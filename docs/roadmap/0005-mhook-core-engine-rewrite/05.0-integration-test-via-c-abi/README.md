# Story 05.0 - Integration test: real in-process hooking via the existing C ABI

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Stories 01.0, 02.0, 03.0, and 04.0 (the rewritten trampoline structures, hook placement, memory management, and thread safety must all exist and pass their own unit/mock tests before a real, in-process hook is installed on top of them)

## Scope

This story adds the first test in the entire roadmap that installs a *real* Win32 inline hook and observes it work — no `FakeWin32Api`, no mocking, no internals-only assertion. It calls `Mhook_SetHook`/`Mhook_Unhook` exactly as they exist today: this milestone deliberately freezes that C ABI's signature (per the milestone's own key constraints), and milestone 0006 does not change it either — `BOOL Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction)` / `BOOL Mhook_Unhook(PVOID *ppHookedFunction)` is the same function, byte for byte, from milestone 0001 through milestone 0010. Because that signature never moves, this test does not need to wait for milestone 0006's new C++20 wrapper to exist — it only needs the rewritten internals from stories 01.0-04.0, which is why it lands here, immediately after the core rewrite, rather than three milestones later.

The test hooks a genuinely callable function — a local statically-linked function, or a safe well-known API such as `Sleep`, the exact choice decided and justified during task 01 — and asserts, in sequence: the hook installs successfully, the hooked-through call exhibits the hook's behavior while installed, and original behavior is restored exactly after `Mhook_Unhook`.

Whether this integration test lands as new `.cpp` files added to the existing `mhook_tests` target, or as its own standalone executable (mirroring `win32_api_teardown_test`'s isolation pattern from milestone 0003, in case a real hook install/remove in the same process as other GoogleTest cases risks flakiness), is an implementation judgment call. Both options are legitimate; task 01 documents which one was chosen and why, but this story does not force the answer up front.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Identify a real, hookable target function](01-identify-real-hookable-target-function.md) | ⬜ Not started | 02 |
| 02 | [Author the C ABI integration test](02-author-c-abi-integration-test.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- `Mhook_SetHook`/`Mhook_Unhook` are called exactly as a real consumer would — no test-only bypass, no mocking, and no change whatsoever to their existing signatures (this story only *exercises* the frozen C ABI, it does not touch `include/mhook/mhook.h`).
- The hooked target must have no side effect visible outside the test process — a local, statically-linked, `__declspec(noinline)` function, or an equally safe, well-known Windows API — decided and justified in task 01.
- Each test asserts three things in sequence: the hook installs successfully, calling the hooked-through pointer or trampoline produces the hook function's behavior (not the original's) while installed, and after unhooking the original behavior is restored exactly.
- Whether this test is added to the existing `mhook_tests` target or built as its own standalone executable (like `win32_api_teardown_test`) is an implementation judgment call made and documented in task 01 — not prescribed by this story.
- `/W4 /WX` and C++20 standard apply; `-DMHOOK_BUILD_TESTS=ON` is required to build this test target, consistent with the root `CMakeLists.txt`'s `MHOOK_BUILD_TESTS` option (default `OFF`).

## Files or directories created or modified by this story

- `mhook/tests/integration/mhook_c_abi_integration_test.cpp` (new) — or an equivalent standalone executable's source file, per task 01's judgment call
- `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt` (modified: new test file or new standalone test executable wired in, registered with CTest)
