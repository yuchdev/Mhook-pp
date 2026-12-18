# 01 - Choose and wire dependency manager

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Document the `FetchContent`-based dependency decision in `docs/dev/testing.md`, and add the `FetchContent_Declare`/`FetchContent_MakeAvailable` wiring for GoogleTest to the root `CMakeLists.txt`, pinned to a specific release tag, guarded so it only activates when test targets are actually configured.

## Files

- **Create** `docs/dev/testing.md`:
  ```markdown
  # Testing

  MhookPlus uses GoogleTest and GoogleMock, pulled in via CMake `FetchContent`
  and pinned to release tag `v1.15.2`.

  ## Why FetchContent, not vcpkg/Conan

  This is a small, Windows-only library (see `CLAUDE.md`) buildable today with
  nothing beyond CMake and a Visual Studio toolchain or MinGW cross-compiler.
  Adding a package manager solely to obtain a test framework would raise the
  barrier to building the project for every contributor, including those who
  never touch the test targets. `FetchContent` ships with CMake itself and
  needs no extra tool installation; pinning to a release tag (not a floating
  branch) keeps the dependency reproducible.

  ## Building and running tests

  \`\`\`
  cmake -S . -B build -DMHOOK_BUILD_TESTS=ON
  cmake --build build
  ctest --test-dir build
  \`\`\`
  ```
- **Modify** `/CMakeLists.txt` (root):
  ```diff
   cmake_minimum_required(VERSION 3.0)
   project(mhook)

   option(MHOOK_ENABLE_ASAN "Enable MSVC AddressSanitizer for Debug builds" OFF)
  +option(MHOOK_BUILD_TESTS "Build GoogleTest-based unit/mock test targets" OFF)
  +
  +if (MHOOK_BUILD_TESTS)
  +  include(FetchContent)
  +  FetchContent_Declare(
  +    googletest
  +    GIT_REPOSITORY https://github.com/google/googletest.git
  +    GIT_TAG        v1.15.2
  +  )
  +  # Keep gtest's own runtime-library setting consistent with this project's
  +  # MSVC CRT linkage rather than overriding it per /MD vs /MT.
  +  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  +  FetchContent_MakeAvailable(googletest)
  +endif ()

   add_subdirectory(disasm)
   add_subdirectory(mhook)
   add_subdirectory(mhook-test-app)
  ```

## Functions and Classes

N/A - this task only adds CMake dependency-fetching logic and a documentation file; no C++ function, class, or type is introduced.

## Constraints

- `MHOOK_BUILD_TESTS` defaults to `OFF` — reason: fetching and building GoogleTest from source should not be a cost paid by a contributor who only wants to build `disasm`/`mhook`/`mhook-test-app`, matching this story's Key constraints.
- The `GIT_TAG` must be an exact release tag (e.g. `v1.15.2`), never a branch name like `main` — reason: reproducibility, per the dependency-strategy decision recorded in `docs/dev/testing.md`.
- `gtest_force_shared_crt` is set because MSVC requires the test binary and GoogleTest to agree on static vs. dynamic CRT linkage, and this project's existing targets do not override the CRT choice — leaving this unset is a common source of MSVC link errors with GoogleTest.
- The `FetchContent` block is wrapped in `if (MHOOK_BUILD_TESTS)` so the network fetch and GoogleTest build only occur when explicitly requested.

## Tests

Run `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON` and confirm CMake successfully fetches and configures GoogleTest (no network/tag-resolution error). Run `cmake -S . -B build-notests` (option left at default `OFF`) and confirm no network fetch occurs and configuration still succeeds for the three library/app targets.

## Success criteria

- [ ] `docs/dev/testing.md` exists and documents the `FetchContent` decision and the exact pinned release tag.
- [ ] `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON` successfully fetches and configures GoogleTest at the pinned tag.
- [ ] `cmake -S . -B build-notests` (default options) configures successfully with zero GoogleTest fetch activity.
- [ ] `grep -n 'GIT_TAG' CMakeLists.txt` shows an exact release tag, not a branch name.
