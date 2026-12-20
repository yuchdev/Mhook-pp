# Testing

MhookPlus uses GoogleTest and GoogleMock, pulled in via CMake `FetchContent`
and pinned to release `v1.15.2` by its commit hash
(`b514bdc898e2951020cbdca1304b75f5950d1f59`), not by the tag name, because a
tag can be moved upstream. To upgrade, change both the hash and its
`# vX.Y.Z` comment in the root `CMakeLists.txt`, and this page.

GoogleTest is fetched and built only when the `MHOOK_BUILD_TESTS` option is
`ON` (default `OFF`), so a library-only build needs no network access and
does not pay GoogleTest's build cost.

## Why FetchContent, not vcpkg/Conan

This is a small, Windows-only library (see `CLAUDE.md`) buildable today with
nothing beyond CMake and a Visual Studio toolchain or MinGW cross-compiler.
Adding a package manager solely to obtain a test framework would raise the
barrier to building the project for every contributor, including those who
never touch the test targets. `FetchContent` ships with CMake itself and
needs no extra tool installation; pinning to one release commit (not a
floating branch) keeps the dependency reproducible.

Requirements when `MHOOK_BUILD_TESTS=ON`: CMake 3.18 or newer
(`FetchContent_MakeAvailable`, and `gtest_discover_tests(... DISCOVERY_MODE)`
in `mhook/tests/`) and `git` on `PATH` with network access to `github.com`
on the first configure. The checkout is kept in `<build>/_deps/`, but a later
configure may still contact the remote; pass
`-DFETCHCONTENT_UPDATES_DISCONNECTED=ON` (or `FETCHCONTENT_FULLY_DISCONNECTED`)
to work offline once it exists.

The root `CMakeLists.txt` also sets two GoogleTest cache options:

- `gtest_force_shared_crt=ON`: GoogleTest links the dynamic CRT (`/MD`,
  `/MDd`) like this project's own targets. A mismatch is a common source of
  MSVC link errors (LNK2038).
- `INSTALL_GTEST=OFF`: GoogleTest is a test-only dependency and is never
  installed.

## Link targets

`FetchContent_MakeAvailable(googletest)` defines `gtest`, `gtest_main`,
`gmock` and `gmock_main`, plus `GTest::` aliases for each. A
`tests/CMakeLists.txt` in this repository links:

```cmake
target_link_libraries(<test-target> PRIVATE <library-under-test> GTest::gtest_main GTest::gmock)
```

`GTest::gtest_main` supplies `main()`; `GTest::gmock` supplies GoogleMock
(`MOCK_METHOD`, matchers) on top of GoogleTest.

## Building and running tests

```
cmake -S . -B build -DMHOOK_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build
```

Add `-A x64` or `-A Win32` to the first command to pick the architecture, and
`-DCMAKE_POLICY_VERSION_MINIMUM=3.5` with CMake 4.0 or newer (see `CLAUDE.md`,
"Build"). With a multi-config generator (Visual Studio), pass the
configuration to `ctest` as well, for example `ctest --test-dir build -C Debug`.
`ctest --test-dir` needs CTest 3.20 or newer; with an older CTest, run
`ctest` from inside the build directory instead.

## Running the full test suite

```
cmake -S . -B build -DMHOOK_BUILD_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Expect one passing test today: `Smoke.TrueIsTrue` from `mhook_tests`. It is
a placeholder proving the harness runs end to end; real test cases are
added alongside the mhook core engine rewrite (milestone 0005 onward).
`disasm` itself has no test target here — it is tested only transitively,
through `disasm_pp_tests` once the `disasm-pp` wrapper target exists
(milestone 0004).

`mhook/tests/CMakeLists.txt` defines `mhook_tests` and is added by
`mhook/CMakeLists.txt` only when `MHOOK_BUILD_TESTS=ON`. Its cases are
registered one per `TEST` with `gtest_discover_tests(... DISCOVERY_MODE
PRE_TEST)`: `ctest` lists the binary's tests when it runs, rather than the
build running the binary after linking. `enable_testing()` is called once,
in the root `CMakeLists.txt`, and covers every subdirectory added after it.

`mhook_tests` builds under the same `/W4 /WX` gate as the product targets,
and under `MHOOK_ENABLE_ASAN` like them (see [sanitizers.md](sanitizers.md)
for running an ASan build, which needs the ASan runtime DLL on `PATH`).
