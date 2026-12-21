# 03 - Write the Rust example

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write a minimal Rust crate at `examples/rust/hook_example/` demonstrating `mhook`'s C ABI from Rust via `extern "C"` FFI declarations of `Mhook_SetHook`/`Mhook_Unhook`, hooking a safe, well-known Windows API (`Sleep` or `MessageBeep`) and printing proof the hook fired. Document, in the crate's README, exactly how the crate links against the prebuilt `mhook.lib` — via a `build.rs` emitting `cargo:rustc-link-lib` (preferred, if feasible without excessive build-script complexity) or via documented manual linker-flag steps if not — since this project does not ship a Rust-native crate, only FFI bindings to the existing C ABI.

## Files

- **Create** `examples/rust/hook_example/Cargo.toml`: a minimal binary crate manifest, no external dependencies beyond the Windows FFI needs (the `windows` or `winapi` crate may be used for Windows type definitions, or raw `extern "system"` declarations may be hand-written — document the choice).
- **Create** `examples/rust/hook_example/src/main.rs`: illustrative shape (spec sketch, not committed code):

  ```rust
  use std::os::raw::c_void;

  #[link(name = "mhook")]
  extern "C" {
      fn Mhook_SetHook(pp_system_function: *mut *mut c_void, p_hook_function: *mut c_void) -> i32;
      fn Mhook_Unhook(pp_hooked_function: *mut *mut c_void) -> i32;
  }

  // Windows Sleep() via raw extern "system" (or the windows/winapi crate).
  extern "system" {
      fn Sleep(dw_milliseconds: u32);
  }

  static mut ORIGINAL_SLEEP: *mut c_void = Sleep as *mut c_void;

  unsafe extern "system" fn hooked_sleep(dw_milliseconds: u32) {
      println!("[hook fired] Sleep({dw_milliseconds}) intercepted");
      let original: extern "system" fn(u32) = std::mem::transmute(ORIGINAL_SLEEP);
      original(dw_milliseconds);
  }

  fn main() {
      unsafe {
          let ok = Mhook_SetHook(
              std::ptr::addr_of_mut!(ORIGINAL_SLEEP),
              hooked_sleep as *mut c_void,
          );
          assert!(ok != 0, "Mhook_SetHook failed");

          println!("Calling Sleep(100) through the hook...");
          Sleep(100);

          let ok = Mhook_Unhook(std::ptr::addr_of_mut!(ORIGINAL_SLEEP));
          assert!(ok != 0, "Mhook_Unhook failed");

          println!("Calling Sleep(100) after unhook (should not print [hook fired])...");
          Sleep(100);
      }
  }
  ```

- **Create** `examples/rust/hook_example/build.rs` (if the chosen linking approach is build-script-driven): emits `println!("cargo:rustc-link-search=native=<path-to-built mhook.lib>");` and `println!("cargo:rustc-link-lib=static=mhook");` (or `dylib=mhook` if `mhook` is built as a DLL) — document in the README exactly which build configuration/path this expects, since it must point at a build directory produced by the project's own CMake build, not a published package.
- **Create** `examples/rust/hook_example/README.md`: exact `cargo build`/linker-flag steps, explicitly documenting that this crate is manually build-verified (no Rust toolchain in CI, per this milestone's non-goals), including the precise commands a reader must run (e.g. build `mhook` first via CMake, then set `MHOOK_LIB_DIR` or equivalent before `cargo build`, or run with `RUSTFLAGS="-L <path>"` if linking manually instead of via `build.rs`).

## Functions and Classes

- `hooked_sleep` (or the `MessageBeep` equivalent): the `extern "system"` hook callback, printing proof of interception before calling through to the original function pointer.
- `main`: installs the hook via the `Mhook_SetHook` FFI declaration, exercises it, unhooks via `Mhook_Unhook`, exercises again to prove restoration.
- `build.rs`'s build script logic (if used): locates the built `mhook.lib` and emits the correct `cargo:rustc-link-lib`/`cargo:rustc-link-search` directives — one-line purpose: let `cargo build` link against the CMake-built static/import library without the developer hand-editing linker flags.

## Constraints

- Declares `Mhook_SetHook`/`Mhook_Unhook` via `extern "C"` matching the exact finalized C ABI signatures from milestone 0006's `mhook.h` (`BOOL Mhook_SetHook(PVOID*, PVOID)`, `BOOL Mhook_Unhook(PVOID*)`) — the Rust FFI types must map correctly (`BOOL` as `i32`/`c_int`, `PVOID`/`PVOID*` as raw pointers).
- This story produces a local example crate only — no `-sys` crate is published to crates.io, and no attempt is made to make `mhook` a Rust-native library.
- The linking approach (build.rs-automated vs. manual) is explicitly stated as a decision in the README, with the reasoning for whichever is chosen (e.g. "a build.rs is used because the CMake build output path is deterministic enough to locate automatically" or "manual linking is documented instead because the CMake output path varies by generator/config and automating it reliably is out of scope for an example").
- Hooks `Sleep` or another equally safe, well-known API — never `NtOpenProcess`.
- No Rust toolchain is added to CI — the workflow created in milestone 0005 never added one, and milestone 0008's narrower formatting/lint-gate scope does not add one either — this example's correctness is verified by documented manual steps only (task 04 records this verification).

## Success criteria

- [ ] `examples/rust/hook_example/` contains a buildable Cargo crate whose `main.rs` declares and calls `Mhook_SetHook`/`Mhook_Unhook` via `extern "C"` FFI.
- [ ] Running `cargo build` followed by the documented run step, after first building `mhook` via CMake per the README's instructions, produces a working executable that prints a hook-fired message while hooked and none after unhook.
- [ ] `examples/rust/hook_example/README.md` states explicitly whether linking is `build.rs`-automated or manual, with exact commands either way, and states explicitly that this example is manually build-verified rather than CI-automated.
