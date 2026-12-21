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
 * trampoline, and the returned Hook owns the installation: it records that
 * trampoline, and destroying it removes exactly that hook (see Hook). On
 * failure, nothing is installed and @p *system_function_slot is left
 * unchanged.
 *
 * Thread safety: the installation is serialised against every other
 * Mhook_SetHook / Mhook_Unhook call in the process by mhook's global lock,
 * which the C function takes.
 *
 * @param system_function_slot Pointer to the caller's function pointer. Must
 *        stay valid for the whole lifetime of the returned Hook, which may
 *        write the original address back through it (see Hook).
 * @param hook_function The function that runs instead of the target.
 * @return The owning Hook, or HookError::SetHookFailed if Mhook_SetHook
 *         returned FALSE (including for a null @p system_function_slot, a null
 *         @p *system_function_slot or a null @p hook_function).
 */
[[nodiscard]] Expected<Hook, HookError> SetHook(PVOID* system_function_slot, PVOID hook_function);

/**
 * @brief Move-only RAII owner of one hook installed by mhook::SetHook.
 *
 * A Hook stores two values: the caller's function-pointer slot (the PVOID*
 * passed to SetHook, not a copy of the pointer it holds) and the trampoline
 * address that Mhook_SetHook wrote into that slot. The trampoline identifies
 * the hook: unhooking calls Mhook_Unhook on a local copy of the stored
 * trampoline, never on the slot, so it always removes exactly the hook this
 * object installed, whatever the slot holds by then. Mhook_Unhook hands back
 * the original function's address, and the Hook writes it into the slot only
 * if the slot still holds this Hook's trampoline. That address is the target
 * after mhook has followed any leading jump stubs (for example an
 * incremental-linking thunk), so it can differ from the pointer originally
 * stored in the slot.
 *
 * Ownership: the Hook does not own the slot. **The slot must outlive the Hook**,
 * because unhooking reads it and may write the restored address through it.
 * Using, for example, a local variable that goes out of scope before the Hook
 * does is undefined behaviour. Overwriting the slot while the Hook lives is
 * harmless: the hook is still removed, and the caller's value is kept. A Hook
 * owns at most one installed hook; copying is deleted because two owners
 * would both unhook it.
 *
 * Trampoline lifetime: mhook never frees an unhooked trampoline, because a
 * thread may still be returning into it. Its relocated original code stays
 * callable after unhooking and still runs the original function, so a slot
 * that was not restored, and any copy of OriginalFunction(), remains safe to
 * call. mhook also never reuses a trampoline address, so a stored trampoline
 * cannot come to name another hook.
 *
 * Unhook failures: the destructor and move-assignment ignore a FALSE from
 * Mhook_Unhook, since they cannot report it; the hook then stays installed
 * with no owner. Callers that must know the hook is gone, for example before
 * unloading the DLL that holds the hook function, should call Reset() first
 * and check its result.
 *
 * Empty and moved-from state: a default-constructed Hook, a Hook that has
 * been moved from, and a Hook after a successful Reset() own nothing.
 * OriginalFunction() returns nullptr, Reset() returns true, and destroying or
 * move-assigning over them calls nothing.
 *
 * Thread safety: installing and removing hooks is serialised by mhook's global
 * lock, taken inside Mhook_SetHook / Mhook_Unhook, so different Hook objects
 * may be created and destroyed on different threads. A single Hook object, and
 * its slot, are not synchronised: do not use or destroy one Hook from two
 * threads at once, and do not access the slot while another thread unhooks
 * the Hook. As with the C API, unhooking while another thread is still
 * executing inside the hook function is the caller's responsibility.
 */
class Hook
{
public:
    /// @brief Owns nothing.
    Hook() noexcept = default;

    /**
     * @brief Removes the hook this Hook owns, if any (see Reset()), ignoring
     *        failure.
     */
    ~Hook() noexcept;

    Hook(const Hook&) = delete;
    Hook& operator=(const Hook&) = delete;

    /// @brief Takes over @p other's hook; @p other is left owning nothing.
    Hook(Hook&& other) noexcept;

    /**
     * @brief Removes whatever hook this Hook owns, then takes over @p other's.
     *
     * A failure to remove the old hook is ignored, as in the destructor: the
     * old hook then stays installed with no owner. Call Reset() first to
     * detect that. @p other is left owning nothing. Self-move-assignment does
     * nothing and keeps the hook installed.
     */
    Hook& operator=(Hook&& other) noexcept;

    /**
     * @brief Removes the hook this Hook owns and reports whether that worked.
     *
     * On success, Mhook_Unhook has removed this Hook's trampoline, the slot
     * holds the original function's address again if it still held the
     * trampoline (otherwise it is left as the caller set it), and this Hook
     * owns nothing.
     *
     * On failure (Mhook_Unhook returned FALSE, for example because the code
     * could not be made writable), nothing changes: the hook stays installed,
     * the slot is untouched, and this Hook keeps ownership, so the caller can
     * retry or log it; the destructor tries once more. If the hook was
     * already removed by a direct Mhook_Unhook call on a copy of the
     * trampoline, every retry returns false, which is harmless.
     *
     * @return true if the owned hook was removed, or if this Hook owned
     *         nothing (so a second Reset() also returns true); false if
     *         Mhook_Unhook failed.
     */
    [[nodiscard]] bool Reset() noexcept;

    /**
     * @brief The trampoline address: call it, cast to the target's type, to run
     *        the original code.
     *
     * This is the value Mhook_SetHook wrote into the caller's slot, as
     * recorded at installation; the slot itself is not read.
     *
     * @return The trampoline while this Hook owns a hook; nullptr when it is
     *         empty or moved-from.
     */
    [[nodiscard]] PVOID OriginalFunction() const noexcept;

private:
    friend Expected<Hook, HookError> SetHook(PVOID* system_function_slot, PVOID hook_function);

    /**
     * @brief The shared unhook step behind Reset(), the destructor and
     *        move-assignment.
     *
     * @return true if nothing was owned or the hook was removed (this Hook is
     *         then empty); false if Mhook_Unhook failed (ownership is kept).
     */
    [[nodiscard]] bool unhookOwned() noexcept;

    /// The caller's slot that Mhook_SetHook rewrote; not owned. Null exactly
    /// when _trampoline is null.
    PVOID* _system_function_slot = nullptr;
    /// The trampoline Mhook_SetHook wrote into the slot; identifies the owned
    /// hook. Null when owning nothing.
    PVOID _trampoline = nullptr;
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
    // the slot now holds the trampoline; record it, since it identifies the hook
    hook._trampoline = *system_function_slot;
    return hook;
}

inline Hook::~Hook() noexcept
{
    // a destructor cannot report a failure; callers who must know call Reset() first
    static_cast<void>(unhookOwned());
}

inline Hook::Hook(Hook&& other) noexcept
    : _system_function_slot {std::exchange(other._system_function_slot, nullptr)}
    , _trampoline {std::exchange(other._trampoline, nullptr)}
{
}

inline Hook& Hook::operator=(Hook&& other) noexcept
{
    if (this != &other) {
        // release the hook this object owns before taking over other's; a
        // failure cannot be reported here (see the class comment)
        static_cast<void>(unhookOwned());
        _system_function_slot = std::exchange(other._system_function_slot, nullptr);
        _trampoline = std::exchange(other._trampoline, nullptr);
    }
    return *this;
}

inline bool Hook::Reset() noexcept
{
    return unhookOwned();
}

inline PVOID Hook::OriginalFunction() const noexcept
{
    return _trampoline;
}

inline bool Hook::unhookOwned() noexcept
{
    if (_trampoline == nullptr) {
        return true;
    }
    // unhook through a local copy, so exactly this Hook's trampoline is
    // removed whatever the slot holds now; on success Mhook_Unhook writes the
    // original function's address into the copy
    PVOID function = _trampoline;
    const BOOL removed = Mhook_Unhook(&function);
    if (removed == FALSE) {
        return false;
    }
    // restore the slot only if the caller has not overwritten it
    if (*_system_function_slot == _trampoline) {
        *_system_function_slot = function;
    }
    _system_function_slot = nullptr;
    _trampoline = nullptr;
    return true;
}

}  // namespace mhook
