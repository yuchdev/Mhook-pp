# Testing

MhookPlus uses GoogleTest and GoogleMock, pulled in via CMake `FetchContent`
and pinned to release tag `v1.15.2`. They are fetched and built only when the
`MHOOK_BUILD_TESTS` option is `ON` (default `OFF`), so a library-only build
needs no network access and does not pay GoogleTest's build cost.

## Why FetchContent, not vcpkg/Conan

This is a small, Windows-only library (see `CLAUDE.md`) buildable today with
nothing beyond CMake and a Visual Studio toolchain or MinGW cross-compiler.
Adding a package manager solely to obtain a test framework would raise the
barrier to building the project for every contributor, including those who
never touch the test targets. `FetchContent` ships with CMake itself and
needs no extra tool installation; pinning to a release tag (not a floating
branch) keeps the dependency reproducible.

Requirements when `MHOOK_BUILD_TESTS=ON`: CMake 3.14 or newer
(`FetchContent_MakeAvailable`) and `git` on `PATH` with network access to
`github.com` on the first configure. Later configures reuse the checkout in
`<build>/_deps/`.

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
