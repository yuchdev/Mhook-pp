# 01 - Create the Rust target app (cargo project)

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Stand up `examples/targets/rust/` as a minimal cargo binary crate showing
the same three-call `MessageBoxA` sequence as the C and C++ target apps,
with no hooking logic yet — task 02 adds the FFI-based hook. `MessageBoxA`
is declared by hand via `extern "system"` (matching milestone 0009's
documented choice of hand-written declarations over an external crate,
unless that milestone chose the `windows`/`winapi` crate instead, in which
case this task follows the same choice for consistency).

## Files

- **Create** `examples/targets/rust/Cargo.toml`:
  ```toml
  [package]
  name = "mhook-example-target-rust"
  version = "0.1.0"
  edition = "2021"

  [[bin]]
  name = "mhook-example-target-rust"
  path = "src/main.rs"
  ```
- **Create** `examples/targets/rust/src/main.rs`:
  ```rust
  use std::ffi::CString;
  use std::ptr;

  #[link(name = "user32")]
  extern "system" {
      fn MessageBoxA(hwnd: *mut std::ffi::c_void, text: *const i8, caption: *const i8, utype: u32) -> i32;
  }

  fn show(text: &str) {
      let text_c = CString::new(text).unwrap();
      let caption_c = CString::new("mhook Rust target").unwrap();
      unsafe { MessageBoxA(ptr::null_mut(), text_c.as_ptr(), caption_c.as_ptr(), 0) };
  }

  fn main() {
      println!("Showing dialog #1 (pre-hook)...");
      show("Original text");

      println!("(task 02 will install a hook here)");
      show("Original text");

      println!("(task 02 will remove the hook here)");
      show("Original text");
  }
  ```

## Functions and Classes

- `show` - a small helper wrapping the raw `MessageBoxA` FFI call with
  `CString` conversion; `main` only calls `show`, no hooking logic yet.

## Constraints

- No `Mhook_SetHook`/`Mhook_Unhook` FFI declarations yet — this task is
  pure scaffolding, mirroring stories 01.0/02.0's task 01 pattern.
- Follows whichever of "hand-written `extern "system"`" or "the
  `windows`/`winapi` crate" milestone 0009 already chose for
  `examples/rust/hook_example/`, rather than introducing a second
  convention.

## Success criteria

- [ ] `cargo build` inside `examples/targets/rust/` succeeds with no
      `mhook`-related linking yet (this binary doesn't need `mhook.lib`
      until task 02).
- [ ] Running the built executable manually shows three identical dialogs
      reading "Original text".
