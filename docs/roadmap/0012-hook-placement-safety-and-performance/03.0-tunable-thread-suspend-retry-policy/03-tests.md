# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Extend the existing `FakeWin32Api`-based mock test suite
(`suspend_other_threads_mock_test.cpp`, from milestone 0005 story 04.0)
with cases proving a custom retry count/delay set via
`Mhook_SetThreadSuspendRetryPolicy` is actually honored - no real threads,
same mocking seam already in use.

## Files

- **Modify** `mhook/tests/suspend_other_threads_mock_test.cpp`:
  ```cpp
  TEST(SuspendOtherThreadsMock, HonorsCustomRetryCount)
  {
      Mhook_SetThreadSuspendRetryPolicy(1, 10);  // 1 retry, 10ms delay, instead of the 3/100 default

      PBYTE code_start = reinterpret_cast<PBYTE>(0x3000);
      const DWORD code_len = 16;
      const DWORD thread_id = 99;
      ASSERT_NE(GetCurrentThreadId(), thread_id);

      // IP never leaves the colliding region.
      FakeWin32Api api({{thread_id, {code_start, code_start, code_start}}});

      const BOOL result = CallSuspendOtherThreadsForTest(api, code_start, code_len);

      EXPECT_TRUE(result);
      EXPECT_EQ(api.getThreadContextCallCount(thread_id), 2);  // 1 retry, give up on the 2nd
      EXPECT_EQ(api.suspendCallCount(thread_id), 2);
      EXPECT_EQ(api.resumeCallCount(thread_id), 2);

      CallResumeOtherThreadsForTest(api);

      Mhook_SetThreadSuspendRetryPolicy(3, 100);  // restore the default so later tests are unaffected
  }

  TEST(SuspendOtherThreadsMock, ZeroRetriesGivesUpImmediately)
  {
      Mhook_SetThreadSuspendRetryPolicy(0, 0);

      PBYTE code_start = reinterpret_cast<PBYTE>(0x4000);
      const DWORD code_len = 16;
      const DWORD thread_id = 55;
      ASSERT_NE(GetCurrentThreadId(), thread_id);

      FakeWin32Api api({{thread_id, {code_start}}});

      const BOOL result = CallSuspendOtherThreadsForTest(api, code_start, code_len);

      EXPECT_TRUE(result);
      EXPECT_EQ(api.getThreadContextCallCount(thread_id), 1);  // give up on the very first probe
      EXPECT_EQ(api.resumeCallCount(thread_id), 1);

      CallResumeOtherThreadsForTest(api);

      Mhook_SetThreadSuspendRetryPolicy(3, 100);  // restore the default
  }
  ```

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `SuspendOtherThreadsMock.HonorsCustomRetryCount` - sets a custom policy
  (1 retry, 10 ms), asserts exactly one retry occurs before giving up,
  mirroring the exact call-count assertion style the existing
  `GivesUpAfterThreeRetries` test already uses for the default policy.
- `SuspendOtherThreadsMock.ZeroRetriesGivesUpImmediately` - sets
  `maxRetries = 0`, asserts the colliding thread is given up on on the
  very first probe, with no `Sleep` call.

## Success criteria

- [ ] Both new tests pass using only `FakeWin32Api` - no real thread is
      created or suspended, no real `Sleep` delay beyond what the fake
      allows (the fake does not need to actually sleep; `Sleep` itself is
      outside the `IWin32Api` seam, exactly as the existing default-policy
      tests already accept a real 100ms-per-retry cost - the custom-policy
      tests deliberately use a short delay to keep this fast).
- [ ] The existing `suspend_other_threads_mock_test.cpp` tests
      (`RetriesUntilIpLeavesCollidingRegion`, `GivesUpAfterThreeRetries`)
      continue to pass unmodified, proving the default policy (3, 100) is
      preserved exactly.
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`, picked up by the
      existing CI workflow with no new CI work needed.
- [ ] Milestone `0012-hook-placement-safety-and-performance/status.md`'s
      `## Current status` table row for Story 03.0 is updated to
      `✅ Complete` once this gate passes.
