# 02 - Migrate disasm sources and headers

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Move all 9 existing files under `mhook/disasm-lib/` into the new `disasm/src/` and `disasm/include/disasm/` directories created in task 01 — headers to `include/disasm/`, `.c` sources to `src/` — with file contents unchanged (copyright headers, logic, and formatting all preserved verbatim). This is a `git mv`-style relocation, not a rewrite; the include-line rewrite is deliberately deferred to task 03 so this task's diff is a pure rename/move that `git` can track as such.

## Files

- **Create** `disasm/include/disasm/cpu.h`: verbatim move of `mhook/disasm-lib/cpu.h` (276 lines). Content unchanged, including its `#include <windows.h>` / `#include "misc.h"` lines (rewritten in task 03).
- **Create** `disasm/include/disasm/disasm.h`: verbatim move of `mhook/disasm-lib/disasm.h` (581 lines), including its trailing `#include "disasm_x86.h"`.
- **Create** `disasm/include/disasm/disasm_x86.h`: verbatim move of `mhook/disasm-lib/disasm_x86.h` (837 lines, no internal includes today).
- **Create** `disasm/include/disasm/disasm_x86_tables.h`: verbatim move of `mhook/disasm-lib/disasm_x86_tables.h` (3653 lines, pure opcode/operand data tables per `CLAUDE.md` — copied byte-for-byte, no reformatting).
- **Create** `disasm/include/disasm/misc.h`: verbatim move of `mhook/disasm-lib/misc.h` (53 lines).
- **Create** `disasm/src/cpu.c`: verbatim move of `mhook/disasm-lib/cpu.c` (93 lines).
- **Create** `disasm/src/disasm.c`: verbatim move of `mhook/disasm-lib/disasm.c` (122 lines).
- **Create** `disasm/src/disasm_x86.c`: verbatim move of `mhook/disasm-lib/disasm_x86.c` (4662 lines).
- **Create** `disasm/src/misc.c`: verbatim move of `mhook/disasm-lib/misc.c` (185 lines).
- **Delete** `mhook/disasm-lib/cpu.c`, `mhook/disasm-lib/cpu.h`, `mhook/disasm-lib/disasm.c`, `mhook/disasm-lib/disasm.h`, `mhook/disasm-lib/disasm_x86.c`, `mhook/disasm-lib/disasm_x86.h`, `mhook/disasm-lib/disasm_x86_tables.h`, `mhook/disasm-lib/misc.c`, `mhook/disasm-lib/misc.h`: the old copies, once the new copies are confirmed present and identical (a `diff -r` against a pre-move backup, as exercised by task 04's tests task, is the actual proof).

## Functions and Classes

N/A - no function, type, or signature is added, removed, or renamed; every symbol defined in these 9 files (e.g. `GetInstruction`, the `t_disasm`/`t_disasm_structure` types, the opcode tables) is carried over unchanged.

## Constraints

- Use a move (`git mv`) rather than copy-then-delete where tooling allows, so `git log --follow` can still trace each file's history across the rename — reason: preserves blame/history for the vendored disassembler code per `CLAUDE.md`'s guidance to treat `disasm-lib/` as vendored.
- Do not touch any `#include` line in this task — every include rewrite (quoted same-directory includes becoming `<disasm/x.h>`) is task 03's sole responsibility, so this task's diff is reviewable as "pure move, zero content change."
- Preserve the Matt Conover 2003 copyright header verbatim in every moved file — reason: per `CLAUDE.md`'s Licensing section, the disasm library's attribution must be kept intact.
- File extensions stay exactly as they are today (`.c` stays `.c`, `.h` stays `.h`) — reason: the C-to-C++ conversion is explicitly out of scope for milestone 0001 per the milestone's Non-goals.

## Tests

Run a recursive diff between a pre-move snapshot of `mhook/disasm-lib/*.c` + `*.h` and the corresponding new files under `disasm/src/` + `disasm/include/disasm/` (e.g. `diff -r /tmp/disasm-lib-backup disasm/src disasm/include/disasm`, accounting for the header/source split) and confirm zero content differences beyond file location. This re-verification is folded into this task because content fidelity, not just presence, is the risk this task introduces; the story's closing `04-tests.md` additionally re-checks this as part of the full build/old-path-cleanup gate.

## Success criteria

- [ ] All 9 files listed above exist at their new paths under `disasm/src/` and `disasm/include/disasm/` with content byte-identical to the pre-move versions (verified by `diff`).
- [ ] `mhook/disasm-lib/` contains zero files (either removed entirely or left as an empty directory pending story 03.0's final cleanup check).
- [ ] `git log --follow -- disasm/src/disasm_x86.c` (or equivalent) shows history continuing from `mhook/disasm-lib/disasm_x86.c`, confirming the move (not copy+delete) was tracked.
