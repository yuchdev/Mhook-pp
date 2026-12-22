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

// The manual demo. Its console output must stay identical to the pre-C++20 demo
// (milestone 0007 story 02.0), so it keeps printf: the HeapAlloc hook prints
// every heap allocation, and iostreams would allocate differently and change
// which calls are printed.

#include <cstdio>
#include <cstdlib>

#include <mhook-test-app/demo.h>
#include <mhook-test-app/native_api.h>
#include <mhook/mhook.hpp>

namespace mhook_test_app
{
namespace
{

// The original (unhooked) functions, resolved during static initialisation, as
// the pre-C++20 demo did. Each slot outlives the mhook::Hook installed through it.
HookSlot<NtOpenProcessFn> gTrueNtOpenProcess {resolveExport("ntdll", "NtOpenProcess")};
HookSlot<SelectObjectFn> gTrueSelectObject {resolveExport("gdi32", "SelectObject")};
HookSlot<GetaddrinfoFn> gTrueGetaddrinfo {resolveExport("ws2_32", "getaddrinfo")};
HookSlot<HeapAllocFn> gTrueHeapAlloc {resolveExport("kernel32", "HeapAlloc")};
HookSlot<NtCloseFn> gTrueNtClose {resolveExport("ntdll", "NtClose")};

/// @brief Replaces NtOpenProcess while hooked: prints the target PID, then calls the original.
ULONG WINAPI hookNtOpenProcess(PHANDLE process_handle,
                               ACCESS_MASK access_mask,
                               PVOID object_attributes,
                               ClientId* client_id) noexcept
{
    // ClientId is optional for NtOpenProcess; OpenProcess always passes one, so the
    // demo's output is unchanged, but a caller that omits it must not crash the hook.
    if (client_id != nullptr) {
        // (int): the low 32 bits, as the original demo printed them
        std::printf("***** Call to open process %d\n", static_cast<int>(client_id->unique_process));
    }
    else {
        std::printf("***** Call to open process (no ClientId)\n");
    }
    return gTrueNtOpenProcess.function()(process_handle, access_mask, object_attributes, client_id);
}

/// @brief Replaces SelectObject while hooked: prints its arguments, then calls the original.
HGDIOBJ WINAPI hookSelectObject(HDC hdc, HGDIOBJ object) noexcept
{
    std::printf("***** Call to SelectObject(0x%p, 0x%p)\n", static_cast<void*>(hdc), static_cast<void*>(object));
    return gTrueSelectObject.function()(hdc, object);
}

/// @brief Replaces getaddrinfo while hooked: prints its arguments, then calls the original.
int WSAAPI hookGetaddrinfo(const char* node_name,
                           const char* service_name,
                           const addrinfo* hints,
                           addrinfo** result) noexcept
{
    std::printf("***** Call to getaddrinfo(0x%p, 0x%p, 0x%p, 0x%p)\n",
                static_cast<const void*>(node_name),
                static_cast<const void*>(service_name),
                static_cast<const void*>(hints),
                static_cast<void*>(result));
    return gTrueGetaddrinfo.function()(node_name, service_name, hints, result);
}

/// @brief Replaces HeapAlloc while hooked: prints its arguments, then calls the original.
LPVOID WINAPI hookHeapAlloc(HANDLE heap, DWORD flags, SIZE_T bytes) noexcept
{
    // the size goes through %p, as the original demo printed it (same width and bits)
    std::printf("***** Call to HeapAlloc(0x%p, %lu, 0x%p)\n", heap, flags, reinterpret_cast<void*>(bytes));
    return gTrueHeapAlloc.function()(heap, flags, bytes);
}

/// @brief Replaces NtClose while hooked: prints the handle, then calls the original.
ULONG WINAPI hookNtClose(HANDLE handle) noexcept
{
    std::printf("***** Call to NtClose(0x%p)\n", handle);
    return gTrueNtClose.function()(handle);
}

/// @brief Opens the current process through OpenProcess (which calls NtOpenProcess) and prints the outcome.
void openSelfAndReport() noexcept
{
    const UniqueHandle process {::OpenProcess(PROCESS_ALL_ACCESS, FALSE, ::GetCurrentProcessId())};
    if (process) {
        std::printf("Successfully opened self: %p\n", process.get());
    }
    else {
        std::printf("Could not open self: %lu\n", ::GetLastError());
    }
}

/// @brief Selects a bitmap into a memory DC and back, so SelectObject runs twice.
void exerciseSelectObject() noexcept
{
    // Error checking omitted, as in the original demo: only the two SelectObject calls matter.
    // SelectObject is interesting because on XP x64 the second instruction of its
    // trampoline uses IP-relative addressing, which mhook has to fix up.
    const HDC screen_dc = ::GetDC(nullptr);
    const HDC memory_dc = ::CreateCompatibleDC(screen_dc);
    const HBITMAP bitmap = ::CreateCompatibleBitmap(screen_dc, 32, 32);
    const HGDIOBJ previous = ::SelectObject(memory_dc, bitmap);
    ::SelectObject(memory_dc, previous);
    ::DeleteObject(bitmap);
    ::DeleteDC(memory_dc);
    ::ReleaseDC(nullptr, screen_dc);
}

/// @brief Resolves "localhost" through getaddrinfo and prints how many addresses came back.
void exerciseGetaddrinfo() noexcept
{
    const WinsockSession winsock;
    addrinfo hints {};
    hints.ai_family = PF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* raw_result = nullptr;
    if (::getaddrinfo("localhost", nullptr, &hints, &raw_result) != 0) {
        std::printf("getaddrinfo failed\n");
        return;
    }
    const UniqueAddrinfo result {raw_result};
    int count = 0;
    for (const addrinfo* entry = result.get(); entry != nullptr; entry = entry->ai_next) {
        ++count;
    }
    std::printf("got %d addresses\n", count);
    // result is freed, then WSACleanup runs, before the caller's hook is removed, as in the original demo
}

/// @brief Allocates and frees through the CRT, which calls HeapAlloc.
void exerciseHeapAlloc() noexcept
{
    // volatile: keeps the compiler from removing the malloc/free pair
    void* volatile block = std::malloc(10);
    std::free(block);
}

}  // namespace

void runDemo()
{
    // Every hook is an mhook::Hook scoped to its if-statement, so it is removed
    // where the original demo called Mhook_Unhook: at the end of that block,
    // before the next section starts.
    if (const auto hook = mhook::SetHook(gTrueNtOpenProcess.slot(), asHookFunction(&hookNtOpenProcess))) {
        // OpenProcess reaches NtOpenProcess under the hood, so the hook fires
        openSelfAndReport();
    }

    // The hook is gone, so this call is not redirected.
    openSelfAndReport();

    std::printf("Testing SelectObject.\n");
    if (const auto hook = mhook::SetHook(gTrueSelectObject.slot(), asHookFunction(&hookSelectObject))) {
        exerciseSelectObject();
    }

    std::printf("Testing getaddrinfo.\n");
    if (const auto hook = mhook::SetHook(gTrueGetaddrinfo.slot(), asHookFunction(&hookGetaddrinfo))) {
        exerciseGetaddrinfo();
    }

    std::printf("Testing HeapAlloc.\n");
    if (const auto hook = mhook::SetHook(gTrueHeapAlloc.slot(), asHookFunction(&hookHeapAlloc))) {
        exerciseHeapAlloc();
    }

    std::printf("Testing NtClose.\n");
    if (const auto hook = mhook::SetHook(gTrueNtClose.slot(), asHookFunction(&hookNtClose))) {
        ::CloseHandle(nullptr);
    }
}

}  // namespace mhook_test_app
