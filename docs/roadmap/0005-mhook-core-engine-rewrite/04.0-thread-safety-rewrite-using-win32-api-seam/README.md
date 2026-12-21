# Story 04.0 - Thread-safety rewrite using the Win32 API seam

**Parent milestone:** [plan.md](../plan.md)
**Status:** ✅ Complete (2026-12-21)
**Depends on:** Story 01.0 (needs the RAII critical-section type and base data structures; this story is otherwise independent of stories 02.0 and 03.0)

## Scope

This story rewrites `SuspendOtherThreads`/`ResumeOtherThreads` — per `ARCHITECTURE.md` §6: snapshot the process's threads via Toolhelp, suspend each (except the caller), check whether its instruction pointer lies inside the bytes about to be patched, and if so resume + sleep 100ms + retry up to 3 times before giving up on that thread — to go through the milestone-0003 `IWin32Api` seam instead of calling Toolhelp/`SuspendThread`/`GetThreadContext` directly. This makes the retry logic deterministically mock-testable: a test can simulate a thread's IP landing inside the patch range on the first two probes and clear on the third, and assert exactly two retries plus the two 100ms sleep calls happened, without any real thread ever existing.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Rewrite SuspendOtherThreads/ResumeOtherThreads with the seam](01-rewrite-suspend-resume-other-threads-with-seam.md) | ✅ Complete | 02 |
| 02 | [Mock-based retry logic tests](02-mock-based-retry-logic-tests.md) | ✅ Complete | 03 |
| 03 | [Tests](03-tests.md) | ✅ Complete | - |

## Key constraints

- The retry policy — resume, sleep 100ms, re-suspend, re-check IP, up to 3 retries, then give up on that thread (resume it and leave it out) — is preserved exactly, per `ARCHITECTURE.md` §6.
- Suspension failures remain tolerated (best-effort): a thread that cannot be suspended is ignored, matching the original's documented bet that such failures are rare, per `ARCHITECTURE.md` §6's note that "the `bFailed` path is commented out" and the return value is not checked by callers — this story may surface that bet more explicitly in code (e.g. a named `enum class SuspendOutcome` logged for test assertions) but must not change the actual tolerance behavior.
- All Toolhelp and thread-control calls (`CreateToolhelp32Snapshot`, `Thread32First`/`Thread32Next`, `OpenThread`, `SuspendThread`/`ResumeThread`, `GetThreadContext`, `Sleep`) go through the `IWin32Api` seam, with zero direct Win32 call remaining in the rewritten functions.
- `ResumeOtherThreads` must still resume and close every handle that was kept, exactly as today — no handle leak is introduced or fixed silently as a side effect (if the pre-rewrite code already has no leak, this story preserves that; it is not a license to also audit/fix unrelated issues here).
- `/W4 /WX` and C++20 standard apply.

## Files or directories created or modified by this story

- `mhook/src/mhook.cpp` (modified: `SuspendOtherThreads`, `ResumeOtherThreads`, `SuspendOneThread` rewritten onto `IWin32Api`)
- `mhook/tests/thread_safety_tests.cpp` (new)
