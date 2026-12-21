# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Verify `DetectHotpatchPrologue` against synthetic byte sequences that do and
don't match the pattern (unit-level, no real memory/OS involvement), and
verify the fast path actually fires and produces a correct, working hook
against a real hotpatchable Windows export (integration-level, extending
milestone 0005 story 05.0's existing real-hooking pattern).

## Files

- **Create** `mhook/tests/hotpatch_detection_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include "mhook_test_hooks.h"  // extended with a test-only
                                   // CallDetectHotpatchPrologueForTest, mirroring
                                   // the existing CallSuspendOtherThreadsForTest pattern

  namespace mhook::test {
  namespace {

  TEST(HotpatchDetection, MatchesCanonicalPattern) {
      BYTE buffer[7] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x8B, 0xFF};
      EXPECT_TRUE(CallDetectHotpatchPrologueForTest(buffer + 5));
  }

  TEST(HotpatchDetection, RejectsWrongEntryBytes) {
      BYTE buffer[7] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90};  // no mov edi,edi
      EXPECT_FALSE(CallDetectHotpatchPrologueForTest(buffer + 5));
  }

  TEST(HotpatchDetection, RejectsIncompletePadding) {
      BYTE buffer[7] = {0xCC, 0x90, 0x90, 0x90, 0x90, 0x8B, 0xFF};  // one non-NOP byte of padding
      EXPECT_FALSE(CallDetectHotpatchPrologueForTest(buffer + 5));
  }

  }  // namespace
  }  // namespace mhook::test
  ```
- **Create** `mhook/tests/integration/mhook_hotpatch_integration_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.h>

  namespace mhook::test {
  namespace {

  TEST(MhookHotpatchIntegration, FastPathHooksRealHotpatchableExport) {
      PVOID target = /* the real hotpatchable system export identified and
                         justified in task 01 */;
      ASSERT_TRUE(Mhook_SetHook(&target, /* a trivial hook function
                                              observably changing behavior */));
      // ... call through target, assert hook behavior observed ...
      ASSERT_TRUE(Mhook_Unhook(&target));
      // ... call through target again, assert original behavior restored ...
  }

  }  // namespace
  }  // namespace mhook::test
  ```
- **Modify** `mhook/tests/mhook_test_hooks.h` / `mhook/src/mhook.cpp`: add
  `CallDetectHotpatchPrologueForTest`, compiled only under
  `MHOOK_BUILD_TESTS`, mirroring `CallSuspendOtherThreadsForTest`'s existing
  pattern exactly.
- **Modify** `mhook/tests/CMakeLists.txt`: add both new test files.

## Functions and Classes

N/A - this task adds test code (plus one test-only forwarding function in
`mhook.cpp`, gated the same way the existing test hooks already are).

## Tests

- `HotpatchDetection.MatchesCanonicalPattern` / `RejectsWrongEntryBytes` /
  `RejectsIncompletePadding` - synthetic byte-sequence unit tests proving
  `DetectHotpatchPrologue`'s exact matching rule.
- `MhookHotpatchIntegration.FastPathHooksRealHotpatchableExport` - a real,
  in-process hook via the fast path against a genuinely hotpatchable system
  export, following the same three-assertion pattern (installs, hooked
  behavior observed, original behavior restored after unhook) milestone
  0005 story 05.0 established.

## Success criteria

- [ ] All three synthetic unit tests pass with no real memory access beyond
      the local test buffer (no `VirtualQuery` call reached in the unit
      test - `CallDetectHotpatchPrologueForTest` either skips the bounds
      check for a stack buffer or the test documents how that's handled).
- [ ] The integration test's fast-path hook installs, observably changes
      behavior while active, and is fully restored after `Mhook_Unhook` -
      byte-for-byte the same three-step proof milestone 0005's integration
      test already established for the full-disassembly path.
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`, picked up
      automatically by the existing CI workflow and `ctest` registration -
      no new CI work needed.
- [ ] Milestone `0012-hook-placement-safety-and-performance/status.md`'s
      `## Current status` table row for Story 01.0 is updated to
      `✅ Complete` once this gate passes.
