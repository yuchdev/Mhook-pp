# Story 03.0 - Integration tests: real in-process hooking through both interfaces

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 and Story 02.0 (both the finalized C ABI and the C++20 wrapper must exist before they can be exercised end to end)

## Scope

This story adds integration tests, distinct from every unit/mock test earlier in the roadmap, that hook a genuinely callable function in the test process — a local statically-linked function, or a safe well-known API such as `Sleep`, or a custom exported test function, decided during task 01's implementation — through (a) the raw C ABI (`Mhook_SetHook`/`Mhook_Unhook` directly) and (b) the C++20 wrapper (`mhook::SetHook`/`mhook::Hook`), calling the hooked function, asserting the hook actually fired, unhooking, and asserting original behavior is restored. These are the first tests in the entire roadmap (milestones 0001-0006) that install a real Win32 inline hook and observe it work — everything before this has exercised internals in isolation via unit or mock tests.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Integration test: C API](01-integration-test-c-api.md) | ⬜ Not started | 02 |
| 02 | [Integration test: C++20 wrapper](02-integration-test-cxx20-wrapper.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- These tests call real Win32 APIs and a real in-process function — no `FakeWin32Api`, no mocking seam. They are integration tests in the literal sense, and must be organized (e.g. a distinct `mhook_integration_tests` binary, or a clearly-separated test filter/tag within `mhook_tests`, confirmed against the as-built milestone 0003 test infrastructure) so the fast unit-test suite is not slowed down or made flaky by real OS-level hooking in CI.
- The hooked target must be safe to call repeatedly from a test process with no externally-visible side effect beyond what the test itself controls (e.g. incrementing a local counter) — no test hooks a function whose real side effects (network, filesystem, registry) could affect the test environment.
- Each test must assert three things in sequence: the hook installs successfully, calling the hooked-through pointer or trampoline produces the hook function's behavior (not the original's) while installed, and after unhooking the original behavior is restored exactly.
- `/W4 /WX` and C++20 standard apply; these tests still build as part of the `mhook` target's test suite, just logically separated from the unit tests.

## Files or directories created or modified by this story

- `mhook/tests/integration/mhook_c_api_integration_test.cpp` (new)
- `mhook/tests/integration/mhook_cxx_wrapper_integration_test.cpp` (new)
- `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt` (modified: integration test target or filter wiring)
