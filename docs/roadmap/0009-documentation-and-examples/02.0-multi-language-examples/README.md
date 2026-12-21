# Story 02.0 - Multi-language usage examples (C, C++, Rust)

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Milestone 0006 (needs the finalized `mhook.h` C ABI and `mhook.hpp` C++20 wrapper to write against) — see [docs/roadmap/0006-mhook-public-api/plan.md](/docs/roadmap/0006-mhook-public-api/plan.md)

## Scope

This story creates three small, standalone usage examples demonstrating `mhook`'s public API from three different language surfaces: `examples/c/hook_example.c` (calls `Mhook_SetHook`/`Mhook_Unhook` directly — the plain C ABI, no C++ wrapper), `examples/cpp/hook_example.cpp` (uses `mhook::Hook`/`mhook::SetHook` from `mhook.hpp`, demonstrating RAII auto-unhook), and `examples/rust/hook_example/` (a minimal Rust crate with an `extern "C"` FFI declaration of `Mhook_SetHook`/`Mhook_Unhook`, documenting whether it links the prebuilt `mhook.lib` via a `build.rs` + `cargo:rustc-link-lib` or via manual linking steps, since this project does not produce a Rust-native crate — only FFI bindings to the C ABI). Each example hooks a small, safe, well-known Windows API (e.g. `Sleep` or `MessageBeep`) and prints proof the hook fired, with a short companion README explaining how to build and run it. This story proceeds independently of story 01.0 (architecture docs); both feed into story 03.0.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Write the C example](01-write-c-example.md) | ⬜ Not started | 04 |
| 02 | [Write the C++ example](02-write-cpp-example.md) | ⬜ Not started | 04 |
| 03 | [Write the Rust example](03-write-rust-example.md) | ⬜ Not started | 04 |
| 04 | [Tests](04-tests.md) | ⬜ Not started | - |

## Key constraints

- The C example must use only `Mhook_SetHook`/`Mhook_Unhook` from `mhook.h` directly — no inclusion of `mhook.hpp`, proving the plain C ABI is independently consumable.
- The C++ example must use `mhook::Hook`/`mhook::SetHook` from `mhook.hpp` — not the raw C ABI — specifically to demonstrate RAII auto-unhook (the hook object going out of scope restores the original function without an explicit unhook call).
- The Rust example declares `Mhook_SetHook`/`Mhook_Unhook` via `extern "C"` FFI bindings against the prebuilt `mhook.lib`; this story does not produce a Rust-native reimplementation or a `-sys` crate published to crates.io, only a local example crate.
- Every example hooks a small, safe, well-known Windows API — `Sleep` or `MessageBeep` are suggested — never `NtOpenProcess` or anything requiring elevated privileges or process inspection, so any reader can build and run the examples without special setup.
- Each example directory gets its own short README (`examples/c/README.md`, `examples/cpp/README.md`, `examples/rust/hook_example/README.md`) with exact build/run commands.
- Per this milestone's non-goals, the Rust example's CI verification (or lack thereof) is Rust-toolchain-free: no `.github/workflows/` change adds a Rust build step. The C and C++ examples, by contrast, are added as a compile-and-run smoke step to the CI matrix already established in milestone 0005 (and extended with lint gates in milestone 0008), since they are pure MSVC/CMake.

## Files or directories created or modified by this story

- `examples/c/hook_example.c`, `examples/c/README.md` (new)
- `examples/cpp/hook_example.cpp`, `examples/cpp/README.md` (new)
- `examples/rust/hook_example/Cargo.toml`, `examples/rust/hook_example/src/main.rs`, `examples/rust/hook_example/build.rs` (if linking is automated), `examples/rust/hook_example/README.md` (new)
- `examples/CMakeLists.txt` (new, or additions to the root `CMakeLists.txt`, wiring the C and C++ examples into the build so the CI workflow already running from milestone 0005 can compile-and-run them as a smoke step)
