# 01 - Integration test: C API

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write an integration test that hooks a real, genuinely callable in-process function through the raw C ABI (`Mhook_SetHook`/`Mhook_Unhook` directly, no wrapper), calls it, asserts the hook fired, unhooks, and asserts the original behavior is restored. This is the first point in the roadmap where `Mhook_SetHook` actually patches live, executing code in the test process and a thread runs through the resulting trampoline for real.

## Files

- **Create** `mhook/tests/integration/mhook_c_api_integration_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.h>

  namespace {

  int g_originalCallCount = 0;
  int g_hookCallCount = 0;

  // A locally-defined, statically-linked, __declspec(noinline) function —
  // chosen (per this task's investigation into the safest viable target)
  // specifically so hooking it has no side effect beyond what this test
  // observes, and so it is definitely not inlined away by the optimizer.
  __declspec(noinline) int TargetFunction(int x) {
      ++g_originalCallCount;
      return x * 2;
  }

  using TargetFunctionPtr = int (*)(int);
  TargetFunctionPtr TrueTargetFunction = TargetFunction;

  int HookFunction(int x) {
      ++g_hookCallCount;
      return TrueTargetFunction(x) + 1;  // calls through the trampoline to the real original
  }

  }  // namespace

  TEST(MhookCApiIntegrationTest, InstallsCallsAndRemovesRealHook) {
      g_originalCallCount = 0;
      g_hookCallCount = 0;

      PVOID original = reinterpret_cast<PVOID>(TargetFunction);
      ASSERT_TRUE(Mhook_SetHook(&original, reinterpret_cast<PVOID>(HookFunction)));
      TrueTargetFunction = reinterpret_cast<TargetFunctionPtr>(original);  // now points at the trampoline

      int result = TargetFunction(21);  // the patched entry point now jumps to HookFunction

      EXPECT_EQ(g_hookCallCount, 1);
      EXPECT_EQ(g_originalCallCount, 1);  // HookFunction called through to the real original via the trampoline
      EXPECT_EQ(result, 21 * 2 + 1);

      PVOID hooked = reinterpret_cast<PVOID>(TargetFunction);
      ASSERT_TRUE(Mhook_Unhook(&hooked));

      g_hookCallCount = 0;
      g_originalCallCount = 0;
      int restoredResult = TargetFunction(21);

      EXPECT_EQ(g_hookCallCount, 0);       // hook no longer fires
      EXPECT_EQ(g_originalCallCount, 1);   // original behavior restored
      EXPECT_EQ(restoredResult, 21 * 2);
  }
  ```
- **Modify** `mhook/tests/CMakeLists.txt`: add the integration test to a distinct `mhook_integration_tests` target (or an equivalently-separated filter), per the story's key constraint.

## Functions and Classes

- `TargetFunction`, `HookFunction`, `TrueTargetFunction` — test-local doubles, not production code; chosen as safe, side-effect-free (beyond local counters) hookable targets per the story's safety constraint.
- No new production function or class is introduced.

## Constraints

- `Mhook_SetHook`/`Mhook_Unhook` are called exactly as a real consumer would — no test-only bypass, no mocking.
- The target function must be `__declspec(noinline)` (or an equivalent compiler barrier) to guarantee it has real, patchable machine code at a stable address rather than being inlined away.
- The test must restore the original, unhooked behavior before the test process continues to any other test — `TearDown`/explicit `Mhook_Unhook` at the end of the test body, not relying on process exit, since other tests in the same binary may run afterward.
- `/W4 /WX` clean.

## Success criteria

- [ ] `MhookCApiIntegrationTest.InstallsCallsAndRemovesRealHook` passes: the hook fires exactly once while installed, the original is called through the trampoline exactly once per hooked call, and after `Mhook_Unhook` the original behavior (no hook firing, correct return value) is fully restored.
- [ ] The test exercises a real `VirtualProtect`-patched function in the actual test process — not a mock, not a simulated address space.
- [ ] The integration test is built as part of a distinct target/filter from the fast unit-test suite, confirmed by inspection of the CMake wiring.
