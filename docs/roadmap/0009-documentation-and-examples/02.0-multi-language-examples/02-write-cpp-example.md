# 02 - Write the C++ example

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write `examples/cpp/hook_example.cpp`, a small standalone C++20 program that uses `mhook::Hook`/`mhook::SetHook` from `mhook.hpp` to hook a safe, well-known Windows API — `MessageBeep` is suggested, for variety from the C example's `Sleep` — demonstrating RAII auto-unhook: the hook is installed in a scope, exercised, and the scope exits without an explicit unhook call, after which the example proves the original behavior was restored anyway. Add a companion `examples/cpp/README.md` with exact build/run instructions.

## Files

- **Create** `examples/cpp/hook_example.cpp`: illustrative shape (spec sketch, not committed code):

  ```cpp
  #include <windows.h>
  #include <mhook/mhook.hpp>
  #include <iostream>

  using MessageBeep_t = BOOL(WINAPI*)(UINT);
  MessageBeep_t g_pOriginalMessageBeep = ::MessageBeep;

  BOOL WINAPI HookedMessageBeep(UINT uType) {
      std::cout << "[hook fired] MessageBeep(" << uType << ") intercepted\n";
      return g_pOriginalMessageBeep(uType);
  }

  void RunHookedInScope() {
      // mhook::Hook ctor calls mhook::SetHook; destructor auto-unhooks
      // when this function returns -- no explicit Mhook_Unhook call.
      mhook::Hook hook{reinterpret_cast<PVOID&>(g_pOriginalMessageBeep),
                        reinterpret_cast<PVOID>(&HookedMessageBeep)};
      if (!hook) {
          std::cerr << "mhook::SetHook failed\n";
          return;
      }

      std::cout << "Calling MessageBeep through the hook...\n";
      ::MessageBeep(MB_OK);
  } // <-- hook auto-unhooks here via ~Hook()

  int main() {
      RunHookedInScope();

      std::cout << "Calling MessageBeep after scope exit "
                   "(should not print [hook fired])...\n";
      ::MessageBeep(MB_OK);

      return 0;
  }
  ```

- **Create** `examples/cpp/README.md`: build/run instructions, e.g. `cmake --build build --target hook_example_cpp` then `build/.../hook_example_cpp.exe`, with expected console output documented, calling out that the RAII unhook happens automatically at scope exit (no manual `Mhook_Unhook`/`hook.Unhook()` call appears in `main`).

## Functions and Classes

- `HookedMessageBeep`: the hook callback, printing proof of interception before calling through to the real `MessageBeep`.
- `RunHookedInScope`: installs the hook via `mhook::Hook`'s constructor, exercises it, and relies on the destructor to unhook at scope exit — the RAII demonstration.
- `main`: calls `RunHookedInScope`, then exercises `MessageBeep` again afterward to prove the hook was actually removed.

## Constraints

- Uses `mhook::Hook` (or `mhook::SetHook`) from `mhook.hpp` — not the raw `Mhook_SetHook`/`Mhook_Unhook` C ABI — since this example specifically demonstrates the RAII wrapper's value.
- No explicit unhook call appears anywhere in the example's `main`/scope functions — the unhook must happen purely via RAII destruction, which is the entire point of this example.
- Hooks `MessageBeep` (or another equally safe, well-known API) — never `NtOpenProcess`.
- Compiles under C++20 with `/W4 /WX` clean, consistent with the toolchain baseline from milestone 0002.

## Success criteria

- [ ] `examples/cpp/hook_example.cpp` compiles cleanly under C++20 `/W4 /WX` against `mhook.hpp` and links against the `mhook` library.
- [ ] Running the built executable prints a hook-fired message while the `mhook::Hook` object is in scope, and no such message after the scope exits, with no explicit unhook call present in the source.
- [ ] `examples/cpp/README.md` gives exact, copy-pasteable build/run commands that work from a clean checkout.
