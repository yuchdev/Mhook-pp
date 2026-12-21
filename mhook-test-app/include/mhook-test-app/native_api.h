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
// type it hooks them through, and a Winsock RAII session. Shared by the
// manual demo (demo.cpp) and the --e2e self-check (e2e_self_check.cpp).

// <WS2tcpip.h> (which pulls in <winsock2.h>) must come before <Windows.h>,
// which would otherwise pull in the incompatible legacy <winsock.h>.
#include <WS2tcpip.h>
#include <Windows.h>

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
using NtOpenProcessFn = ULONG(WINAPI*)(PHANDLE process_handle_, ACCESS_MASK access_mask_, PVOID object_attributes_,
                                       ClientId* client_id_);

/// @brief gdi32!SelectObject.
using SelectObjectFn = HGDIOBJ(WINAPI*)(HDC hdc_, HGDIOBJ object_);

/// @brief ws2_32!getaddrinfo.
using GetaddrinfoFn = int(WSAAPI*)(const char* node_name_, const char* service_name_, const addrinfo* hints_,
                                   addrinfo** result_);

/// @brief kernel32!HeapAlloc.
using HeapAllocFn = LPVOID(WINAPI*)(HANDLE heap_, DWORD flags_, SIZE_T bytes_);

/// @brief ntdll!NtClose.
using NtCloseFn = ULONG(WINAPI*)(HANDLE handle_);

/**
 * @brief Looks up an export of an already-loaded module.
 * @param module_name_ Module name as GetModuleHandleA takes it, e.g. "ntdll".
 * @param export_name_ Exported function name.
 * @return The export's address, or nullptr if the module is not loaded or has
 *         no such export.
 */
[[nodiscard]] inline PVOID resolveExport(const char* module_name_, const char* export_name_) noexcept
{
    // FARPROC -> PVOID: function-to-object pointer cast, supported by every Windows compiler
    return reinterpret_cast<PVOID>(::GetProcAddress(::GetModuleHandleA(module_name_), export_name_));
}

/**
 * @brief Converts a hook function to the PVOID that Mhook_SetHook / mhook::SetHook take.
 * @param function_ The replacement function.
 */
template<class Function>
    requires std::is_function_v<Function>
[[nodiscard]] PVOID asHookFunction(Function* function_) noexcept
{
    return reinterpret_cast<PVOID>(function_);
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
    /// @brief Holds @p address_, normally the result of resolveExport().
    explicit HookSlot(PVOID address_) noexcept
        : _address {address_}
    {
    }

    HookSlot(const HookSlot&) = delete;
    HookSlot& operator=(const HookSlot&) = delete;

    /// @brief The slot itself, to pass to mhook::SetHook.
    [[nodiscard]] PVOID* slot() noexcept { return &_address; }

    /// @brief The address the slot holds now: the target, or the trampoline while hooked.
    [[nodiscard]] PVOID address() const noexcept { return _address; }

    /// @brief The slot's address as a callable function pointer.
    [[nodiscard]] FunctionPointer function() const noexcept { return reinterpret_cast<FunctionPointer>(_address); }

private:
    PVOID _address;
};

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

    /// @brief Whether WSAStartup succeeded.
    [[nodiscard]] bool isStarted() const noexcept { return _is_started; }

private:
    bool _is_started = false;
};

} // namespace mhook_test_app
