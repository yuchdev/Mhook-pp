# 02 - Hook MessageBoxA via the C ABI

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add the actual hook: before the second `MessageBoxA` call in
`examples/targets/c/main.c`, call `Mhook_SetHook` to redirect `MessageBoxA`
to a local `HookedMessageBoxA` that rewrites `lpText` to `"Hooked text!"`
before forwarding to the real function (via the trampoline pointer
`Mhook_SetHook` writes back); before the third call, call `Mhook_Unhook` to
restore the original. Each call also prints to stdout which text it's
about to show, so the console transcript alone (without reading the dialog
boxes) already proves the hook fired and was removed correctly.

## Files

- **Modify** `examples/targets/c/main.c`:
  ```c
  #include <mhook/mhook.h>
  #include <windows.h>
  #include <stdio.h>

  typedef int (WINAPI *MESSAGEBOXA_FN)(HWND, LPCSTR, LPCSTR, UINT);
  static MESSAGEBOXA_FN g_OriginalMessageBoxA = MessageBoxA;

  static int WINAPI HookedMessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType) {
      printf("[hook fired] original text was: %s\n", lpText);
      return g_OriginalMessageBoxA(hWnd, "Hooked text!", lpCaption, uType);
  }

  int main(void) {
      printf("Showing dialog #1 (pre-hook): \"Original text\"\n");
      MessageBoxA(NULL, "Original text", "mhook C target", MB_OK);

      printf("Installing hook...\n");
      if (!Mhook_SetHook((PVOID *)&g_OriginalMessageBoxA, (PVOID)HookedMessageBoxA)) {
          fprintf(stderr, "Mhook_SetHook failed\n");
          return 1;
      }
      printf("Showing dialog #2 (hooked): expect \"Hooked text!\"\n");
      MessageBoxA(NULL, "Original text", "mhook C target", MB_OK);

      printf("Removing hook...\n");
      if (!Mhook_Unhook((PVOID *)&g_OriginalMessageBoxA)) {
          fprintf(stderr, "Mhook_Unhook failed\n");
          return 1;
      }
      printf("Showing dialog #3 (post-unhook): \"Original text\"\n");
      MessageBoxA(NULL, "Original text", "mhook C target", MB_OK);
      return 0;
  }
  ```
- **Modify** `examples/targets/c/CMakeLists.txt`: add
  `target_link_libraries(${TARGET} PRIVATE mhook user32)` and
  `add_dependencies(${TARGET} mhook)`.

## Functions and Classes

- `HookedMessageBoxA` - the hook callback; rewrites `lpText`, logs the
  original text, forwards to the real function through the trampoline.
- `main` - drives the before/hooked/after sequence, printing and showing
  one dialog for each phase.

## Constraints

- Call through `g_OriginalMessageBoxA` (the trampoline `Mhook_SetHook`
  rewrote), never a second, separate `GetProcAddress("MessageBoxA")` —
  calling the stale original address instead of the trampoline is the
  classic in-process-hooking bug this constraint exists to prevent.
- `HookedMessageBoxA`'s signature matches `MessageBoxA`'s exactly
  (calling convention, parameter types, return type) — a mismatched
  signature here would not just be a style issue, it would corrupt the
  stack on some calling conventions.

## Success criteria

- [ ] Running the built executable manually shows dialog #1 reading
      "Original text", dialog #2 reading "Hooked text!", and dialog #3
      reading "Original text" again.
- [ ] The console transcript shows `[hook fired] original text was:
      Original text` exactly once, between the "Installing hook..." and
      "Removing hook..." lines.
- [ ] `Mhook_SetHook` and `Mhook_Unhook` are each called exactly once.
