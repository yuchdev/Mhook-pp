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

namespace mhook::detail
{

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

}  // namespace mhook::detail
