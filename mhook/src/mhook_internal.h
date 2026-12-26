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
#include <cstdint>

#include <array>
#include <memory>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>

#include <mhook/win32_api.h>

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

/**
 * @brief One x64 RIP-relative instruction recorded for later fixup (was MHOOKS_RIPINFO).
 *
 * A plain aggregate, so its public fields are snake_case (ruling D6).
 */
struct RipInfo
{
    /// Byte offset, from the start of the decoded code, of the instruction's
    /// disp32: the instruction's own offset plus a hardcoded 3 (REX + opcode +
    /// ModRM). The +3 is kept from the original (ruling D3); disasm-pp does not
    /// expose the displacement's real byte position.
    std::size_t offset = 0;
    /// The instruction's displacement as disasm decoded it (full 64-bit value,
    /// kept wide so the fixup's arithmetic stays bit-identical to the original).
    std::int64_t displacement = 0;
};

/**
 * @brief What disassembleAndSkip learned about the code it covered (was MHOOKS_PATCHDATA).
 *
 * A plain aggregate, so its public fields are snake_case (ruling D6). Only x64
 * fills it; on x86 it stays in its default (all-zero) state.
 */
struct PatchData
{
    /// Largest (displacement + instruction offset) over recorded instructions, or 0.
    /// Passed to TrampolineAlloc, which narrows its allocation window with it.
    std::int64_t limit_up = 0;
    /// Smallest (displacement + instruction offset) over recorded instructions, or 0.
    std::int64_t limit_down = 0;
    /// Number of valid entries in rips.
    std::size_t rip_count = 0;
    /// The recorded RIP-relative instructions, in code order.
    std::array<RipInfo, cMaxRips> rips {};
};

/**
 * @brief Decodes whole instructions from the start of @p code until at least
 *        @p min_bytes are covered (was DisassembleAndSkip).
 *
 * Every decode goes through disasmpp::Decode, in the build's own mode (x86
 * under _M_IX86, x64 under _M_X64), on code.subspan(covered); nothing past the
 * end of @p code is ever read. Decoding stops early, without covering the
 * stopping instruction, when:
 *
 * - an instruction does not decode (any disasmpp::DecodeError);
 * - its category is Ret, Branch, ConditionalBranch, Call or ConditionalCall
 *   (these cannot be relocated into a trampoline);
 * - x64 only: it has an IP-relative operand that is not the supported form
 *   (below), or it is a supported form but cMaxRips instructions are already
 *   recorded.
 *
 * x64 supported form: a Mov or Lea with a 64-bit operand size, exactly two
 * operands, and a `[rip+disp32]` operand (operand 0 or 1) whose register is
 * RIP. Each one, before the capacity check, widens patch_data's limit_down /
 * limit_up to cover (displacement + its offset in @p code); if there is room it
 * is then recorded in patch_data.rips. On x86 no IP-relative logic runs.
 *
 * @param code Code to decode, starting at the hook target. Callers pass at most
 *        cMaxCodeBytes bytes, clamped to the target's memory region.
 * @param min_bytes Number of bytes that must be covered (MHOOK_JMPSIZE).
 * @param patch_data Reset to its default state, then filled as described.
 *        Its contents are meaningful only when a value is returned.
 * @return The number of bytes covered (at least @p min_bytes, always on an
 *         instruction boundary), or std::nullopt if decoding stopped first.
 *         The original returned the covered count unconditionally and its
 *         caller tested `>= MHOOK_JMPSIZE`; std::nullopt is exactly the
 *         "fewer than min_bytes" case, so callers observe the same outcome.
 */
[[nodiscard]] std::optional<std::size_t> disassembleAndSkip(std::span<const std::byte> code,
                                                            std::size_t min_bytes,
                                                            PatchData& patch_data) noexcept;

/**
 * @brief How many bytes at @p target Mhook_SetHook lets disassembleAndSkip()
 *        read (ruling D9).
 *
 * disasmpp::Decode copies up to 15 bytes of its input eagerly, even for a
 * 1-byte instruction, so an unclamped span over a target near the end of its
 * memory could read into the next, possibly unmapped, page. This walks the
 * VirtualQuery regions from @p target onwards and adds up the readable ones
 * (MEM_COMMIT, not PAGE_NOACCESS or PAGE_GUARD) until cMaxCodeBytes is
 * reached, so code that straddles two adjacent committed regions (for example
 * pages with different protections) is still fully decodable.
 *
 * @param api    Seam through which VirtualQuery is called.
 * @param target First byte of the code to be decoded.
 * @return cMaxCodeBytes if the very first query fails (no information: the
 *         original unclamped behaviour); otherwise the readable byte count
 *         from @p target, at most cMaxCodeBytes, 0 if @p target itself is not
 *         readable (the hook then fails cleanly instead of faulting).
 *
 * Thread safety: stateless apart from the calls into @p api.
 */
[[nodiscard]] std::size_t decodableCodeSize(IWin32Api& api, const std::byte* target) noexcept;

/**
 * @brief Re-targets the RIP-relative displacements recorded by
 *        disassembleAndSkip() after the instructions they belong to were copied
 *        from the target into a trampoline.
 *
 * For each recorded RipInfo, writes the 4-byte little-endian disp32
 * `displacement - trampoline_to_target_offset` at `trampoline_code[offset]`,
 * so the copied instruction still addresses the original memory. The result is
 * truncated to 32 bits exactly as the original code did; it is computed with
 * unsigned arithmetic, which gives the same bits without signed overflow.
 * TrampolineAlloc's window (derived from PatchData's limits) is what keeps the
 * true value within ±2 GB.
 *
 * On x86 builds there is no RIP-relative addressing: the function compiles to
 * a no-op and modifies nothing (ARCHITECTURE.md §8).
 *
 * @param trampoline_code             The trampoline's copy of the target code
 *                                    (Trampoline::codeTrampoline). Each record's
 *                                    offset + 4 must lie inside it (checked by
 *                                    assert in Debug builds).
 * @param trampoline_to_target_offset Address of trampoline_code minus address of
 *                                    the target code it was copied from.
 * @param patch_data                  Records produced by disassembleAndSkip().
 *
 * Thread safety: writes only @p trampoline_code; the caller holds hookLock().
 */
void fixupIpRelativeAddressing(std::span<std::byte> trampoline_code,
                               std::int64_t trampoline_to_target_offset,
                               const PatchData& patch_data) noexcept;

/**
 * @name Trampoline lists
 *
 * Two intrusive doubly linked lists through Trampoline::pPrevTrampoline /
 * pNextTrampoline (were g_pHooks and g_pFreeList). A trampoline is on at most
 * one of them; a used trampoline that was unhooked is on neither (it is leaked
 * on purpose, ARCHITECTURE.md §5). Both are guarded by hookLock(); the
 * functions below that touch them expect the caller to hold it.
 *
 * Tests that drive these functions must save both heads first and restore them
 * afterwards, so the engine's real state (and other tests) are not disturbed.
 * @{
 */
/// @brief Head of the list of trampolines that currently hold a hook (null when empty).
extern Trampoline* gHooks;
/// @brief Head of the list of carved, never-used trampolines (null when empty).
extern Trampoline* gFreeList;
/// @}

/**
 * @brief Unlinks @p node from the list headed by @p list_head (was ListRemove).
 *
 * Relinks the neighbours, advances @p list_head if @p node was its head, and
 * clears both of @p node's links.
 *
 * @param list_head Head of the list @p node is on (gHooks or gFreeList).
 * @param node      Entry to remove; must be on that list.
 */
void listRemove(Trampoline*& list_head, Trampoline& node) noexcept;

/**
 * @brief Makes @p node the new head of the list headed by @p list_head (was ListPrepend).
 *
 * @param list_head Head of the list to prepend to; updated to &node.
 * @param node      Entry to insert; must not be on any list.
 */
void listPrepend(Trampoline*& list_head, Trampoline& node) noexcept;

/**
 * @brief Size of the blocks trampolines are carved from:
 *        max(SYSTEM_INFO::dwAllocationGranularity, 4096).
 *
 * Calls ::GetSystemInfo directly (not through IWin32Api). Kept separate from
 * blockAlloc() so tests can pass a smaller block size.
 */
[[nodiscard]] std::size_t allocationBlockSize() noexcept;

/**
 * @brief Commits one PAGE_EXECUTE_READWRITE block near @p target and carves it
 *        into Trampoline entries (was BlockAlloc).
 *
 * Candidates start at @p target rounded down to @p block_size and spiral
 * outwards one block at a time: 0, -1, +1, -2, +2, ... blocks. The search runs
 * while a candidate lies strictly inside (@p lower, @p upper), and ends at the
 * first candidate where api.virtualQuery fails. A candidate is tried when its
 * region is MEM_FREE and at least @p block_size long; it is used when
 * api.virtualAlloc(candidate, block_size, MEM_COMMIT | MEM_RESERVE,
 * PAGE_EXECUTE_READWRITE) succeeds, otherwise the spiral continues. Address
 * arithmetic is modulo 2^N (as in the original), so a candidate that steps
 * past either end of the address space wraps and fails the window test.
 *
 * The block holds block_size / sizeof(Trampoline) entries, chained in address
 * order through pPrevTrampoline/pNextTrampoline; the first entry's prev and the
 * last entry's next are null. The free list is not touched: splicing the
 * entries into gFreeList is the caller's job (trampolineAlloc()).
 *
 * @param api        Seam through which VirtualQuery and VirtualAlloc are called.
 * @param target     Address the block should be near (the hook target).
 * @param lower      Exclusive lower bound for the block's address.
 * @param upper      Exclusive upper bound for the block's address.
 * @param block_size Bytes to allocate; Mhook_SetHook passes allocationBlockSize().
 *                   The memory api.virtualAlloc returns must be zero-filled
 *                   and at least this long.
 * @return The carved entries, or std::nullopt if no candidate could be
 *         allocated or @p block_size cannot hold a single Trampoline.
 */
[[nodiscard]] std::optional<std::span<Trampoline>> blockAlloc(IWin32Api& api,
                                                              const std::byte* target,
                                                              const std::byte* lower,
                                                              const std::byte* upper,
                                                              std::size_t block_size) noexcept;

/**
 * @brief Takes the first gFreeList entry whose address lies strictly inside
 *        (@p lower, @p upper) (was FindTrampolineInRange).
 *
 * The entry is unlinked from gFreeList (with listRemove()) before it is
 * returned. Only the entry's start address is compared.
 *
 * @return The entry, now on no list, or nullptr if none is in range.
 */
[[nodiscard]] Trampoline* findTrampolineInRange(const std::byte* lower, const std::byte* upper) noexcept;

/**
 * @brief Gets a free trampoline within reach of @p target and puts it on
 *        gHooks (was TrampolineAlloc).
 *
 * The window is (target + limit_up - 0x7fff0000, target + limit_down +
 * 0x7ff80000), with the lower bound clamped to 1 and the upper bound to
 * 0xfffffffffff80000 (both 64-bit constants truncate to 32 bits on Win32, as
 * in the original). gFreeList is searched first; if nothing is in range a new
 * block is allocated with blockAlloc() and its entries are spliced in front of
 * gFreeList (new entries first, then the existing list), then the search is
 * repeated.
 *
 * Unlike the original, a failed blockAlloc() leaves gFreeList unchanged
 * (ARCHITECTURE.md §9), and the old list head's pPrevTrampoline is set to the
 * new block's last entry (ruling D2).
 *
 * @param api        Seam passed to blockAlloc().
 * @param target     The hook target.
 * @param limit_up   PatchData::limit_up from disassembleAndSkip() (0 on x86).
 * @param limit_down PatchData::limit_down from disassembleAndSkip() (0 on x86).
 * @param block_size Passed to blockAlloc(); Mhook_SetHook passes allocationBlockSize().
 * @return The trampoline, now the head of gHooks, or nullptr on failure.
 */
[[nodiscard]] Trampoline* trampolineAlloc(IWin32Api& api,
                                          const std::byte* target,
                                          std::int64_t limit_up,
                                          std::int64_t limit_down,
                                          std::size_t block_size) noexcept;

/**
 * @brief Finds the gHooks entry whose codeTrampoline is @p hooked_function (was TrampolineGet).
 *
 * @return The entry, or nullptr if no hook has that trampoline address.
 */
[[nodiscard]] Trampoline* trampolineGet(TrampolineAddress hooked_function) noexcept;

/**
 * @brief Removes @p trampoline from gHooks (was TrampolineFree).
 *
 * If @p never_used is true (Mhook_SetHook's failure path) the entry is put back
 * at the head of gFreeList. Otherwise (Mhook_Unhook) it is deliberately leaked:
 * a thread may still return into its code, so it is never reused or freed
 * (ARCHITECTURE.md §5).
 *
 * @param trampoline Entry on gHooks.
 * @param never_used True if no thread can have executed the trampoline's code.
 */
void trampolineFree(Trampoline& trampoline, bool never_used) noexcept;

/**
 * @name Thread suspension
 *
 * Mhook_SetHook and Mhook_Unhook suspend every other thread of the process
 * while they rewrite a function's first bytes, and make sure no suspended
 * thread's instruction pointer lies inside those bytes (ARCHITECTURE.md
 * section 6). Every Toolhelp, thread-control and Sleep call goes through
 * IWin32Api (ruling D1); CloseHandle, GetCurrentThreadId, GetCurrentProcessId
 * and Get/SetThreadPriority stay direct calls.
 *
 * Suspension is best effort, exactly as in the original: a thread that cannot
 * be opened or suspended, or whose IP cannot be moved out of the patch range,
 * is skipped and the hook proceeds anyway.
 *
 * Thread safety: none of these functions is thread-safe. Mhook_SetHook and
 * Mhook_Unhook call them while holding hookLock().
 * @{
 */

/// @brief Number of resume-sleep-resuspend retries for a thread whose IP is in
///        the patch range before it is given up on (so at most 4 IP probes).
inline constexpr int cSuspendRetryCount = 3;

/// @brief Pause between resuming a colliding thread and suspending it again, in ms.
inline constexpr DWORD cSuspendRetryDelayMs = 100;

/**
 * @brief Move-only owner of a Win32 kernel-object HANDLE.
 *
 * Closes the handle with a direct ::CloseHandle when destroyed, reset or
 * move-assigned over. Both NULL and INVALID_HANDLE_VALUE count as "no handle"
 * (the original GOOD_HANDLE test) and are never closed, so it can hold the
 * result of OpenThread (NULL on failure) and CreateToolhelp32Snapshot
 * (INVALID_HANDLE_VALUE on failure) alike.
 *
 * Owning a thread handle does not keep the thread suspended or resume it:
 * closing a suspended thread's handle leaves the thread suspended. Resuming is
 * resumeOtherThreads()'s job.
 *
 * Thread safety: a single instance must not be used from two threads at once.
 */
class UniqueHandle
{
public:
    /// @brief No handle.
    UniqueHandle() noexcept = default;

    /// @brief Takes ownership of @p handle (which may be NULL or INVALID_HANDLE_VALUE).
    explicit UniqueHandle(HANDLE handle) noexcept
        : _handle {handle}
    {
    }

    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;

    /// @brief Takes over @p other's handle; @p other is left holding none.
    UniqueHandle(UniqueHandle&& other) noexcept
        : _handle {std::exchange(other._handle, nullptr)}
    {
    }

    /// @brief Closes the current handle (if valid), then takes over @p other's.
    UniqueHandle& operator=(UniqueHandle&& other) noexcept
    {
        if (this != &other) {
            reset(std::exchange(other._handle, nullptr));
        }
        return *this;
    }

    /// @brief Closes the handle if it is valid.
    ~UniqueHandle() { reset(); }

    /// @brief The owned handle value, still owned by this object.
    [[nodiscard]] HANDLE get() const noexcept { return _handle; }

    /// @brief True unless the handle is NULL or INVALID_HANDLE_VALUE.
    [[nodiscard]] explicit operator bool() const noexcept { return isValid(_handle); }

    /// @brief Closes the current handle (if valid) and takes ownership of @p handle.
    void reset(HANDLE handle = nullptr) noexcept
    {
        const HANDLE old = std::exchange(_handle, handle);
        if (isValid(old)) {
            ::CloseHandle(old);
        }
    }

private:
    [[nodiscard]] static bool isValid(HANDLE handle) noexcept
    {
        return handle != nullptr && handle != INVALID_HANDLE_VALUE;
    }

    HANDLE _handle = nullptr;
};

/// @brief Result of one suspendOneThread() call.
enum class SuspendOutcome
{
    Suspended,  ///< suspended, IP clear of the patch range (or unreadable); handle kept
    OpenFailed,  ///< api.openThread failed; nothing to close
    SuspendFailed,  ///< api.suspendThread returned (DWORD)-1; handle closed
    GivenUp,  ///< IP still in the patch range after cSuspendRetryCount retries; resumed, handle closed
};

/// @brief What suspendOneThread() reports: the outcome and, only for
///        SuspendOutcome::Suspended, the owned handle of the suspended thread.
struct SuspendAttempt
{
    SuspendOutcome outcome = SuspendOutcome::OpenFailed;
    UniqueHandle handle;  ///< valid only when outcome is Suspended
};

/// @brief One thread suspendOtherThreads() suspended and kept (replaces an
///        entry of the old g_hThreadHandles array). Move-only.
struct SuspendedThread
{
    UniqueHandle handle;  ///< owned; resumeOtherThreads() resumes, then closes it
    DWORD thread_id = 0;  ///< Toolhelp thread id, for diagnostics and tests
};

/// @brief What suspendOtherThreads() returns.
struct SuspendAllResult
{
    SuspendAllResult() noexcept = default;
    SuspendAllResult(const SuspendAllResult&) = delete;
    SuspendAllResult& operator=(const SuspendAllResult&) = delete;
    SuspendAllResult(SuspendAllResult&& other) noexcept
        : threads {std::move(other.threads)}
        , thread_count {std::exchange(other.thread_count, 0)}
        , succeeded {std::exchange(other.succeeded, false)}
    {
    }
    SuspendAllResult& operator=(SuspendAllResult&& other) noexcept
    {
        if (this != &other) {
            threads = std::move(other.threads);
            thread_count = std::exchange(other.thread_count, 0);
            succeeded = std::exchange(other.succeeded, false);
        }
        return *this;
    }

    /// The threads left suspended, in enumeration order; the caller owns them
    /// and must pass them to resumeOtherThreads().
    std::unique_ptr<SuspendedThread[]> threads;
    std::size_t thread_count = 0;  ///< Number of occupied slots.
    /// The original SuspendOtherThreads' BOOL result: false if the snapshot
    /// failed, no other thread of the process was counted, or the handle list
    /// could not be allocated; true otherwise, even if individual threads were
    /// skipped. Mhook_SetHook/Mhook_Unhook ignore it, as before.
    bool succeeded = false;
};

/**
 * @brief Suspends one thread and makes sure its instruction pointer is outside
 *        @p patch_range (was SuspendOneThread).
 *
 * Opens the thread once with THREAD_ALL_ACCESS and suspends it. Then, while
 * api.getThreadContext (CONTEXT_CONTROL) succeeds, reads Eip/Rip: if the IP is
 * outside [patch_range.begin, patch_range.end) the thread stays suspended
 * (Suspended). If it is inside, the thread is resumed, api.sleep(100) is
 * called and the thread is suspended again (the re-suspend's result is not
 * checked), up to cSuspendRetryCount times; on the next collision it is
 * resumed, its handle closed, and the outcome is GivenUp. A failing
 * getThreadContext ends the loop, at the start or mid-retry, and the thread
 * counts as Suspended with its handle kept (the original's behaviour, kept on
 * purpose, ruling D3).
 *
 * @param api         Seam for openThread/suspendThread/getThreadContext/resumeThread/sleep.
 * @param thread_id   Thread to suspend; must not be the calling thread.
 * @param patch_range Bytes about to be overwritten; only compared, never read.
 * @return The outcome; the handle is valid only for SuspendOutcome::Suspended,
 *         and the caller then owns a suspended thread it must resume.
 */
[[nodiscard]] SuspendAttempt suspendOneThread(IWin32Api& api,
                                              DWORD thread_id,
                                              std::span<const std::byte> patch_range) noexcept;

/**
 * @brief Suspends every other thread of the current process, keeping their
 *        IPs out of @p patch_range (was SuspendOtherThreads).
 *
 * Raises the calling thread to THREAD_PRIORITY_TIME_CRITICAL, takes a
 * TH32CS_SNAPTHREAD snapshot of the current process and walks it twice,
 * considering only entries whose th32OwnerProcessID is the current process and
 * whose th32ThreadID is not the calling thread (THREADENTRY32::dwSize is reset
 * before every Thread32First/Next). The first pass counts them; if the count is
 * zero nothing is suspended. The second pass calls suspendOneThread() for each
 * and keeps the Suspended ones; every other outcome is tolerated. Then the
 * snapshot is closed and the priority restored.
 *
 * The first pass bounds the preallocated array. If the second pass sees more
 * threads than counted, it stops once that array is full (ruling D15).
 *
 * If the result is not succeeded, resumeOtherThreads() is called on the (then
 * empty) list, as the original did; it only toggles the priority. If allocating
 * the array fails, no threads are suspended and a not-succeeded result is
 * returned. No exception escapes.
 *
 * @param api         Seam for the Toolhelp calls and, through suspendOneThread(),
 *                    the thread-control calls.
 * @param patch_range Bytes about to be overwritten; only compared, never read.
 * @return The suspended threads (ownership passes to the caller, who must call
 *         resumeOtherThreads()) and the original BOOL result.
 */
[[nodiscard]] SuspendAllResult suspendOtherThreads(IWin32Api& api, std::span<const std::byte> patch_range) noexcept;

/**
 * @brief Resumes and closes every thread in @p threads, then clears it (was ResumeOtherThreads).
 *
 * Raises the calling thread to THREAD_PRIORITY_TIME_CRITICAL, then for each
 * entry, in order, calls api.resumeThread and then closes the handle; finally
 * restores the priority. The priority is toggled even when @p threads is
 * empty, as before. Resume failures are ignored.
 *
 * @param api     Seam for resumeThread.
 * @param result Result from suspendOtherThreads(); its thread count is zero on return.
 */
void resumeOtherThreads(IWin32Api& api, SuspendAllResult& result) noexcept;

/// @}

/**
 * @name Hook transactions
 *
 * Injectable implementations behind the public C ABI. Production entry
 * points pass defaultWin32Api(); unit tests pass FakeWin32Api to exercise
 * allocation and memory-protection failure paths deterministically.
 * @{
 */

/**
 * @brief Implements Mhook_SetHook using @p api for Win32 seam calls.
 *
 * Null inputs are rejected before hookLock() is taken. On failure the caller's
 * slot and target bytes are left unchanged, and a never-used trampoline is
 * returned to gFreeList.
 */
[[nodiscard]] BOOL setHook(IWin32Api& api, PVOID* system_function, PVOID hook_function);

/**
 * @brief Implements Mhook_Unhook using @p api for Win32 seam calls.
 *
 * Null or unknown trampoline pointers fail without mutation. A protection
 * failure leaves the installed hook and caller's slot intact.
 */
[[nodiscard]] BOOL unhook(IWin32Api& api, PVOID* hooked_function);

/// @}

}  // namespace mhook::detail
