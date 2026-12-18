# 02 - Migrate test application sources

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Move `test-application/mhook-test-application.cpp` (224 lines) into the new `mhook-test-app/src/` directory created in task 01, content unchanged. The include-line rewrite (`<mhook.h>` -> `<mhook/mhook.h>`) is deferred to task 03 so this task's diff is a pure move.

## Files

- **Create** `mhook-test-app/src/mhook-test-application.cpp`: verbatim move of `test-application/mhook-test-application.cpp` (224 lines). Content unchanged, including the `NtOpenProcess` hook demo and the Winsock hook demos (`WSAStartup`, `connect`, `send`, etc., per `CLAUDE.md`'s description of what the test app exercises) and its manual console-output `printf` calls, which the milestone's baseline-comparison test depends on being byte-identical.
- **Delete** `test-application/mhook-test-application.cpp`: the old copy, once the new copy is confirmed byte-identical.

## Functions and Classes

N/A - no function, type, or signature is added, removed, or renamed; `main()` and every demo hook function in the file move over unchanged except for the include rewrite deferred to task 03.

## Constraints

- Use a move (`git mv`) rather than copy-then-delete so `git log --follow` traces history across the rename.
- Do not touch any `#include` line in this task — rewriting `#include <mhook.h>` to `#include <mhook/mhook.h>` is task 03's responsibility.
- No change to any `printf`/console-output string, formatting, or call order — reason: the milestone's exit condition requires the test app's console output to be byte-identical to a pre-restructuring baseline run, and any incidental text change here would make that baseline comparison meaningless.

## Tests

Capture a baseline run of the pre-restructuring `mhook_example.exe` binary's console output (`mhook_example.exe > baseline.txt` on a Windows host, run once before any restructuring work begins) if not already captured by an earlier task in this milestone; this baseline is the reference the story's `04-tests.md` compares against after the full rebuild. Diff the pre-move and post-move `.cpp` file content and confirm zero differences.

## Success criteria

- [ ] `mhook-test-app/src/mhook-test-application.cpp` exists with content byte-identical to the pre-move original.
- [ ] `test-application/` contains zero `.cpp`/`.h` files (only possibly its old `CMakeLists.txt`, removed in task 03).
- [ ] `git log --follow -- mhook-test-app/src/mhook-test-application.cpp` shows history continuing from `test-application/mhook-test-application.cpp`.
