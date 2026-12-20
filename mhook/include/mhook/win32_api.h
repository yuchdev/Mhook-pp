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

#include <Windows.h>
#include <tlhelp32.h>

namespace mhook
{

/**
 * @brief Seam over the Win32 calls mhook.cpp makes for thread suspension and
 *        memory protection, so unit tests can substitute a test double.
 *
 * Twelve methods: the calls enumerated in
 * docs/roadmap/0003-test-infrastructure-foundation/plan.md (Toolhelp thread
 * enumeration, thread open/suspend/resume/context, and
 * VirtualProtect/VirtualQuery/VirtualAlloc/VirtualFree), plus Sleep, added in
 * milestone 0005 (ruling D1) so the suspend-retry delay is observable without
 * really sleeping. Every other Win32 call in mhook.cpp (CloseHandle,
 * GetCurrentThreadId, GetCurrentProcessId, GetProcAddress, thread priority,
 * ...) stays a direct call.
 *
 * Each method has exactly the contract of the Win32 function it is named
 * after: same arguments, same return value, same GetLastError() behaviour.
 * The production implementation (defaultWin32Api()) forwards unchanged.
 *
 * Thread safety: implementations need not be thread-safe; mhook.cpp calls
 * them only while holding its global critical section.
 */
class IWin32Api
{
public:
    virtual ~IWin32Api() = default;

    /// @brief CreateToolhelp32Snapshot. Returns INVALID_HANDLE_VALUE on failure.
    virtual HANDLE createToolhelp32Snapshot(DWORD flags, DWORD process_id) = 0;
    /// @brief Thread32First. @p entry->dwSize must be set by the caller.
    virtual BOOL thread32First(HANDLE snapshot, LPTHREADENTRY32 entry) = 0;
    /// @brief Thread32Next. Returns FALSE once the snapshot is exhausted.
    virtual BOOL thread32Next(HANDLE snapshot, LPTHREADENTRY32 entry) = 0;

    /// @brief OpenThread. Returns NULL on failure; the caller owns the handle
    ///        and releases it with CloseHandle.
    virtual HANDLE openThread(DWORD access, BOOL inherit_handle, DWORD thread_id) = 0;
    /// @brief SuspendThread. Returns the previous suspend count, or (DWORD)-1.
    virtual DWORD suspendThread(HANDLE thread) = 0;
    /// @brief ResumeThread. Returns the previous suspend count, or (DWORD)-1.
    virtual DWORD resumeThread(HANDLE thread) = 0;
    /// @brief GetThreadContext. @p context->ContextFlags selects what is read.
    virtual BOOL getThreadContext(HANDLE thread, LPCONTEXT context) = 0;
    /// @brief Sleep: suspends the calling thread for @p milliseconds. Used for
    ///        the 100 ms pause between suspend retries; a test double may only
    ///        record the call.
    virtual void sleep(DWORD milliseconds) = 0;

    /// @brief VirtualProtect on the current process.
    virtual BOOL virtualProtect(LPVOID address, SIZE_T size, DWORD new_protect, PDWORD old_protect) = 0;
    /// @brief VirtualQuery on the current process. Returns bytes written, 0 on failure.
    virtual SIZE_T virtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length) = 0;
    /// @brief VirtualAlloc in the current process. Returns NULL on failure.
    virtual LPVOID virtualAlloc(LPVOID address, SIZE_T size, DWORD allocation_type, DWORD protect) = 0;
    /// @brief VirtualFree in the current process. No mhook.cpp call site yet:
    ///        trampoline blocks are never freed (ARCHITECTURE.md section 5).
    virtual BOOL virtualFree(LPVOID address, SIZE_T size, DWORD free_type) = 0;
};

/**
 * @brief Returns the process-wide production IWin32Api, which forwards every
 *        call to the real Win32 API.
 *
 * CreateToolhelp32Snapshot, Thread32First and Thread32Next are resolved once,
 * with GetProcAddress against kernel32, on first use (the same dynamic binding
 * mhook.cpp used before the seam existed). Initialisation is thread-safe
 * (function-local static).
 */
IWin32Api& defaultWin32Api();

}  // namespace mhook
