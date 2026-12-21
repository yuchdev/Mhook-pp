#include <atomic>

#include <gtest/gtest.h>
#include <mhook/mhook.h>

// Integration tests for milestone 0006 story 03.0, task 01: real in-process
// hooking through the raw C ABI (Mhook_SetHook / Mhook_Unhook), no wrapper.
//
// Type:       integration (ctest label `integration`, binary
//             mhook_integration_tests). No FakeWin32Api and no mhook::detail
//             internal: Mhook_SetHook really suspends this process's other
//             threads, VirtualProtects and patches live code, and the calls
//             below really run through the patched entry point and the
//             trampoline.
// Scenarios:  (1) a local noinline function is hooked, called once (the hook
//             fires once and reaches the original once through the
//             trampoline), unhooked, and runs unhooked again; (2) the exported
//             kernel32!GetCurrentProcessId is hooked, called through its
//             GetProcAddress pointer and through the import, unhooked, and
//             returns the real process id again.
// Boundaries: every test unhooks before it ends (explicit Mhook_Unhook, not
//             process exit), because other tests share this process. Calls
//             are made from the test thread only; no test drives a second
//             thread through a hook.
// On failure, first check: if Mhook_SetHook returns FALSE, disassemble the
//             target in that configuration (it needs at least 5 bytes of
//             relocatable code before any ret/jmp/call, and on x64 no
//             RIP-relative operand other than a 64-bit mov/lea, ruling D9).
//             If Mhook_Unhook returns FALSE, check it was passed the slot
//             that Mhook_SetHook rewrote (ruling D5).

namespace
{

// ---------------------------------------------------------------------------
// Scenario 1: a local function.
//
// Why the target looks the way it does (ruling D9): the spec's sample counts
// calls in a global. On x64 a global access is RIP-relative (for example
// `inc dword ptr [rip+disp32]` in Release), and mhook's relocator only accepts
// a 64-bit mov/lea with a RIP-relative operand in the bytes it overwrites, so
// Mhook_SetHook would refuse the target on x64 Release and ASan. The target
// therefore counts through a pointer argument. It also records its argument,
// which keeps at least 5 bytes of plain code ahead of its `ret` in every
// configuration. Its body (x * 2) differs from every other function in this
// binary, so /OPT:ICF cannot fold it into another target, and every call goes
// through a volatile function pointer (callThrough) so the optimiser cannot
// inline or constant-fold it in Release.
// ---------------------------------------------------------------------------

/// What the target and the hook observed; passed to both by pointer.
struct CallCounts
{
    int original = 0;
    int hook = 0;
    int lastArgument = 0;
};

/// The signature shared by TargetFunction, HookFunction and the trampoline.
using TargetFunctionPtr = int (*)(CallCounts* counts, int x);

/// The function under hook: counts its calls and doubles its argument.
__declspec(noinline) int TargetFunction(CallCounts* counts, int x)
{
    ++counts->original;
    counts->lastArgument = x;
    return x * 2;
}

/// The original code: TargetFunction while unhooked, the trampoline while hooked.
TargetFunctionPtr TrueTargetFunction = TargetFunction;

/// Runs instead of TargetFunction while hooked; calls the original through the trampoline.
__declspec(noinline) int HookFunction(CallCounts* counts, int x)
{
    ++counts->hook;
    return TrueTargetFunction(counts, x) + 1;
}

/// Calls @p function through a volatile pointer so Release cannot bypass the patched code.
__declspec(noinline) int callThrough(TargetFunctionPtr function, CallCounts* counts, int x)
{
    const TargetFunctionPtr volatile call = function;
    return call(counts, x);
}

// ---------------------------------------------------------------------------
// Scenario 2: an exported Win32 function, kernel32!GetCurrentProcessId.
//
// Why this API: it has no side effect, its result is constant for the life of
// the process (so a test can compare against a value read before hooking),
// and on both x86 and x64 its body reads the TEB through fs:/gs: with no
// RIP-relative operand (ruling D9). GetCurrentThreadId was not used because
// the hook below needs it, and GetTickCount's result changes between calls.
//
// Why the hook looks the way it does: a hooked system function is reached by
// every thread in the process, including mhook itself, which calls
// GetCurrentProcessId while enumerating threads inside Mhook_Unhook. The hook
// therefore stays transparent (it returns the real id, captured before
// hooking) unless the call comes from the test thread while the test has
// armed it, and only armed calls are counted. Transparent calls do not touch
// the trampoline, so a call that reaches the hook before the test has stored
// the trampoline is still safe. A hook for a no-argument function has nowhere
// to receive state but a global; it is all atomic because any thread may read
// it.
// ---------------------------------------------------------------------------

/// The signature of GetCurrentProcessId, its hook and its trampoline.
using GetCurrentProcessIdPtr = DWORD(WINAPI*)();

/// What the armed hook returns. Never a real process id: those are multiples of 4.
constexpr DWORD cSentinelPid = 0x7FFFFFF1;

/// State shared between the test and HookGetCurrentProcessId.
struct PidHookState
{
    /// The thread whose calls the hook intercepts; 0 (no thread has it) disarms the hook.
    std::atomic<DWORD> armedThreadId {0};
    /// GetCurrentProcessId's real result, read before hooking.
    std::atomic<DWORD> realPid {0};
    /// The trampoline Mhook_SetHook wrote back; nullptr while not hooked.
    std::atomic<GetCurrentProcessIdPtr> trampoline {nullptr};
    /// Armed calls that reached the hook.
    std::atomic<int> hookCalls {0};
    /// What the trampoline returned to the last armed call.
    std::atomic<DWORD> trampolineResult {0};
};

PidHookState gPidHook;

/// Runs instead of GetCurrentProcessId while hooked (see the comment above).
DWORD WINAPI HookGetCurrentProcessId()
{
    if (gPidHook.armedThreadId.load() != GetCurrentThreadId()) {
        return gPidHook.realPid.load();
    }
    ++gPidHook.hookCalls;
    gPidHook.trampolineResult = gPidHook.trampoline.load()();
    return cSentinelPid;
}

/// Calls @p function through a volatile pointer.
__declspec(noinline) DWORD callThrough(GetCurrentProcessIdPtr function)
{
    const GetCurrentProcessIdPtr volatile call = function;
    return call();
}

}  // namespace

TEST(MhookCApiIntegrationTest, InstallsCallsAndRemovesRealHook)
{
    CallCounts counts;

    PVOID original = reinterpret_cast<PVOID>(&TargetFunction);
    ASSERT_TRUE(Mhook_SetHook(&original, reinterpret_cast<PVOID>(&HookFunction)));
    // the slot now holds the trampoline
    EXPECT_NE(original, reinterpret_cast<PVOID>(&TargetFunction));
    TrueTargetFunction = reinterpret_cast<TargetFunctionPtr>(original);

    // the patched entry point now jumps to HookFunction
    const int result = callThrough(&TargetFunction, &counts, 21);

    EXPECT_EQ(counts.hook, 1);
    // HookFunction called through to the real original via the trampoline
    EXPECT_EQ(counts.original, 1);
    EXPECT_EQ(counts.lastArgument, 21);
    EXPECT_EQ(result, 21 * 2 + 1);

    // Ruling D5: Mhook_Unhook takes the slot Mhook_SetHook rewrote (it holds
    // the trampoline), not the target's own address.
    ASSERT_TRUE(Mhook_Unhook(&original));
    TrueTargetFunction = TargetFunction;

    counts = {};
    const int restoredResult = callThrough(&TargetFunction, &counts, 21);

    EXPECT_EQ(counts.hook, 0);  // hook no longer fires
    EXPECT_EQ(counts.original, 1);  // original behaviour restored
    EXPECT_EQ(restoredResult, 21 * 2);

    // Mhook_Unhook wrote the original function's address back into the slot
    counts = {};
    EXPECT_EQ(callThrough(reinterpret_cast<TargetFunctionPtr>(original), &counts, 21), 21 * 2);
    EXPECT_EQ(counts.hook, 0);
    EXPECT_EQ(counts.original, 1);
}

TEST(MhookCApiIntegrationTest, HooksExportedWin32FunctionAndRestoresIt)
{
    const HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    ASSERT_NE(kernel32, nullptr);
    const auto exported = reinterpret_cast<GetCurrentProcessIdPtr>(GetProcAddress(kernel32, "GetCurrentProcessId"));
    ASSERT_NE(exported, nullptr);

    const DWORD realPid = GetCurrentProcessId();
    ASSERT_NE(realPid, cSentinelPid);
    gPidHook.armedThreadId = 0;
    gPidHook.realPid = realPid;
    gPidHook.trampoline = nullptr;
    gPidHook.hookCalls = 0;
    gPidHook.trampolineResult = 0;

    PVOID slot = reinterpret_cast<PVOID>(exported);
    ASSERT_TRUE(Mhook_SetHook(&slot, reinterpret_cast<PVOID>(&HookGetCurrentProcessId)));
    EXPECT_NE(slot, reinterpret_cast<PVOID>(exported));
    gPidHook.trampoline = reinterpret_cast<GetCurrentProcessIdPtr>(slot);

    // Hooked: both the GetProcAddress pointer and the import reach the hook,
    // and the hook reaches the real function through the trampoline.
    gPidHook.armedThreadId = GetCurrentThreadId();
    const DWORD viaExport = callThrough(exported);
    const int hookCallsAfterExport = gPidHook.hookCalls.load();
    const DWORD exportTrampolineResult = gPidHook.trampolineResult.exchange(0);
    const DWORD viaImport = GetCurrentProcessId();
    const int hookCallsAfterImport = gPidHook.hookCalls.load();
    const DWORD importTrampolineResult = gPidHook.trampolineResult.load();
    // calling the trampoline itself runs the original and bypasses the hook
    const DWORD viaTrampoline = callThrough(gPidHook.trampoline.load());
    gPidHook.armedThreadId = 0;

    EXPECT_EQ(viaExport, cSentinelPid);
    EXPECT_EQ(hookCallsAfterExport, 1);
    EXPECT_EQ(exportTrampolineResult, realPid);
    EXPECT_EQ(viaImport, cSentinelPid);
    EXPECT_EQ(hookCallsAfterImport, 2);
    EXPECT_EQ(importTrampolineResult, realPid);
    EXPECT_EQ(viaTrampoline, realPid);
    EXPECT_EQ(gPidHook.hookCalls.load(), 2);

    // Ruling D5: unhook through the slot holding the trampoline.
    ASSERT_TRUE(Mhook_Unhook(&slot));
    // Mhook_Unhook calls GetCurrentProcessId itself (enumerating threads) on
    // this thread while the hook is still installed; none of those calls may
    // count, which proves the hook was disarmed and stayed transparent.
    EXPECT_EQ(gPidHook.hookCalls.load(), hookCallsAfterImport);
    EXPECT_EQ(gPidHook.trampolineResult.load(), importTrampolineResult);
    gPidHook.trampoline = nullptr;

    // Unhooked: the hook is armed but no longer reached, and every path
    // returns the real id again, including the address written back to the slot.
    gPidHook.hookCalls = 0;
    gPidHook.armedThreadId = GetCurrentThreadId();
    const DWORD restoredViaExport = callThrough(exported);
    const DWORD restoredViaImport = GetCurrentProcessId();
    const DWORD restoredViaSlot = callThrough(reinterpret_cast<GetCurrentProcessIdPtr>(slot));
    gPidHook.armedThreadId = 0;

    EXPECT_EQ(gPidHook.hookCalls.load(), 0);
    EXPECT_EQ(restoredViaExport, realPid);
    EXPECT_EQ(restoredViaImport, realPid);
    EXPECT_EQ(restoredViaSlot, realPid);
}
