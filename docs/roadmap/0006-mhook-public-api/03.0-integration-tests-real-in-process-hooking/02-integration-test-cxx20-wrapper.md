# 02 - Integration test: C++20 wrapper

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write the C++20-wrapper counterpart of task 01's integration test: hook a real, genuinely callable in-process function through `mhook::SetHook`/`mhook::Hook` (milestone 0006 story 02.0's RAII wrapper), call it, assert the hook fired, let the `Hook` object go out of scope (exercising the destructor's automatic `Mhook_Unhook` call on real, live-patched code, not a test double this time), and assert original behavior is restored.

## Files

- **Create** `mhook/tests/integration/mhook_cxx_wrapper_integration_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.hpp>

  namespace {

  int g_originalCallCount = 0;
  int g_hookCallCount = 0;

  __declspec(noinline) int TargetFunction(int x) {
      ++g_originalCallCount;
      return x * 3;
  }

  using TargetFunctionPtr = int (*)(int);
  TargetFunctionPtr TrueTargetFunction = TargetFunction;

  int HookFunction(int x) {
      ++g_hookCallCount;
      return TrueTargetFunction(x) + 2;
  }

  }  // namespace

  TEST(MhookCxxWrapperIntegrationTest, RaiiHookInstallsAndAutoUnhooksOnRealFunction) {
      g_originalCallCount = 0;
      g_hookCallCount = 0;

      PVOID original = reinterpret_cast<PVOID>(TargetFunction);
      {
          auto result = mhook::SetHook(&original, reinterpret_cast<PVOID>(HookFunction));
          ASSERT_TRUE(result.has_value());
          TrueTargetFunction = reinterpret_cast<TargetFunctionPtr>(result->OriginalFunction());

          int hookedResult = TargetFunction(10);
          EXPECT_EQ(g_hookCallCount, 1);
          EXPECT_EQ(g_originalCallCount, 1);
          EXPECT_EQ(hookedResult, 10 * 3 + 2);
      }  // result's Hook destructs here — must call Mhook_Unhook on the real, live-patched function

      g_hookCallCount = 0;
      g_originalCallCount = 0;
      int restoredResult = TargetFunction(10);

      EXPECT_EQ(g_hookCallCount, 0);
      EXPECT_EQ(g_originalCallCount, 1);
      EXPECT_EQ(restoredResult, 10 * 3);
  }
  ```
- **Modify** `mhook/tests/CMakeLists.txt`: add this test to the same integration test target/filter introduced in task 01.

## Functions and Classes

- `TargetFunction`, `HookFunction`, `TrueTargetFunction` — test-local doubles distinct from task 01's (separate translation unit, separate counters), same safety rationale.
- No new production function or class.

## Constraints

- The `Hook` object must be scoped so its destructor runs inside the test body (not relying on test-process exit), proving the RAII automatic-unhook behavior against a real, live-patched function, not just the test-double target used in story 02.0's unit tests.
- Same noinline/stable-address requirement on the target function as task 01.
- `/W4 /WX` clean.

## Success criteria

- [ ] `MhookCxxWrapperIntegrationTest.RaiiHookInstallsAndAutoUnhooksOnRealFunction` passes: the hook fires while the `Hook` is alive, and original behavior is restored immediately after it goes out of scope, with no explicit `Mhook_Unhook` call in the test body.
- [ ] The test exercises a real, live-patched function in the actual test process.
- [ ] The integration test is built as part of the same distinct integration target/filter as task 01's C-API test.
