# 02 - Fix the known macro and doc defects

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Fix `mhook.h`'s two known defects. First, investigate every use of the `_M_IX86_X64` macro across the codebase; since both the `_M_IX86` and `_M_X64` preprocessor branches currently `#define _M_IX86_X64` with the identical name, the macro cannot distinguish architectures today — decide, based on what the investigation finds, whether to (a) make it correctly expand to something architecture-distinguishing (e.g. `_M_IX86_X64_X86`/`_M_IX86_X64_X64`, or simply rely on testing `_M_IX86`/`_M_X64` directly wherever the distinction is needed and remove the broken macro) or (b) remove the macro entirely if nothing in the codebase actually consumes the distinction. Second, fix the Doxygen typo on `Mhook_SetHook`'s `@return` line: "TRUE if succef, favle otherwise" becomes "TRUE on success, FALSE otherwise."

## Files

- **Modify** `mhook/include/mhook/mhook.h`:
  ```c
  // Before:
  #ifdef _M_IX86
  #define _M_IX86_X64
  #elif defined _M_X64
  #define _M_IX86_X64
  #endif

  // After (Option A — if investigation finds a real consumer needing a
  // distinguishing value, not just an "is this either arch" presence check):
  #if defined(_M_IX86)
  #define _M_IX86_X64 1
  #elif defined(_M_X64)
  #define _M_IX86_X64 2
  #endif

  // After (Option B — if investigation finds no consumer actually reads the
  // macro's value, only checks whether it's defined at all, or finds no
  // consumer at all):
  // [macro removed; any prior #ifdef _M_IX86_X64 guard across the codebase
  // is replaced with #if defined(_M_IX86) || defined(_M_X64)]
  ```
  ```c
  // Before:
  /// @return TRUE if succef, favle otherwise.
  // After:
  /// @return TRUE on success, FALSE otherwise.
  BOOL Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction);
  ```
- **Modify** any other file found during the investigation to actually consume `_M_IX86_X64` (e.g. if `mhook.cpp`'s rewritten internals from milestone 0005 test `#ifdef _M_IX86_X64` anywhere) — update it to match whichever fix option is chosen.

## Functions and Classes

N/A - this task changes a preprocessor macro definition and a comment string; no function signature or runtime logic changes.

## Constraints

- The investigation (grep for `_M_IX86_X64` across `disasm/`, `disasm-pp/`, `mhook/`, `mhook-test-app/`, and the roadmap docs themselves) must run before deciding between Option A (fix to distinguish) and Option B (remove as dead code) — do not guess which option applies without checking actual usage first.
- If Option B (removal) is chosen, every `#ifdef _M_IX86_X64`/`#if defined(_M_IX86_X64)` guard anywhere in the codebase must be replaced with the equivalent `defined(_M_IX86) || defined(_M_X64)` check, so no code silently stops compiling for either architecture.
- The Doxygen fix touches only the comment text — no surrounding code line is reformatted as a drive-by change.
- `/W4 /WX` clean on both `_M_IX86` (x86) and `_M_X64` (x64) build configurations.

## Tests

- A compile-time regression check (task 03) confirms `_M_IX86_X64` (if kept) now expands to a value that actually differs between an x86 and an x64 translation unit, or (if removed) that no reference to it remains anywhere in the codebase.
- A doc-lint check (task 03) confirms the string "succef" / "favle" no longer appears anywhere in `mhook.h`.

## Success criteria

- [ ] The investigation's outcome (Option A or Option B) is recorded in this task's implementation notes, with the grep evidence that justified the choice.
- [ ] Whichever option was chosen is applied consistently — no leftover guard using the old no-op-macro assumption remains anywhere in the codebase.
- [ ] `mhook.h`'s `Mhook_SetHook` Doxygen comment reads "TRUE on success, FALSE otherwise" with no remaining occurrence of "succef" or "favle".
- [ ] `mhook` target builds clean under `/W4 /WX` on both x86 and x64 configurations, verified by the regression tests landed in task 03.
