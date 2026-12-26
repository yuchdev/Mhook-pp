# Story 02.0 - C++20 batch wrapper

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

Add an idiomatic C++20 wrapper over story 01.0's `Mhook_SetHooks`/
`Mhook_UnhookAll`, matching `mhook.hpp`'s existing `mhook::Hook`/
`mhook::SetHook` style exactly (RAII ownership via a `std::vector<Hook>`,
`std::expected`-based failure reporting) rather than inventing a
differently-shaped API for the batch case.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Design the SetHooks wrapper shape](01-design-sethooks-wrapper-shape.md) | ⬜ Not started | 02 |
| 02 | [Implement the C++20 batch wrapper](02-implement-cxx20-batch-wrapper.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- `mhook::SetHooks` is implemented strictly by calling `Mhook_SetHooks`,
  never by duplicating the single-pass install/unwind logic.
- The wrapper's failure reporting reuses `mhook::HookError` from milestone
  0006 (`SetHookFailed` already covers "the underlying `Mhook_SetHook`
  -shaped call returned `FALSE`") rather than inventing a new,
  batch-specific error enum - the all-or-nothing contract means there is
  still only one failure mode to report (the whole call failed), exactly
  as `mhook::SetHook`'s existing `std::expected<Hook, HookError>` already
  models for the single-hook case.
- On success, the wrapper returns ownership of every installed hook as a
  `std::vector<Hook>` (move-only `Hook` objects, reusing milestone 0006's
  existing RAII class unchanged) - destroying that vector (or any one
  `Hook` moved out of it) unhooks exactly that one hook via `Hook`'s
  existing destructor, with no new "batch `Hook`" type introduced.
- `/W4 /WX` and C++20 standard apply.

## Files or directories created or modified by this story

- `mhook/include/mhook/mhook.hpp` (modified — adds `mhook::HookRequest` and
  `mhook::SetHooks`)
- `tests/unit/mhook/` (modified — new tests covering the wrapper's success and
  all-or-nothing-failure paths)
