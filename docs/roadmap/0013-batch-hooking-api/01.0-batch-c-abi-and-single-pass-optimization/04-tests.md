# 04 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Prove, through a mix of mock and real-API integration tests: (a) N hooks
installed via `Mhook_SetHooks` all fire correctly, (b) the suspend/resume
pass count is exactly 1 regardless of N, and (c) a deliberately-failing
entry triggers the documented all-or-nothing unwind - plus coverage of
`Mhook_UnhookAll`'s continue-past-failure behavior.

## Files

- **Create** `tests/mock/mhook/batch_hooking_suspend_pass_count_mock_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.h>

  #include "fake_win32_api.h"
  #include "mhook_test_hooks.h"

  namespace mhook::test {
  namespace {

  TEST(BatchHookingMock, SetHooksSuspendsExactlyOncePerCallRegardlessOfCount) {
      // Uses the same FakeWin32Api seam as thread_safety_tests.cpp,
      // but observes createToolhelp32Snapshot()'s call count (thread
      // enumeration happens once per SuspendOtherThreads call) across a
      // 5-entry Mhook_SetHooks call, asserting exactly 1 - not 5.
      FakeWin32Api api({/* a small set of fake threads, none colliding */});

      MHOOK_ENTRY entries[5] = { /* 5 distinct, safely-hookable targets and
                                    trivial hook functions */ };
      // CallMhookSetHooksForTest is a test-only entry point injecting the
      // fake api, mirroring CallSuspendOtherThreadsForTest's existing
      // pattern, added alongside it in mhook_test_hooks.h.
      BOOL result = CallMhookSetHooksForTest(api, entries, 5);

      EXPECT_TRUE(result);
      EXPECT_EQ(api.createToolhelp32SnapshotCallCount(), 1);  // exactly one pass for all 5 entries
  }

  }  // namespace
  }  // namespace mhook::test
  ```
- **Create** `tests/integration/mhook/mhook_batch_hooking_integration_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.h>

  namespace mhook::test {
  namespace {

  TEST(MhookBatchHookingIntegration, NHooksInstallAndAllFireCorrectly) {
      PVOID targets[3] = { /* 3 distinct, safely-hookable real functions */ };
      MHOOK_ENTRY entries[3] = {
          { &targets[0], /* HookFn0 */ },
          { &targets[1], /* HookFn1 */ },
          { &targets[2], /* HookFn2 */ },
      };

      ASSERT_TRUE(Mhook_SetHooks(entries, 3));
      // ... call through each target, assert each one's specific hook
      //     function's effect is observed (not a mix-up between entries) ...
      ASSERT_TRUE(Mhook_UnhookAll());
      // ... call through each target again, assert original behavior
      //     restored for all 3 ...
  }

  TEST(MhookBatchHookingIntegration, DeliberatelyFailingEntryUnwindsEverything) {
      PVOID targetA = /* a real, hookable function */;
      PVOID targetB = targetA;  // deliberately the same target, so the
                                  // second entry's double-hook check fails
      PVOID targetC = /* a third real, hookable function */;

      MHOOK_ENTRY entries[3] = {
          { &targetA, /* HookFnA */ },
          { &targetB, /* HookFnB - rejected: targetB resolves to the same
                          already-hooked function as entry 0 */ },
          { &targetC, /* HookFnC */ },
      };

      EXPECT_FALSE(Mhook_SetHooks(entries, 3));
      // ... call through the real function targetA/targetB point to,
      //     assert original (unhooked) behavior - entry 0's install was
      //     unwound despite having succeeded on its own ...
      // ... call through targetC's real function, assert original
      //     (unhooked) behavior - entry 0 and entry 2 never remain
      //     half-installed ...
  }

  TEST(MhookBatchHookingIntegration, UnhookAllContinuesPastAnIndividualFailure) {
      // Documents Mhook_UnhookAll's deliberately different (non-all-or-
      // nothing) teardown contract from task 03: install 2 real hooks,
      // then corrupt or otherwise force one Mhook_Unhook-equivalent step
      // to fail for one of them (exact fault-injection mechanism is an
      // implementation judgment call for this test), and assert the OTHER
      // hook was still successfully removed even though Mhook_UnhookAll
      // overall returns FALSE.
  }

  }  // namespace
  }  // namespace mhook::test
  ```
- **Modify** `tests/mock/mhook/mhook_test_hooks.h` / `mhook/src/mhook.cpp`: add
  `CallMhookSetHooksForTest`, compiled only under `MHOOK_BUILD_TESTS`,
  mirroring the existing test-hook pattern.
- **Modify** `tests/mock/mhook/fake_win32_api.h` / `.cpp`: add
  `createToolhelp32SnapshotCallCount()` if not already tracked (the
  existing fake already tracks per-thread suspend/resume/context call
  counts; this adds a call-level counter for the enumeration call itself).
- **Modify** `tests/mock/mhook/CMakeLists.txt` to add the mock test. The
  integration CMake source glob picks up the integration test after CMake is
  rerun.

## Functions and Classes

N/A - this task adds test code (plus the test-only forwarding function and
fake call-count accessor described above).

## Tests

- `BatchHookingMock.SetHooksSuspendsExactlyOncePerCallRegardlessOfCount` -
  the story's core performance claim, verified via the mock seam's
  call-count tracking.
- `MhookBatchHookingIntegration.NHooksInstallAndAllFireCorrectly` - a real,
  in-process batch install/removal cycle proving every entry's hook fires
  correctly and is fully restored.
- `MhookBatchHookingIntegration.DeliberatelyFailingEntryUnwindsEverything` -
  the all-or-nothing unwind proof, using a deliberate double-hook collision
  as the triggering failure.
- `MhookBatchHookingIntegration.UnhookAllContinuesPastAnIndividualFailure` -
  documents `Mhook_UnhookAll`'s deliberately different continue-past
  -failure teardown contract from task 03.

## Success criteria

- [ ] All four tests pass.
- [ ] The mock test proves the suspend-pass count claim directly (not by
      inference) - `createToolhelp32SnapshotCallCount() == 1` for a 5-entry
      batch.
- [ ] The integration tests use the real C ABI and real OS hooking (no
      `FakeWin32Api`), consistent with milestone 0005 story 05.0's existing
      integration-test pattern.
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`, picked up by the
      existing CI workflow with no new CI work needed.
- [ ] Milestone `0013-batch-hooking-api/status.md`'s `## Current status`
      table row for Story 01.0 is updated to `✅ Complete` once this gate
      passes.
