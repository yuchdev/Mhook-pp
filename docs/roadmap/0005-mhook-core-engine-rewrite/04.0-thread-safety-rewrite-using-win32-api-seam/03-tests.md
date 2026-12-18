# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 04.0 by rounding out `mhook/tests/thread_safety_tests.cpp` (started in task 02) with coverage of `SuspendOtherThreads`'s multi-thread enumeration and exclusion-of-caller behavior, and `ResumeOtherThreads`'s resume-and-close-every-handle behavior, completing this story's verification gate.

## Files

- **Modify** `mhook/tests/thread_safety_tests.cpp`:
  ```cpp
  TEST(SuspendOtherThreadsTests, ExcludesCallingThreadFromSuspension) {
      FakeWin32Api fake;
      fake.SeedProcessThreads({/*callerId*/ 1, /*other*/ 2, /*other*/ 3});
      fake.SetCallingThreadId(1);
      std::array<std::byte, 16> patchBytes{};

      auto suspended = mhook::detail::SuspendOtherThreads(fake, patchBytes);

      EXPECT_EQ(suspended.size(), 2);  // threads 2 and 3, never 1
      EXPECT_FALSE(fake.CallLog().AnyCallTargetedThread(1, "OpenThread"));
  }

  TEST(ResumeOtherThreadsTests, ResumesAndClosesEveryHandle) {
      FakeWin32Api fake;
      std::vector<mhook::detail::SuspendedThread> suspended = {
          {fake.MakeFakeHandle(), 2}, {fake.MakeFakeHandle(), 3},
      };

      mhook::detail::ResumeOtherThreads(fake, suspended);

      EXPECT_EQ(fake.CallLog().CountOf("ResumeThread"), 2);
      EXPECT_EQ(fake.CallLog().CountOf("CloseHandle"), 2);
  }

  TEST(SuspendOtherThreadsTests, ToleratesOpenThreadFailureOnOneThread) {
      FakeWin32Api fake;
      fake.SeedProcessThreads({1, 2, 3});
      fake.SetCallingThreadId(1);
      fake.FailOpenThreadFor(2);  // thread 2 cannot be opened — must be tolerated, not fatal
      std::array<std::byte, 16> patchBytes{};

      auto suspended = mhook::detail::SuspendOtherThreads(fake, patchBytes);

      EXPECT_EQ(suspended.size(), 1);  // only thread 3 ends up suspended; thread 2 is skipped, not an error
  }
  ```
- **Modify** `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt`: confirm all of this story's test cases (task 02 and this task) are part of `mhook_tests`.

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `SuspendOtherThreadsTests.ExcludesCallingThreadFromSuspension` — the calling thread is never suspended.
- `ResumeOtherThreadsTests.ResumesAndClosesEveryHandle` — every handle passed in is both resumed and closed.
- `SuspendOtherThreadsTests.ToleratesOpenThreadFailureOnOneThread` — a per-thread `OpenThread` failure does not abort the whole suspend-all operation, matching the documented best-effort tolerance.
- Plus task 02's `SuspendOneThreadTests.RetriesTwiceThenSucceedsOnThirdProbe` and `SuspendOneThreadTests.GivesUpAfterThreeFailedRetries`, both re-confirmed passing as part of this closeout.

## Success criteria

- [ ] All `SuspendOneThreadTests.*`, `SuspendOtherThreadsTests.*`, and `ResumeOtherThreadsTests.*` cases pass, with zero real OS thread ever created or suspended in any of them.
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`.
- [ ] Story 04.0's row in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
- [ ] Milestone 0005's exit condition is met once all four stories close: `mhook_tests` passes trampoline-invariant, hook-placement, free-list, and mock thread-suspension/block-allocation tests, all without real OS thread suspension.
