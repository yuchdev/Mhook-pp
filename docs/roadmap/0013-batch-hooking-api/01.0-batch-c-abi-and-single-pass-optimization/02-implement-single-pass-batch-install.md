# 02 - Implement the single-pass suspend/resume batch install

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Refactor `Mhook_SetHook`'s existing body to extract a shared, internal
per-entry installation primitive (everything from `SkipJumps` through
writing the trampoline pointer back, *excluding* the
`SuspendOtherThreads`/`ResumeOtherThreads` calls that wrap it), then
implement `Mhook_SetHooks` as: one `SuspendOtherThreads` call, a loop
calling that primitive once per entry, and one `ResumeOtherThreads` call -
with an all-or-nothing unwind if any entry fails partway through the loop.

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  //=========================================================================
  // Internal function:
  //
  // Installs one hook (SkipJumps -> hotpatch-fast-path-or-DisassembleAndSkip
  // -> double-hook check -> trampoline allocation -> patch byte write ->
  // ppSystemFunction rewrite), identical to Mhook_SetHook's existing body
  // minus the SuspendOtherThreads/ResumeOtherThreads calls that used to
  // wrap it directly. Caller must already hold g_cs and must already have
  // called SuspendOtherThreads covering pSystemFunction's patch range
  // before calling this.
  //=========================================================================
  static BOOL MhookInstallOneEntryLocked(mhook::IWin32Api& api, PVOID *ppSystemFunction, PVOID pHookFunction) {
      // ... exactly Mhook_SetHook's existing per-entry logic, including
      //     story 01.0/02.0 of milestone 0012 if already landed (hotpatch
      //     fast path, double-hook check) - unchanged in substance, only
      //     relocated out of Mhook_SetHook and into this shared primitive ...
  }

  BOOL Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction) {
      // ... existing parameter validation, api instance ...
      if (!SuspendOtherThreads(api, /* pSystemFunction, cbBytes - determined
                                        as today, before the patch write */)) {
          return FALSE;
      }
      EnterCriticalSection(&g_cs);
      BOOL result = MhookInstallOneEntryLocked(api, ppSystemFunction, pHookFunction);
      LeaveCriticalSection(&g_cs);
      ResumeOtherThreads(api);
      return result;
  }

  BOOL Mhook_SetHooks(MHOOK_ENTRY *pEntries, SIZE_T count) {
      if (count == 0) {
          return TRUE;  // documented no-op, no suspend/resume pass at all
      }
      if (!pEntries) {
          return FALSE;
      }

      mhook::IWin32Api& api = mhook::defaultWin32Api();
      if (!SuspendOtherThreads(api, /* a range covering every entry's patch
                                        bytes - task notes whether this is a
                                        single widened range or whether
                                        SuspendOtherThreads is extended to
                                        accept multiple ranges; either is a
                                        legitimate implementation choice,
                                        documented here once decided */)) {
          return FALSE;
      }

      EnterCriticalSection(&g_cs);
      SIZE_T installedCount = 0;
      BOOL allOk = TRUE;
      for (SIZE_T i = 0; i < count; i++) {
          if (!MhookInstallOneEntryLocked(api, pEntries[i].ppSystemFunction, pEntries[i].pHookFunction)) {
              allOk = FALSE;
              break;
          }
          installedCount++;
      }

      if (!allOk) {
          // all-or-nothing unwind: unhook everything installed so far in
          // this call, while still holding g_cs and the single suspend pass.
          for (SIZE_T i = 0; i < installedCount; i++) {
              MhookUninstallOneEntryLocked(api, pEntries[i].ppSystemFunction);
          }
      }
      LeaveCriticalSection(&g_cs);
      ResumeOtherThreads(api);
      return allOk;
  }
  ```
  (`MhookUninstallOneEntryLocked` is `Mhook_Unhook`'s existing per-entry
  logic, similarly extracted, reused by both the unwind path here and by
  task 03's `Mhook_UnhookAll`.)

## Functions and Classes

- `MhookInstallOneEntryLocked` - the extracted, shared per-entry install
  primitive; identical in substance to `Mhook_SetHook`'s pre-refactor body.
- `MhookUninstallOneEntryLocked` - the extracted, shared per-entry uninstall
  primitive; identical in substance to `Mhook_Unhook`'s pre-refactor body.
- `Mhook_SetHook` - refactored to: suspend, lock, call the shared install
  primitive once, unlock, resume - behaviorally unchanged.
- `Mhook_SetHooks` - new: suspend once, lock, loop the shared install
  primitive per entry with all-or-nothing unwind on failure, unlock, resume
  once.

## Constraints

- `Mhook_SetHook`'s refactored body must be behaviorally identical to its
  pre-refactor form for every existing test case (milestone 0005's
  mock/integration tests, milestone 0006's wrapper integration test,
  milestone 0012's new tests if already landed) - this task's own gate is
  that zero existing tests change their expected outcome.
- `SuspendOtherThreads`'s existing signature takes a single
  `(pbCode, cbBytes)` range; `Mhook_SetHooks` covering `count` entries'
  *distinct* addresses either widens `SuspendOtherThreads`'s collision
  check to accept multiple ranges, or (the simpler option, preferred unless
  it proves insufficient) suspends every other thread unconditionally for
  the duration of the whole batch install without narrowing the
  collision-check range at all - documented and justified, whichever is
  chosen, since this is an implementation judgment call the task must
  settle, not leave ambiguous.
- The unwind loop (`MhookUninstallOneEntryLocked` over `[0,
  installedCount)`) runs while `g_cs` is still held and before
  `ResumeOtherThreads` is called - the single suspend pass covers the
  unwind too, not just the forward install.
- `/W4 /WX` clean.

## Tests

Covered by this story's final task (04 - Tests).

## Success criteria

- [ ] `Mhook_SetHooks` calls `SuspendOtherThreads` exactly once and
      `ResumeOtherThreads` exactly once per call, for any `count >= 1` -
      verified via the `IWin32Api` mock seam's call-count tracking.
- [ ] A deliberately-failing entry partway through a batch (e.g. entry 3 of
      5 targets an already-hooked function) results in zero of the 5
      entries remaining hooked, and `Mhook_SetHooks` returns `FALSE`.
- [ ] `Mhook_SetHook`'s existing behavior (single-hook install, its own
      suspend/resume pass) is unchanged - every pre-existing test for it
      continues to pass without modification.
- [ ] `Mhook_SetHooks(pEntries, 0)` returns `TRUE` and triggers no
      suspend/resume pass at all.
- [ ] `mhook` target builds clean under `/W4 /WX`.
