# 03 - Implement Mhook_UnhookAll

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement `Mhook_UnhookAll`, walking `g_pHooks` and removing every
currently active hook via the `MhookUninstallOneEntryLocked` primitive
task 02 extracted, under one suspend/resume pass covering all of them -
mirroring `Mhook_SetHooks`'s single-pass shape for the removal direction.

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  BOOL Mhook_UnhookAll(VOID) {
      mhook::IWin32Api& api = mhook::defaultWin32Api();

      EnterCriticalSection(&g_cs);
      // Snapshot the current hook list's target addresses before
      // suspending - MhookUninstallOneEntryLocked mutates g_pHooks as it
      // removes each one, so iterating g_pHooks directly while also
      // unhooking from it would invalidate the cursor.
      std::vector<PBYTE> targets;  // or a fixed-size stack buffer + heap
                                     // fallback, consistent with this
                                     // codebase's existing allocation style
      for (MHOOKS_TRAMPOLINE* p = g_pHooks; p; p = p->pNextTrampoline) {
          targets.push_back(p->pSystemFunction);
      }
      LeaveCriticalSection(&g_cs);

      if (targets.empty()) {
          return TRUE;  // nothing to do, no suspend/resume pass
      }

      if (!SuspendOtherThreads(api, /* a range covering every snapshotted
                                        target's patched bytes, per the same
                                        judgment call task 02 settled for
                                        Mhook_SetHooks */)) {
          return FALSE;
      }

      EnterCriticalSection(&g_cs);
      BOOL allOk = TRUE;
      for (PBYTE target : targets) {
          if (!MhookUninstallOneEntryLocked(api, target)) {
              allOk = FALSE;  // continues attempting the rest - see Constraints
          }
      }
      LeaveCriticalSection(&g_cs);
      ResumeOtherThreads(api);
      return allOk;
  }
  ```

## Functions and Classes

- `Mhook_UnhookAll` - new: snapshots every active hook's target address
  under `g_cs`, then suspends once, unhooks every snapshotted target
  (continuing past an individual failure rather than stopping early - see
  Constraints), resumes once.

## Constraints

- **Design decision - partial-failure behavior for `Mhook_UnhookAll`:**
  unlike `Mhook_SetHooks`'s all-or-nothing install semantics,
  `Mhook_UnhookAll` attempts every target even if one fails to unhook, and
  returns `FALSE` if *any* failed (with every other target still correctly
  unhooked). This is deliberately different from `Mhook_SetHooks`'s
  all-or-nothing contract: unhooking is a cleanup/teardown operation (often
  called during process shutdown) where leaving as few hooks active as
  possible is strictly better than stopping early and leaving the rest
  installed - there is no analogous "roll back to the starting state"
  concept for a teardown call the way there is for an install call.
- The target-address snapshot is taken before suspension (a short,
  separate `g_cs` critical section) specifically so that iterating and
  mutating `g_pHooks` never happen in the same pass.
- If `g_pHooks` is empty when called, `Mhook_UnhookAll` returns `TRUE`
  immediately with no suspend/resume pass - matching `Mhook_SetHooks(pEntries,
  0)`'s same "nothing to do" shape.
- `/W4 /WX` clean.

## Tests

Covered by this story's final task (04 - Tests).

## Success criteria

- [ ] After installing N hooks (via any mix of `Mhook_SetHook` and
      `Mhook_SetHooks`), `Mhook_UnhookAll` removes all N and returns `TRUE`.
- [ ] `Mhook_UnhookAll` calls `SuspendOtherThreads`/`ResumeOtherThreads`
      exactly once for the whole call, regardless of how many hooks are
      active.
- [ ] Calling `Mhook_UnhookAll` with zero active hooks returns `TRUE` and
      triggers no suspend/resume pass.
- [ ] `mhook` target builds clean under `/W4 /WX`.
