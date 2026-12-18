# 01 - Write the C example

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write `examples/c/hook_example.c`, a small standalone C program that uses `Mhook_SetHook`/`Mhook_Unhook` from `mhook.h` directly (no C++ wrapper) to hook a safe, well-known Windows API — `Sleep` is suggested — and prints proof the hook fired (e.g. a message from the hook callback before calling through to the original), then unhooks and prints proof the original behavior is restored. Add a companion `examples/c/README.md` with exact build/run instructions and a short explanation of what the example demonstrates (the plain C ABI's standalone usability).

## Files

- **Create** `examples/c/hook_example.c`: illustrative shape (spec sketch, not committed code):

  ```c
  #include <windows.h>
  #include <stdio.h>
  #include <mhook/mhook.h>

  typedef VOID (WINAPI *Sleep_t)(DWORD);
  static Sleep_t g_pOriginalSleep = Sleep;

  VOID WINAPI HookedSleep(DWORD dwMilliseconds) {
      printf("[hook fired] Sleep(%lu) intercepted\n", dwMilliseconds);
      g_pOriginalSleep(dwMilliseconds);
  }

  int main(void) {
      if (!Mhook_SetHook((PVOID*)&g_pOriginalSleep, (PVOID)HookedSleep)) {
          fprintf(stderr, "Mhook_SetHook failed\n");
          return 1;
      }

      printf("Calling Sleep(100) through the hook...\n");
      Sleep(100);

      if (!Mhook_Unhook((PVOID*)&g_pOriginalSleep)) {
          fprintf(stderr, "Mhook_Unhook failed\n");
          return 1;
      }

      printf("Calling Sleep(100) after unhook (should not print [hook fired])...\n");
      Sleep(100);

      return 0;
  }
  ```

- **Create** `examples/c/README.md`: build/run instructions, e.g. `cmake --build build --target hook_example_c` then `build/.../hook_example_c.exe`, with the expected console output documented.

## Functions and Classes

- `HookedSleep`: the hook callback, printing proof of interception before calling through to the real `Sleep`.
- `main`: installs the hook via `Mhook_SetHook`, exercises it, unhooks via `Mhook_Unhook`, exercises again to prove restoration.

## Constraints

- Uses `Mhook_SetHook`/`Mhook_Unhook` only — no `#include <mhook/mhook.hpp>`, since this example specifically proves the plain C ABI stands alone.
- Hooks `Sleep` (or another equally safe, well-known API such as `MessageBeep`) — never `NtOpenProcess` or anything requiring process-inspection privileges.
- Must compile as C (not silently rely on being compiled as C++) — the example's build target should use a C compiler mode to genuinely exercise the ABI as a C consumer would.

## Success criteria

- [ ] `examples/c/hook_example.c` compiles cleanly as C against `mhook.h` and links against the `mhook` library.
- [ ] Running the built executable prints a hook-fired message while hooked and no such message after `Mhook_Unhook` is called, demonstrating both install and restore.
- [ ] `examples/c/README.md` gives exact, copy-pasteable build/run commands that work from a clean checkout.
