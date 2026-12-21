# Story 01.0 - Global state and trampoline data structures

**Parent milestone:** [plan.md](../plan.md)
**Status:** ✅ Complete (2026-12-21)

## Scope

This story rewrites `mhook.cpp`'s foundational data structures before any of the three sibling stories touch the logic built on top of them: wrap the global critical section `g_cs` in an RAII lock type, replace the `MHOOKS_TRAMPOLINE` struct's raw `BYTE[32]` buffer fields (`codeJumpToHookFunction`, `codeTrampoline`, `codeUntouched`, per `ARCHITECTURE.md` §3) with `std::array<std::byte, MHOOKS_MAX_CODE_BYTES>`, and introduce strong/distinct types for addresses so that a target address, a hook address, and a trampoline address are not silently interchangeable `PVOID`s in the rewritten code. `g_pHooks`/`g_pFreeList` stay intrusive doubly-linked lists exactly as today — `ARCHITECTURE.md` §5 is explicit that the never-reused-trampoline design is deliberate, and this story does not change that design, only the types the list nodes are built from.

This story is the dependency root for the milestone's other three stories: hook placement (02.0) reads/writes the new byte-buffer types, memory management (03.0) allocates/frees the new struct shape, and thread safety (04.0) is logically independent of the struct's internals but still depends on the RAII critical-section wrapper landing first.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [RAII-wrap the critical section and handles](01-raii-wrap-critical-section-and-handles.md) | ✅ Complete | 02 |
| 02 | [Strong types for addresses and byte buffers](02-strong-types-for-addresses-and-byte-buffers.md) | ✅ Complete | 03 |
| 03 | [Tests](03-tests.md) | ✅ Complete | - |

## Key constraints

- `g_pHooks`/`g_pFreeList` remain intrusive doubly-linked lists (`pPrevTrampoline`/`pNextTrampoline` fields shared between the two lists, never both at once, per `ARCHITECTURE.md` §3) — this story changes the node's field *types*, not the list's data structure or traversal algorithm.
- The RAII critical-section wrapper must be usable as a drop-in replacement for every existing `EnterCriticalSection`/`LeaveCriticalSection` pair in `mhook.cpp`, including the lazy-initialization pattern `EnterCritSec` currently performs (`g_bVarsInitialized` check) — this story does not change *when* the lock is taken, only *how* it is held.
- `MHOOKS_MAX_CODE_BYTES` (32) and `MHOOKS_MAX_RIPS` (4) stay the same numeric limits; only the field types built around them change.
- No OS call (`VirtualAlloc`, `VirtualQuery`, Toolhelp) is touched by this story — those belong to stories 03.0 and 04.0. This story is pure data-structure/type work, verifiable with no mocking seam at all.

## Files or directories created or modified by this story

- `mhook/src/mhook.cpp` (modified: `g_cs` usage sites rewritten onto the RAII wrapper; `MHOOKS_TRAMPOLINE` struct fields rewritten onto `std::array`/strong address types)
- `mhook/include/mhook/mhook_internal.hpp` (new, if the project's layout separates internal-only declarations from the public `mhook.h`; otherwise these types are declared at the top of `mhook.cpp` directly — confirmed against the as-built milestone 0001-0003 layout during implementation)
- `mhook/tests/trampoline_struct_tests.cpp` (new)
