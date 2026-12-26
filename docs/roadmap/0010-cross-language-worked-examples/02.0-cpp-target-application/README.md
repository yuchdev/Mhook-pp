# Story 02.0 - C++ target application

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** [docs/roadmap/0006-mhook-public-api/plan.md](/docs/roadmap/0006-mhook-public-api/plan.md) (needs the finalized `mhook::Hook`/`mhook::SetHook` C++20 wrapper)

## Scope

Add `examples/targets/cpp/`, a standalone C++20 executable (compiled by
MSVC as C++, `/TP`, with `cxx_std_20`) that calls `MessageBoxA` and hooks
it using the `mhook::Hook` RAII wrapper and `mhook::SetHook` factory from
milestone 0006 — not the raw C ABI directly, which is deliberately story
01.0's distinguishing feature. The point of difference from the C target
app: the hook is removed automatically when the owning `mhook::Hook` goes
out of scope, with no explicit `Mhook_Unhook`/`Hook::~Hook()` call written
by the example's own code, demonstrating the RAII wrapper's actual value
in a real target binary rather than only in `tests/unit/mhook/`'s unit tests.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Create the C++ target app](01-create-cpp-target-app.md) | ⬜ Not started | 02 |
| 02 | [Hook MessageBoxA via the C++20 wrapper](02-hook-messageboxa-via-cxx20-wrapper.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- Compiled as C++20 (`/TP`, `target_compile_features(... cxx_std_20)`),
  consuming `#include <mhook/mhook.hpp>` — never `mhook.h`'s raw
  `Mhook_SetHook`/`Mhook_Unhook` directly; using the C ABI here would
  defeat the story's purpose of exercising the C++ wrapper in a real
  target application.
- The hook's lifetime is scoped to a C++ block (e.g. an inner `{ ... }` or
  a helper function) so its destructor runs before the "post-unhook"
  dialog, proving automatic cleanup rather than relying on `main`
  returning.

## Files or directories created or modified by this story

- `examples/targets/cpp/CMakeLists.txt` (new)
- `examples/targets/cpp/main.cpp` (new)
- Root `CMakeLists.txt` (modified — adds `add_subdirectory(examples/targets/cpp)`)
