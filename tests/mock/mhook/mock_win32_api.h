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

#include <gmock/gmock.h>
#include <mhook/win32_api.h>

namespace mhook::test
{

class MockWin32Api : public IWin32Api
{
public:
    MOCK_METHOD(HANDLE, createToolhelp32Snapshot, (DWORD flags, DWORD process_id), (override));
    MOCK_METHOD(BOOL, thread32First, (HANDLE snapshot, LPTHREADENTRY32 entry), (override));
    MOCK_METHOD(BOOL, thread32Next, (HANDLE snapshot, LPTHREADENTRY32 entry), (override));
    MOCK_METHOD(HANDLE, openThread, (DWORD access, BOOL inherit_handle, DWORD thread_id), (override));
    MOCK_METHOD(DWORD, suspendThread, (HANDLE thread), (override));
    MOCK_METHOD(DWORD, resumeThread, (HANDLE thread), (override));
    MOCK_METHOD(BOOL, getThreadContext, (HANDLE thread, LPCONTEXT context), (override));
    MOCK_METHOD(void, sleep, (DWORD milliseconds), (override));
    MOCK_METHOD(BOOL, virtualProtect, (LPVOID address, SIZE_T size, DWORD new_protect, PDWORD old_protect), (override));
    MOCK_METHOD(SIZE_T, virtualQuery, (LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length), (override));
    MOCK_METHOD(LPVOID, virtualAlloc, (LPVOID address, SIZE_T size, DWORD allocation_type, DWORD protect), (override));
    MOCK_METHOD(BOOL, virtualFree, (LPVOID address, SIZE_T size, DWORD free_type), (override));
};

}  // namespace mhook::test
