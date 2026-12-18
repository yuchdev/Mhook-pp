# Story 01.0 - Wire GoogleTest/GoogleMock as a dependency

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** [docs/roadmap/0002-cxx20-toolchain-baseline/plan.md](/docs/roadmap/0002-cxx20-toolchain-baseline/plan.md) (GoogleTest/GoogleMock headers assume a modern C++ standard, already raised to C++20 by that milestone)

## Scope

This story chooses and documents a dependency strategy for GoogleTest/GoogleMock — CMake `FetchContent`, pinned to a specific GoogleTest release tag — and wires it at the root `CMakeLists.txt` so that `disasm/tests/` and `mhook/tests/` (added in story 02.0) can each `target_link_libraries(... GTest::gtest_main GTest::gmock)`. `FetchContent` is recommended over requiring vcpkg/Conan specifically because this avoids adding a system-level package-manager dependency for a small Windows-only library — a contributor can still build the whole project with nothing more than CMake and a Visual Studio toolchain, which is the project's existing build story per `CLAUDE.md`.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Choose and wire dependency manager](01-choose-and-wire-dependency-manager.md) | ⬜ Not started | 02 |
| 02 | [Add GTest/GMock to the build](02-add-gtest-gmock-to-build.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- GoogleTest is pinned to a specific release tag (not `main`/a floating branch) in the `FetchContent_Declare` call — reason: reproducible builds; a floating dependency would make CI (milestone 0008) and local builds potentially diverge over time.
- `enable_testing()` and `ctest`-registration itself is story 02.0's job; this story's scope stops at making `GTest::gtest_main`/`GTest::gmock` link-able targets available to the root build.
- No vcpkg, Conan, or other package manager is introduced — `FetchContent` (built into CMake 3.11+) is the sole mechanism, per this story's documented decision.
- Building GoogleTest from source via `FetchContent` must not become a required step for building `disasm`, `mhook`, or `mhook-test-app` themselves — it should only be pulled in when a `tests/` subdirectory that depends on it is configured, so a contributor who only wants the library targets doesn't pay the GTest build cost.

## Files or directories created or modified by this story

- `CMakeLists.txt` (root, modified — adds the `FetchContent` declaration and population for GoogleTest)
- `docs/dev/testing.md` (new — records the dependency-strategy decision and rationale in full; the milestone's [plan.md](../plan.md) also carries a summary of this decision in its own Rationale section)
