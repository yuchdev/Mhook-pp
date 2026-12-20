# 02 - Hook MessageBoxA via FFI

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add `extern "C"` FFI declarations of `Mhook_SetHook`/`Mhook_Unhook`
(matching milestone 0009's `examples/rust/hook_example/` exactly, down to
the type mapping) and use them to hook `MessageBoxA` around the second
`show()` call, exactly mirroring the C and C++ target apps' before/hooked/
after structure. Link against the CMake-built `mhook` static/import
library using whichever of `build.rs`-automated or manually-documented
linking milestone 0009 already settled on.

## Files

- **Modify** `examples/targets/rust/src/main.rs`:
  ```rust
  use std::ffi::{c_void, CString};
  use std::ptr;

  #[link(name = "user32")]
  extern "system" {
      fn MessageBoxA(hwnd: *mut c_void, text: *const i8, caption: *const i8, utype: u32) -> i32;
  }

  #[link(name = "mhook")]
  extern "C" {
      fn Mhook_SetHook(pp_system_function: *mut *mut c_void, p_hook_function: *mut c_void) -> i32;
      fn Mhook_Unhook(pp_hooked_function: *mut *mut c_void) -> i32;
  }

  static mut ORIGINAL_MESSAGE_BOX_A: Option<unsafe extern "system" fn(*mut c_void, *const i8, *const i8, u32) -> i32> = None;

  unsafe extern "system" fn hooked_message_box_a(hwnd: *mut c_void, text: *const i8, caption: *const i8, utype: u32) -> i32 {
      println!("[hook fired] original text pointer was: {:?}", text);
      let hooked = CString::new("Hooked text!").unwrap();
      (ORIGINAL_MESSAGE_BOX_A.unwrap())(hwnd, hooked.as_ptr(), caption, utype)
  }

  fn show(text: &str) {
      let text_c = CString::new(text).unwrap();
      let caption_c = CString::new("mhook Rust target").unwrap();
      unsafe { MessageBoxA(ptr::null_mut(), text_c.as_ptr(), caption_c.as_ptr(), 0) };
  }

  fn main() {
      println!("Showing dialog #1 (pre-hook): \"Original text\"");
      show("Original text");

      unsafe {
          ORIGINAL_MESSAGE_BOX_A = Some(MessageBoxA);
          println!("Installing hook...");
          let ok = Mhook_SetHook(
              (&mut ORIGINAL_MESSAGE_BOX_A as *mut _) as *mut *mut c_void,
              hooked_message_box_a as *mut c_void,
          );
          assert_ne!(ok, 0, "Mhook_SetHook failed");

          println!("Showing dialog #2 (hooked): expect \"Hooked text!\"");
          show("Original text");

          println!("Removing hook...");
          let ok = Mhook_Unhook((&mut ORIGINAL_MESSAGE_BOX_A as *mut _) as *mut *mut c_void);
          assert_ne!(ok, 0, "Mhook_Unhook failed");
      }

      println!("Showing dialog #3 (post-unhook): \"Original text\"");
      show("Original text");
  }
  ```
  (Illustrative spec sketch — the exact `static mut` function-pointer
  storage pattern above has well-known soundness sharp edges in real Rust;
  the implementer should confirm the final shape against whatever idiom
  milestone 0009's own Rust example already settled on for storing/
  swapping the original-function pointer, to keep both examples
  consistent.)
- **Modify** `examples/targets/rust/build.rs` (or document manual linking,
  whichever milestone 0009 chose): point at the CMake-built `mhook`
  library the same way `examples/rust/hook_example/build.rs` does.

## Functions and Classes

- `hooked_message_box_a` - the hook callback, same behavior as the C/C++
  versions: logs, rewrites the text, forwards through the stored original
  function pointer.
- `main` - installs the hook via the `Mhook_SetHook` FFI call around the
  second `show()`, removes it via `Mhook_Unhook` before the third.

## Constraints

- FFI type mapping matches milestone 0009's Rust example exactly: `BOOL`
  as `i32`/`c_int`, `PVOID`/`PVOID*` as raw pointers — no divergent
  convention introduced for this second Rust example.
- Must link against the same `mhook` build artifact the C and C++ target
  apps in this milestone link against — not a separately rebuilt copy —
  so a single `cmake --build` output is reused by all three.

## Success criteria

- [ ] Running the built executable manually shows the same three-dialog
      text sequence as stories 01.0/02.0.
- [ ] The console prints `[hook fired] original text pointer was: ...`
      exactly once, between "Installing hook..." and "Removing hook...".
- [ ] `Mhook_SetHook` and `Mhook_Unhook` FFI calls both return a nonzero
      (`TRUE`) result.
