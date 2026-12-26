# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Prove, against a real, in-process hook, that hooking a target twice fails
cleanly on the second call and leaves the first hook fully working.

## Files

- **Create** `tests/integration/mhook/mhook_double_hook_integration_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.h>

  namespace mhook::test {
  namespace {

  int g_firstHookCallCount = 0;
  // ... a trivial hook function for the first hook, incrementing
  //     g_firstHookCallCount and forwarding to the original ...

  TEST(MhookDoubleHookIntegration, SecondSetHookFailsCleanlyFirstHookStillWorks) {
      PVOID target = /* the same safe, hookable target function milestone
                         0005 story 05.0's integration test already
                         identified and justified */;
      ASSERT_TRUE(Mhook_SetHook(&target, /* FirstHookFunction */));

      // call through target once, assert FirstHookFunction's effect observed
      // and g_firstHookCallCount == 1

      PVOID sameTargetAgain = /* same underlying function, re-resolved exactly
                                  as the first call did, e.g. via the same
                                  GetProcAddress/pointer the first call used */;
      EXPECT_FALSE(Mhook_SetHook(&sameTargetAgain, /* SecondHookFunction */));

      // call through target again - FirstHookFunction's effect must still be
      // observed (not SecondHookFunction's), and g_firstHookCallCount == 2,
      // proving the first hook's trampoline chain was not corrupted by the
      // rejected second call

      ASSERT_TRUE(Mhook_Unhook(&target));
  }

  }  // namespace
  }  // namespace mhook::test
  ```
- **Modify** `tests/integration/mhook/CMakeLists.txt` only if needed; its
  source glob already picks up the new test after CMake is rerun.

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `MhookDoubleHookIntegration.SecondSetHookFailsCleanlyFirstHookStillWorks`
  - the story's headline scenario: hook a real target, attempt to hook it
  again, assert `FALSE`, then assert the original hook's behavior is still
  correctly observed through at least one more call.

## Success criteria

- [ ] The second `Mhook_SetHook` call returns `FALSE`.
- [ ] The first hook's effect is observed correctly both before and after
      the rejected second call - no corruption, no change in behavior.
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`, picked up by the
      existing CI workflow with no new CI work needed.
- [ ] Milestone `0012-hook-placement-safety-and-performance/status.md`'s
      `## Current status` table row for Story 02.0 is updated to
      `✅ Complete` once this gate passes.
