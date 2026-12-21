# 04 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out the hook-introspection story with an integration-style test that
calls the real C ABI (`Mhook_SetHook`/`Mhook_Unhook`/`Mhook_GetStats`) — no
`FakeWin32Api`, no mocking — and asserts the reported counts match a
controlled sequence of hook installs and removals in the test process. This
mirrors milestone 0005's story 05.0 integration test in spirit (a real,
in-process hook, asserted end to end), reused here to validate a read-only
API instead of the hooking mechanism itself.

## Files

- **Create** `mhook/tests/integration/mhook_get_stats_integration_test.cpp`
  (or added to the existing `mhook_c_abi_integration_test.cpp` from
  milestone 0005 story 05.0, if that file already hooks a safe target
  function this test can reuse — task decides which, consistent with how
  milestone 0006 story 03.0 reused milestone 0005's existing integration
  test file layout rather than creating a parallel one unnecessarily):
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.h>
  #include <mhook/mhook.hpp>

  namespace mhook::test {
  namespace {

  TEST(MhookGetStatsIntegration, ReflectsRealSetHookAndUnhookSequence) {
      MHOOKS_STATS before{};
      Mhook_GetStats(&before);

      PVOID target = /* the same safe, hookable target function milestone
                         0005 story 05.0's integration test already
                         identified and justified */;
      ASSERT_TRUE(Mhook_SetHook(&target, /* a trivial hook function */));

      MHOOKS_STATS afterHook{};
      Mhook_GetStats(&afterHook);
      EXPECT_EQ(afterHook.ActiveHookCount, before.ActiveHookCount + 1);
      EXPECT_GE(afterHook.TrampolineBlocksAllocated, before.TrampolineBlocksAllocated);
      EXPECT_EQ(afterHook.TrampolineBytesInUse,
                afterHook.ActiveHookCount * sizeof(/* MHOOKS_TRAMPOLINE, via a
                                                        test-only size accessor
                                                        if the struct itself is
                                                        file-local to mhook.cpp */));

      ASSERT_TRUE(Mhook_Unhook(&target));

      MHOOKS_STATS afterUnhook{};
      Mhook_GetStats(&afterUnhook);
      EXPECT_EQ(afterUnhook.ActiveHookCount, before.ActiveHookCount);
      EXPECT_EQ(afterUnhook.FreeListCount, afterHook.FreeListCount + 1);
      // Trampoline blocks are never freed (ARCHITECTURE.md section 5).
      EXPECT_EQ(afterUnhook.TrampolineBlocksAllocated, afterHook.TrampolineBlocksAllocated);
  }

  TEST(MhookGetStatsIntegration, CxxWrapperMirrorsCAbiSnapshot) {
      mhook::Stats viaWrapper = mhook::GetStats();
      MHOOKS_STATS viaCAbi{};
      Mhook_GetStats(&viaCAbi);

      EXPECT_EQ(viaWrapper.active_hook_count, viaCAbi.ActiveHookCount);
      EXPECT_EQ(viaWrapper.trampoline_blocks_allocated, viaCAbi.TrampolineBlocksAllocated);
      EXPECT_EQ(viaWrapper.free_list_count, viaCAbi.FreeListCount);
      EXPECT_EQ(viaWrapper.trampoline_bytes_in_use, viaCAbi.TrampolineBytesInUse);
  }

  }  // namespace
  }  // namespace mhook::test
  ```
- **Modify** `mhook/tests/CMakeLists.txt`: add the new test file to the
  `mhook_tests` target (or confirm it is already covered if folded into the
  existing integration test file).

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `MhookGetStatsIntegration.ReflectsRealSetHookAndUnhookSequence` - the
  story's headline scenario: a real `Mhook_SetHook`/`Mhook_Unhook` pair
  against a real target function, asserting `Mhook_GetStats`'s counts move
  exactly as expected at each step.
- `MhookGetStatsIntegration.CxxWrapperMirrorsCAbiSnapshot` - confirms
  `mhook::GetStats()`'s field-by-field copy from task 03 is correct,
  compared directly against a same-instant `Mhook_GetStats` call.

## Success criteria

- [ ] Both tests pass using the real C ABI and real OS hooking (no
      `FakeWin32Api`) — consistent with this story's read-only,
      integration-level nature.
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX` with the new
      cases, and `ctest` picks them up automatically via the existing
      `gtest_discover_tests` registration from milestone 0003 — no new CI
      workflow changes are needed.
- [ ] Milestone `0011-diagnostics-and-operational-visibility/status.md`'s
      `## Current status` table row for Story 01.0 is updated to
      `✅ Complete` once this gate passes.
