# MhookPlus Roadmap

Planning and progress tracking for MhookPlus, organized as a three-tier
hierarchy: **Milestone → Story → Task**.

## Hierarchy & vocabulary

| Tier          | Meaning                                                                                                       | Lives in                                                |
|---------------|---------------------------------------------------------------------------------------------------------------|---------------------------------------------------------|
| **Milestone** | A large, strategic initiative / development direction (e.g. the generic implementation effort).               | A folder `docs/roadmap/{NNNN}-{milestone-slug}/`.       |
| **Story**     | One deliverable unit of a milestone (e.g. "AWS Bedrock Backend"). Listed in the milestone's `## Stories` table. | A subfolder `…/{TT.t}-{story-slug}/` with a `README.md`. |
| **Task**      | An atomic, implementable spec (one file, one set of classes/tests). Listed in the story's `## Tasks` table. | A file `…/{TT.t}-{story-slug}/{NN}-{task-slug}.md`.   |

A *task* is part of a *story*; a *story* is part of a *milestone*.

## File & folder convention

```
docs/roadmap/
  README.md                              ← this index + convention
  {NNNN}-{milestone-slug}/               ← MILESTONE
    plan.md                              ← milestone spec; opens with a `## Stories` table
    status.md                            ← progress tracker (optional); `## Current status` table
    {TT.t}-{story-slug}/                 ← STORY
      README.md                          ← story spec; opens with a `## Tasks` table
      {NN}-{task-slug}.md                ← TASK spec
```

- `{NNNN}` - zero-padded milestone number (`0001`, `0002`, …).
- `{TT.t}` - story number, carried from the milestone's `## Stories` table (e.g. `03.2`, `06.1`, `08.0`).
- `{NN}` - zero-padded task order (`01`, `02`, …).
- Slugs are kebab-case.

### Heading vocabulary

- A milestone's `plan.md` lists its stories under a `## Stories` heading (table column: `Story`).
- A story's `README.md` lists its tasks under a `## Tasks` heading.

### Linking convention

When a document references another **specific** document, use an
absolute-from-repo-root Markdown link:

```
[docs/roadmap/0001-generic-implementation/plan.md](/docs/roadmap/0001-generic-implementation/plan.md)
```

- Always a leading `/` (repo root), never relative `../../` chains.
- **Template** paths (containing `{` / `}`, e.g. `` `{NN}-{task-slug}.md` ``) stay as
  backtick code spans, not links.
- Run `python scripts/check_doc_links.py docs/` (or the `/link-check` skill) to verify every
  link target and `#heading-anchor` resolves. The `doc_link_check` hook runs it on edits.

## Program overview

MhookPlus is being rewritten end-to-end in C++20 across three root-level
targets — `disasm`, `mhook`, `mhook-test-app` — plus a fourth, `disasm-pp`,
added along the way. The ten milestones below execute that rewrite, and
then demonstrate it, in dependency order:

1. **0001** restructures the repo first: `disasm-lib`/`mhook-lib`/`test-application`
   move to root-level `disasm/`, `mhook/`, `mhook-test-app/` targets with a
   `src/` + `include/{name}/` layout, with zero behavior change — a pure
   move, verified by a before/after console-output diff.
2. **0002** raises the language standard and build-quality gates
   (`cxx_std_20`, `/W4 /WX`, `.clang-format`/`.clang-tidy`, an ASan Debug
   config) before any logic rewrite begins, so every later milestone writes
   idiomatic C++20 from its first commit instead of retrofitting standard
   changes into an in-flight rewrite. `disasm` is deliberately excluded —
   see 0004.
3. **0003** stands up GoogleTest/GoogleMock and a `mhook`-side Win32 API
   mocking seam (`IWin32Api`), so the rewrites in 0005-0006 can unit- and
   mock-test OS-dependent logic deterministically.
4. **0004** adds `disasm-pp`, a new, separate C++20 wrapper target over the
   *unmodified* `disasm` library. `disasm` (Matt Conover's vendored
   disassembler, ~10,000 lines, mostly opcode/operand data tables) is never
   rewritten — it stays pure C beyond its 0001 relocation. All C++20
   disassembly code lives in `disasm-pp` instead, translating disasm's
   existing `extern "C"` API into a `std::span`/`std::expected` surface.
5. **0005** rewrites `mhook`'s internals (trampoline structures, hook
   placement via `disasm-pp`, trampoline memory management, thread safety)
   while deliberately freezing the public `Mhook_SetHook`/`Mhook_Unhook`
   surface — an internals-only rewrite with no observable behavior change.
   Its scope was later expanded to also add the roadmap's first real,
   in-process integration test against that existing, never-changing C
   ABI, and to stand up the GitHub Actions CI pipeline itself
   (`.github/workflows/ci.yml`) immediately afterward — so the rewritten
   core gets continuous unit + mock + integration validation on every
   push/PR from this milestone onward, rather than three-plus milestones
   later.
6. **0006** finalizes the public surface: the stable C ABI (fixing two
   known header defects) and a new RAII/`std::expected`-based C++20
   wrapper built strictly on top of the C ABI. Its integration-test story
   now covers only that new wrapper — the C ABI's own integration test
   already exists from milestone 0005 and is not duplicated here, since
   the C ABI's signature never changes and didn't need to wait for this
   milestone's wrapper.
7. **0007** opens by renaming the project itself — "MhookPlus" becomes
   "Mhook++", and the repository slug becomes `Mhook-pp` — in Markdown
   documentation and source comments only, with zero code or build impact,
   so every story and milestone after it is authored under the new name.
   It then ports the demo app to C++20 and adds the roadmap's single
   required end-to-end test: a scriptable mode of the real compiled
   `mhook-test-app` binary that hooks real Windows APIs and asserts
   pass/fail programmatically, registered as one `ctest` entry. The
   already-existing CI workflow from milestone 0005 picks this test up
   automatically, with no new CI work.
8. **0008** now only adds formatting/static-analysis gates (`clang-format`,
   `clang-tidy`) on top of the CI workflow milestone 0005 already created
   and already runs on every push/PR — it no longer stands up the workflow
   itself.
9. **0009** documents the finished result: a per-library architecture doc
   for each of `disasm`, `disasm-pp`, `mhook`, `mhook-test-app`; C, C++, and
   Rust usage examples; and a refreshed top-level README/CLAUDE.md with zero
   stale references to the pre-rewrite layout.
10. **0010** goes one step further than 0009's quick snippets: three new,
    complete target applications — one built with MSVC/C, one with
    MSVC/C++20, one with `cargo`/rustc — each hook the same well-known call
    (`MessageBoxA`) from within their own process, proving the trampoline
    logic generalizes across compiler toolchains, not just mhook's own
    build. A fourth story packages the simplest of the three as the
    project's lead-with, five-minute demo.

## Post-rewrite feature additions

Milestones 0011-0013 are not part of the rewrite above — they add genuinely
new capability on top of the finished, modernized library, sequenced after
milestone 0010 and depending on the full 0001-0010 rewrite being complete:

11. **0011** adds diagnostics/observability: a hook-introspection API
    (`Mhook_GetStats`) and a pluggable logging callback
    (`Mhook_SetLogCallback`) replacing the `_DEBUG`-only `ODPRINTF`
    tracing — zero change to hooking behavior itself.
12. **0012** extends `Mhook_SetHook`'s own placement and safety logic: a
    hot-patch-prologue fast path, double-hook detection (rejecting a
    second `Mhook_SetHook` on an already-hooked target with a plain
    `FALSE`, no new error-code API), and a tunable, global thread-suspend
    retry policy (today's 3-retries/100ms are hardcoded).
13. **0013** adds `Mhook_SetHooks`/`Mhook_UnhookAll`, a new batch-hooking
    API installing/removing N hooks under a single suspend-all/resume-all
    pass — big enough to warrant its own milestone and its own explicit,
    all-or-nothing partial-failure-semantics decision.

## Milestones

| #    | Milestone                                                      | Spec                                                       | Status                                                         |
|------|-----------------------------------------------------------------|-------------------------------------------------------------|-----------------------------------------------------------------|
| 0001 | Repository Restructuring to Root-Level Targets                 | [plan.md](./0001-repository-restructuring/plan.md)         | [status.md](./0001-repository-restructuring/status.md)         |
| 0002 | C++20 Toolchain and Quality-Gate Baseline                      | [plan.md](./0002-cxx20-toolchain-baseline/plan.md)          | [status.md](./0002-cxx20-toolchain-baseline/status.md)          |
| 0003 | Test Infrastructure Foundation                                 | [plan.md](./0003-test-infrastructure-foundation/plan.md)    | [status.md](./0003-test-infrastructure-foundation/status.md)   |
| 0004 | disasm-pp C++20 Wrapper Library                                | [plan.md](./0004-disasm-pp-wrapper-library/plan.md)         | [status.md](./0004-disasm-pp-wrapper-library/status.md)        |
| 0005 | mhook Core Engine Rewrite with Complete Test Coverage and CI Pipeline | [plan.md](./0005-mhook-core-engine-rewrite/plan.md)         | [status.md](./0005-mhook-core-engine-rewrite/status.md)        |
| 0006 | mhook Public API: C and C++20 Interfaces                       | [plan.md](./0006-mhook-public-api/plan.md)                 | [status.md](./0006-mhook-public-api/status.md)                 |
| 0007 | mhook-test-app Modernization and End-to-End Test               | [plan.md](./0007-test-app-and-e2e/plan.md)                 | [status.md](./0007-test-app-and-e2e/status.md)                 |
| 0008 | CI Quality Gates                                               | [plan.md](./0008-ci-pipeline/plan.md)                       | [status.md](./0008-ci-pipeline/status.md)                      |
| 0009 | Documentation: Architecture and Multi-Language Examples        | [plan.md](./0009-documentation-and-examples/plan.md)        | [status.md](./0009-documentation-and-examples/status.md)       |
| 0010 | Cross-Language Worked Examples and a Flagship Demo             | [plan.md](./0010-cross-language-worked-examples/plan.md)    | [status.md](./0010-cross-language-worked-examples/status.md)   |
| 0011 | Diagnostics and Operational Visibility                         | [plan.md](./0011-diagnostics-and-operational-visibility/plan.md) | [status.md](./0011-diagnostics-and-operational-visibility/status.md) |
| 0012 | Hook Placement Safety and Performance                          | [plan.md](./0012-hook-placement-safety-and-performance/plan.md) | [status.md](./0012-hook-placement-safety-and-performance/status.md) |
| 0013 | Batch Hooking API                                              | [plan.md](./0013-batch-hooking-api/plan.md)                 | [status.md](./0013-batch-hooking-api/status.md)                |
