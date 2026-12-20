# Story 03.0 - Trampoline memory management rewrite

**Parent milestone:** [plan.md](../plan.md)
**Status:** ✅ Complete (2026-12-21)
**Depends on:** Story 01.0 (needs the rewritten `Trampoline` struct and address types before the allocator can carve blocks of them)

## Scope

This story rewrites `BlockAlloc` (reserves/commits a 4KB-or-larger `PAGE_EXECUTE_READWRITE` block near the target address, probing outward in a spiral via `VirtualQuery`, per `ARCHITECTURE.md` §5) and `TrampolineAlloc`/`TrampolineFree`'s free-list bookkeeping into C++20, preserving the deliberate "leaked trampoline, never reused" unhook behavior (`ARCHITECTURE.md` §5: a used trampoline is never recycled because a thread might still return into it). This story also **fixes** the known free-list-overwrite risk `ARCHITECTURE.md` §9 flags: *"`g_pFreeList` is overwritten by the result of `BlockAlloc`. If the call fails it becomes NULL, which drops entries that were on the old list."* The fix and its regression test are part of this story's scope, not deferred.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Rewrite BlockAlloc](01-rewrite-block-alloc.md) | ✅ Complete | 02 |
| 02 | [Rewrite TrampolineAlloc and free-list bookkeeping](02-rewrite-trampoline-alloc-and-free-list.md) | ✅ Complete | 03 |
| 03 | [Tests](03-tests.md) | ✅ Complete | - |

## Key constraints

- The "leaked trampoline, never reused" design is preserved exactly: `TrampolineFree`'s `bUsed`/reuse-or-not distinction (per `ARCHITECTURE.md` §5 and §7 step 5: `Mhook_Unhook` calls it with `FALSE`, meaning unlink-only, never return-to-free-list) is not changed by this story.
- The free-list-overwrite fix must specifically address the scenario `ARCHITECTURE.md` §9 describes: a `BlockAlloc` failure must not silently drop pre-existing entries from `g_pFreeList` — the fix must preserve the old free list's entries when a new block cannot be carved.
- `BlockAlloc`'s spiral probing order (−1, +1, −2, +2, … blocks relative to the target, using `VirtualQuery` to skip non-free regions) is preserved exactly — this story changes the implementation's idiom and testability, not its search order.
- This story's tests use the milestone-0003 `IWin32Api` seam (`FakeVirtualAlloc`/`FakeVirtualQuery`-equivalent) to exercise the probing logic deterministically, without depending on real OS memory layout.
- `/W4 /WX` and C++20 standard apply.

## Files or directories created or modified by this story

- `mhook/src/mhook.cpp` (modified: `BlockAlloc`, `TrampolineAlloc`, `TrampolineFree`, `g_pFreeList`/`g_pHooks` management rewritten; free-list-overwrite bug fixed)
- `mhook/tests/trampoline_alloc_tests.cpp` (new)
