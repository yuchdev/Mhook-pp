# 01 - Create disasm-pp directory skeleton

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Create the empty directory skeleton for the new root-level `disasm-pp` target — `disasm-pp/src/` and `disasm-pp/include/disasm-pp/` — mirroring the `src/` + `include/{name}/` shape already used by `disasm/` and `mhook/`, before any build file or wrapper source exists. This gives task 02 a destination to write `CMakeLists.txt` and (in story 02.0) real wrapper files into.

## Files

- **Create** `disasm-pp/src/` (empty directory, holds a `.gitkeep` placeholder only if task 02's build wiring does not land in the same commit):
  ```
  disasm-pp/
    src/              <- disasm.cpp lands here in story 02.0
    include/
      disasm-pp/      <- disasm.hpp lands here in story 02.0
  ```
- **Create** `disasm-pp/include/disasm-pp/` (empty directory, same rationale as above).

## Functions and Classes

N/A - this task is pure directory scaffolding; no source file is created or modified.

## Constraints

- Do not create `disasm-pp/CMakeLists.txt` in this task — that is task 02's job, so the directory-creation diff and the build-wiring diff stay separate and independently reviewable.
- Do not create any `.hpp`/`.cpp` file with real content in this task — story 02.0 owns the wrapper's actual API and implementation; this task only needs enough structure for task 02 to point a `CMakeLists.txt` at.
- Directory names must be exactly `disasm-pp/src` and `disasm-pp/include/disasm-pp` (hyphenated directory name, matching the target name) — not `disasm_pp`, `disasm++`, or a flattened `disasm-pp/disasm-pp`.

## Success criteria

- [ ] `disasm-pp/src/` exists as an empty directory (or tracked via `.gitkeep` if the repository's tooling does not track empty directories).
- [ ] `disasm-pp/include/disasm-pp/` exists as an empty directory (or tracked via `.gitkeep`).
- [ ] No file under `disasm/` is created, moved, or modified by this task.
