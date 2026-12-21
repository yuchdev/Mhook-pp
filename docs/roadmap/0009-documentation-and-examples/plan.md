# Milestone 0009 - Documentation: Architecture and Multi-Language Examples

This is the final milestone of the C++20 rewrite roadmap. It writes the per-library architecture documentation and the C/C++/Rust usage examples the user requires, and refreshes the top-level `README.md`/`CLAUDE.md` to describe the new `disasm/`/`mhook/`/`mhook-test-app/` repository layout instead of the pre-rewrite `mhook/disasm-lib`, `mhook/mhook-lib`, `test-application` paths. It documents the finished rewrite rather than changing any of it.

This milestone depends on milestones 0006 and 0007: it needs the finalized public API (`mhook.h`/`mhook.hpp` from 0006) and the e2e harness mode (from 0007) to exist so the architecture docs and examples describe real, shipped behavior rather than a moving target. It can reasonably start once those two land, even if milestone 0008's CI polish (static analysis/formatting gates) is still in progress, since documentation content does not depend on CI being green — only story 02.0's example-compilation smoke step benefits from the CI workflow already existing (from milestone 0005) to add a step to; milestone 0008 merely layers narrower formatting/lint gates on top of that same workflow.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-per-library-architecture-docs/README.md) | Per-library architecture documentation | Documentation | `docs/architecture/disasm.md`, `docs/architecture/disasm-pp.md`, `docs/architecture/mhook.md`, `docs/architecture/mhook-test-app.md` |
| [02.0](./02.0-multi-language-examples/README.md) | Multi-language usage examples (C, C++, Rust) | Documentation + examples | `examples/c/`, `examples/cpp/`, `examples/rust/` with companion READMEs |
| [03.0](./03.0-readme-and-layout-refresh/README.md) | Top-level README and repo-layout docs refresh | Documentation | Updated root `README.md`, `CLAUDE.md`, retired/redirected `ARCHITECTURE.md` |

## Rationale

The existing root `ARCHITECTURE.md` documents only `mhook`, at a depth this milestone must match and then split four ways, updating every internal detail for the new C++20 structures (RAII critical section, span-based byte buffers, Win32 API seams) introduced in milestones 0003 and 0005, and for the new `disasm-pp` wrapper target (milestone 0004) that did not exist when `ARCHITECTURE.md` was originally written. Without this milestone, the finished rewrite would ship with documentation that still describes the pre-rewrite raw-pointer internals and references deleted paths (`mhook/disasm-lib`, `mhook/mhook-lib`, `test-application`, the `mhook_example` target name) — actively misleading to anyone reading `README.md`/`CLAUDE.md`/`ARCHITECTURE.md` after the rewrite lands. The multi-language examples exist because the user explicitly asked for usage examples in C, C++, and Rust against the finalized public API: the C example proves the plain C ABI (`mhook.h`) is usable standalone, the C++ example proves the RAII wrapper (`mhook.hpp`) from milestone 0006 works as intended outside the library's own test suite, and the Rust example proves (and documents) that the C ABI is FFI-friendly from a non-C/C++ consumer, which is the strongest possible signal that `mhook.h`'s surface is a stable, exportable contract rather than an implementation detail.

## Key constraints

- Architecture docs (story 01.0) must describe the actual post-rewrite C++20 internals from milestones 0003-0006 (RAII critical section, span-based byte buffers, Win32 API seams for thread suspension/`VirtualProtect`) — not the pre-rewrite raw-pointer design the current root `ARCHITECTURE.md` describes.
- Exactly four architecture docs are produced, one per root-level target (`disasm`, `disasm-pp`, `mhook`, `mhook-test-app`), splitting and expanding the existing single `ARCHITECTURE.md`'s content rather than leaving it as one undifferentiated file. `disasm.md` documents `disasm` as unmodified beyond milestone 0001's relocation; `disasm-pp.md` is net-new content with no counterpart in the pre-rewrite `ARCHITECTURE.md`, since the target itself did not exist before milestone 0004.
- The C example (`examples/c/hook_example.c`) calls `Mhook_SetHook`/`Mhook_Unhook` directly — the plain C ABI, no C++ wrapper — to prove that surface is independently usable.
- The C++ example (`examples/cpp/hook_example.cpp`) uses `mhook::Hook`/`mhook::SetHook` from `mhook.hpp`, demonstrating RAII auto-unhook, not the raw C ABI.
- The Rust example documents (rather than fully automates in CI) how `extern "C"` FFI bindings link against the prebuilt `mhook.lib` — a Rust toolchain is explicitly out of scope for CI: the workflow created in milestone 0005 never added one, and milestone 0008's narrower formatting/lint-gate scope does not add one either, so this example's verification is manual-build-documented, not automated.
- Every hooked API in every example must be a small, safe, well-known Windows call (e.g. `Sleep` or `MessageBeep`) — none of the examples hook `NtOpenProcess` or anything requiring elevated process-inspection privileges, keeping the examples trivially runnable by anyone.
- The README/CLAUDE.md refresh (story 03.0) must leave zero references anywhere in `README.md`, `CLAUDE.md`, or `ARCHITECTURE.md` to the pre-rewrite paths (`mhook/disasm-lib`, `mhook/mhook-lib`, `test-application`) or the pre-rewrite target name `mhook_example`.

## Non-goals

- No CI automation for the Rust example — adding a Rust toolchain to GitHub Actions is explicitly out of scope for this milestone, and no toolchain was added by the CI workflow milestone 0005 created or by milestone 0008's narrower formatting/lint-gate scope either; the Rust example is verified by documented manual build steps only.
- No new public API surface — this milestone documents and demonstrates the API finalized in milestone 0006; it does not request or make any change to `mhook.h`/`mhook.hpp`.
- No change to `disasm/`, `disasm-pp/`, `mhook/`, or `mhook-test-app/` source code — this milestone is documentation and example code under `docs/` and `examples/` only (examples are new, separate, minimal programs, not modifications to the libraries themselves).
- No translation of documentation into languages other than English.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Per-library architecture docs"] --> C["Story 03.0<br/>README/CLAUDE.md/ARCHITECTURE.md refresh"]
  B["Story 02.0<br/>Multi-language examples (C/C++/Rust)"] --> C
  C --> M["Milestone exit:<br/>disasm, disasm-pp, mhook, mhook-test-app each have a dedicated<br/>architecture doc; working C/C++ examples exist (Rust documented);<br/>README/CLAUDE.md/ARCHITECTURE.md have zero stale references<br/>to the pre-rewrite layout"]
```
