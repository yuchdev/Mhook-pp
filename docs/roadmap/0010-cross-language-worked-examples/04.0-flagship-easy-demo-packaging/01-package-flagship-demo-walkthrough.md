# 01 - Package the flagship demo walkthrough

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write `examples/targets/c/DEMO.md`, a numbered, zero-context walkthrough
distinct from `examples/targets/c/README.md` (story 01.0's task 03, which
documents the build/run mechanics for someone already navigating this
repo's example tree) — `DEMO.md` is the page a newcomer is handed first,
answering "what does this project even do" in under five minutes, not
just "how do I run this specific example."

## Files

- **Create** `examples/targets/c/DEMO.md`:
  ```markdown
  # See mhook work in 5 minutes

  This hooks a real Windows API call — `MessageBoxA`, the function behind
  every simple "OK/Cancel" dialog box — and rewrites what it displays,
  live, without touching the calling code.

  1. Clone this repo and open a "Developer Command Prompt for VS" (or any
     shell with `cmake` and MSVC on `PATH`).
  2. Run `run_demo.bat` from this directory (or see
     [README.md](README.md) for the manual CMake steps).
  3. You'll see three dialog boxes, one at a time:
     - **"Original text"** - this is `MessageBoxA` running normally.
     - **"Hooked text!"** - `mhook` just rewrote this call's arguments
       before it reached the real `MessageBoxA`.
     - **"Original text"** again - the hook was removed, and the call
       goes back to original behavior.
  4. Read the console output alongside the dialogs - it narrates exactly
     when the hook was installed and removed, and prints a line each time
     the hook callback fires.

  That's the whole trick: `mhook` rewrote the first few bytes of
  `MessageBoxA`'s own code in memory to redirect it to `mhook`'s code,
  then restored the original bytes afterward. No source code of
  `MessageBoxA` was changed - it's the same `user32.dll` Windows ships -
  and no other process was touched.

  Curious how it actually works? See
  [the main README](../../../README.md) and
  [ARCHITECTURE.md](../../../ARCHITECTURE.md) (or
  `docs/architecture/mhook.md`, once milestone 0009 lands).
  ```
- **Create** `examples/targets/c/run_demo.bat`:
  ```bat
  @echo off
  cmake -S ../../.. -B ../../../build
  cmake --build ../../../build --target mhook-example-target-c --config Debug
  "../../../build/examples/targets/c/Debug/mhook-example-target-c.exe"
  ```
  (Illustrative — the implementer should confirm the exact relative paths
  and config-subdirectory naming against whatever the real build produces,
  since multi-config generators place binaries differently than
  single-config ones.)

## Functions and Classes

N/A - documentation and a batch helper script only.

## Constraints

- `DEMO.md` never assumes the reader has read any other document in this
  repo first — every term it uses (dialog box, hook, `MessageBoxA`) is
  either self-explanatory or explained inline, in one sentence.
- `run_demo.bat` is a convenience wrapper only — it must not be the *only*
  documented way to run the demo; `README.md` (story 01.0, task 03) keeps
  the manual step-by-step CMake instructions for anyone who prefers them
  or is on a non-Windows-batch shell (e.g. PowerShell).

## Success criteria

- [ ] `examples/targets/c/DEMO.md` exists, is under roughly 60 lines, and
      contains zero references to internal implementation concepts
      (trampoline, `disasm-pp`, critical section, etc.) outside its final
      "curious how it works" pointer.
- [ ] `run_demo.bat`, run from a clean clone with only `cmake` and MSVC on
      `PATH`, builds and launches the demo without any other manual step.
