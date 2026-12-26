# Milestone 0010 - Cross-Language Worked Examples and a Flagship Demo

This milestone adds three new, standalone target applications — one built
with MSVC as plain C, one built with MSVC as C++20, one built with `cargo`/
`rustc` as Rust — each of which calls `MessageBoxA` and then uses `mhook` to
hook that exact call from within its own process. All three hook the same
Windows API so the three toolchains are directly comparable: the point of
this milestone is proving that `mhook`'s disassembler-driven trampoline
(`disasm-pp` from milestone 0004, consumed by `mhook`'s rewritten internals
from milestone 0005) patches function prologues correctly regardless of
which compiler emitted them — MSVC's C and C++ codegen and rustc/LLVM's
codegen can differ in prologue shape, padding, and instruction selection
even for the same target function. A fourth story then packages the
simplest of the three (the C target app) as the project's lead-with,
five-minute "see it work" demo.

`MessageBoxA` was chosen deliberately as the one call all three stories
hook: it is the single most recognized Windows API for a hooking
demonstration, its effect is trivially visible (a dialog box's text differs
before/after the hook fires), and it is a realistic "known call" — real
Windows utilities call it constantly — without needing any capability
`mhook` doesn't already have (same-process hooking only; see `## Non-goals`).

This is additive to, not a replacement for, the quick usage snippets
milestone 0009 already produced in `examples/c/`, `examples/cpp/`, and
`examples/rust/` (those remain minimal, doc-embedded illustrations of the
API surface). This milestone's three target applications are new, complete,
independently buildable executables under `examples/targets/{c,cpp,rust}/`,
distinct from both `mhook-test-app` (milestone 0007, which hooks
`NtOpenProcess`/Winsock, console-only, no new target binaries) and from
milestone 0009's snippets.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-c-target-application/README.md) | C target application | Example | `examples/targets/c/` — standalone C `.exe` hooking `MessageBoxA` via the C ABI |
| [02.0](./02.0-cpp-target-application/README.md) | C++ target application | Example | `examples/targets/cpp/` — standalone C++20 `.exe` hooking `MessageBoxA` via `mhook::Hook` |
| [03.0](./03.0-rust-target-application/README.md) | Rust target application | Example | `examples/targets/rust/` — standalone cargo-built `.exe` hooking `MessageBoxA` via FFI |
| [04.0](./04.0-flagship-easy-demo-packaging/README.md) | Flagship "easy demo" packaging | Docs | A walkthrough-documented, lead-with demo built on story 01.0's C target app |

## Rationale

Every prior milestone validated `mhook` against code *mhook's own authors*
built (`mhook-test-app`, the GoogleTest fixtures in `tests/unit/mhook/`). None of
that proves the trampoline logic generalizes to prologues emitted by a
toolchain nobody on this project controls — which is exactly the kind of
gap that caused real historical Detours/Mhook-family bugs (a short prologue,
an unexpected padding NOP, a jump-table entry point) to surface only in the
field. Building genuinely separate C, C++, and Rust target binaries and
hooking the same well-known call in each is the cheapest way to get that
coverage before calling the rewrite done. The flagship-demo story (04.0)
exists for a different reason: everything built in milestones 0001-0009 is
correct but not especially *legible* to someone meeting this project for
the first time — a newcomer should be able to clone, build, and see a hook
fire in well under five minutes, without first understanding trampolines,
`disasm-pp`, or the Win32 API mocking seam.

## Key constraints

- All three target applications hook the exact same call, `MessageBoxA`
  (`user32.dll`), so results are directly comparable across toolchains —
  no story substitutes a different API "for simplicity."
- Each target application is a genuinely separate, independently buildable
  executable from `mhook-test-app` — they exist to add toolchain diversity,
  not to duplicate milestone 0007's console-only demo.
- The C target app uses `mhook`'s C ABI (`Mhook_SetHook`/`Mhook_Unhook`)
  directly; the C++ target app uses the `mhook::Hook`/`mhook::SetHook` RAII
  wrapper from milestone 0006; the Rust target app uses hand-written
  `extern "C"` FFI bindings to the C ABI, following the linking pattern
  milestone 0009's `examples/rust/hook_example/` already established
  (`build.rs` emitting `cargo:rustc-link-lib`, or documented manual linking).
- None of the three Rust/C/C++ target builds are assumed to run unattended
  in an automated test harness without a visible dialog — `MessageBoxA`
  blocks on user input by default. Every target app's own hook callback
  must dismiss the dialog programmatically (e.g. by calling the real
  `MessageBoxA` with a short/no-wait presentation is not available on
  Win32, so instead each hook callback logs proof of interception to
  stdout/stderr *before* calling through, and the story's own `tests.md`
  task defines a non-interactive verification path — see each story's
  `## Tests` section for the exact mechanism; a real dialog box still
  appears for the manual/flagship demo path in story 04.0).

## Non-goals

- **Cross-process or DLL-injection hooking into an already-running
  third-party executable** (e.g. attaching to a real, already-launched
  `notepad.exe`) is explicitly out of scope. `mhook` is same-process only —
  this is a documented limitation (see the root `README.md`'s
  "Limitations" section and `docs/architecture/mhook.md` from milestone
  0009), not something this milestone changes. Every target application
  here hooks a call made from *within its own process*, which is the
  closest faithful demonstration of "hooking a known utility's known call"
  achievable without adding a new injection capability nobody has asked
  for.
- No new public API is added to `mhook`, `disasm`, or `disasm-pp` — this
  milestone only consumes the surfaces milestones 0001-0009 already
  finalized.
- The Rust target application does not add a Rust toolchain to CI — the
  workflow created in milestone 0005 never added one, and milestone 0008's
  narrower formatting/lint-gate scope does not add one either — consistent
  with milestone 0009's same non-goal for
  `examples/rust/hook_example/`, it is manually build-verified and
  documented, not gated in the automated pipeline.
- This milestone does not revisit or re-litigate milestone 0009's existing
  `examples/c/`, `examples/cpp/`, `examples/rust/` snippets — those are
  left exactly as they are.

## Dependency graph

```mermaid
flowchart TD
  A[Story 01.0 - C target app] --> D[Story 04.0 - flagship demo packaging]
  B[Story 02.0 - C++ target app]
  C[Story 03.0 - Rust target app]
  A --> M
  B --> M
  C --> M
  D --> M["Milestone exit:<br/>C, C++, and Rust target apps each<br/>hook and unhook MessageBoxA via mhook;<br/>a documented flagship demo runs in under 5 minutes"]
```

Depends on [docs/roadmap/0006-mhook-public-api/plan.md](/docs/roadmap/0006-mhook-public-api/plan.md)
(both the C ABI and the C++20 wrapper must be finalized) and
[docs/roadmap/0009-documentation-and-examples/plan.md](/docs/roadmap/0009-documentation-and-examples/plan.md)
(reuses the Rust FFI linking pattern and `examples/` convention it
established). Stories 01.0, 02.0, and 03.0 are independent of each other
and may proceed in any order or in parallel; story 04.0 depends only on
01.0.
