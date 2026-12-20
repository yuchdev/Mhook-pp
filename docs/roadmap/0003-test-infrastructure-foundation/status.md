Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Wire GoogleTest/GoogleMock as a dependency | ✅ Complete | ✅ |
| 02.0 | mhook test target scaffolding | ⬜ Not started | ⬜ |
| 03.0 | Win32 API mocking seam in `mhook` | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full MhookPlus C++20 rewrite roadmap. No implementation has started.
- **2026-12-20, Phase R audit (implement-milestone run):** status NEW; no story artifact pre-existed (no `tests/`, no GoogleTest wiring, no `IWin32Api`). Every story has a README and one spec per task row; no spec was missing. These spec defects were found against the as-built `mhook.cpp`. All are implementation-level, so the loop corrects them in place instead of raising a contract fork:
  - 01.0 README and 01.0/02 mention a `disasm/tests/` target that story 02.0 rules out. Corrected to `mhook/tests/` only.
  - 03.0/02 says to thread `IWin32Api&` into `BlockAlloc`. Its only caller is `TrampolineAlloc`, so the reference is threaded through `TrampolineAlloc` too.
  - 03.0/02 says `Mhook_SetHook`'s failure-path `VirtualFree` becomes `api.virtualFree`. `mhook.cpp` has no `VirtualFree` call at all, because trampoline blocks are never freed (ARCHITECTURE.md §5). `IWin32Api::virtualFree` is kept as specified but has no call site yet.
  - 03.0/04 `GivesUpAfterThreeRetries` expects `resumeCallCount == 3`. `SuspendOneThread` resumes once per retry (3) and once more on give-up, so the real count is 4. The test asserts 4, because the spec's own constraint forbids changing the algorithm.
  - 03.0/03 suggests synthetic `HANDLE` values (`threadId + 1`) for fake threads. `SuspendOneThread`, `SuspendOtherThreads` and `ResumeOtherThreads` call the real `CloseHandle` (outside the seam), so a synthetic value could close an unrelated live handle in the test process. `FakeWin32Api` instead hands out real, owned event handles that `CloseHandle` can close safely.
  - 03.0/04 needs a link-time entry point into the `static` `SuspendOtherThreads`. It is provided under `#ifdef MHOOK_BUILD_TESTS` in `mhook.cpp`, a compile definition the `mhook` target gets only when the option is ON, as the spec allows. `ResumeOtherThreads` is exposed the same way so the test can release the global handle list it suspended into.

## Task details

### Story 01.0 - Wire GoogleTest/GoogleMock as a dependency (⬜ Not started)

**Delivered:** Not yet — see [README.md](01.0-wire-googletest-googlemock-as-a-dependency/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 02.0 - mhook test target scaffolding (⬜ Not started)

**Delivered:** Not yet — see [README.md](02.0-mhook-test-target-scaffolding/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 03.0 - Win32 API mocking seam in `mhook` (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-win32-api-mocking-seam-in-mhook/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `04-tests.md` task.

## Milestone 3 - closing summary

Not yet reached. This milestone has not been started.
