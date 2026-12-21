# Story 03.0 - Tunable thread-suspend retry policy

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

Expose `SuspendOneThread`'s hardcoded collision-retry count and sleep
interval - confirmed directly against `mhook.cpp` as `nTries < 3` and
`Sleep(100)` (also documented in `ARCHITECTURE.md` §6 and `CLAUDE.md`) - as
an overridable, process-wide policy via `Mhook_SetThreadSuspendRetryPolicy(
DWORD maxRetries, DWORD retryDelayMs)`, defaulting to exactly today's
hardcoded values (3 retries, 100 ms) if never called. This is a global
setting, not a per-call parameter - see
[../plan.md](../plan.md)'s `## Key constraints` for the full design
rationale.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Confirm the current constants and design the policy API](01-confirm-constants-and-design-policy-api.md) | ⬜ Not started | 02 |
| 02 | [Implement Mhook_SetThreadSuspendRetryPolicy and thread the values through](02-implement-retry-policy-and-thread-through.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- `Mhook_SetThreadSuspendRetryPolicy` is global/process-wide, per the
  design decision in [../plan.md](../plan.md) - no per-call override, no
  new `Mhook_SetHookEx`.
- Default values, if the function is never called, are exactly today's
  hardcoded constants: `maxRetries = 3`, `retryDelayMs = 100` - confirmed
  against `mhook.cpp`'s actual `SuspendOneThread` before any implementation
  task begins.
- `SuspendOneThread`/`SuspendOtherThreads`'s existing control flow
  (suspend, check IP, resume + sleep + re-suspend on collision, give up
  after the configured retry count) is unchanged in shape - only the retry
  count and sleep duration become configured values instead of literals.
- The policy value is read the same way milestone 0011's log callback
  pointer is read (a simple atomic load, not `g_cs`) - reading it must not
  block against an in-flight `Mhook_SetHook`/`Mhook_Unhook` call, and
  setting it must be safe to call concurrently with one.
- Tests use the existing `IWin32Api`/`FakeWin32Api` mocking seam and the
  existing `CallSuspendOtherThreadsForTest` test hook (milestone 0003/0005)
  - no real threads, no new test infrastructure.

## Files or directories created or modified by this story

- `mhook/include/mhook/mhook.h` (modified — adds
  `Mhook_SetThreadSuspendRetryPolicy`)
- `mhook/src/mhook.cpp` (modified — `SuspendOneThread`/`SuspendOtherThreads`
  read the configured retry count/delay instead of the literals `3`/`100`)
- `mhook/tests/` (modified — extends the existing mock-based retry test
  from `suspend_other_threads_mock_test.cpp` with a custom-policy case)
