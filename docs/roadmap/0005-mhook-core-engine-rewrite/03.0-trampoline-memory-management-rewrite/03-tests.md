# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 03.0 with mock tests — using a fake `VirtualAlloc`/`VirtualQuery` via the milestone-0003 `IWin32Api` seam — exercising `BlockAlloc`'s spiral probing deterministically, plus a regression test specifically targeting the free-list-overwrite fix from task 02.

## Files

- **Create** `mhook/tests/trampoline_alloc_tests.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include "mhook_internal.hpp"
  #include "fake_win32_api.hpp"  // milestone 0003's FakeWin32Api

  TEST(BlockAllocTests, ProbesInDocumentedSpiralOrderAndStopsAtFirstFreeRegion) {
      FakeWin32Api fake;
      fake.MarkRegionBusy(/* block at offset 0 (the rounded-down target) */);
      fake.MarkRegionBusy(/* block at offset -1 */);
      fake.MarkRegionFree(/* block at offset +1 */);  // first free region the spiral should reach
      auto result = mhook::detail::BlockAlloc(fake, /* target */, /* blockSize */);
      ASSERT_TRUE(result.has_value());
      EXPECT_EQ(fake.CallLog().back().address, /* expected +1 block address */);
  }

  TEST(TrampolineAllocTests, FreeListSurvivesBlockAllocFailure) {
      // Regression test for ARCHITECTURE.md §9's free-list-overwrite bug.
      FakeWin32Api fake;
      mhook::detail::Trampoline preexisting;
      mhook::detail::Link(mhook::detail::g_pFreeList, &preexisting);  // seed a pre-existing entry
      fake.FailAllVirtualAllocCalls();                                 // force BlockAlloc to fail

      auto result = mhook::detail::TrampolineAlloc(fake, /* target far from preexisting */, 0, 0);

      EXPECT_FALSE(result.has_value());
      EXPECT_TRUE(mhook::detail::IsLinked(mhook::detail::g_pFreeList, &preexisting))
          << "pre-existing free-list entry must survive a BlockAlloc failure";
  }

  TEST(TrampolineFreeTests, UsedTrampolineIsLeakedNotRecycled) {
      mhook::detail::Trampoline t;
      mhook::detail::Link(mhook::detail::g_pHooks, &t);
      mhook::detail::TrampolineFree(&t, /*wasUsed=*/true);
      EXPECT_FALSE(mhook::detail::IsLinked(mhook::detail::g_pHooks, &t));
      EXPECT_FALSE(mhook::detail::IsLinked(mhook::detail::g_pFreeList, &t));
  }

  TEST(TrampolineFreeTests, NeverUsedTrampolineReturnsToFreeList) {
      mhook::detail::Trampoline t;
      mhook::detail::Link(mhook::detail::g_pHooks, &t);
      mhook::detail::TrampolineFree(&t, /*wasUsed=*/false);
      EXPECT_TRUE(mhook::detail::IsLinked(mhook::detail::g_pFreeList, &t));
  }
  ```
- **Modify** `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt`: add the new test file to `mhook_tests`.

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `BlockAllocTests.ProbesInDocumentedSpiralOrderAndStopsAtFirstFreeRegion` — proves the −1,+1,−2,+2,… probing order via `FakeWin32Api`'s call log.
- `TrampolineAllocTests.FreeListSurvivesBlockAllocFailure` — the required regression test for the free-list-overwrite fix: seeds `g_pFreeList` with a pre-existing entry, forces `BlockAlloc` to fail via the fake, and asserts the pre-existing entry is still linked afterward.
- `TrampolineFreeTests.UsedTrampolineIsLeakedNotRecycled`, `TrampolineFreeTests.NeverUsedTrampolineReturnsToFreeList` — the two branches of the leaked-trampoline design, both confirmed unchanged.

## Success criteria

- [ ] All listed `TEST`s pass, including `TrampolineAllocTests.FreeListSurvivesBlockAllocFailure`, which must fail against the pre-fix implementation and pass against task 02's fixed implementation (confirmed by the implementing session actually running it against both, or by code inspection if reverting task 02 is impractical).
- [ ] No test in this file performs a real `VirtualAlloc`/`VirtualQuery` call — all go through `FakeWin32Api`.
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`.
- [ ] Story 03.0's row in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
