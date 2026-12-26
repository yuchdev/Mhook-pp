# 04 - Write the mhook-test-app architecture doc

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write `docs/architecture/mhook-test-app.md` describing the post-rewrite `mhook-test-app`: its two modes (the modernized manual demo from milestone 0007 story 01.0, dogfooding `mhook.hpp`, and the scriptable `--e2e` self-check from milestone 0007 story 02.0), and an explicit statement that the `mhook_e2e` CTest entry is the project's single end-to-end test and why.

## Files

- **Create** `docs/architecture/mhook-test-app.md`: illustrative section outline (spec sketch, not final prose):

  ```markdown
  # mhook-test-app Architecture

  ## Purpose
  <the project's one runnable demonstration of mhook, and (since milestone 0007)
  its one end-to-end test>

  ## Source layout
  <mhook-test-app/src/, mhook-test-app/include/mhook-test-app/, post-milestone-0001 layout>

  ## Manual demo mode (default invocation)
  <what it hooks (NtOpenProcess, Winsock calls), how it now uses mhook::Hook /
  mhook::SetHook from mhook.hpp per milestone 0007 story 01.0, console output
  behavior preserved from the pre-rewrite binary>

  ## Scriptable e2e mode (--e2e)
  <what it hooks, the side-channel assertion mechanism, exit-code pass/fail
  semantics, and why this is the project's ONLY end-to-end test (registered
  as the single mhook_e2e CTest entry — see
  [docs/roadmap/0007-test-app-and-e2e/03.0-scriptable-e2e-harness/README.md]
  (/docs/roadmap/0007-test-app-and-e2e/03.0-scriptable-e2e-harness/README.md))>

  ## Relationship to disasm-pp/mhook's own test suites
  <contrast with the unit/mock/integration tests in tests/unit/disasm-pp and
  tests/unit/mhook, tests/mock/mhook, and tests/integration/mhook, which test internals/APIs directly, not the shipped binary;
  disasm itself has no test target of its own — see docs/architecture/disasm.md>
  ```

## Functions and Classes

N/A - this task is documentation authorship; it introduces no new C++ function, class, or type. It documents existing ones from milestone 0007's rewrite.

## Constraints

- Must reflect the actual rewritten source under `mhook-test-app/src/`/`mhook-test-app/include/mhook-test-app/` as it exists at the time this task is executed (post-milestone-0007), not a projection from this roadmap's specs — read the real files before writing.
- Must explicitly state that `mhook_e2e` is the project's only end-to-end test and explain, in prose, why (real compiled binary, real unmocked Windows APIs, black-box process launch via CTest) — this reinforces the roadmap-wide "exactly one e2e test" requirement at the documentation layer.
- The cross-reference to milestone 0007's story 02.0 README uses the absolute-from-repo-root linking convention, since it targets a different top-level directory tree (`docs/roadmap/...` from `docs/architecture/...`).

## Success criteria

- [ ] `docs/architecture/mhook-test-app.md` exists and documents the actual post-milestone-0007 `mhook-test-app/src/`/`mhook-test-app/include/mhook-test-app/` structure, verified by a side-by-side read of the doc against the real source tree.
- [ ] The document describes both the manual demo mode and the `--e2e` self-check mode as distinct sections.
- [ ] The document explicitly states `mhook_e2e` is the project's only end-to-end test and explains why, with a resolving link to milestone 0007 story 02.0's README.
- [ ] Every internal link in the document resolves (verified in task 05 via a link-check pass).
