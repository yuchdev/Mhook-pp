# Story 02.0 - Pluggable logging callback

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

Add `Mhook_SetLogCallback(MHOOK_LOG_CALLBACK pCallback)` (C ABI) and
`mhook::SetLogCallback` (C++20) so a host application can receive every
trace message `ODPRINTF` already produces at every existing call site
(`SkipJumps`, `DisassembleAndSkip`, `BlockAlloc`, `TrampolineAlloc`,
`SuspendOneThread`, `SuspendOtherThreads`, `Mhook_SetHook`, etc.) without
needing a `_DEBUG` build. Today, outside `_DEBUG`, `ODPRINTF(a)` expands to
nothing and every one of those messages is silently discarded; this story
makes that stream available to any Release-configured host that registers a
callback, while guaranteeing zero added cost when no callback is registered.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Design the callback signature and thread-safety contract](01-design-callback-signature-and-thread-safety-contract.md) | ⬜ Not started | 02 |
| 02 | [Route existing ODPRINTF call sites through the callback](02-route-odprintf-call-sites-through-callback.md) | ⬜ Not started | 03 |
| 03 | [Add the C++20 wrapper](03-cxx20-wrapper.md) | ⬜ Not started | 04 |
| 04 | [Tests](04-tests.md) | ⬜ Not started | - |

## Key constraints

- Zero-cost when no callback is registered: every existing `ODPRINTF` call
  site pays, at most, one relaxed-atomic pointer load and a null check
  before any message formatting is attempted — no call site is allowed to
  format a string first and discard it after discovering no callback is
  registered.
- The callback mechanism does not change what `ODPRINTF` already does in
  `_DEBUG` builds (`OutputDebugStringA`/`OutputDebugStringW` keeps firing
  exactly as today) — it is purely additive: the same formatted message is
  also handed to the registered callback, in every build configuration.
- `mhook.cpp`'s `odprintf` has two overloads today - `odprintf(PCSTR, ...)`
  (used by exactly one call site, `DisassembleAndSkip`'s per-instruction
  trace) and `odprintf(PCWSTR, ...)` (used by every other call site). The
  public callback signature settles on a single, wide (`LPCWSTR`) string
  type — task 01 documents how the one narrow-format call site's message is
  converted to wide before reaching the callback, so callers never need to
  handle two string encodings.
- No existing `ODPRINTF(...)` call site's arguments change — the macro's
  expansion changes, not its call sites, so a diff against `mhook.cpp`
  outside the macro definition and `odprintf` bodies themselves should be
  empty.
- `mhook::SetLogCallback` is implemented strictly by calling
  `Mhook_SetLogCallback`, never by duplicating the dispatch logic.
- `/W4 /WX` and C++20 standard apply.

## Files or directories created or modified by this story

- `mhook/include/mhook/mhook.h` (modified — adds `MHOOK_LOG_CALLBACK` and
  `Mhook_SetLogCallback`)
- `mhook/src/mhook.cpp` (modified — `odprintf`'s two overloads additionally
  dispatch to the registered callback; no call site's arguments change)
- `mhook/include/mhook/mhook.hpp` (modified — adds `mhook::SetLogCallback`)
- `tests/integration/mhook/` (modified — new test installing a callback and asserting
  it fires during a real `Mhook_SetHook`/`Mhook_Unhook` cycle)
