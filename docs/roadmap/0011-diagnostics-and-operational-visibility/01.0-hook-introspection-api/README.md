# Story 01.0 - Hook introspection API

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

Add a read-only snapshot API, `Mhook_GetStats(MHOOKS_STATS* pStats)` in the
C ABI (`mhook.h`) and `mhook::GetStats() -> mhook::Stats` in the C++20
wrapper (`mhook.hpp`), reporting at minimum: the number of currently active
hooks, the number of trampoline blocks allocated, the number of trampolines
sitting on the free list, and the total trampoline bytes currently in use.
The implementation walks the existing `g_pHooks`/`g_pFreeList` intrusive
linked lists under the existing `g_cs` critical section — the same state
`Mhook_SetHook`/`Mhook_Unhook` already maintain, now simply read back instead
of only written. This call cannot fail (there is no error state to report),
so the C++20 wrapper returns a plain struct, not `std::expected`.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Design the stats shape and C ABI signature](01-design-stats-shape-and-c-abi-signature.md) | ⬜ Not started | 02 |
| 02 | [Implement Mhook_GetStats by walking g_pHooks/g_pFreeList](02-implement-get-stats-walking-trampoline-lists.md) | ⬜ Not started | 03 |
| 03 | [Add the C++20 wrapper](03-cxx20-wrapper.md) | ⬜ Not started | 04 |
| 04 | [Tests](04-tests.md) | ⬜ Not started | - |

## Key constraints

- `MHOOKS_STATS` is a plain C struct (no pointers, no dynamic allocation) so
  it can be passed by value or by pointer across the C ABI with no ownership
  questions.
- `Mhook_GetStats` takes the existing `g_cs` critical section for the
  duration of the snapshot and releases it before returning — it never
  returns a pointer into live internal state, only a copy.
- `Mhook_GetStats` returns `VOID`, not `BOOL` — unlike `Mhook_SetHook`/
  `Mhook_Unhook`, there is no failure mode to report (a null `pStats` is a
  caller contract violation, not a runtime failure; task 02 decides and
  documents how that case is handled, e.g. `_ASSERTE`/early return).
- `mhook::GetStats()` is implemented strictly by calling `Mhook_GetStats`,
  never by duplicating the list-walk logic in the header.
- `/W4 /WX` and C++20 standard apply.

## Files or directories created or modified by this story

- `mhook/include/mhook/mhook.h` (modified — adds `MHOOKS_STATS` and
  `Mhook_GetStats`)
- `mhook/src/mhook.cpp` (modified — implements `Mhook_GetStats`)
- `mhook/include/mhook/mhook.hpp` (modified — adds `mhook::Stats` and
  `mhook::GetStats()`)
- `tests/integration/mhook/` (modified — new integration test exercising
  `Mhook_GetStats` against a real sequence of `Mhook_SetHook`/`Mhook_Unhook`
  calls)
