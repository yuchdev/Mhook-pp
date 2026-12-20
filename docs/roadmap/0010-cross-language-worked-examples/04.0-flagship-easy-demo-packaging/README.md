# Story 04.0 - Flagship "easy demo" packaging

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 (packages that story's C target app; this story adds no new hooking logic)

## Scope

Take the C target app from story 01.0 — the simplest of the three
(no C++ wrapper, no Rust toolchain, no `cargo` prerequisite) — and package
it as the project's lead-with, five-minute demo: a dedicated, numbered
walkthrough README written for a reader who has never seen this project
before, a one-command build helper, and a cross-link from the top-level
`README.md`'s existing "Usage" section so newcomers land on this exact
example first instead of having to discover it. This is a documentation/
packaging story — it adds no new source code or hooking behavior beyond
what story 01.0 already built.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Package the flagship demo walkthrough](01-package-flagship-demo-walkthrough.md) | ⬜ Not started | 02 |
| 02 | [Cross-link from top-level docs](02-cross-link-from-top-level-docs.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- Reuses story 01.0's `examples/targets/c/` source verbatim — this story
  adds documentation and a build helper script, not new C code.
- The walkthrough assumes zero prior context: no familiarity with
  trampolines, `disasm-pp`, or any other internal concept from milestones
  0001-0009 is required to follow it.
- Cross-links into the top-level `README.md` are additive — this story
  does not re-open or restructure milestone 0009's README rewrite, it only
  adds one new pointer to it.

## Files or directories created or modified by this story

- `examples/targets/c/DEMO.md` (new — the numbered, zero-context walkthrough)
- `examples/targets/c/run_demo.bat` (new — one-command build+run helper)
- Root `README.md` (modified — one new cross-link in its "Usage" section)
