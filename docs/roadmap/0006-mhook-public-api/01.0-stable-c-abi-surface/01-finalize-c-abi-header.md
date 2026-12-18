# 01 - Finalize the C ABI header

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Review `include/mhook/mhook.h` end to end against milestone 0005's rewritten internals, confirming `Mhook_SetHook`/`Mhook_Unhook`'s declared signatures still match their implementations in `mhook.cpp` exactly, and that the header otherwise needs no change beyond what task 02 will fix. This is a verification/finalization pass, establishing the known-good baseline the defect fixes in task 02 are applied against.

## Files

- **Modify** `mhook/include/mhook/mhook.h`: no signature change. Confirm/update only:
  - `#include <Windows.h>` and any other include lines, if milestone 0005's internal header split (if any, from story 01.0's `mhook_internal.hpp`) changed what `mhook.h` itself needs to include.
  - That the Doxygen comments above both functions otherwise accurately describe the current (rewritten-internals, unchanged-signature) behavior.
  ```c
  #include <Windows.h>

  #ifdef _M_IX86
  #define _M_IX86_X64
  #elif defined _M_X64
  #define _M_IX86_X64
  #endif

  //=========================================================================
  /// @brief Set function hook.
  /// ...
  BOOL Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction);

  //=========================================================================
  /// @brief Remove function hook.
  /// ...
  BOOL Mhook_Unhook(PVOID *ppHookedFunction);
  ```
  (Shown as-is, pre-fix — task 02 applies the two defect fixes on top of this confirmed baseline.)
- **Modify** `mhook/src/mhook.cpp`: confirm `Mhook_SetHook`/`Mhook_Unhook`'s definitions match the header's declarations exactly, calling into milestone 0005's rewritten internals (`detail::SkipJumps`, `detail::DisassembleAndSkip`, `detail::TrampolineAlloc`, `detail::SuspendOtherThreads`, etc.) in the same step sequence `ARCHITECTURE.md` §4/§7 document.

## Functions and Classes

- N/A - no new function or class; this task verifies `Mhook_SetHook` and `Mhook_Unhook`'s existing declarations/definitions agree, and that they correctly call into the rewritten internals from milestone 0005's four stories.

## Constraints

- Zero signature change to either function in this task — defect fixes are task 02's job, done on top of this confirmed baseline.
- `Mhook_SetHook`'s body must call, in order: `SkipJumps` (both target and hook), `DisassembleAndSkip`, `SuspendOtherThreads`, `TrampolineAlloc`, the `VirtualProtect`/build-trampoline/patch-target sequence, `FlushInstructionCache`, publish, `ResumeOtherThreads` — matching `ARCHITECTURE.md` §4's 11-step sequence with milestone 0005's rewritten function names substituted in.
- `Mhook_Unhook`'s body must call, in order: `TrampolineGet`, `SuspendOtherThreads`, restore `codeUntouched`, `FlushInstructionCache`, `TrampolineFree(..., /*wasUsed=*/true)`, `ResumeOtherThreads` — matching `ARCHITECTURE.md` §7's 6-step sequence.
- `/W4 /WX` clean.

## Success criteria

- [ ] `Mhook_SetHook`/`Mhook_Unhook`'s declarations in `mhook.h` and definitions in `mhook.cpp` match exactly (parameter types, order, return type).
- [ ] Both functions' bodies call milestone 0005's rewritten internal functions in the documented step order, verified by code inspection against `ARCHITECTURE.md` §4 and §7.
- [ ] `mhook` target builds clean under `/W4 /WX`.
