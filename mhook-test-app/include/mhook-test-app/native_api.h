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

// Signatures of the functions mhook-test-app hooks, the function-pointer slot
// type it hooks them through, and RAII owners for handles, getaddrinfo results
// and a Winsock session. Shared by the
// manual demo (demo.cpp) and the --e2e self-check
// (tests/e2e/mhook-test-app/src/e2e_self_check.cpp).

// <WS2tcpip.h> (which pulls in <winsock2.h>) must come before <Windows.h>,
// which would otherwise pull in the incompatible legacy <winsock.h>.
#include <WS2tcpip.h>
#include <Windows.h>

#include <memory>
#include <type_traits>

namespace mhook_test_app
{

/// @brief Mirror of ntdll's CLIENT_ID, the process/thread pair NtOpenProcess takes.
struct ClientId
{
    DWORD_PTR unique_process;
    DWORD_PTR unique_thread;
};

/// @brief ntdll!NtOpenProcess; resolved dynamically because no SDK import library exports it.
using NtOpenProcessFn = ULONG(WINAPI*)(PHANDLE process_handle,
                                       ACCESS_MASK access_mask,
                                       PVOID object_attributes,
                                       ClientId* client_id);

/// @brief gdi32!SelectObject.
using SelectObjectFn = HGDIOBJ(WINAPI*)(HDC hdc, HGDIOBJ object);

/// @brief ws2_32!getaddrinfo.
using GetaddrinfoFn = int(WSAAPI*)(const char* node_name,
                                   const char* service_name,
                                   const addrinfo* hints,
                                   addrinfo** result);

/// @brief kernel32!HeapAlloc.
using HeapAllocFn = LPVOID(WINAPI*)(HANDLE heap, DWORD flags, SIZE_T bytes);

/// @brief ntdll!NtClose.
using NtCloseFn = ULONG(WINAPI*)(HANDLE handle);

/**
 * @brief Looks up an export of an already-loaded module.
 * @param module_name Module name as GetModuleHandleA takes it, e.g. "ntdll".
 * @param export_name Exported function name.
 * @return The export's address, or nullptr if the module is not loaded or has
 *         no such export.
 */
[[nodiscard]] inline PVOID resolveExport(const char* module_name, const char* export_name) noexcept
{
    // FARPROC -> PVOID: function-to-object pointer cast, supported by every Windows compiler
    return reinterpret_cast<PVOID>(::GetProcAddress(::GetModuleHandleA(module_name), export_name));
}

/**
 * @brief Converts a hook function to the PVOID that Mhook_SetHook / mhook::SetHook take.
 * @param function The replacement function.
 */
template<class Function>
    requires std::is_function_v<Function>
[[nodiscard]] PVOID asHookFunction(Function* function) noexcept
{
    return reinterpret_cast<PVOID>(function);
}

/**
 * @brief A typed function-pointer slot for mhook to rewrite.
 *
 * mhook rewrites a PVOID through a PVOID*. Keeping the slot as a PVOID and
 * converting it to @p FunctionPointer only when calling avoids type-punning a
 * function pointer through a PVOID*. While the function is hooked the slot holds
 * the trampoline, so call() always reaches the original code.
 *
 * Lifetime: an mhook::Hook keeps a pointer to the slot (see mhook.hpp), so a
 * slot must outlive every Hook installed through it; this app keeps its
 * slots at namespace scope for that reason.
 *
 * Thread safety: none of its own; mhook's global lock serialises the rewrites.
 */
template<class FunctionPointer>
    requires std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>
class HookSlot
{
public:
    /// @brief Holds @p initial_address, normally the result of resolveExport().
    explicit HookSlot(PVOID initial_address) noexcept
        : _address {initial_address}
    {
    }

    // Pinned: an mhook::Hook holds a pointer to the slot, so it must not move.
    HookSlot(const HookSlot&) = delete;
    HookSlot& operator=(const HookSlot&) = delete;
    HookSlot(HookSlot&&) = delete;
    HookSlot& operator=(HookSlot&&) = delete;
    ~HookSlot() = default;

    /// @brief The slot itself, to pass to mhook::SetHook.
    [[nodiscard]] PVOID* slot() noexcept { return &_address; }

    /// @brief The address the slot holds now: the target, or the trampoline while hooked.
    [[nodiscard]] PVOID address() const noexcept { return _address; }

    /// @brief The slot's address as a callable function pointer.
    [[nodiscard]] FunctionPointer function() const noexcept { return reinterpret_cast<FunctionPointer>(_address); }

private:
    PVOID _address;
};

/// @brief Deleter for UniqueHandle: closes a kernel handle.
struct HandleCloser
{
    void operator()(HANDLE handle) const noexcept { ::CloseHandle(handle); }
};

/// @brief Owns a kernel handle (e.g. from OpenProcess) and closes it on destruction.
using UniqueHandle = std::unique_ptr<std::remove_pointer_t<HANDLE>, HandleCloser>;

/// @brief Deleter for UniqueAddrinfo: frees a getaddrinfo result list.
struct AddrinfoDeleter
{
    void operator()(addrinfo* list) const noexcept { ::freeaddrinfo(list); }
};

/// @brief Owns a getaddrinfo result list and frees it on destruction.
using UniqueAddrinfo = std::unique_ptr<addrinfo, AddrinfoDeleter>;

/**
 * @brief Pairs WSAStartup(2.2) with WSACleanup, the way mhook::Hook pairs hook and unhook.
 * Not copyable or movable: one object is one started session.
 */
class WinsockSession
{
public:
    /// @brief Calls WSAStartup for Winsock 2.2.
    WinsockSession() noexcept
    {
        WSADATA data {};
        _is_started = ::WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }

    /// @brief Calls WSACleanup if WSAStartup succeeded.
    ~WinsockSession()
    {
        if (_is_started) {
            ::WSACleanup();
        }
    }

    WinsockSession(const WinsockSession&) = delete;
    WinsockSession& operator=(const WinsockSession&) = delete;
    WinsockSession(WinsockSession&&) = delete;
    WinsockSession& operator=(WinsockSession&&) = delete;

    /// @brief Whether WSAStartup succeeded.
    [[nodiscard]] bool isStarted() const noexcept { return _is_started; }

private:
    bool _is_started = false;
};

}  // namespace mhook_test_app
