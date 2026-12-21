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

#pragma once

// C++20 wrapper over the C ABI in <mhook/mhook.h> (milestone 0006, story 02.0).
//
// Everything here is implemented only by calling Mhook_SetHook and
// Mhook_Unhook: no Win32 call and no mhook::detail internal is used, so the
// wrapper cannot drift from the C functions' behaviour.

#include <type_traits>
#include <utility>

#include <disasm-pp/expected.hpp>
#include <mhook/mhook.h>

namespace mhook
{

/**
 * @brief Holds either a value of type T or an error of type E.
 *
 * MhookPlus builds as C++20, which has no std::expected (milestone 0006,
 * ruling D1), so this aliases the in-house disasmpp::Expected. Moving to
 * C++23 changes only this alias and Unexpected.
 */
template<class T, class E>
using Expected = disasmpp::Expected<T, E>;

/// @brief Wraps an error so it can initialise an Expected in its error state.
template<class E>
using Unexpected = disasmpp::Unexpected<E>;

/// @brief Why mhook::SetHook failed.
enum class HookError
{
    /// Mhook_SetHook returned FALSE. Its single BOOL result does not say why
    /// (for example a null argument, or target code mhook cannot relocate).
    SetHookFailed,
};

class Hook;

/**
 * @brief Installs a hook through Mhook_SetHook and returns an owning Hook.
 *
 * On success, Mhook_SetHook rewrites @p *system_function_slot to point at the
 * trampoline, and the returned Hook owns the installation: destroying it calls
 * Mhook_Unhook(@p system_function_slot). On failure, nothing is installed and
 * @p *system_function_slot is left unchanged.
 *
 * Thread safety: the installation is serialised against every other
 * Mhook_SetHook / Mhook_Unhook call in the process by mhook's global lock,
 * which the C function takes.
 *
 * @param system_function_slot Pointer to the caller's function pointer. Must
 *        stay valid for the whole lifetime of the returned Hook (see Hook).
 * @param hook_function The function that runs instead of the target.
 * @return The owning Hook, or HookError::SetHookFailed if Mhook_SetHook
 *         returned FALSE (including for a null @p system_function_slot, a null
 *         @p *system_function_slot or a null @p hook_function).
 */
[[nodiscard]] Expected<Hook, HookError> SetHook(PVOID* system_function_slot, PVOID hook_function);

/**
 * @brief Move-only RAII owner of one hook installed by mhook::SetHook.
 *
 * A Hook stores the caller's function-pointer slot, the PVOID* that was passed
 * to SetHook; it does not copy the pointer. While it owns a hook, that slot
 * holds the trampoline address, through which the original code can be called
 * (see OriginalFunction()). Its destructor calls Mhook_Unhook on the slot,
 * which removes the hook and writes the original function's address back
 * through the slot. That address is the target after mhook has followed any
 * leading jump stubs (for example an incremental-linking thunk), so it can
 * differ from the pointer originally stored in the slot.
 *
 * Ownership: the Hook does not own the slot. **The slot must outlive the Hook**,
 * because the destructor writes through it. Using, for example, a local
 * variable that goes out of scope before the Hook does is undefined
 * behaviour. A Hook owns at most one installed hook; copying is deleted
 * because two owners would both unhook it.
 *
 * Empty and moved-from state: a default-constructed Hook, and a Hook that has
 * been moved from, own nothing. OriginalFunction() returns nullptr, and
 * destroying or move-assigning over them calls nothing.
 *
 * Thread safety: installing and removing hooks is serialised by mhook's global
 * lock, taken inside Mhook_SetHook / Mhook_Unhook, so different Hook objects
 * may be created and destroyed on different threads. A single Hook object, and
 * its slot, are not synchronised: do not use or destroy one Hook from two
 * threads at once, and do not read the slot while another thread destroys the
 * Hook. As with the C API, unhooking while another thread is still executing
 * inside the hook function is the caller's responsibility.
 */
class Hook
{
public:
    /// @brief Owns nothing.
    Hook() noexcept = default;

    /// @brief Calls Mhook_Unhook on the slot if this Hook owns a hook; otherwise does nothing.
    ~Hook() noexcept;

    Hook(const Hook&) = delete;
    Hook& operator=(const Hook&) = delete;

    /// @brief Takes over @p other's hook; @p other is left owning nothing.
    Hook(Hook&& other) noexcept;

    /**
     * @brief Unhooks whatever this Hook owns, then takes over @p other's hook.
     *
     * @p other is left owning nothing. Self-move-assignment does nothing and
     * keeps the hook installed.
     */
    Hook& operator=(Hook&& other) noexcept;

    /**
     * @brief The trampoline address: call it, cast to the target's type, to run
     *        the original code.
     *
     * This is the current value of the caller's slot, which Mhook_SetHook
     * rewrote to the trampoline.
     *
     * @return The trampoline while this Hook owns a hook; nullptr when it is
     *         empty or moved-from.
     */
    [[nodiscard]] PVOID OriginalFunction() const noexcept;

private:
    friend Expected<Hook, HookError> SetHook(PVOID* system_function_slot, PVOID hook_function);

    /// The caller's slot that Mhook_SetHook rewrote; null when owning nothing.
    PVOID* _system_function_slot = nullptr;
};

// The class's ownership contract, checked at compile time.
static_assert(!std::is_copy_constructible_v<Hook> && !std::is_copy_assignable_v<Hook>,
              "mhook::Hook must not be copyable");
static_assert(std::is_nothrow_move_constructible_v<Hook> && std::is_nothrow_move_assignable_v<Hook>,
              "mhook::Hook must be nothrow-movable");

inline Expected<Hook, HookError> SetHook(PVOID* system_function_slot, PVOID hook_function)
{
    // the C function rejects null arguments itself (ruling D3), so no checks here
    if (Mhook_SetHook(system_function_slot, hook_function) == FALSE) {
        return Unexpected<HookError> {HookError::SetHookFailed};
    }
    Hook hook;
    hook._system_function_slot = system_function_slot;
    return hook;
}

inline Hook::~Hook() noexcept
{
    if (_system_function_slot != nullptr) {
        // FALSE (hook not found) leaves nothing to undo, and a destructor cannot report it
        static_cast<void>(Mhook_Unhook(_system_function_slot));
    }
}

inline Hook::Hook(Hook&& other) noexcept
    : _system_function_slot {std::exchange(other._system_function_slot, nullptr)}
{
}

inline Hook& Hook::operator=(Hook&& other) noexcept
{
    if (this != &other) {
        // release the hook this object owns before taking over other's
        if (_system_function_slot != nullptr) {
            static_cast<void>(Mhook_Unhook(_system_function_slot));
        }
        _system_function_slot = std::exchange(other._system_function_slot, nullptr);
    }
    return *this;
}

inline PVOID Hook::OriginalFunction() const noexcept
{
    return _system_function_slot != nullptr ? *_system_function_slot : nullptr;
}

}  // namespace mhook
