# Story 02.0 - C++20 ergonomic wrapper

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 (the C ABI must be finalized, defects fixed, before a wrapper is built on top of it)

## Scope

This story adds `include/mhook/mhook.hpp`, a thin C++20 layer over the finalized C ABI: an RAII `mhook::Hook` class (constructor installs the hook by calling `Mhook_SetHook`, destructor calls `Mhook_Unhook` automatically, move-only semantics so a `Hook` object has single, unambiguous ownership of the installed hook) and a `std::expected<Hook, HookError>`-returning `mhook::SetHook(...)` factory function. Both are implemented purely by calling the C ABI's `Mhook_SetHook`/`Mhook_Unhook` — never by duplicating hooking logic — which is how this story proves the wrapper cannot drift from the underlying ABI's actual behavior.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Design the RAII Hook class and expected error type](01-design-raii-hook-class-and-expected-error-type.md) | ⬜ Not started | 02 |
| 02 | [Implement the C++20 wrapper over the C ABI](02-implement-cxx20-wrapper-over-c-abi.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- `mhook::Hook`/`mhook::SetHook` call only `Mhook_SetHook`/`Mhook_Unhook` from `mhook.h` — no direct Win32 call, no direct call into any `mhook::detail` internal from milestone 0005, is permitted in this header. This is the mechanism that proves ABI stability by construction.
- `mhook::Hook` is move-only (no copy constructor/assignment) since a hook installation has single ownership — copying would imply two destructors each trying to unhook the same installed hook.
- The destructor calls `Mhook_Unhook` only if the `Hook` object actually owns an installed hook (i.e., it was not moved-from and construction succeeded) — a moved-from or failed-construction `Hook` must not call `Mhook_Unhook` on a stale/null pointer.
- `mhook::SetHook`'s `std::expected<Hook, HookError>` return makes failure (a `FALSE` return from `Mhook_SetHook`) an explicit, checked value rather than a silently ignorable `BOOL`.
- If the toolchain baseline (milestone 0002) does not provide `<expected>`, follow the same substitution pattern milestone 0004 story 03.0 used (`std::optional` + separate error signaling) for consistency across the roadmap.

## Files or directories created or modified by this story

- `mhook/include/mhook/mhook.hpp` (new)
- `mhook/tests/mhook_wrapper_tests.cpp` (new)
