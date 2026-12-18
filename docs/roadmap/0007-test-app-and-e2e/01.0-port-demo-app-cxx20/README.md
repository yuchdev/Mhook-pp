# Story 01.0 - Port the demo app to C++20 under the new layout

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Milestone 0006 (needs the finalized `include/mhook/mhook.h` C ABI and `include/mhook/mhook.hpp` C++20 RAII wrapper to build against) — see [docs/roadmap/0006-mhook-public-api/plan.md](/docs/roadmap/0006-mhook-public-api/plan.md)

## Scope

This story rewrites `mhook-test-app/src/mhook-test-application.cpp` (the 224-line demo that today lives at `test-application/mhook-test-application.cpp` and hooks `NtOpenProcess` plus several Winsock calls such as `getaddrinfo`) into idiomatic C++20, consuming `mhook::Hook` / `mhook::SetHook` from the new `include/mhook/mhook.hpp` RAII wrapper where that is the natural fit, instead of calling the raw `Mhook_SetHook` / `Mhook_Unhook` C ABI directly. This is a modernization, not a behavior change: the default (no-argument) invocation must still hook the same functions, call them the same way, and print the same lines to the console, in the same order, as the pre-rewrite binary. The verification technique mirrors milestone 0001's story 03.0 approach — a pre-rewrite console-output baseline is captured there, and this story's closeout task diffs against it. This story is sequenced first in the milestone because story 02.0's scriptable e2e mode is added to the already-modernized, C++20 source produced here, not to the old C-style file.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Rewrite the test app in C++20](01-rewrite-test-app-cxx20.md) | ⬜ Not started | 02 |
| 02 | [Preserve manual demo mode behavior](02-preserve-manual-demo-mode.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- No change to which Windows APIs are hooked (`NtOpenProcess`, the Winsock calls already hooked today) and no change to the order or content of console output for the default invocation — only the C++ idiom and which header/API surface (`mhook.hpp` vs. `mhook.h`) is used to install the hooks changes.
- Prefer `mhook::Hook` / `mhook::SetHook` (the C++20 RAII wrapper from milestone 0006) over the raw `Mhook_SetHook` / `Mhook_Unhook` C ABI wherever the demo's control flow allows natural RAII scoping; where the demo's existing manual unhook timing cannot be expressed as RAII without changing observable behavior, call out the raw C ABI usage explicitly and justify it in a code comment.
- No new third-party dependencies are introduced; the app continues to link only `ws2_32` plus the `mhook` target (per the layout fixed in milestone 0001).
- The file lives at `mhook-test-app/src/mhook-test-application.cpp` (or split across multiple `.cpp` files under `mhook-test-app/src/` if that improves clarity) with any new public-ish helper types under `mhook-test-app/include/mhook-test-app/`, per the repository layout from milestone 0001.
- `/W4 /WX` and C++20 must be clean, per the toolchain baseline from milestone 0002 — no warnings suppressed to make the port compile.

## Files or directories created or modified by this story

- `mhook-test-app/src/mhook-test-application.cpp` (rewritten in C++20)
- `mhook-test-app/include/mhook-test-app/` (new helper headers, if the rewrite introduces any demo-local types)
- `mhook-test-app/CMakeLists.txt` (modified only if new source files are added; no new targets)
