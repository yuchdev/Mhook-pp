// Copyright (c) 2007-2008, Marton Anka, 2018 Yurii Cherkasov
//
// Permission is hereby granted, free of charge, to any person obtaining a
// copy of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sub-license,
// and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
// THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
// IN THE SOFTWARE.

/**
 * @file mhook_internal.h
 * @brief Private declarations shared by the mhook engine and its unit tests.
 *
 * Not installed and not under include/, so it is not part of the public API.
 * Everything here lives in mhook::detail with external linkage so mhook_tests
 * can call the internals directly (milestone 0005, ruling D4).
 */

#pragma once

#include <Windows.h>
#include <cstddef>

#include <array>
#include <type_traits>

namespace mhook::detail
{

/// @brief Size of each of a Trampoline's code buffers, in bytes (was MHOOKS_MAX_CODE_BYTES).
inline constexpr std::size_t cMaxCodeBytes = 32;

/// @brief Maximum number of RIP-relative instructions patched per hook (was MHOOKS_MAX_RIPS).
inline constexpr std::size_t cMaxRips = 4;

/**
 * @brief Non-owning code address tagged with what it points at.
 *
 * Each Tag gives a distinct type, so a system-function address, a hook-function
 * address and a trampoline's code address cannot be assigned to one another
 * without a visible conversion through get(). The wrapper is exactly one
 * pointer, trivially copyable and destructible, and its all-zero bit pattern
 * is the null (default) state, so it can live inside a Trampoline carved from
 * zeroed VirtualAlloc memory.
 *
 * @tparam Tag Empty marker type naming the kind of address.
 */
template<typename Tag>
class Address
{
public:
    /// @brief Null address.
    constexpr Address() noexcept = default;

    /// @brief Wraps @p ptr; explicit so raw pointers never convert silently.
    constexpr explicit Address(std::byte* ptr) noexcept
        : _ptr {ptr}
    {
    }

    /**
     * @brief Wraps a Win32-style untyped pointer (PVOID, PBYTE, ...).
     *
     * The named factory keeps the void*-to-byte conversion visible at call
     * sites while avoiding a reinterpret_cast at each of them.
     */
    [[nodiscard]] static Address fromPointer(void* ptr) noexcept { return Address {static_cast<std::byte*>(ptr)}; }

    /// @brief The wrapped pointer (null for a default-constructed Address).
    [[nodiscard]] constexpr std::byte* get() const noexcept { return _ptr; }

    /// @brief True if the address is non-null.
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return _ptr != nullptr; }

    /// @brief Same-tag equality; addresses of different tags do not compare.
    [[nodiscard]] friend constexpr bool operator==(Address lhs, Address rhs) noexcept = default;

private:
    std::byte* _ptr = nullptr;
};

/// @brief Tag for the address of the original (hooked) function's code.
struct SystemFunctionTag
{
};

/// @brief Tag for the address of the caller-supplied hook function.
struct HookFunctionTag
{
};

/// @brief Tag for the address of a trampoline's relocated-code entry point.
struct TrampolineTag
{
};

/// @brief Address of the function being hooked (after SkipJumps).
using SystemFunctionAddress = Address<SystemFunctionTag>;
/// @brief Address of the hook function (after SkipJumps).
using HookFunctionAddress = Address<HookFunctionTag>;
/// @brief Address of Trampoline::codeTrampoline, the "call original" entry point handed to callers.
using TrampolineAddress = Address<TrampolineTag>;

/**
 * @brief Everything mhook stores about one hook (was MHOOKS_TRAMPOLINE).
 *
 * Trampolines are carved from 4 KB VirtualAlloc'd, zero-filled blocks that
 * BlockAlloc casts to Trampoline* without constructing objects. That is valid
 * because Trampoline is an implicit-lifetime aggregate whose all-zero bit
 * pattern equals its default state; the static_asserts below pin this down.
 * Its size must also stay what it was, because BlockAlloc's trampolines-per-
 * block count is cAllocSize / sizeof(Trampoline).
 *
 * The field names and order are kept from the original struct for
 * reviewability against it; this deliberately departs from the _snake_case
 * member convention (ruling D6) for this aggregate only.
 *
 * Executable code lives in the three code buffers, so the whole structure is
 * made PAGE_EXECUTE_READWRITE while a hook is written.
 */
struct Trampoline
{
    SystemFunctionAddress pSystemFunction;  ///< the original system function
    DWORD cbOverwrittenCode = 0;  ///< number of bytes overwritten by the jump
    HookFunctionAddress pHookFunction;  ///< the hook function that we provide
    /// code that jumps to the hook function (used when the hook is out of rel32 range)
    std::array<std::byte, cMaxCodeBytes> codeJumpToHookFunction {};
    /// the first few bytes from the system function and a jump to the remainder in the original location
    std::array<std::byte, cMaxCodeBytes> codeTrampoline {};
    /// unmodified original code (codeTrampoline gets its IP-relative addressing patched)
    std::array<std::byte, cMaxCodeBytes> codeUntouched {};
    /// in the free list: previous free entry; in the hook list: previous hook
    Trampoline* pPrevTrampoline = nullptr;
    /// in the free list: next free entry; in the hook list: next hook
    Trampoline* pNextTrampoline = nullptr;
};

static_assert(sizeof(SystemFunctionAddress) == sizeof(void*));
static_assert(std::is_trivially_copyable_v<SystemFunctionAddress>);
static_assert(std::is_trivially_destructible_v<SystemFunctionAddress>);
static_assert(!std::is_convertible_v<SystemFunctionAddress, HookFunctionAddress>);
static_assert(!std::is_convertible_v<HookFunctionAddress, TrampolineAddress>);
static_assert(!std::is_convertible_v<TrampolineAddress, SystemFunctionAddress>);
static_assert(std::is_aggregate_v<Trampoline>);
static_assert(std::is_trivially_copyable_v<Trampoline>);
static_assert(std::is_trivially_destructible_v<Trampoline>);
static_assert(sizeof(Trampoline) == (sizeof(void*) == 8 ? 136 : 116),
              "Trampoline size changed; BlockAlloc's per-block count depends on it");

/**
 * @brief Thin owner of a Win32 CRITICAL_SECTION satisfying BasicLockable, so
 *        it can be held with std::scoped_lock / std::lock_guard.
 *
 * The constructor initialises the critical section and the destructor deletes
 * it. The engine's own instance, hookLock(), is never destroyed (ruling D5),
 * so its critical section is never deleted, as in the original code; the
 * destructor only matters for short-lived instances such as those in tests.
 *
 * Non-copyable and non-movable: a CRITICAL_SECTION must not be relocated
 * after initialisation.
 *
 * Thread safety: lock()/unlock() are safe to call from any thread; the lock is
 * recursive, like every Win32 critical section.
 */
class CriticalSection
{
public:
    /// @brief Initialises the underlying CRITICAL_SECTION.
    CriticalSection() noexcept { InitializeCriticalSection(&_cs); }

    CriticalSection(const CriticalSection&) = delete;
    CriticalSection& operator=(const CriticalSection&) = delete;
    CriticalSection(CriticalSection&&) = delete;
    CriticalSection& operator=(CriticalSection&&) = delete;

    /// @brief Deletes the underlying CRITICAL_SECTION. The caller must not own it.
    ~CriticalSection() { DeleteCriticalSection(&_cs); }

    /// @brief Blocks until the calling thread owns the critical section.
    void lock() noexcept { EnterCriticalSection(&_cs); }

    /// @brief Releases one level of ownership held by the calling thread.
    void unlock() noexcept { LeaveCriticalSection(&_cs); }

private:
    CRITICAL_SECTION _cs {};
};

/**
 * @brief The global lock guarding all of mhook's hook and trampoline state.
 *
 * Mhook_SetHook and Mhook_Unhook hold it for the whole of their work. The
 * instance is created on first use and never destroyed, so it stays usable
 * during static teardown (Mhook_Unhook may be called from another object's
 * static destructor), the same pattern as mhook::defaultWin32Api().
 *
 * First-use construction relies on C++11 thread-safe function-local static
 * initialisation. This replaces the old g_bVarsInitialized flag, whose
 * unsynchronised check-then-initialise could race on the first concurrent
 * calls; the change is strictly safer and not externally observable.
 *
 * @return The process-wide hook lock.
 */
CriticalSection& hookLock() noexcept;

/**
 * @brief Follows jump stubs from @p code to the real function body (was SkipJumps).
 *
 * Mhook_SetHook calls it on both the system function and the hook function, so
 * import thunks, incremental-linking stubs and hot-patch pads are hooked at the
 * code they lead to. Patterns, checked in this order:
 *
 * - x86 only, two independent optional skips applied in sequence: `8B FF`
 *   (`mov edi,edi` hot-patch pad) advances 2 bytes, then `55 8B EC 5D`
 *   (MSVC's collapsed `push ebp; mov ebp,esp; pop ebp`) advances 4 bytes.
 *   They do not recurse; the jump checks below run at the advanced position.
 * - `FF 25`: on x86, `jmp dword ptr [abs32]`: reads the absolute pointer at
 *   code+2, then reads the pointer stored there, and follows that (a double
 *   dereference). On x64, `jmp qword ptr [rip+disp32]`: reads the 8-byte
 *   pointer at code+6+disp32 and follows it.
 * - x64 only, `48 FF 25 disp32` (REX.W form): reads the 8-byte pointer at
 *   code+7+disp32 and follows it.
 * - `E9 rel32`: follows code+5+rel32.
 * - `EB rel8`: follows code+2+rel8, with rel8 signed.
 *
 * Each followed destination is resolved recursively, so chains of stubs are
 * walked to the end. Operands are read with std::memcpy, so they may be
 * unaligned.
 *
 * @param code Address of the code to inspect; must be readable.
 * @return The final address reached after following every jump. If no jump
 *         matches at the (possibly pad-advanced) position, returns @p code
 *         itself, not the address after an x86 pad.
 *
 * @warning Reads target memory (and any pointer slots it references) in place
 *          without validating that it is readable, unchanged from the
 *          original; an unreadable address faults.
 * @warning No cycle guard: stubs that jump to each other (or `EB FE`) recurse
 *          without end, as in the original. Kept as-is for behaviour parity;
 *          a candidate for a future hardening task.
 */
[[nodiscard]] std::byte* skipJumps(std::byte* code) noexcept;

}  // namespace mhook::detail
