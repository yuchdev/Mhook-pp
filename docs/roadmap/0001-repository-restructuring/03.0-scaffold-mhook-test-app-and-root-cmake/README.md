# Story 03.0 - Scaffold `mhook-test-app` and rewrite root CMake

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 02.0 (needs the `mhook` target already present at its new root-level path, since the test app links against it and includes `<mhook/mhook.h>`)

## Scope

This story creates the root-level `mhook-test-app/` target: a new `mhook-test-app/src/` directory (no `include/mhook-test-app/` content is needed yet, since the test application has no header of its own today — the directory is still scaffolded per the target layout for consistency with `disasm/` and `mhook/`), migrates `test-application/mhook-test-application.cpp` (224 lines) into `src/`, updates its include of `mhook.h` (currently the angle-bracket form `#include <mhook.h>`, resolved via the old `test-application/CMakeLists.txt`'s `include_directories(${CMAKE_SOURCE_DIR}/mhook/mhook-lib)`) to the new public form `#include <mhook/mhook.h>`, rewrites the root `CMakeLists.txt` to add the three new subdirectories instead of the two old ones, and rewrites `mhook-test-app/CMakeLists.txt` with target name `mhook-test-app` linking `mhook` and `ws2_32`. This story is last in the milestone because it is the one that finally retires the old `test-application/` directory and the old root `CMakeLists.txt` wiring, completing the move.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Create the mhook-test-app skeleton](01-create-mhook-test-app-skeleton.md) | ⬜ Not started | 02 |
| 02 | [Migrate test application sources](02-migrate-test-application-sources.md) | ⬜ Not started | 03 |
| 03 | [Rewrite root and per-target CMakeLists](03-rewrite-root-and-per-target-cmakelists.md) | ⬜ Not started | 04 |
| 04 | [Tests](04-tests.md) | ⬜ Not started | - |

## Key constraints

- The test application has no header file today (`test-application/` contains only `mhook-test-application.cpp` and `CMakeLists.txt`); `mhook-test-app/include/mhook-test-app/` is still created for layout consistency but starts and stays empty for this milestone.
- The old `test-application/` directory must be fully emptied by the end of this story.
- The root `CMakeLists.txt`'s `add_subdirectory(mhook)` and `add_subdirectory(test-application)` lines are replaced with `add_subdirectory(disasm)`, `add_subdirectory(mhook)`, `add_subdirectory(mhook-test-app)` — the `cmake_minimum_required(VERSION 3.0)` and `project(mhook)` lines are untouched in this milestone.
- `mhook-test-app/CMakeLists.txt` must define a target literally named `mhook-test-app` (replacing the old `mhook_example` target name) linking both `mhook` and `ws2_32`, and must declare `add_dependencies(mhook-test-app mhook)` as the old `test-application/CMakeLists.txt` did, to preserve build-order guarantees.
- This story's exit is also the milestone's exit: a clean full rebuild from repo root must produce all three targets with zero source left under any of the three old paths (`mhook/mhook-lib`, `mhook/disasm-lib`, `test-application/`), and the test app's console output must be unchanged from a captured pre-restructuring baseline run.

## Files or directories created or modified by this story

- `CMakeLists.txt` (root, modified — `add_subdirectory` lines rewritten)
- `mhook-test-app/CMakeLists.txt` (new, replacing `test-application/CMakeLists.txt`)
- `mhook-test-app/src/mhook-test-application.cpp` (new, migrated)
- `mhook-test-app/include/mhook-test-app/` (new, empty placeholder directory)
- `test-application/` (deleted at the end of this story, once migration is verified)
