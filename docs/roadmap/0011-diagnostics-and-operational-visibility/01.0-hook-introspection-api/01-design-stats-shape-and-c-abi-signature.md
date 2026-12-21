# 01 - Design the stats shape and C ABI signature

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Design — as a declaration added to `include/mhook/mhook.h`, with the
implementation deferred to task 02 — the `MHOOKS_STATS` struct and the
`Mhook_GetStats` signature, settling the exact fields before task 02 fills
in the body.

## Files

- **Modify** `mhook/include/mhook/mhook.h` (declaration only in this task):
  ```c
  //=========================================================================
  /// @brief Point-in-time snapshot of mhook's internal bookkeeping.
  /// All fields are read under mhook's internal critical section, so a
  /// snapshot is always internally consistent, but may be stale the instant
  /// it is returned if another thread calls Mhook_SetHook/Mhook_Unhook
  /// concurrently.
  typedef struct _MHOOKS_STATS {
      /// Number of hooks currently installed and active (g_pHooks length).
      SIZE_T ActiveHookCount;
      /// Number of 4 KB trampoline blocks allocated from the OS so far
      /// (BlockAlloc call count still holding memory); never decreases,
      /// since trampoline blocks are never freed (see ARCHITECTURE.md
      /// section 5 - unhooked trampolines are intentionally leaked).
      SIZE_T TrampolineBlocksAllocated;
      /// Number of unused trampoline slots currently on the free list
      /// (g_pFreeList length).
      SIZE_T FreeListCount;
      /// Total bytes of trampoline code currently in use across all active
      /// hooks (ActiveHookCount * sizeof(MHOOKS_TRAMPOLINE), exposed as a
      /// separate field rather than requiring the caller to know the
      /// trampoline struct's internal size).
      SIZE_T TrampolineBytesInUse;
  } MHOOKS_STATS, *PMHOOKS_STATS;

  //=========================================================================
  /// @brief Snapshot mhook's current internal bookkeeping.
  /// Read-only; never fails; never changes hooking behavior.
  /// @param pStats: pointer to a caller-owned MHOOKS_STATS to fill in. Must
  ///        not be NULL (task 02 decides and documents the exact behavior
  ///        on a NULL pointer).
  VOID Mhook_GetStats(PMHOOKS_STATS pStats);
  ```

## Functions and Classes

- `MHOOKS_STATS` / `PMHOOKS_STATS` - plain data struct and its pointer
  typedef, following the existing header's `_Name` / `Name, *PName` naming
  convention (mirrors how Win32 structs like `MEMORY_BASIC_INFORMATION` are
  named, which this codebase already follows via `<Windows.h>`).
- `Mhook_GetStats(PMHOOKS_STATS pStats)` - the new C ABI entry point;
  declared here, implemented in task 02.

## Constraints

- No implementation logic lands in this task — declaration only, so task
  02's implementation diff is reviewable against an already-agreed shape.
- Every field is a `SIZE_T` (no signed counters, no `BOOL` flags) — counts
  can never be negative, and `SIZE_T` matches the width `mhook.cpp` already
  uses for byte counts (`cbOverwrittenCode`, etc.).
- `TrampolineBlocksAllocated` is documented as monotonically non-decreasing
  for the lifetime of the process, consistent with the existing
  "trampolines are never freed" design documented in
  [ARCHITECTURE.md](/ARCHITECTURE.md) section 5 and `CLAUDE.md` — this task
  does not change that design, only documents it accurately in the new
  struct's field comment.
- `/W4 /WX` clean (the header must compile standalone).

## Success criteria

- [ ] `mhook/include/mhook/mhook.h` declares `MHOOKS_STATS`/`PMHOOKS_STATS`
      and `Mhook_GetStats` exactly as above, or a documented equivalent if
      task 02's implementation reveals a necessary field adjustment (in
      which case this task's file is updated to match before task 02
      closes).
- [ ] The header compiles standalone under `/W4 /WX` with the declaration
      alone (no body yet).
- [ ] Every field's doc comment states whether it can decrease over the
      process lifetime (only `ActiveHookCount` and `FreeListCount` can;
      `TrampolineBlocksAllocated` and `TrampolineBytesInUse`'s
      "blocks" component cannot, per the never-freed design).
