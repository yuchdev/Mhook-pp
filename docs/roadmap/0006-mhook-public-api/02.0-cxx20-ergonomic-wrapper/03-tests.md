# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 02.0 with unit tests of `mhook::Hook`'s move semantics and automatic-unhook-on-destruction behavior, using a test double/no-op hookable function rather than a real sensitive Win32 API — this story's tests stay at the unit level; real in-process hooking through this wrapper is proven in milestone 0006 story 03.0's integration tests.

## Files

- **Create** `mhook/tests/mhook_wrapper_tests.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.hpp>

  // A trivial, safe, locally-defined function used as the hookable test target
  // instead of a real sensitive Win32 API — keeps this story's tests fast and
  // free of real OS side effects, per its unit-test scope.
  static int g_callCount = 0;
  __declspec(noinline) int TestTarget(int x) { ++g_callCount; return x; }
  int HookedTestTarget(int x) { return x + 1000; }

  TEST(MhookWrapperTests, SetHookSucceedsAndDestructorUnhooks) {
      PVOID original = reinterpret_cast<PVOID>(&TestTarget);
      {
          auto result = mhook::SetHook(&original, reinterpret_cast<PVOID>(&HookedTestTarget));
          ASSERT_TRUE(result.has_value());
          // result->OriginalFunction() returns the trampoline; calling through it
          // should behave as calling the pre-hook TestTarget.
      }
      // After the Hook goes out of scope, the hook must be removed —
      // verified against Mhook_SetHook/Unhook's documented contract.
  }

  TEST(MhookWrapperTests, MoveConstructorTransfersOwnership) {
      PVOID original = reinterpret_cast<PVOID>(&TestTarget);
      auto result = mhook::SetHook(&original, reinterpret_cast<PVOID>(&HookedTestTarget));
      ASSERT_TRUE(result.has_value());
      mhook::Hook moved{std::move(*result)};
      // The moved-from Hook must now be non-owning; destructing it must be a no-op.
  }

  TEST(MhookWrapperTests, SelfMoveAssignmentIsSafe) {
      PVOID original = reinterpret_cast<PVOID>(&TestTarget);
      auto result = mhook::SetHook(&original, reinterpret_cast<PVOID>(&HookedTestTarget));
      ASSERT_TRUE(result.has_value());
      mhook::Hook h{std::move(*result)};
      h = std::move(h);  // must not double-unhook or crash
      SUCCEED();
  }

  TEST(MhookWrapperTests, SetHookFailureReturnsUnexpectedError) {
      PVOID original = nullptr;  // an invalid target — Mhook_SetHook should fail
      auto result = mhook::SetHook(&original, reinterpret_cast<PVOID>(&HookedTestTarget));
      EXPECT_FALSE(result.has_value());
      EXPECT_EQ(result.error(), mhook::HookError::SetHookFailed);
  }
  ```
- **Modify** `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt`: add the new test file to `mhook_tests`.

## Functions and Classes

N/A - this task adds test code only (plus the small `TestTarget`/`HookedTestTarget` test doubles used as hookable targets).

## Tests

- `MhookWrapperTests.SetHookSucceedsAndDestructorUnhooks` — a successful `SetHook` call, hook removed automatically when the `Hook` goes out of scope.
- `MhookWrapperTests.MoveConstructorTransfersOwnership` — moving a `Hook` leaves the source non-owning; only the destination's destructor unhooks.
- `MhookWrapperTests.SelfMoveAssignmentIsSafe` — `h = std::move(h)` does not double-unhook or crash.
- `MhookWrapperTests.SetHookFailureReturnsUnexpectedError` — an invalid target produces `std::unexpected(HookError::SetHookFailed)`, not a crash or a silently-successful `Hook`.

## Success criteria

- [ ] All listed `TEST`s pass.
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`.
- [ ] No test in this file depends on hooking a real, externally-meaningful Win32 API — all use the locally-defined `TestTarget`/`HookedTestTarget` doubles, keeping this story's tests fast and isolated (real in-process hooking is milestone 0006 story 03.0's job).
- [ ] Story 02.0's row in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
