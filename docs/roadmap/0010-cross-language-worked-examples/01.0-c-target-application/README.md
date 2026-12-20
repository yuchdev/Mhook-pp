# Story 01.0 - C target application

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

Add `examples/targets/c/`, a standalone C executable (compiled by MSVC as
plain C, `/TC`) that calls `MessageBoxA` and then uses `mhook`'s C ABI
(`Mhook_SetHook`/`Mhook_Unhook`, finalized in milestone 0006) to hook that
exact call from within its own process. Before the hook is installed, the
app shows the real dialog with its original text; after `Mhook_SetHook`
installs a hook callback that rewrites the displayed text, the same call
site shows the rewritten text; after `Mhook_Unhook`, a third call shows the
original text again. This is the simplest of the three target applications
(no C++ wrapper, no FFI) and is reused verbatim as the base for story
04.0's flagship demo.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Create the C target app](01-create-c-target-app.md) | ⬜ Not started | 02 |
| 02 | [Hook MessageBoxA via the C ABI](02-hook-messageboxa-via-c-abi.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- Compiled as plain C (`/TC` on MSVC) — no C++ features, matching the
  "hook a C application" claim literally, not just "a C-ish C++ file."
- Links `mhook` the same way `mhook-test-app` does (`target_link_libraries`
  against the `mhook` target), but is a separate executable target under
  `examples/targets/c/`, not a mode of `mhook-test-app` itself.
- The hook callback's signature matches `MessageBoxA`'s exactly:
  `int WINAPI HookedMessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType)`.

## Files or directories created or modified by this story

- `examples/targets/c/CMakeLists.txt` (new)
- `examples/targets/c/main.c` (new)
- Root `CMakeLists.txt` (modified — adds `add_subdirectory(examples/targets/c)`, guarded the same way milestone 0009's `examples/` targets are, e.g. an `MHOOK_BUILD_EXAMPLES` option)
