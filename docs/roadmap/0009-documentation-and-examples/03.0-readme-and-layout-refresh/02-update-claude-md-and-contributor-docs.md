# 02 - Update CLAUDE.md and contributor docs

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Update `CLAUDE.md`'s "Overview" and "Build" sections to describe the actual post-rewrite project: C++20 throughout (not "C/C++03-ish style"), root-level `disasm`/`disasm-pp`/`mhook`/`mhook-test-app` targets (not `mhook/mhook-lib` → target `mhook`, `test-application/` → target `mhook_example`), the GoogleTest-based `ctest` suite including the single `mhook_e2e` end-to-end test, and the GitHub Actions CI pipeline from milestone 0005 (extended with static-analysis/formatting gates in milestone 0008). Update the root `ARCHITECTURE.md` to either redirect to the four new per-library documents from story 01.0 of this milestone, or be retired (replaced with a short pointer document) in favor of them.

## Files

- **Modify** `CLAUDE.md`: update the "Overview" section (currently: "MhookPlus is a CMake-based fork of Mhook... currently nests all three build targets under non-obvious paths... plain C/C++03-ish style") to state the post-rewrite facts: C++20 throughout, root-level `disasm`/`mhook`/`mhook-test-app` layout, finalized `mhook.h`/`mhook.hpp` public API. Update the "Build" section's target-name references (`static library target mhook`, globbing `disasm-lib/*.c` and `mhook-lib/mhook.cpp`; `test-application/` → executable `mhook_example`) to the real post-rewrite target names and CTest registration, including `mhook_e2e`.
- **Modify** `ARCHITECTURE.md`: illustrative shape for the redirect approach (spec sketch, not final prose):

  ```markdown
  # Architecture

  This document has been split into per-library architecture documents,
  reflecting the post-C++20-rewrite structure:

  - [docs/architecture/disasm.md](docs/architecture/disasm.md)
  - [docs/architecture/disasm-pp.md](docs/architecture/disasm-pp.md)
  - [docs/architecture/mhook.md](docs/architecture/mhook.md)
  - [docs/architecture/mhook-test-app.md](docs/architecture/mhook-test-app.md)

  This file is retained only as a pointer; it is not updated further.
  ```

  (If the decision is instead to delete `ARCHITECTURE.md` entirely rather than retain a pointer stub, document that choice and update any other file that links to `ARCHITECTURE.md` accordingly — but retaining a short pointer is preferred, since external links to the old file path then still resolve to something useful.)

## Functions and Classes

N/A - this task is documentation authorship; it introduces no new function, class, or type.

## Constraints

- `grep -n 'mhook-lib\|disasm-lib\|test-application\|mhook_example' CLAUDE.md ARCHITECTURE.md` must return zero matches once this task is complete.
- `CLAUDE.md`'s guidance that the project "cannot be built or run on macOS/Linux" and other Windows-only framing from the original document remains accurate and should be preserved — this task updates stale layout/language-version claims, not the Windows-only guidance, which is still true post-rewrite.
- If `ARCHITECTURE.md` is retired to a pointer stub, every other file in the repository that links to `ARCHITECTURE.md` must still resolve correctly (the stub, not a dead link) — checked in task 03's link-check pass.

## Success criteria

- [ ] `CLAUDE.md`'s "Overview" section accurately describes the post-rewrite C++20 architecture and layout.
- [ ] `CLAUDE.md`'s "Build" section accurately describes the post-rewrite target names (`disasm`, `disasm-pp`, `mhook`, `mhook-test-app`) and the `ctest`/`mhook_e2e` testing story.
- [ ] `ARCHITECTURE.md` either redirects to, or is retired in favor of, the four documents from story 01.0, with no stale pre-rewrite internals description left in place.
- [ ] `grep -rn 'mhook-lib\|disasm-lib\|test-application\|mhook_example' CLAUDE.md ARCHITECTURE.md README.md` returns zero matches (re-confirming task 01's README fix alongside this task's own files).
