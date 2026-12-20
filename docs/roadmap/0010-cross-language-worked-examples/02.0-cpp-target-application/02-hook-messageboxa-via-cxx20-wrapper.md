# 02 - Hook MessageBoxA via the C++20 wrapper

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add the hook using `mhook::SetHook`/`mhook::Hook`, scoped to an inner block
so the `Hook`'s destructor fires (and calls `Mhook_Unhook` internally)
before the third dialog is shown — with no explicit unhook call written in
this file at all. This is the one, deliberate behavioral difference from
story 01.0's C target app.

## Files

- **Modify** `examples/targets/cpp/main.cpp`:
  ```cpp
  #include <mhook/mhook.hpp>
  #include <windows.h>
  #include <iostream>

  using MessageBoxAFn = int(WINAPI*)(HWND, LPCSTR, LPCSTR, UINT);
  static MessageBoxAFn g_OriginalMessageBoxA = MessageBoxA;

  int WINAPI HookedMessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType) {
      std::cout << "[hook fired] original text was: " << lpText << "\n";
      return g_OriginalMessageBoxA(hWnd, "Hooked text!", lpCaption, uType);
  }

  int main() {
      std::cout << "Showing dialog #1 (pre-hook): \"Original text\"\n";
      MessageBoxA(nullptr, "Original text", "mhook C++ target", MB_OK);

      {
          std::cout << "Installing hook (RAII-scoped)...\n";
          auto result = mhook::SetHook(
              reinterpret_cast<PVOID*>(&g_OriginalMessageBoxA),
              reinterpret_cast<PVOID>(HookedMessageBoxA));
          if (!result) {
              std::cerr << "mhook::SetHook failed\n";
              return 1;
          }
          mhook::Hook hook{std::move(*result)};

          std::cout << "Showing dialog #2 (hooked): expect \"Hooked text!\"\n";
          MessageBoxA(nullptr, "Original text", "mhook C++ target", MB_OK);
      }  // hook's destructor runs here: Mhook_Unhook is called automatically.
      std::cout << "Hook scope exited; hook was removed automatically.\n";

      std::cout << "Showing dialog #3 (post-unhook): \"Original text\"\n";
      MessageBoxA(nullptr, "Original text", "mhook C++ target", MB_OK);
      return 0;
  }
  ```
- **Modify** `examples/targets/cpp/CMakeLists.txt`: add
  `target_link_libraries(${TARGET} PRIVATE mhook user32)` and
  `add_dependencies(${TARGET} mhook)`.

## Functions and Classes

- `HookedMessageBoxA` - the hook callback, same shape as story 01.0's.
- `main` - installs the hook inside an inner scope, relies on `mhook::Hook`'s
  destructor for cleanup instead of calling `Mhook_Unhook`/any explicit
  unhook method.

## Constraints

- No call to `Mhook_Unhook` or any `Hook`-level unhook method appears
  anywhere in this file — the whole point is that RAII does it.
- `mhook::SetHook`'s returned `std::expected` is checked before
  constructing/using the `Hook` — an unchecked `*result` on failure would
  be undefined behavior, not just a missed error message.

## Success criteria

- [ ] Running the built executable manually shows the same three-dialog
      text sequence as story 01.0 ("Original text", "Hooked text!",
      "Original text").
- [ ] The console transcript includes "Hook scope exited; hook was removed
      automatically." printed after the inner block, before dialog #3.
- [ ] `grep -c Mhook_Unhook examples/targets/cpp/main.cpp` reports `0`.
