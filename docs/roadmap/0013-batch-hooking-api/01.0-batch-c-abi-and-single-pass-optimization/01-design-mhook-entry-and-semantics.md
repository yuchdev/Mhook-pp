# 01 - Design MHOOK_ENTRY, Mhook_SetHooks, and the all-or-nothing contract

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Design - as declarations added to `include/mhook/mhook.h`, with
implementation deferred to tasks 02/03 - `MHOOK_ENTRY`'s shape and
`Mhook_SetHooks`/`Mhook_UnhookAll`'s signatures, restating and applying the
all-or-nothing design decision already recorded in
[../plan.md](../plan.md).

## Files

- **Modify** `mhook/include/mhook/mhook.h`:
  ```c
  //=========================================================================
  /// @brief One hook request for Mhook_SetHooks: pairs a system-function
  /// slot with its hook function, mirroring Mhook_SetHook's existing
  /// per-pair contract exactly.
  typedef struct _MHOOK_ENTRY {
      /// Pointer to pointer to the hooked (system) function. On success,
      /// rewritten to point at the trampoline, exactly as
      /// Mhook_SetHook's ppSystemFunction is.
      PVOID *ppSystemFunction;
      /// Pointer to hook function, which will be executed instead.
      PVOID pHookFunction;
  } MHOOK_ENTRY, *PMHOOK_ENTRY;

  //=========================================================================
  /// @brief Installs count hooks under exactly one suspend-all/resume-all
  /// thread pass, instead of count separate passes (what count calls to
  /// Mhook_SetHook would cost).
  ///
  /// All-or-nothing: on success (TRUE), every entry in pEntries is hooked,
  /// exactly as if Mhook_SetHook had been called on each in order. On
  /// failure (FALSE), zero entries from this call remain hooked - any
  /// entry already installed earlier in this same call is unwound before
  /// returning. There is no partial-success outcome and no per-entry
  /// result - see docs/roadmap/0013-batch-hooking-api/plan.md's "Design
  /// decision - partial-failure semantics" for the rationale. A caller
  /// wanting independent per-entry outcomes should call Mhook_SetHook
  /// count times instead - this function does not replace that option.
  ///
  /// @param pEntries: array of count MHOOK_ENTRY pairs.
  /// @param count: number of entries in pEntries. 0 is a no-op returning
  ///        TRUE with no suspend/resume pass performed at all.
  /// @return TRUE if every entry installed successfully, FALSE otherwise
  ///         (with zero entries from this call left active).
  BOOL Mhook_SetHooks(MHOOK_ENTRY *pEntries, SIZE_T count);

  //=========================================================================
  /// @brief Unhooks every currently active hook in the process, regardless
  /// of whether each was installed via Mhook_SetHook or Mhook_SetHooks.
  /// Not scoped to a particular Mhook_SetHooks call - there is no "batch
  /// handle" concept. A caller wanting to remove only the hooks from one
  /// specific Mhook_SetHooks call should Mhook_Unhook each slot
  /// individually instead.
  /// @return TRUE if every active hook was removed successfully; FALSE if
  ///         at least one failed to unhook (task 03 decides and documents
  ///         whether a single failure here still attempts to unhook the
  ///         rest, or stops at the first failure - see task 03).
  BOOL Mhook_UnhookAll(VOID);
  ```

## Functions and Classes

- `MHOOK_ENTRY` / `PMHOOK_ENTRY` - plain data struct, two fields, matching
  `Mhook_SetHook`'s existing per-pair contract.
- `Mhook_SetHooks` - declared here, implemented in task 02.
- `Mhook_UnhookAll` - declared here, implemented in task 03.

## Constraints

- No implementation logic lands in this task - declarations only.
- `MHOOK_ENTRY` gains no field beyond `ppSystemFunction`/`pHookFunction` -
  any temptation to add a per-entry result/status field here is explicitly
  rejected, since that would be the best-effort design this milestone
  deliberately did not choose.
- `count == 0` is documented as a valid no-op (`TRUE`, no suspend/resume
  pass) rather than an error - task 02 must implement this exact edge
  case.
- `/W4 /WX` clean.

## Success criteria

- [ ] `mhook/include/mhook/mhook.h` declares `MHOOK_ENTRY`/`PMHOOK_ENTRY`,
      `Mhook_SetHooks`, and `Mhook_UnhookAll` exactly as above (or a
      documented equivalent if task 02/03's implementation reveals a
      necessary adjustment, in which case this task's file is updated to
      match before those tasks close).
- [ ] The header compiles standalone under `/W4 /WX` with the declarations
      alone.
- [ ] The all-or-nothing contract is stated in `Mhook_SetHooks`'s own
      Doxygen comment, not only in this task file or `plan.md`, so a
      consumer reading `mhook.h` alone understands the semantics without
      cross-referencing the roadmap.
