# Story 03.0 - Rust target application

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** [docs/roadmap/0009-documentation-and-examples/02.0-multi-language-examples/03-write-rust-example.md](/docs/roadmap/0009-documentation-and-examples/02.0-multi-language-examples/03-write-rust-example.md) (reuses its FFI/linking pattern)

## Scope

Add `examples/targets/rust/`, a standalone cargo-built Rust executable
that calls `MessageBoxA` and hooks it through hand-written `extern "C"`
FFI bindings to `mhook`'s C ABI — the same linking approach (`build.rs`
emitting `cargo:rustc-link-lib`, or documented manual linking) milestone
0009's `examples/rust/hook_example/` already established, reused here
rather than re-decided from scratch. This is the story that matters most
for the milestone's stated rationale: rustc/LLVM's function-prologue
codegen is a genuinely different input to `mhook`'s disassembler-driven
trampoline than anything MSVC produces, so a hook succeeding here is real
evidence the hooking engine generalizes beyond its own toolchain.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Create the Rust target app (cargo project)](01-create-rust-target-app-cargo-project.md) | ⬜ Not started | 02 |
| 02 | [Hook MessageBoxA via FFI](02-hook-messageboxa-via-ffi.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- Hooks the function `MessageBoxA` resolves to **as called from the Rust
  binary's own `main`**, not a copy of the C target's compiled code — the
  point is testing rustc/LLVM-compiled call-site and prologue shape, which
  only happens if the call genuinely originates from Rust-compiled code.
- Reuses milestone 0009's established linking decision (`build.rs` vs.
  manual) rather than re-deciding it — if milestone 0009 chose `build.rs`,
  this story's `Cargo.toml`/`build.rs` follows the same shape with the
  target updated to this new binary.
- No Rust toolchain is added to CI (same non-goal as milestone 0009's
  Rust example) — verified by documented manual steps only.

## Files or directories created or modified by this story

- `examples/targets/rust/Cargo.toml` (new)
- `examples/targets/rust/src/main.rs` (new)
- `examples/targets/rust/build.rs` (new, if the build-script-driven
  linking approach is reused from milestone 0009)
- `examples/targets/rust/README.md` (new — manual build/run steps)
