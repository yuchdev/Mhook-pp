# 04 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 03.0 — and with it, milestone 0003 — by adding the demonstrative mock test that proves `IWin32Api`/`FakeWin32Api` is actually swappable into `mhook.cpp`'s suspend/resume retry logic in a unit test, and by re-confirming the production code path (`mhook::defaultWin32Api()`) is unaffected.

## Files

- **Create** `mhook/tests/suspend_other_threads_mock_test.cpp`:
  ```cpp
  #include <mhook/win32_api.h>

  #include "fake_win32_api.h"

  #include <gtest/gtest.h>

  // Exercises mhook.cpp's internal SuspendOneThread retry logic (suspend,
  // check IP, resume+sleep+retry up to 3 times, then give up) through the
  // IWin32Api seam, without any real OS thread. This is the demonstrative
  // test required by docs/roadmap/0003-test-infrastructure-foundation/
  // plan.md: it proves the seam is actually injectable, not just defined.
  //
  // SuspendOneThread is file-local (static) to mhook.cpp; this test exercises
  // it indirectly through SuspendOtherThreads, which this story's task 02
  // also threads an IWin32Api& through, and which is reachable from this
  // test binary because mhook_tests links the mhook static library (whose
  // object file retains the symbol for intra-library linkage even though it
  // is not exported through mhook/include/mhook/mhook.h's public API).

  namespace mhook::test {
  namespace {

  TEST(SuspendOtherThreadsMock, RetriesUntilIpLeavesCollidingRegion) {
    PBYTE code_start = reinterpret_cast<PBYTE>(0x1000);
    DWORD code_len = 16;

    // Thread's IP starts inside [code_start, code_start+code_len), then
    // moves outside it after two simulated resume/sleep/retry cycles.
    FakeWin32Api::FakeThread thread{
        /*threadId=*/42,
        /*ipSequence=*/{code_start + 4, code_start + 4, code_start + code_len + 8},
    };
    FakeWin32Api api({thread});

    // Exercised via mhook.cpp's internal SuspendOtherThreads, declared for
    // test linkage in a small test-only forwarding header (see Files below
    // in the parent task spec for the declaration this test relies on).
    BOOL result = mhook::test::CallSuspendOtherThreadsForTest(api, code_start, code_len);

    EXPECT_TRUE(result);
    EXPECT_EQ(api.resumeCallCount(42), 2);
    EXPECT_EQ(api.suspendCallCount(42), 3);  // initial suspend + 2 retries
  }

  TEST(SuspendOtherThreadsMock, GivesUpAfterThreeRetries) {
    PBYTE code_start = reinterpret_cast<PBYTE>(0x2000);
    DWORD code_len = 16;

    // IP never leaves the colliding region, across all 3 retries.
    FakeWin32Api::FakeThread thread{
        /*threadId=*/7,
        /*ipSequence=*/{code_start, code_start, code_start, code_start},
    };
    FakeWin32Api api({thread});

    BOOL result = mhook::test::CallSuspendOtherThreadsForTest(api, code_start, code_len);

    EXPECT_TRUE(result);  // SuspendOtherThreads itself still succeeds; this
                           // one thread is simply left unsuspended (handle
                           // NULL), matching SuspendOneThread's documented
                           // "give up on that thread" behavior.
    EXPECT_EQ(api.resumeCallCount(7), 3);
  }

  }  // namespace
  }  // namespace mhook::test
  ```
  (`CallSuspendOtherThreadsForTest` is a small test-only forwarding function — declared in a new `mhook/tests/mhook_test_hooks.h` and implemented inside `mhook.cpp` itself under a `#ifdef MHOOK_BUILD_TESTS`-guarded block, or equivalently exposed via a test-only internal header, whichever the task 02 implementer finds least invasive — its only job is giving the test binary a linkable entry point into the otherwise-`static` `SuspendOtherThreads`. The exact mechanism is left to the implementer's judgment at task 02/03 time since it is a test-linkage detail, not a behavior change.)
- **Modify** `mhook/tests/CMakeLists.txt`: add `fake_win32_api.cpp` and `suspend_other_threads_mock_test.cpp` to `mhook_tests`' sources.

## Functions and Classes

- `mhook::test::CallSuspendOtherThreadsForTest` — test-only forwarding declaration giving `mhook_tests` a linkable entry point to `mhook.cpp`'s file-local `SuspendOtherThreads`, introduced to make this task's mock test possible without changing `SuspendOtherThreads`'s visibility in the public API.
- `TEST(SuspendOtherThreadsMock, RetriesUntilIpLeavesCollidingRegion)` / `TEST(SuspendOtherThreadsMock, GivesUpAfterThreeRetries)` — the two demonstrative mock tests proving the seam is swappable and exercising both the retry-succeeds and retry-exhausted branches of `SuspendOneThread`'s logic.

## Constraints

- These two tests are the one exception to the milestone's "one trivial smoke test per target" framing for `mhook_tests` — they are explicitly called for by the milestone's plan.md as "a demonstrative mock test" proving the seam is injectable, not a broader regression suite; no further test cases beyond these two (plus the existing `Smoke.TrueIsTrue`) are added in this milestone.
- `CallSuspendOtherThreadsForTest`'s existence must not weaken `mhook.cpp`'s production encapsulation — it is additive, test-only, and does not change `SuspendOtherThreads`'s `static` linkage with respect to any other translation unit.
- The test must not depend on real wall-clock timing (`SuspendOneThread`'s real `Sleep(100)` between retries) taking any particular real duration — since `FakeWin32Api` fully replaces the Win32 surface, `Sleep` itself is still a direct call in `SuspendOneThread` today (not part of the enumerated seam), so this test should tolerate the real ~100ms-per-retry wall-clock cost (under 1 second total for 3 retries) rather than requiring it be mocked away — mocking `Sleep` itself is out of scope for this story's enumerated API list.

## Tests

Run `ctest --test-dir build -R mhook` and confirm the full `mhook_tests` binary — `Smoke.TrueIsTrue` plus the two `SuspendOtherThreadsMock` cases — passes. Re-run `cmake --build build` for the full project (all targets, tests included) from a clean `build/` directory and confirm zero errors/warnings. Re-run `mhook-test-app` and diff its console output against the milestone 0001 baseline to confirm the whole story introduced no behavioral change to the shipped library.

## Success criteria

- [ ] `ctest --test-dir build -R mhook` passes all three `mhook_tests` cases (`Smoke.TrueIsTrue`, `SuspendOtherThreadsMock.RetriesUntilIpLeavesCollidingRegion`, `SuspendOtherThreadsMock.GivesUpAfterThreeRetries`).
- [ ] The mock test's retry-count assertions (`resumeCallCount`/`suspendCallCount`) match `SuspendOneThread`'s documented retry behavior (up to 3 retries, give up on the 4th colliding check).
- [ ] `mhook-test-app`'s console output remains byte-identical to the milestone 0001 baseline.
- [ ] This completes milestone 0003's exit condition: `ctest` passes `mhook_tests`' GoogleTest smoke test, and a demonstrative mock test proves `IWin32Api` is injectable.
