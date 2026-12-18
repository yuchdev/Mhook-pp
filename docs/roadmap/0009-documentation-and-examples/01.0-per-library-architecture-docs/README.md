# Story 01.0 - Per-library architecture documentation

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Milestones 0004, 0005, 0006 (describes the actual post-rewrite internals of `disasm-pp` and `mhook`, including the finalized public API) — see [docs/roadmap/0006-mhook-public-api/plan.md](/docs/roadmap/0006-mhook-public-api/plan.md); also milestone 0007 (describes `mhook-test-app`'s post-rewrite design, including its e2e mode) — see [docs/roadmap/0007-test-app-and-e2e/plan.md](/docs/roadmap/0007-test-app-and-e2e/plan.md)

## Scope

This story writes `docs/architecture/disasm.md`, `docs/architecture/disasm-pp.md`, `docs/architecture/mhook.md`, and `docs/architecture/mhook-test-app.md`, each covering one root-level target's internal design after the full rewrite, mirroring the depth of the existing root `ARCHITECTURE.md` (which today covers only `mhook`) but splitting and expanding its content four ways and updating every detail for the new C++20 internals. `disasm.md` describes `disasm` as it actually is — unmodified and relocated-only, per milestone 0004's "wrap, don't rewrite" decision — while `disasm-pp.md` covers the new C++20 wrapper target where all disassembly-adjacent C++20 idioms actually live. In particular, `mhook.md` must describe the RAII critical-section wrapper, span-based byte buffers, and the Win32 API seam used for thread suspension/`VirtualProtect` calls introduced in milestones 0003 and 0005 — not the old raw-pointer, manually-locked version the current document describes. This story can proceed independently of story 02.0 (examples); both feed into story 03.0, which retires or redirects the old root `ARCHITECTURE.md` once these four documents exist.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Write the disasm architecture doc](01-write-disasm-architecture-doc.md) | ⬜ Not started | 05 |
| 02 | [Write the disasm-pp architecture doc](02-write-disasm-pp-architecture-doc.md) | ⬜ Not started | 05 |
| 03 | [Write the mhook architecture doc](03-write-mhook-architecture-doc.md) | ⬜ Not started | 05 |
| 04 | [Write the mhook-test-app architecture doc](04-write-mhook-test-app-architecture-doc.md) | ⬜ Not started | 05 |
| 05 | [Tests](05-tests.md) | ⬜ Not started | - |

## Key constraints

- Each document must match or exceed the existing root `ARCHITECTURE.md`'s depth for the portion of its content that applies to that target — this is an expansion into four documents, not four shorter summaries.
- Every design claim in each document must be traceable to the actual post-rewrite source it describes (milestones 0004-0007's deliverables) — this story is written and verified against the real `src/`/`include/` trees, not against this roadmap's specs alone, since the specs may have been refined during implementation.
- `mhook.md` specifically must describe: the RAII critical-section wrapper (replacing the old manual `EnterCriticalSection`/`LeaveCriticalSection` pairing), span-based byte buffers (replacing raw pointer + length pairs in the trampoline/relocation logic), and the Win32 API seam that makes thread-suspension and `VirtualProtect` calls substitutable in tests (from milestone 0003's test infrastructure and milestone 0005's rewrite); any disassembly-related description must name `disasm-pp`, never a "disasm C++ header."
- `disasm.md` must describe `disasm` as unmodified beyond milestone 0001's relocation — no rewritten `.cpp`/`.hpp` files, no C++20 types — while noting that `disasm_x86_tables.h`'s data remains frozen/unchanged, per `CLAUDE.md`'s vendored-data guidance, and cross-referencing `disasm-pp.md` for the C++ story.
- `disasm-pp.md` must describe the wrapper's translation-only design (no decode logic duplicated from `disasm`), its `std::expected`-based error model, and the one narrowly-scoped RAII init/close guard around `X86_InitInstruction`/`X86_CloseInstruction`.
- `mhook-test-app.md` must describe both the modernized manual-demo mode (milestone 0007 story 01.0) and the scriptable `--e2e` self-check mode (milestone 0007 story 02.0), including why the latter is the project's only end-to-end test.
- Internal cross-links between these four documents and to other docs use the repository's linking convention: absolute-from-repo-root links (`[docs/architecture/mhook.md](/docs/architecture/mhook.md)`) for links to the sibling documents, since they are not in the same roadmap-story directory as each other.

## Files or directories created or modified by this story

- `docs/architecture/disasm.md` (new)
- `docs/architecture/disasm-pp.md` (new)
- `docs/architecture/mhook.md` (new)
- `docs/architecture/mhook-test-app.md` (new)
