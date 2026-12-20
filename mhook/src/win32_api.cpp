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

#include <new>

#include <mhook/win32_api.h>

namespace mhook
{

namespace
{

// Production IWin32Api: forwards every call to the real Win32 function.
// Toolhelp functions are resolved with GetProcAddress against kernel32 rather
// than statically imported, preserving mhook.cpp's original dynamic binding
// (see ARCHITECTURE.md, section 6).
class Win32Api final : public IWin32Api
{
public:
    Win32Api()
    {
        HMODULE kernel32 = GetModuleHandleA("kernel32");
        _create_toolhelp32_snapshot =
            reinterpret_cast<CreateToolhelp32SnapshotFn>(GetProcAddress(kernel32, "CreateToolhelp32Snapshot"));
        _thread32_first = reinterpret_cast<Thread32FirstFn>(GetProcAddress(kernel32, "Thread32First"));
        _thread32_next = reinterpret_cast<Thread32NextFn>(GetProcAddress(kernel32, "Thread32Next"));
    }

    // If kernel32 ever lacked an export, fail the way the real function fails
    // (mhook.cpp already handles these failures) instead of calling NULL.
    HANDLE createToolhelp32Snapshot(DWORD flags, DWORD process_id) override
    {
        if (_create_toolhelp32_snapshot == nullptr) {
            SetLastError(ERROR_PROC_NOT_FOUND);
            return INVALID_HANDLE_VALUE;
        }
        return _create_toolhelp32_snapshot(flags, process_id);
    }
    BOOL thread32First(HANDLE snapshot, LPTHREADENTRY32 entry) override
    {
        if (_thread32_first == nullptr) {
            SetLastError(ERROR_PROC_NOT_FOUND);
            return FALSE;
        }
        return _thread32_first(snapshot, entry);
    }
    BOOL thread32Next(HANDLE snapshot, LPTHREADENTRY32 entry) override
    {
        if (_thread32_next == nullptr) {
            SetLastError(ERROR_PROC_NOT_FOUND);
            return FALSE;
        }
        return _thread32_next(snapshot, entry);
    }

    HANDLE openThread(DWORD access, BOOL inherit_handle, DWORD thread_id) override
    {
        return OpenThread(access, inherit_handle, thread_id);
    }
    DWORD suspendThread(HANDLE thread) override { return SuspendThread(thread); }
    DWORD resumeThread(HANDLE thread) override { return ResumeThread(thread); }
    BOOL getThreadContext(HANDLE thread, LPCONTEXT context) override { return GetThreadContext(thread, context); }
    void sleep(DWORD milliseconds) override { ::Sleep(milliseconds); }

    BOOL virtualProtect(LPVOID address, SIZE_T size, DWORD new_protect, PDWORD old_protect) override
    {
        return VirtualProtect(address, size, new_protect, old_protect);
    }
    SIZE_T virtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length) override
    {
        return VirtualQuery(address, buffer, length);
    }
    LPVOID virtualAlloc(LPVOID address, SIZE_T size, DWORD allocation_type, DWORD protect) override
    {
        return VirtualAlloc(address, size, allocation_type, protect);
    }
    BOOL virtualFree(LPVOID address, SIZE_T size, DWORD free_type) override
    {
        return VirtualFree(address, size, free_type);
    }

private:
    using CreateToolhelp32SnapshotFn = HANDLE(WINAPI*)(DWORD, DWORD);
    using Thread32FirstFn = BOOL(WINAPI*)(HANDLE, LPTHREADENTRY32);
    using Thread32NextFn = BOOL(WINAPI*)(HANDLE, LPTHREADENTRY32);

    CreateToolhelp32SnapshotFn _create_toolhelp32_snapshot = nullptr;
    Thread32FirstFn _thread32_first = nullptr;
    Thread32NextFn _thread32_next = nullptr;
};

}  // namespace

IWin32Api& defaultWin32Api()
{
    // Hook owners may call this during static teardown, after first-use statics
    // would otherwise have been destroyed.
    alignas(Win32Api) static unsigned char storage[sizeof(Win32Api)];
    static Win32Api* const instance = new (storage) Win32Api;
    return *instance;
}

}  // namespace mhook
