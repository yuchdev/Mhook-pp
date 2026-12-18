# Story 02.0 - mhook test target scaffolding

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 (needs `GTest::gtest_main`/`GTest::gmock` already link-able and `enable_testing()` already called at root scope)

## Scope

This story adds `mhook/tests/CMakeLists.txt`, building an `mhook_tests` executable registered via `gtest_discover_tests` (GoogleTest's CMake helper, which enumerates individual `TEST`/`TEST_F` cases into `ctest` automatically, rather than the coarser `add_test` that registers the whole binary as one test), starting with one trivial `TEST(Smoke, TrueIsTrue)` placeholder proving the harness runs top-to-bottom. The root `CMakeLists.txt` is updated to add `mhook`'s `tests/` subdirectory when `MHOOK_BUILD_TESTS` is on.

`disasm` gets no test target in this story (hence this story's name is "mhook test target scaffolding," not "per-library"): `disasm` is never modified by this roadmap beyond milestone 0001's relocation, and the architecture adopted for it is "wrap, don't rewrite" (see milestone 0004) — all C++20 code that calls into `disasm` lives in the new `disasm-pp` wrapper target instead. `disasm`'s decoder is therefore tested only transitively, through `disasm_pp_tests` once `disasm-pp` exists (milestone 0004); authoring a `disasm_tests` target here would test a C ABI no later milestone ever builds on directly.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Create mhook tests target](01-create-mhook-tests-target.md) | ⬜ Not started | 02 |
| 02 | [Register ctest at root](02-register-ctest-at-root.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- The test target's single smoke test must be literally `TEST(Smoke, TrueIsTrue)` (or an equivalent unmistakably-trivial assertion) — this milestone's Non-goals explicitly rule out authoring real regression tests here; the smoke test's only job is proving the harness runs.
- `mhook/tests/CMakeLists.txt` is only added to the build when `MHOOK_BUILD_TESTS` is `ON`, consistent with story 01.0's guard — `mhook/CMakeLists.txt` gets a conditional `add_subdirectory(tests)`, keeping the root `CMakeLists.txt` as the thin dispatcher it already is rather than reaching into nested paths.
- `mhook_tests` links against both `mhook` and `disasm` (transitively, via `mhook`'s existing `PUBLIC` link to `disasm`) plus `GTest::gtest_main`/`GTest::gmock` — there is no `disasm` test target for it to depend on.
- `gtest_discover_tests` (not plain `add_test`) is used so individual `TEST(...)` cases show up as separate `ctest` entries — this matters once milestones 0005-0007 add many real test cases to `mhook_tests`; discovering them individually from the start avoids a later rework of the registration mechanism.

## Files or directories created or modified by this story

- `mhook/tests/CMakeLists.txt` (new)
- `mhook/tests/smoke_test.cpp` (new — the one `TEST(Smoke, TrueIsTrue)` placeholder)
- `mhook/CMakeLists.txt` (modified — adds a conditional `add_subdirectory(tests)` guarded by `MHOOK_BUILD_TESTS`)
