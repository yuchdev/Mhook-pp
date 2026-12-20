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
6. **0006** finalizes that public surface: the stable C ABI (fixing two
   known header defects), a new RAII/`std::expected`-based C++20 wrapper
   built strictly on top of the C ABI, and integration tests proving both
   surfaces really hook/unhook a real in-process function.
7. **0007** ports the demo app to C++20 and adds the roadmap's single
   required end-to-end test: a scriptable mode of the real compiled
   `mhook-test-app` binary that hooks real Windows APIs and asserts
   pass/fail programmatically, registered as one `ctest` entry.
8. **0008** stands up `.github/workflows/` (nonexistent today) to build all
   four targets and run the full `ctest` suite — unit, mock, integration,
   and the one e2e test — on every push/PR, plus formatting/static-analysis
   gates. Sequenced last-but-one because it validates the whole rewrite.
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

## Milestones

| #    | Milestone                                                      | Spec                                                       | Status                                                         |
|------|-----------------------------------------------------------------|-------------------------------------------------------------|-----------------------------------------------------------------|
| 0001 | Repository Restructuring to Root-Level Targets                 | [plan.md](./0001-repository-restructuring/plan.md)         | [status.md](./0001-repository-restructuring/status.md)         |
| 0002 | C++20 Toolchain and Quality-Gate Baseline                      | [plan.md](./0002-cxx20-toolchain-baseline/plan.md)          | [status.md](./0002-cxx20-toolchain-baseline/status.md)          |
| 0003 | Test Infrastructure Foundation                                 | [plan.md](./0003-test-infrastructure-foundation/plan.md)    | [status.md](./0003-test-infrastructure-foundation/status.md)   |
| 0004 | disasm-pp C++20 Wrapper Library                                | [plan.md](./0004-disasm-pp-wrapper-library/plan.md)         | [status.md](./0004-disasm-pp-wrapper-library/status.md)        |
| 0005 | mhook Core Engine C++20 Rewrite                                | [plan.md](./0005-mhook-core-engine-rewrite/plan.md)         | [status.md](./0005-mhook-core-engine-rewrite/status.md)        |
| 0006 | mhook Public API: C and C++20 Interfaces                       | [plan.md](./0006-mhook-public-api/plan.md)                 | [status.md](./0006-mhook-public-api/status.md)                 |
| 0007 | mhook-test-app Modernization and End-to-End Test               | [plan.md](./0007-test-app-and-e2e/plan.md)                 | [status.md](./0007-test-app-and-e2e/status.md)                 |
| 0008 | Continuous Integration Pipeline                                | [plan.md](./0008-ci-pipeline/plan.md)                       | [status.md](./0008-ci-pipeline/status.md)                      |
| 0009 | Documentation: Architecture and Multi-Language Examples        | [plan.md](./0009-documentation-and-examples/plan.md)        | [status.md](./0009-documentation-and-examples/status.md)       |
| 0010 | Cross-Language Worked Examples and a Flagship Demo             | [plan.md](./0010-cross-language-worked-examples/plan.md)    | [status.md](./0010-cross-language-worked-examples/status.md)   |
