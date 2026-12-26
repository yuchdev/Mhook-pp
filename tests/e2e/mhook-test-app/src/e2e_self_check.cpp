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

// The --e2e self-check: the project's only end-to-end test (milestone 0007
// story 03.0). It hooks real Windows APIs through the real mhook library, with
// no mocks, and reports pass/fail through the process exit code.

#include <cstddef>
#include <cstdio>
#include <cstring>

#include <array>
#include <atomic>

#include <mhook-test-app/e2e_self_check.h>
#include <mhook-test-app/native_api.h>
#include <mhook/mhook.hpp>

namespace mhook_test_app
{
namespace
{

/// Leading code bytes of a target compared before hooking and after unhooking;
/// covers the 5-byte jump mhook writes. The snapshot is taken at the resolved
/// export; if an export ever began with a jump stub, mhook would patch the
/// stub's destination instead and this comparison would not see the restore.
/// ntdll!NtOpenProcess and ws2_32!getaddrinfo have no such stub on supported Windows.
constexpr std::size_t cCodeSnapshotSize = 16;
using CodeSnapshot = std::array<std::byte, cCodeSnapshotSize>;

/// @brief Copies the first cCodeSnapshotSize bytes of code at @p address (readable, as a loaded export's code is).
[[nodiscard]] CodeSnapshot snapshotCode(PVOID address) noexcept
{
    CodeSnapshot snapshot {};
    std::memcpy(snapshot.data(), address, snapshot.size());
    return snapshot;
}

/// @brief Counts and reports the self-check's checks.
class CheckLog
{
public:
    /**
     * @brief Records one check.
     * @param is_passed The check's outcome.
     * @param id Stable, grep-able check name, e.g. "ntopenprocess.hook-fired".
     * @param failure What went wrong, printed to stderr when @p is_passed is false.
     * @return @p is_passed, so a scenario can stop at its first failure.
     */
    bool expect(bool is_passed, const char* id, const char* failure) noexcept
    {
        ++_total;
        if (is_passed) {
            std::printf("E2E ok   [%s]\n", id);
        }
        else {
            ++_failed;
            std::fprintf(stderr, "E2E FAIL [%s]: %s\n", id, failure);
        }
        return is_passed;
    }

    /// @brief Checks run so far.
    [[nodiscard]] int total() const noexcept { return _total; }

    /// @brief Checks failed so far.
    [[nodiscard]] int failed() const noexcept { return _failed; }

private:
    int _total = 0;
    int _failed = 0;
};

// ---------------------------------------------------------------------------
// NtOpenProcess scenario

HookSlot<NtOpenProcessFn> gNtOpenProcessSlot {resolveExport("ntdll", "NtOpenProcess")};
// Side-channel from the hook: independent of anything printed to the console.
std::atomic<int> gNtOpenProcessHookCalls {0};
std::atomic<bool> gNtOpenProcessHookSawSelf {false};

/// @brief Counts the call, notes whether it targets this process, then calls the original.
ULONG WINAPI countingNtOpenProcess(PHANDLE process_handle,
                                   ACCESS_MASK access_mask,
                                   PVOID object_attributes,
                                   ClientId* client_id) noexcept
{
    gNtOpenProcessHookCalls.fetch_add(1);
    if (client_id != nullptr && client_id->unique_process == ::GetCurrentProcessId()) {
        gNtOpenProcessHookSawSelf.store(true);
    }
    return gNtOpenProcessSlot.function()(process_handle, access_mask, object_attributes, client_id);
}

/// @brief Opens this process through kernel32!OpenProcess, which calls ntdll!NtOpenProcess.
[[nodiscard]] UniqueHandle openSelf() noexcept
{
    return UniqueHandle {::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, ::GetCurrentProcessId())};
}

/// @brief Whether @p process is a valid handle to this process.
[[nodiscard]] bool isHandleToSelf(const UniqueHandle& process) noexcept
{
    return process != nullptr && ::GetProcessId(process.get()) == ::GetCurrentProcessId();
}

void checkNtOpenProcess(CheckLog& log)
{
    const PVOID target = gNtOpenProcessSlot.address();
    if (!log.expect(target != nullptr, "ntopenprocess.resolve", "GetProcAddress(ntdll, NtOpenProcess) returned null")) {
        return;
    }
    const CodeSnapshot original_code = snapshotCode(target);

    auto hook = mhook::SetHook(gNtOpenProcessSlot.slot(), asHookFunction(&countingNtOpenProcess));
    if (!log.expect(hook.has_value(),
                    "ntopenprocess.set-hook",
                    "mhook::SetHook failed for NtOpenProcess (Mhook_SetHook returned FALSE)")) {
        return;
    }
    const PVOID trampoline = hook->OriginalFunction();
    if (!log.expect(trampoline != nullptr && trampoline != target && gNtOpenProcessSlot.address() == trampoline,
                    "ntopenprocess.slot-holds-trampoline",
                    "after SetHook the slot does not hold a trampoline distinct from NtOpenProcess")) {
        return;
    }

    gNtOpenProcessHookCalls.store(0);
    gNtOpenProcessHookSawSelf.store(false);
    {
        const UniqueHandle process = openSelf();
        if (!log.expect(gNtOpenProcessHookCalls.load() > 0,
                        "ntopenprocess.hook-fired",
                        "OpenProcess did not reach the NtOpenProcess hook")) {
            return;
        }
        if (!log.expect(gNtOpenProcessHookSawSelf.load(),
                        "ntopenprocess.hook-saw-arguments",
                        "the NtOpenProcess hook never received this process's PID in ClientId")) {
            return;
        }
        if (!log.expect(isHandleToSelf(process),
                        "ntopenprocess.trampoline-result",
                        "hooked OpenProcess did not return a valid handle to this process through the trampoline")) {
            return;
        }
    }

    if (!log.expect(hook->Reset(),
                    "ntopenprocess.unhook",
                    "Hook::Reset() failed for NtOpenProcess (Mhook_Unhook returned FALSE)")) {
        return;
    }
    const PVOID restored = gNtOpenProcessSlot.address();
    // mhook writes back the address it patched; with no leading jump stub (see
    // cCodeSnapshotSize) that is the resolved export itself.
    if (!log.expect(restored == target,
                    "ntopenprocess.slot-restored",
                    "after unhook the slot does not hold the original NtOpenProcess address")) {
        return;
    }
    if (!log.expect(snapshotCode(target) == original_code,
                    "ntopenprocess.code-restored",
                    "after unhook the first code bytes of NtOpenProcess differ from their pre-hook snapshot")) {
        return;
    }

    gNtOpenProcessHookCalls.store(0);
    const UniqueHandle process = openSelf();
    if (!log.expect(isHandleToSelf(process),
                    "ntopenprocess.original-works",
                    "OpenProcess no longer returns a valid handle to this process after unhook")) {
        return;
    }
    log.expect(gNtOpenProcessHookCalls.load() == 0,
               "ntopenprocess.hook-removed",
               "the NtOpenProcess hook still fired after unhook");
}

// ---------------------------------------------------------------------------
// getaddrinfo scenario

/// Numeric, so resolution needs no DNS, hosts file or network.
constexpr const char* cLoopbackNode = "127.0.0.1";

HookSlot<GetaddrinfoFn> gGetaddrinfoSlot {resolveExport("ws2_32", "getaddrinfo")};
std::atomic<int> gGetaddrinfoHookCalls {0};
std::atomic<bool> gGetaddrinfoHookSawNode {false};

/// @brief Counts the call, notes whether it asks for cLoopbackNode, then calls the original.
int WSAAPI countingGetaddrinfo(const char* node_name,
                               const char* service_name,
                               const addrinfo* hints,
                               addrinfo** result) noexcept
{
    gGetaddrinfoHookCalls.fetch_add(1);
    if (node_name != nullptr && std::strcmp(node_name, cLoopbackNode) == 0) {
        gGetaddrinfoHookSawNode.store(true);
    }
    return gGetaddrinfoSlot.function()(node_name, service_name, hints, result);
}

/// @brief Resolves cLoopbackNode through the imported ws2_32!getaddrinfo; true if it yields 127.0.0.1.
[[nodiscard]] bool resolvesLoopback() noexcept
{
    addrinfo hints {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_NUMERICHOST;
    addrinfo* raw_result = nullptr;
    if (::getaddrinfo(cLoopbackNode, nullptr, &hints, &raw_result) != 0) {
        return false;
    }
    const UniqueAddrinfo result {raw_result};
    if (!result || result->ai_family != AF_INET || result->ai_addr == nullptr) {
        return false;
    }
    sockaddr_in address {};
    std::memcpy(&address, result->ai_addr, sizeof(address));
    return address.sin_addr.s_addr == ::htonl(INADDR_LOOPBACK);
}

void checkGetaddrinfo(CheckLog& log)
{
    const WinsockSession winsock;
    if (!log.expect(winsock.isStarted(), "getaddrinfo.wsastartup", "WSAStartup(2.2) failed")) {
        return;
    }
    const PVOID target = gGetaddrinfoSlot.address();
    if (!log.expect(target != nullptr, "getaddrinfo.resolve", "GetProcAddress(ws2_32, getaddrinfo) returned null")) {
        return;
    }
    const CodeSnapshot original_code = snapshotCode(target);

    auto hook = mhook::SetHook(gGetaddrinfoSlot.slot(), asHookFunction(&countingGetaddrinfo));
    if (!log.expect(hook.has_value(),
                    "getaddrinfo.set-hook",
                    "mhook::SetHook failed for getaddrinfo (Mhook_SetHook returned FALSE)")) {
        return;
    }
    const PVOID trampoline = hook->OriginalFunction();
    if (!log.expect(trampoline != nullptr && trampoline != target && gGetaddrinfoSlot.address() == trampoline,
                    "getaddrinfo.slot-holds-trampoline",
                    "after SetHook the slot does not hold a trampoline distinct from getaddrinfo")) {
        return;
    }

    gGetaddrinfoHookCalls.store(0);
    gGetaddrinfoHookSawNode.store(false);
    const bool is_hooked_result_correct = resolvesLoopback();
    if (!log.expect(gGetaddrinfoHookCalls.load() > 0,
                    "getaddrinfo.hook-fired",
                    "getaddrinfo did not reach the getaddrinfo hook")) {
        return;
    }
    if (!log.expect(gGetaddrinfoHookSawNode.load(),
                    "getaddrinfo.hook-saw-arguments",
                    "the getaddrinfo hook never received the node name \"127.0.0.1\"")) {
        return;
    }
    if (!log.expect(is_hooked_result_correct,
                    "getaddrinfo.trampoline-result",
                    "hooked getaddrinfo did not resolve 127.0.0.1 through the trampoline")) {
        return;
    }

    if (!log.expect(hook->Reset(),
                    "getaddrinfo.unhook",
                    "Hook::Reset() failed for getaddrinfo (Mhook_Unhook returned FALSE)")) {
        return;
    }
    const PVOID restored = gGetaddrinfoSlot.address();
    // as for NtOpenProcess: the restored address is the resolved export itself
    if (!log.expect(restored == target,
                    "getaddrinfo.slot-restored",
                    "after unhook the slot does not hold the original getaddrinfo address")) {
        return;
    }
    if (!log.expect(snapshotCode(target) == original_code,
                    "getaddrinfo.code-restored",
                    "after unhook the first code bytes of getaddrinfo differ from their pre-hook snapshot")) {
        return;
    }

    gGetaddrinfoHookCalls.store(0);
    if (!log.expect(resolvesLoopback(),
                    "getaddrinfo.original-works",
                    "getaddrinfo no longer resolves 127.0.0.1 after unhook")) {
        return;
    }
    log.expect(
        gGetaddrinfoHookCalls.load() == 0, "getaddrinfo.hook-removed", "the getaddrinfo hook still fired after unhook");
}

}  // namespace

E2eExitCode runE2eSelfCheck()
{
    // Unbuffered: if a hook or trampoline crashes the process, the `ok` lines
    // already passed still reach the CTest log.
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    CheckLog log;
    // Independent scenarios: both run, so one failure does not hide another.
    checkNtOpenProcess(log);
    checkGetaddrinfo(log);

    if (log.failed() != 0) {
        std::fprintf(stderr, "E2E FAILED: %d of %d checks failed\n", log.failed(), log.total());
        return E2eExitCode::eCheckFailed;
    }
    std::printf("E2E PASS: %d checks passed\n", log.total());
    return E2eExitCode::ePass;
}

}  // namespace mhook_test_app
