# Story 03.0 - Win32 API mocking seam in `mhook`

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 (needs `GTest::gmock` already link-able for the demonstrative mock test; can start as soon as 01.0 lands, in parallel with story 02.0 — see the milestone's dependency graph)

## Scope

This story defines an `IWin32Api` abstraction covering the specific OS calls `mhook.cpp` makes for thread suspension and memory protection — `CreateToolhelp32Snapshot`, `Thread32First`, `Thread32Next` (today bound dynamically from kernel32 via `GetProcAddress`, per `ARCHITECTURE.md`), `OpenThread`, `SuspendThread`/`ResumeThread`, `GetThreadContext`, `VirtualProtect`, `VirtualQuery`, `VirtualAlloc`/`VirtualFree` — injects it into `SuspendOtherThreads`/`ResumeOtherThreads`/`SuspendOneThread` and the trampoline-allocation path (`BlockAlloc`), and provides an in-memory `FakeWin32Api` test double. A demonstrative mock test proves `SuspendOtherThreads`'s retry logic (suspend, check instruction pointer, resume-sleep-retry up to 3 times, give up) is exercisable without real OS threads. This is the key enabler for milestone 0005's mock tests of the mhook core engine rewrite.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Define IWin32Api abstraction](01-define-iwin32-api-abstraction.md) | ⬜ Not started | 02 |
| 02 | [Inject seam into suspend/resume and alloc paths](02-inject-seam-into-suspend-resume-and-alloc-paths.md) | ⬜ Not started | 03 |
| 03 | [Provide fake implementation for tests](03-provide-fake-implementation-for-tests.md) | ⬜ Not started | 04 |
| 04 | [Tests](04-tests.md) | ⬜ Not started | - |

## Key constraints

- The seam covers exactly the Win32 calls enumerated in the milestone's plan.md — it does not attempt to abstract every Win32 API `mhook.cpp` touches (e.g. `GetProcAddress`, `GetModuleHandle`, `CloseHandle`, `GetCurrentProcessId`, `GetCurrentThread`, `SetThreadPriority`/`GetThreadPriority`, `Sleep` are left as direct calls, since the milestone's own scope names only the thread-suspension and memory-protection set).
- No behavior change to `mhook.cpp`'s actual logic: the production implementation of `IWin32Api` must call the exact same Win32 functions, with the exact same arguments, in the exact same order, as the pre-seam code did — this is a dependency-injection refactor, not a logic rewrite.
- The existing dynamically-bound Toolhelp function pointers (`fnCreateToolhelp32Snapshot`, `fnThread32First`, `fnThread32Next`, bound via `GetProcAddress(GetModuleHandle("kernel32"), ...)` per `ARCHITECTURE.md`) are folded into the production `IWin32Api` implementation's `CreateToolhelp32Snapshot`/`Thread32First`/`Thread32Next` methods, preserving the existing dynamic-binding behavior rather than switching to a static import.
- `FakeWin32Api` models an in-memory set of fake threads with controllable instruction pointers and suspend counts, specifically so a test can simulate "this thread's IP collides with the code being patched" without spawning a real OS thread — this is what makes `SuspendOtherThreads`'s retry-exhaustion path (the "CAN'T FIX" branch after 3 tries) deterministically testable.
- Unhooked trampolines are intentionally leaked per `ARCHITECTURE.md` (never reused, since a thread may still return into them) — the mocking seam does not change this; `VirtualFree` is only ever called from the already-existing failure-path cleanup in `Mhook_SetHook`, which this story preserves unchanged.

## Files or directories created or modified by this story

- `mhook/include/mhook/win32_api.h` (new — `IWin32Api` interface declaration)
- `mhook/src/win32_api.cpp` (new — production implementation calling the real Win32 APIs)
- `mhook/src/mhook.cpp` (modified — `SuspendOtherThreads`, `ResumeOtherThreads`, `SuspendOneThread`, `BlockAlloc` take/use an `IWin32Api&` instead of calling Win32 directly)
- `mhook/tests/fake_win32_api.h` / `mhook/tests/fake_win32_api.cpp` (new — `FakeWin32Api` test double)
- `mhook/tests/suspend_other_threads_mock_test.cpp` (new — the demonstrative mock test)
- `mhook/tests/CMakeLists.txt` (modified — adds the new fake-implementation and mock-test sources to `mhook_tests`)
