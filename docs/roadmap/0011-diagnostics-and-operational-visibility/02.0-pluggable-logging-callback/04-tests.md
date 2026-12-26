# 04 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out the pluggable-logging-callback story with a test that installs a
callback, triggers at least one real `Mhook_SetHook`/`Mhook_Unhook` cycle,
and asserts the callback fired at least once with a non-empty message - in
both the C ABI and the C++20 wrapper - plus a Release-configuration check
that no callback means no formatting cost.

## Files

- **Create** `tests/integration/mhook/mhook_log_callback_integration_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.h>
  #include <mhook/mhook.hpp>

  #include <string>
  #include <vector>

  namespace mhook::test {
  namespace {

  std::vector<std::wstring>& capturedMessages() {
      static std::vector<std::wstring> instance;
      return instance;
  }

  VOID CALLBACK CaptureCallback(LPCWSTR pMessage) {
      capturedMessages().emplace_back(pMessage);
  }

  TEST(MhookLogCallbackIntegration, CAbiCallbackFiresDuringRealSetHookUnhook) {
      capturedMessages().clear();
      MHOOK_LOG_CALLBACK previous = Mhook_SetLogCallback(&CaptureCallback);

      PVOID target = /* the same safe, hookable target function milestone
                         0005 story 05.0's integration test already
                         identified and justified */;
      ASSERT_TRUE(Mhook_SetHook(&target, /* a trivial hook function */));
      ASSERT_TRUE(Mhook_Unhook(&target));

      Mhook_SetLogCallback(previous);  // restore, so later tests are unaffected

      EXPECT_FALSE(capturedMessages().empty());
      for (const auto& message : capturedMessages()) {
          EXPECT_FALSE(message.empty());
      }
  }

  TEST(MhookLogCallbackIntegration, CxxWrapperCallbackFiresDuringRealSetHookUnhook) {
      std::vector<std::wstring> messages;
      mhook::SetLogCallback([&messages](std::wstring_view message) {
          messages.emplace_back(message);
      });

      PVOID target = /* same target as above */;
      ASSERT_TRUE(Mhook_SetHook(&target, /* a trivial hook function */));
      ASSERT_TRUE(Mhook_Unhook(&target));

      mhook::SetLogCallback({});  // clear, so later tests are unaffected

      EXPECT_FALSE(messages.empty());
  }

  TEST(MhookLogCallbackIntegration, ClearingCallbackStopsFurtherInvocations) {
      int callCount = 0;
      mhook::SetLogCallback([&callCount](std::wstring_view) { callCount++; });

      PVOID target = /* same target as above */;
      ASSERT_TRUE(Mhook_SetHook(&target, /* a trivial hook function */));
      ASSERT_TRUE(Mhook_Unhook(&target));
      int countAfterFirstCycle = callCount;
      ASSERT_GT(countAfterFirstCycle, 0);

      mhook::SetLogCallback({});

      ASSERT_TRUE(Mhook_SetHook(&target, /* a trivial hook function */));
      ASSERT_TRUE(Mhook_Unhook(&target));

      EXPECT_EQ(callCount, countAfterFirstCycle);  // no further invocations after clearing
  }

  }  // namespace
  }  // namespace mhook::test
  ```
- **Modify** `tests/integration/mhook/CMakeLists.txt` only if needed; its
  source glob already picks up a new `.cpp` file after CMake is rerun.

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `MhookLogCallbackIntegration.CAbiCallbackFiresDuringRealSetHookUnhook` -
  installs a raw `MHOOK_LOG_CALLBACK`, triggers a real hook cycle, asserts
  at least one non-empty message was captured.
- `MhookLogCallbackIntegration.CxxWrapperCallbackFiresDuringRealSetHookUnhook` -
  same scenario through `mhook::SetLogCallback`'s `std::function`-based
  surface.
- `MhookLogCallbackIntegration.ClearingCallbackStopsFurtherInvocations` -
  confirms `mhook::SetLogCallback({})` (and, transitively,
  `Mhook_SetLogCallback(nullptr)`) actually stops delivery.

## Success criteria

- [ ] All three tests pass using the real C ABI and real OS hooking (no
      `FakeWin32Api`).
- [ ] Every captured message is non-empty and NUL-terminated-safe (no test
      reads past the string the callback received).
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`, and `ctest` picks
      up the new cases automatically via the existing
      `gtest_discover_tests` registration - no new CI workflow changes
      needed.
- [ ] Milestone `0011-diagnostics-and-operational-visibility/status.md`'s
      `## Current status` table row for Story 02.0 is updated to
      `✅ Complete` once this gate passes.
