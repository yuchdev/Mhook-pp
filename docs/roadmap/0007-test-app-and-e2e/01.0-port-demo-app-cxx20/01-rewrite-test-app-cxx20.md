# 01 - Rewrite the test app in C++20

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite `mhook-test-app/src/mhook-test-application.cpp` from its current C/C++03-ish style into idiomatic C++20 — RAII resource management, `<span>`/`<string_view>` where buffers are passed around, `enum class` for any local status codes, range-based loops, and `mhook::Hook` / `mhook::SetHook` from `include/mhook/mhook.hpp` in place of raw `Mhook_SetHook` / `Mhook_Unhook` calls wherever the existing control flow allows a direct RAII substitution — while keeping every hooked function, every hook/unhook call site's timing, and every printed line identical in substance to today's demo. This task produces the rewritten source; task 02 is responsible for confirming no manual-demo behavior drifted, and task 03 is the story's closeout diff against the milestone-0001 baseline.

## Files

- **Modify** `mhook-test-app/src/mhook-test-application.cpp`: full C++20 rewrite of the existing 224-line demo. Illustrative shape of the hook-installation change (not committed code, a spec sketch):

  ```cpp
  // Before (raw C ABI):
  PVOID pOrigNtOpenProcess = NULL;
  *(PVOID*)&pOrigNtOpenProcess = GetProcAddress(hNtDll, "NtOpenProcess");
  Mhook_SetHook(&pOrigNtOpenProcess, (PVOID)HookedNtOpenProcess);
  // ... later ...
  Mhook_Unhook(&pOrigNtOpenProcess);

  // After (C++20, dogfooding mhook.hpp):
  auto pOrigNtOpenProcess = reinterpret_cast<NtOpenProcess_t>(
      ::GetProcAddress(hNtDll, "NtOpenProcess"));
  mhook::Hook ntOpenProcessHook{
      reinterpret_cast<PVOID&>(pOrigNtOpenProcess),
      reinterpret_cast<PVOID>(&HookedNtOpenProcess)};
  if (!ntOpenProcessHook) {
      // mhook::SetHook failed; report and continue as today's demo does on failure.
  }
  // unhook now happens automatically at scope exit via ~Hook(), matching
  // the manual Mhook_Unhook call site's original timing (see task 02).
  ```

- **Modify** `mhook-test-app/CMakeLists.txt`: only if the rewrite splits logic into additional `.cpp`/`.h` files under `src/` / `include/mhook-test-app/`; the glob-based source collection from milestone 0001 should pick these up without new `add_executable` targets.

## Functions and Classes

- `main` (or equivalently-named entry function): unchanged responsibilities — parses no arguments in this task (that's story 02.0's job), installs the demo hooks, exercises `NtOpenProcess` and the Winsock calls, prints results, unhooks, exits.
- `HookedNtOpenProcess` / the Winsock hook trampoline functions: same hook-callback signatures as today, rewritten only for C++20 style (e.g. `noexcept` where the original code path cannot throw, `[[nodiscard]]` on any helper returning a status the caller must check).
- Any new small RAII helper types introduced purely for this demo (e.g. a thin wrapper around `WSAStartup`/`WSACleanup` if one is added for symmetry with `mhook::Hook`) — one-line purpose: pair Winsock init/cleanup via RAII the same way `mhook::Hook` pairs hook/unhook.

## Constraints

- Every hook installed today (`NtOpenProcess`, the Winsock calls) must still be installed, in the same order, hooking the same target functions — no additions, no removals.
- Where `mhook::Hook`'s RAII destructor-driven unhook would fire at a different point in program execution than today's explicit `Mhook_Unhook` call (e.g. if the original code unhooks mid-function to demonstrate restored behavior before continuing), do not use `mhook::Hook` for that call site — call `mhook::SetHook`/`Mhook_Unhook` directly and comment why, per this story's README key constraints.
- `/W4 /WX`, C++20, must be clean.

## Success criteria

- [ ] `mhook-test-app/src/mhook-test-application.cpp` compiles clean under `/W4 /WX` with `/std:c++20`.
- [ ] A text diff of "which Windows functions are hooked, in what order" between the old and new source (manual read-through, documented in the commit/PR description) shows zero differences.
- [ ] At least the `NtOpenProcess` hook installation goes through `mhook::Hook` or `mhook::SetHook` from `mhook.hpp` rather than the raw `Mhook_SetHook` C ABI, demonstrating the dogfooding requirement, unless task 01's own analysis documents a specific call site where RAII timing cannot match and justifies falling back to the C ABI.
