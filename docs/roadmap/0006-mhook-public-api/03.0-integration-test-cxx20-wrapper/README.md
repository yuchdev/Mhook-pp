# Story 03.0 - Integration test: C++20 wrapper

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 and Story 02.0 (both the finalized C ABI and the C++20 wrapper must exist before the wrapper can be exercised end to end)

## Scope

This story covers only the new C++20 wrapper's integration test: hooking a genuinely callable function in the test process — a local statically-linked function, or a safe well-known API such as `Sleep`, the exact choice decided during task 01's implementation — through `mhook::SetHook`/`mhook::Hook`, calling the hooked function, asserting the hook actually fired, letting the `Hook` go out of scope, and asserting original behavior is restored.

The C ABI's own integration test already exists, from [docs/roadmap/0005-mhook-core-engine-rewrite/05.0-integration-test-via-c-abi/README.md](/docs/roadmap/0005-mhook-core-engine-rewrite/05.0-integration-test-via-c-abi/README.md) — it was relocated there because `Mhook_SetHook`/`Mhook_Unhook`'s signature never changes anywhere in this roadmap, so it did not need to wait for this milestone's new wrapper. This story deliberately does not duplicate that C-ABI test; it only needs to prove the wrapper forwards correctly to the (already integration-tested) C ABI underneath it.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Integration test: C++20 wrapper](01-integration-test-cxx20-wrapper.md) | ⬜ Not started | 02 |
| 02 | [Tests](02-tests.md) | ⬜ Not started | - |

## Key constraints

- This test calls real Win32 APIs and a real in-process function — no `FakeWin32Api`, no mocking seam. It is an integration test in the literal sense, and must be organized (e.g. a distinct `mhook_integration_tests` binary, or a clearly-separated test filter/tag within `mhook_tests`, confirmed against the as-built milestone 0003 test infrastructure) so the fast unit-test suite is not slowed down or made flaky by real OS-level hooking in CI — consistent with how milestone 0005 story 05.0's C ABI integration test is already organized.
- The hooked target must be safe to call repeatedly from a test process with no externally-visible side effect beyond what the test itself controls (e.g. incrementing a local counter) — no test hooks a function whose real side effects (network, filesystem, registry) could affect the test environment.
- The test must assert three things in sequence: the hook installs successfully, calling the hooked-through pointer produces the hook function's behavior (not the original's) while installed, and after the `Hook` object goes out of scope the original behavior is restored exactly.
- `/W4 /WX` and C++20 standard apply; this test still builds as part of the `mhook` target's test suite, just logically separated from the unit tests.

## Files or directories created or modified by this story

- `mhook/tests/integration/mhook_cxx_wrapper_integration_test.cpp` (new)
- `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt` (modified: integration test target or filter wiring)
