#include <gtest/gtest.h>
#include <mhook/mhook.hpp>

// Integration test for milestone 0006 story 03.0, task 02: real in-process
// hooking through the C++20 wrapper (mhook::SetHook / mhook::Hook).
//
// Type:       integration (ctest label `integration`, binary
//             mhook_integration_tests). No FakeWin32Api and no mhook::detail
//             internal: the wrapper calls the real Mhook_SetHook, which
//             patches live code in this process, and the Hook's destructor
//             calls the real Mhook_Unhook.
// Scenario:   a local noinline function is hooked through mhook::SetHook and
//             called once (the hook fires once and reaches the original once
//             through the trampoline); the Hook then goes out of scope inside
//             the test body, with no explicit unhook call, and the function
//             runs unhooked again.
// Boundaries: the unhook is observed by behaviour (which code a call
//             reaches) and by the caller's slot being callable again; whether
//             the destructor called Mhook_Unhook is not intercepted. Calls are
//             made from the test thread only.
// On failure, first check: if SetHook fails, disassemble TargetFunction in
//             that configuration (see the comment above it, ruling D9); if
//             the hook still fires after the scope ends, Hook's destructor
//             in mhook.hpp.

namespace
{

// Why the target looks the way it does (ruling D9): the spec's sample counts
// calls in a global. On x64 a global access is RIP-relative (for example
// `inc dword ptr [rip+disp32]` in Release), and mhook's relocator only accepts
// a 64-bit mov/lea with a RIP-relative operand in the bytes it overwrites, so
// SetHook would fail on x64 Release and ASan. The target therefore counts
// through a pointer argument. It also records its argument, which keeps at
// least 5 bytes of plain code ahead of its `ret` in every configuration. Its
// body (x * 3) differs from every other function in this binary, so
// /OPT:ICF cannot fold it into another target (in particular the x * 2 target
// of mhook_c_api_integration_test.cpp), and every call goes through a
// volatile function pointer (callThrough) so the optimiser cannot inline or
// constant-fold it in Release.

/// What the target and the hook observed; passed to both by pointer.
struct CallCounts
{
    int original = 0;
    int hook = 0;
    int lastArgument = 0;
};

/// The signature shared by TargetFunction, HookFunction and the trampoline.
using TargetFunctionPtr = int (*)(CallCounts* counts, int x);

/// The function under hook: counts its calls and triples its argument.
__declspec(noinline) int TargetFunction(CallCounts* counts, int x)
{
    ++counts->original;
    counts->lastArgument = x;
    return x * 3;
}

/// The original code: TargetFunction while unhooked, the trampoline while hooked.
TargetFunctionPtr TrueTargetFunction = TargetFunction;

/// Runs instead of TargetFunction while hooked; calls the original through the trampoline.
__declspec(noinline) int HookFunction(CallCounts* counts, int x)
{
    ++counts->hook;
    return TrueTargetFunction(counts, x) + 2;
}

/// Calls @p function through a volatile pointer so Release cannot bypass the patched code.
__declspec(noinline) int callThrough(TargetFunctionPtr function, CallCounts* counts, int x)
{
    const TargetFunctionPtr volatile call = function;
    return call(counts, x);
}

}  // namespace

TEST(MhookCxxWrapperIntegrationTest, RaiiHookInstallsAndAutoUnhooksOnRealFunction)
{
    CallCounts counts;

    // The slot must outlive the Hook (ruling D8): declared outside its scope.
    PVOID original = reinterpret_cast<PVOID>(&TargetFunction);
    {
        auto result = mhook::SetHook(&original, reinterpret_cast<PVOID>(&HookFunction));
        ASSERT_TRUE(result.has_value());
        EXPECT_NE(result->OriginalFunction(), reinterpret_cast<PVOID>(&TargetFunction));
        TrueTargetFunction = reinterpret_cast<TargetFunctionPtr>(result->OriginalFunction());

        const int hookedResult = callThrough(&TargetFunction, &counts, 10);
        EXPECT_EQ(counts.hook, 1);
        EXPECT_EQ(counts.original, 1);
        EXPECT_EQ(counts.lastArgument, 10);
        EXPECT_EQ(hookedResult, 10 * 3 + 2);
    }  // result's Hook destructs here and must call Mhook_Unhook on the live-patched function
    TrueTargetFunction = TargetFunction;

    counts = {};
    const int restoredResult = callThrough(&TargetFunction, &counts, 10);

    EXPECT_EQ(counts.hook, 0);
    EXPECT_EQ(counts.original, 1);
    EXPECT_EQ(restoredResult, 10 * 3);

    // the destructor's Mhook_Unhook wrote the original function's address back into the slot
    counts = {};
    EXPECT_EQ(callThrough(reinterpret_cast<TargetFunctionPtr>(original), &counts, 10), 10 * 3);
    EXPECT_EQ(counts.hook, 0);
    EXPECT_EQ(counts.original, 1);
}
