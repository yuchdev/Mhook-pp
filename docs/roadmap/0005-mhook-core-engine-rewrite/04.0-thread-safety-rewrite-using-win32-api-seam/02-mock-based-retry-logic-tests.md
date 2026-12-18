# 02 - Mock-based retry logic tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write the primary mock test proving task 01's retry logic is correct: using `FakeWin32Api` from the milestone-0003 seam, simulate a thread whose instruction pointer lands inside the patch range on the first two suspend probes and clear on the third, and assert exactly two retries occurred (two resume calls, two 100ms sleep calls, three `OpenThread`/`SuspendThread`/`GetThreadContext` cycles total) via the fake's call log.

## Files

- **Create** `mhook/tests/thread_safety_tests.cpp` (started here, extended by task 03's closeout tests):
  ```cpp
  #include <gtest/gtest.h>
  #include "mhook_internal.hpp"
  #include "fake_win32_api.hpp"

  TEST(SuspendOneThreadTests, RetriesTwiceThenSucceedsOnThirdProbe) {
      FakeWin32Api fake;
      constexpr DWORD kThreadId = 42;
      std::array<std::byte, 16> patchBytes{};
      std::span<const std::byte> patchRange{patchBytes};

      // Program the fake's GetThreadContext to report an IP inside patchRange
      // on calls 1 and 2, and an IP outside patchRange on call 3.
      fake.QueueThreadContextIpSequence(kThreadId, {
          /*call 1*/ patchRange.data() + 2,     // inside -> retry
          /*call 2*/ patchRange.data() + 10,    // inside -> retry
          /*call 3*/ patchRange.data() + 1000,  // outside -> succeed, stay suspended
      });

      HANDLE outHandle = nullptr;
      auto outcome = mhook::detail::SuspendOneThread(fake, kThreadId, patchRange, outHandle);

      EXPECT_EQ(outcome, mhook::detail::SuspendOutcome::Suspended);
      EXPECT_EQ(fake.CallLog().CountOf("ResumeThread"), 2);
      EXPECT_EQ(fake.CallLog().CountOf("Sleep(100)"), 2);
      EXPECT_EQ(fake.CallLog().CountOf("SuspendThread"), 3);
  }

  TEST(SuspendOneThreadTests, GivesUpAfterThreeFailedRetries) {
      FakeWin32Api fake;
      constexpr DWORD kThreadId = 42;
      std::array<std::byte, 16> patchBytes{};
      std::span<const std::byte> patchRange{patchBytes};

      // IP inside patchRange on all 3 probes.
      fake.QueueThreadContextIpSequence(kThreadId, {
          patchRange.data() + 1, patchRange.data() + 1, patchRange.data() + 1,
      });

      HANDLE outHandle = nullptr;
      auto outcome = mhook::detail::SuspendOneThread(fake, kThreadId, patchRange, outHandle);

      EXPECT_EQ(outcome, mhook::detail::SuspendOutcome::GivenUpAfterRetries);
      EXPECT_EQ(fake.CallLog().CountOf("ResumeThread"), 3);  // resumed after every failed probe, including the last
      EXPECT_EQ(fake.CallLog().CountOf("Sleep(100)"), 3);
  }
  ```
- **Modify** `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt`: add the test file to `mhook_tests` (if not already added by this task, finalized in task 03).

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `SuspendOneThreadTests.RetriesTwiceThenSucceedsOnThirdProbe` — the story's headline scenario: IP in range on probes 1-2, clear on probe 3, exactly 2 retries + 2 sleeps logged, final outcome `Suspended`.
- `SuspendOneThreadTests.GivesUpAfterThreeFailedRetries` — IP in range on all 3 probes, final outcome `GivenUpAfterRetries`, thread left resumed and unsuspended.

## Success criteria

- [ ] Both tests pass using only `FakeWin32Api` — no real thread is created or suspended.
- [ ] `fake.CallLog()` (or equivalent) accurately reflects call counts and ordering for `OpenThread`/`SuspendThread`/`GetThreadContext`/`ResumeThread`/`Sleep`, confirming the retry loop's exact call sequence matches `ARCHITECTURE.md` §6's documented policy.
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`.
