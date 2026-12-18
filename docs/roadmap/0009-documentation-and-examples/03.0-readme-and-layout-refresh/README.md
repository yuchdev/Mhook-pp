# Story 03.0 - Top-level README and repo-layout docs refresh

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 (the four new architecture docs this story redirects `ARCHITECTURE.md` toward must already exist) and Story 02.0 (the examples this story's README section references must already exist) — see [README.md](../01.0-per-library-architecture-docs/README.md) and [README.md](../02.0-multi-language-examples/README.md)

## Scope

This story rewrites the root `README.md`'s "Repository layout" section (today it maps `mhook/mhook-lib`, `mhook/disasm-lib`, `test-application/` — all of which no longer exist post-rewrite) to describe the new `disasm/`, `disasm-pp/`, `mhook/`, `mhook-test-app/` root-level layout (the first three established in milestone 0001; `disasm-pp` added by milestone 0004), plus the new `examples/` and `docs/architecture/` directories from story 02.0 and story 01.0 of this milestone. It updates `CLAUDE.md`'s "Overview" and "Build" sections to match (today they document the old `mhook/` → static lib target `mhook`, `test-application/` → `mhook_example` structure, both now wrong post-rewrite). It updates the root `ARCHITECTURE.md` to either redirect readers to the new split per-library docs from story 01.0, or retire it in favor of them. This is the last story of the milestone because it needs both prior stories' output (the architecture docs to redirect to, the examples to reference) to already exist.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Rewrite the root README](01-rewrite-root-readme.md) | ⬜ Not started | 02 |
| 02 | [Update CLAUDE.md and contributor docs](02-update-claude-md-and-contributor-docs.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- Every reference anywhere in `README.md`, `CLAUDE.md`, or `ARCHITECTURE.md` to the pre-rewrite paths `mhook/disasm-lib`, `mhook/mhook-lib`, `test-application/`, or the pre-rewrite target name `mhook_example` must be removed or corrected — this is the story's single hardest, most falsifiable requirement.
- `CLAUDE.md`'s "Overview" section must describe the actual post-rewrite architecture (C++20, `disasm`/`disasm-pp`/`mhook`/`mhook-test-app` root-level targets) rather than the "CMake-based fork of Mhook... C/C++03-ish style" framing that was accurate before milestones 0002/0004/0005 landed.
- `CLAUDE.md`'s "Build" section must describe the actual post-rewrite target names and paths (`disasm` static library, `disasm-pp` static library, `mhook` static library, `mhook-test-app` executable with its CTest-registered `mhook_e2e` test) in place of the old `mhook` → `mhook_example` structure.
- `ARCHITECTURE.md` must not be left describing only the pre-rewrite `mhook` internals once story 01.0's four documents exist — it is either retired (replaced with a short pointer document) or substantially rewritten to redirect to `docs/architecture/disasm.md`, `docs/architecture/disasm-pp.md`, `docs/architecture/mhook.md`, `docs/architecture/mhook-test-app.md`.
- Cross-references from `README.md`/`CLAUDE.md` to the new architecture docs use the absolute-from-repo-root convention (e.g. `[docs/architecture/mhook.md](/docs/architecture/mhook.md)`), since these root files are not inside `docs/roadmap/`.

## Files or directories created or modified by this story

- `README.md` (modified: "Repository layout" section rewritten)
- `CLAUDE.md` (modified: "Overview" and "Build" sections rewritten)
- `ARCHITECTURE.md` (modified: retired in favor of, or rewritten to redirect to, the new `docs/architecture/*.md` documents from story 01.0)
