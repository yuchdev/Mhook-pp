# 04 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 02.0 with unit tests feeding synthetic byte sequences — jump stubs for `SkipJumps`, instructions needing coverage/early-exit decisions for `DisassembleAndSkip`, and RIP-relative instructions needing fixup for `FixupIPRelativeAddressing` — asserting the computed boundaries/fixups match hand-verified expected values.

## Files

- **Create** `mhook/tests/hook_placement_tests.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include "mhook_internal.hpp"

  TEST(SkipJumpsTests, FollowsE9Rel32ToFinalTarget) {
      // Synthetic byte buffer: E9 <rel32 pointing at a second buffer with real code>.
      // Assert SkipJumps resolves to the second buffer's address.
  }

  TEST(SkipJumpsTests, FollowsHotPatchPadThenFrameCollapse) {
      // 8B FF 55 8B EC 5D — assert SkipJumps skips past the pad.
  }

  TEST(DisassembleAndSkipTests, CoversAtLeastFiveBytesForSimpleInstructions) {
      // A sequence of short instructions totalling >= 5 bytes with no branch/call/ret.
      // Assert the returned covered-byte count >= 5 and PatchData.ripCount == 0.
  }

  TEST(DisassembleAndSkipTests, StopsEarlyOnRetBeforeFiveBytes) {
      // e.g. a 1-byte RET as the first instruction. Assert std::nullopt (hook must fail).
  }

  TEST(DisassembleAndSkipTests, RecordsRipRelativeMovAndRespectsMaxRipsLimit) {
      // A sequence with kMaxRips (4) supported RIP-relative mov/lea instructions, then a 5th.
      // Assert the first 4 are recorded and the 5th triggers std::nullopt.
  }

  TEST(FixupIPRelativeAddressingTests, RewritesDisplacementUsingTrampolineOffsetFormula) {
      // Hand-computed: originalDisplacement=0x100, trampolineToTargetOffset=0x40
      // => newDisplacement == 0x100 - 0x40 == 0xC0. Assert the 4 bytes written match.
  }

  TEST(FixupIPRelativeAddressingTests, IsNoOpOnX86Build) {
  #if !defined(_M_X64)
      // Assert trampolineCode bytes are unchanged after the call.
  #else
      GTEST_SKIP();
  #endif
  }
  ```
- **Modify** `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt`: add the new test file to `mhook_tests`.

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `SkipJumpsTests.FollowsE9Rel32ToFinalTarget`, `SkipJumpsTests.FollowsHotPatchPadThenFrameCollapse` — plus one case per remaining documented jump-stub pattern (`FF 25` absolute on x86, `FF 25` RIP-relative with/without REX on x64, `EB rel8`).
- `DisassembleAndSkipTests.CoversAtLeastFiveBytesForSimpleInstructions`, `DisassembleAndSkipTests.StopsEarlyOnRetBeforeFiveBytes` — plus one case per early-exit category (`BRANCH`, `BRANCHCC`, `CALL`, `CALLCC`).
- `DisassembleAndSkipTests.RecordsRipRelativeMovAndRespectsMaxRipsLimit` — the required RIP-relative-limit boundary case (exactly `kMaxRips` recorded, the next one fails).
- `FixupIPRelativeAddressingTests.RewritesDisplacementUsingTrampolineOffsetFormula` — hand-verified formula check.
- `FixupIPRelativeAddressingTests.IsNoOpOnX86Build` — platform-conditional no-op check.

## Success criteria

- [ ] All listed `TEST`s pass on both x86 and x64 build configurations (platform-conditional tests skip appropriately, per `GTEST_SKIP()` usage shown above).
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`.
- [ ] No test in this file requires real OS thread suspension or real memory allocation — all inputs are synthetic byte buffers constructed in-test.
- [ ] Story 02.0's row in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
