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

#include <mhook-test-app/demo.h>
#include <mhook-test-app/native_api.h>

#include <mhook/mhook.hpp>

#include <cstdio>
#include <cstdlib>
#include <memory>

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
ULONG WINAPI hookNtOpenProcess(PHANDLE process_handle_, ACCESS_MASK access_mask_, PVOID object_attributes_,
                               ClientId* client_id_) noexcept
{
    // (int): the low 32 bits, as the original demo printed them
    std::printf("***** Call to open process %d\n", static_cast<int>(client_id_->unique_process));
    return gTrueNtOpenProcess.function()(process_handle_, access_mask_, object_attributes_, client_id_);
}

/// @brief Replaces SelectObject while hooked: prints its arguments, then calls the original.
HGDIOBJ WINAPI hookSelectObject(HDC hdc_, HGDIOBJ object_) noexcept
{
    std::printf("***** Call to SelectObject(0x%p, 0x%p)\n", static_cast<void*>(hdc_), static_cast<void*>(object_));
    return gTrueSelectObject.function()(hdc_, object_);
}

/// @brief Replaces getaddrinfo while hooked: prints its arguments, then calls the original.
int WSAAPI hookGetaddrinfo(const char* node_name_, const char* service_name_, const addrinfo* hints_,
                           addrinfo** result_) noexcept
{
    std::printf("***** Call to getaddrinfo(0x%p, 0x%p, 0x%p, 0x%p)\n", static_cast<const void*>(node_name_),
                static_cast<const void*>(service_name_), static_cast<const void*>(hints_),
                static_cast<void*>(result_));
    return gTrueGetaddrinfo.function()(node_name_, service_name_, hints_, result_);
}

/// @brief Replaces HeapAlloc while hooked: prints its arguments, then calls the original.
LPVOID WINAPI hookHeapAlloc(HANDLE heap_, DWORD flags_, SIZE_T bytes_) noexcept
{
    // the size goes through %p, as the original demo printed it (same width and bits)
    std::printf("***** Call to HeapAlloc(0x%p, %lu, 0x%p)\n", heap_, flags_, reinterpret_cast<void*>(bytes_));
    return gTrueHeapAlloc.function()(heap_, flags_, bytes_);
}

/// @brief Replaces NtClose while hooked: prints the handle, then calls the original.
ULONG WINAPI hookNtClose(HANDLE handle_) noexcept
{
    std::printf("***** Call to NtClose(0x%p)\n", handle_);
    return gTrueNtClose.function()(handle_);
}

/// @brief Closes a process handle opened by openSelfAndReport().
struct HandleCloser
{
    void operator()(HANDLE handle_) const noexcept { ::CloseHandle(handle_); }
};
using UniqueHandle = std::unique_ptr<std::remove_pointer_t<HANDLE>, HandleCloser>;

/// @brief Frees a getaddrinfo result list.
struct AddrinfoDeleter
{
    void operator()(addrinfo* list_) const noexcept { ::freeaddrinfo(list_); }
};
using UniqueAddrinfo = std::unique_ptr<addrinfo, AddrinfoDeleter>;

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

} // namespace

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

} // namespace mhook_test_app
