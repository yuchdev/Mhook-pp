# 02 - Implement Mhook_GetStats by walking g_pHooks/g_pFreeList

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement task 01's declared `Mhook_GetStats`: take `g_cs`, walk `g_pHooks`
and `g_pFreeList` to count their lengths, derive the block-allocation and
byte-in-use totals, copy the result into `*pStats`, release `g_cs`, return.

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  //=========================================================================
  // Snapshot mhook's internal bookkeeping. Read-only; takes g_cs for the
  // duration of the walk so the snapshot is internally consistent.
  //=========================================================================
  VOID Mhook_GetStats(PMHOOKS_STATS pStats) {
      if (!pStats) {
          // Caller contract violation, not a runtime failure mode (there is
          // nothing to report back through a VOID-returning function) -
          // documented in mhook.h; a debug build may additionally assert.
          ODPRINTF((L"mhooks: Mhook_GetStats: called with pStats == NULL"));
          return;
      }

      EnterCriticalSection(&g_cs);

      SIZE_T activeCount = 0;
      for (MHOOKS_TRAMPOLINE* p = g_pHooks; p; p = p->pNextTrampoline) {
          activeCount++;
      }

      SIZE_T freeCount = 0;
      SIZE_T blockCount = 0;
      for (MHOOKS_TRAMPOLINE* p = g_pFreeList; p; p = p->pNextTrampoline) {
          freeCount++;
      }
      // Each 4 KB block yields a fixed number of trampoline slots (see
      // BlockAlloc); total blocks allocated = (active + free) slots, rounded
      // up to whole blocks via the same trampolineCount BlockAlloc used.
      blockCount = (activeCount + freeCount + (kTrampolinesPerBlock - 1)) / kTrampolinesPerBlock;

      pStats->ActiveHookCount = activeCount;
      pStats->FreeListCount = freeCount;
      pStats->TrampolineBlocksAllocated = blockCount;
      pStats->TrampolineBytesInUse = activeCount * sizeof(MHOOKS_TRAMPOLINE);

      LeaveCriticalSection(&g_cs);
  }
  ```
  (`kTrampolinesPerBlock` is whatever named constant `BlockAlloc` already
  uses internally for "trampolines per 4 KB block" — if `BlockAlloc` does not
  currently expose that count as a named constant, this task adds one rather
  than recomputing `4096 / sizeof(MHOOKS_TRAMPOLINE)` redundantly in two
  places.)
- **Modify** `mhook/include/mhook/mhook.h`: no further change beyond task
  01's declaration (confirm it still matches after this task's
  implementation).

## Functions and Classes

- `Mhook_GetStats` - implemented: locks `g_cs`, counts `g_pHooks` and
  `g_pFreeList` list lengths, derives block/byte totals, copies into
  `*pStats`, unlocks.

## Constraints

- The entire list walk and struct fill happens between one
  `EnterCriticalSection(&g_cs)`/`LeaveCriticalSection(&g_cs)` pair — no
  partial read is visible outside the lock.
- No existing global (`g_pHooks`, `g_pFreeList`, `g_nHooksInUse`, or any
  other) is modified by this function — it is strictly read-only.
- `Mhook_GetStats` must not be callable in a way that deadlocks against
  `Mhook_SetHook`/`Mhook_Unhook` — since `g_cs` is a `CRITICAL_SECTION` (not
  reentrant-safe across different semantics), this function must never be
  called from inside a trace call site (`ODPRINTF`) that itself fires while
  `g_cs` is already held by the calling thread; verified by inspection, since
  no existing `ODPRINTF` call site calls `Mhook_GetStats`.
- `/W4 /WX` clean.

## Tests

Covered by this story's final task (04 - Tests), which exercises
`Mhook_GetStats` end to end against real `Mhook_SetHook`/`Mhook_Unhook`
calls rather than unit-testing this function in isolation (there is no
internal branch complex enough to warrant a separate mock test — the only
interesting behavior is "the counts match reality," which the integration
test in task 04 verifies directly).

## Success criteria

- [ ] `Mhook_GetStats` reports `ActiveHookCount == 0`, `FreeListCount == 0`,
      `TrampolineBlocksAllocated == 0`, `TrampolineBytesInUse == 0` when
      called before any `Mhook_SetHook` call has ever been made in the
      process.
- [ ] After `N` successful `Mhook_SetHook` calls with no `Mhook_Unhook`,
      `ActiveHookCount == N` and `TrampolineBytesInUse == N * sizeof(MHOOKS_TRAMPOLINE)`.
- [ ] After one `Mhook_Unhook`, `ActiveHookCount` decreases by exactly one
      and `FreeListCount` increases by exactly one; `TrampolineBlocksAllocated`
      does not decrease (trampolines are never freed back to the OS).
- [ ] `mhook` target builds clean under `/W4 /WX` with the new
      implementation.
