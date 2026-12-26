# Testing

Mhook++ uses GoogleTest and GoogleMock, pulled in via CMake `FetchContent`
and pinned to release `v1.15.2` by its commit hash
(`b514bdc898e2951020cbdca1304b75f5950d1f59`), not by the tag name, because a
tag can be moved upstream. To upgrade, change both the hash and its
`# vX.Y.Z` comment in the root `CMakeLists.txt`, and this page.

GoogleTest is fetched and built when the `MHOOK_BUILD_TESTS` option is `ON`,
which is the default. Set `-DMHOOK_BUILD_TESTS=OFF` for a library-only build
that needs no network access and does not pay GoogleTest's build cost.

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
in `tests/unit/mhook/`) and `git` on `PATH` with network access to `github.com`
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
`gmock` and `gmock_main`, plus `GTest::` aliases for each. Test targets under
`tests/` link:

```cmake
target_link_libraries(<test-target> PRIVATE <library-under-test> GTest::gtest_main GTest::gmock)
```

`GTest::gtest_main` supplies `main()` for the unit and mock targets;
`GTest::gmock` supplies GoogleMock (`MOCK_METHOD`, matchers) on top of
GoogleTest. `mhook_integration_tests` links `GTest::gtest` instead because its
custom `test_main.cpp` applies the runtime environment gate.

## Building and running tests

```
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

Add `-A x64` or `-A Win32` to the first command to pick the architecture, and
`-DCMAKE_POLICY_VERSION_MINIMUM=3.5` with CMake 4.0 or newer (see `CLAUDE.md`,
"Build"). With a multi-config generator (Visual Studio), pass the
configuration to `ctest` as well, for example `ctest --test-dir build -C Debug`.
`ctest --test-dir` needs CTest 3.20 or newer; with an older CTest, run
`ctest` from inside the build directory instead.

By default, `ctest` runs the unit and mock tests. It discovers the integration
tests and registers the E2E test, but reports them as skipped unless their
runtime environment flags are set:

- `MHOOK_RUN_INTEGRATION_TESTS` enables the real in-process hook tests.
- `MHOOK_RUN_E2E_TESTS` enables `mhook_e2e`.

The variables are checked when `ctest` runs, so changing them does not require
reconfiguring or rebuilding.

## Running the full test suite

In PowerShell:

```powershell
$env:MHOOK_RUN_INTEGRATION_TESTS = '1'
$env:MHOOK_RUN_E2E_TESTS = '1'
ctest --test-dir build -C Debug --output-on-failure
```

Or use CMake's cross-shell environment command:

```
cmake -E env MHOOK_RUN_INTEGRATION_TESTS=1 MHOOK_RUN_E2E_TESTS=1 ctest --test-dir build -C Debug --output-on-failure
```

Configure and build commands no longer need to opt into tests:

```
cmake -S . -B build
cmake --build build --config Debug
```

The suite has four GoogleTest binaries: the unit suites `mhook_tests` and
`disasm_pp_tests`, the mock suite `mhook_mock_tests`, and
`mhook_integration_tests`. Each registers one ctest entry per `TEST`. On top
of those is one end-to-end entry, `mhook_e2e`, which runs
the real `mhook-test-app --e2e` binary (see "End-to-end test" below). A plain
`ctest` runs unit and mock tests and skips integration and E2E tests; see
"Unit, mock, and integration tests" below for enabling or selecting one group.

`mhook_tests` (`tests/unit/mhook/`) calls the `mhook::detail` internals directly:

- `smoke_test.cpp`, a placeholder proving the harness runs end to end;
- `trampoline_struct_tests.cpp`: the `Trampoline` default state, buffer sizes
  and zeroed-storage equivalence, the non-convertible `Address<Tag>` types,
  and `CriticalSection`;
- `hook_placement_tests.cpp`: `skipJumps`, `disassembleAndSkip` (including the
  x64 RIP-relative cases and early-stop categories) and
  `fixupIpRelativeAddressing`;
- `mhook_header_tests.cpp` (milestone 0006): the public header `mhook.h`,
  covering the unchanged `Mhook_SetHook`/`Mhook_Unhook` signatures, the
  removed `_M_IX86_X64` macro and a lint for the old Doxygen typo (it reads the
  header through `MHOOK_PUBLIC_HEADER_PATH`, compiled in by CMake). It also
  checks that each null input returns `FALSE` without taking the hook lock.
  Its `CTranslationUnitLinksAndCalls` case calls into `mhook_c_abi_check.c`,
  a plain-C file compiled into `mhook_tests` that includes `mhook.h` and calls
  both functions, which proves the C-linkage symbols link;
- `Win32Api.StaticTeardown` (`win32_api_teardown_test.cpp`, a separate
  executable), checking that the default Win32 adapter survives static
  teardown.

`mhook_mock_tests` (`tests/mock/mhook/`) exercises the Win32 seam without
touching real threads or virtual memory:

- `trampoline_alloc_tests.cpp`: `decodableCodeSize` region clamping,
  `blockAlloc`'s spiral search, `trampolineAlloc` with the free list,
  `trampolineGet`, and `trampolineFree`;
- `thread_safety_tests.cpp`: retry, give-up, enumeration, suspension, resume,
  and teardown behavior through `FakeWin32Api`;
- `hook_transaction_tests.cpp`: deterministic `setHook`/`unhook`
  orchestration, including allocation and protection failures, rollback,
  successful restoration, and unknown trampoline rejection;
- `win32_api_mock_tests.cpp`: strict GoogleMock expectations for query and
  allocation contracts, thread retry call order, snapshot enumeration, hook
  rollback, and unhook restoration.

`disasm_pp_tests` (`tests/unit/disasm-pp/`):

- `Expected.*`: the in-house `disasmpp::Expected` (the C++20 stand-in for
  `std::expected`).
- `DecodeBattery.*`: the decode-correctness battery for `disasmpp::Decode`,
  and through it for the vendored `disasm` decoder, which has no test target
  of its own.
  - Every expected length cites an independent reference disassembler:
    MASM `ml`/`ml64` plus `dumpbin /disasm`.
  - The battery also covers the error paths (empty, truncated, invalid,
    over-long), a sweep of every one-byte and `0F xx` opcode, and a seeded
    20,000-input fuzz.
  - The two security regressions for the input cap are included.
  - Run it under `MHOOK_ENABLE_ASAN` to check for out-of-bounds reads.

`mhook_integration_tests` (`tests/integration/mhook/`, milestone 0006) hooks
real, running code in the test process through the public API only, with no
fake Win32 API and no `mhook::detail` call:

- `mhook_c_api_integration_test.cpp`: the raw C ABI.
  - `InstallsCallsAndRemovesRealHook` hooks a local `noinline` function with
    `Mhook_SetHook` and calls it once: the hook fires once and reaches the
    original once through the trampoline. After `Mhook_Unhook(&original)`
    (the slot `Mhook_SetHook` rewrote), the function runs unhooked again.
  - `HooksExportedWin32FunctionAndRestoresIt` does the same with
    `kernel32!GetCurrentProcessId`, called both through its `GetProcAddress`
    pointer and through the import. While hooked, both calls return a
    sentinel and the trampoline returns the real process id. After unhooking,
    every path returns the real id. The hook only intercepts calls from the
    test thread, and only while the test arms it, because every thread in the
    process reaches a hooked system function, including mhook's own thread
    enumeration inside `Mhook_Unhook`.
- `mhook_cxx_wrapper_integration_test.cpp`: the C++20 wrapper.
  `RaiiHookInstallsAndAutoUnhooksOnRealFunction` hooks a local function with
  `mhook::SetHook` inside a nested scope. The `Hook`'s destructor unhooks it
  at the end of that scope, with no explicit unhook call, and the test checks
  that the function runs unhooked again.
- `mhook_wrapper_tests.cpp`: dense wrapper ownership coverage using real local
  hooks through the public API. It covers move construction, move assignment,
  self-move, overwritten caller slots, checked reset failure, non-LIFO
  destruction, empty hooks, and null-input errors.

The local targets count their calls through a pointer argument, not a global.
On x64, a global access is RIP-relative, and mhook refuses a target whose
first 5 bytes hold a RIP-relative operand other than a 64-bit `mov`/`lea`
(milestone 0006, ruling D9). Each target has a distinct body, so `/OPT:ICF`
cannot fold it into another function, and each is called through a `volatile`
function pointer, so Release cannot inline the call. Every test unhooks
before it ends, because the tests share one process.

The `mhook` regression tests arrived with the core engine rewrite (milestone
0005).

The root `tests/CMakeLists.txt` owns all test registration and adds
`tests/unit/disasm-pp/`, `tests/unit/mhook/`, `tests/mock/mhook/`, and
`tests/integration/mhook/`; the root project adds `tests/` only when
`MHOOK_BUILD_TESTS=ON`. Their CMake files define `disasm_pp_tests`,
`mhook_tests`, `mhook_mock_tests`, and `mhook_integration_tests`
respectively. The integration target is built from
`tests/integration/mhook/*.cpp` (a glob: re-run CMake after adding a file).
Their cases are registered one per `TEST` with `gtest_discover_tests(...
DISCOVERY_MODE PRE_TEST)`: `ctest` lists the binary's tests when it runs,
rather than the build running the binary after linking. `enable_testing()`
is called once, in the root `CMakeLists.txt`, and covers every subdirectory
added after it.

## Unit, mock, and integration tests

Every ctest entry has one of four labels:

- `unit`: `mhook_tests`, `Win32Api.StaticTeardown` and `disasm_pp_tests`;
- `mock`: `mhook_mock_tests`;
- `integration`: `mhook_integration_tests`;
- `e2e`: `mhook_e2e` (see "End-to-end test" below).

```
ctest --test-dir build -C Debug -L unit          # the fast suite only
ctest --test-dir build -C Debug -L mock          # fake and strict-mock seams
ctest --test-dir build -C Debug -L integration   # skipped unless its flag is set
ctest --test-dir build -C Debug -L e2e           # skipped unless its flag is set
ctest --test-dir build -C Debug                  # runs unit/mock; skips gated tests
```

The integration tests are a separate executable rather than a filter inside
`mhook_tests` (milestone 0006, ruling D7). They patch live code in the
test process and really suspend its other threads, so a defect can crash or
hang the whole binary rather than fail one assertion. Keeping them out of
`mhook_tests` means a run of the unit suite can never be taken down by real
OS-level hooking, and a CI job can run the two groups separately. To check
that they are stable, set `MHOOK_RUN_INTEGRATION_TESTS` and run the binary
directly with `--gtest_repeat=20 --gtest_shuffle`. Each repetition hooks and
unhooks the same functions again in one process.

## End-to-end test

`mhook_e2e` is the project's only end-to-end test (milestone 0007, story 03.0),
and it must stay the only one. Add any new end-to-end scenario as another check
inside it, not as a second ctest entry. It is registered in
`tests/CMakeLists.txt` through `tests/run_if_env.cmake`, with label `e2e` and a
30-second `TIMEOUT`, so a hung hook fails instead of blocking the run. CTest
reports it as skipped unless `MHOOK_RUN_E2E_TESTS` exists in its environment.
Like every other test, it exists only when `MHOOK_BUILD_TESTS=ON`, which is the
default.

Unlike the GoogleTest binaries, it launches the shipped `mhook-test-app`
executable as a separate process and hooks real, unmocked Windows APIs:
`ntdll!NtOpenProcess`, reached through `OpenProcess`, and `ws2_32!getaddrinfo`.
For each one, `tests/e2e/mhook-test-app/src/e2e_self_check.cpp` checks that:

- the hook installs;
- the slot holds the trampoline;
- the hook fires and sees the call's arguments, counted through atomics, never
  by parsing console text;
- the call through the trampoline returns a correct result;
- `Hook::Reset()` unhooks;
- the slot holds the original function address again;
- the target's first 16 code bytes match their pre-hook snapshot;
- a second call works and no longer reaches the hook.

Each check prints `E2E ok   [<id>]` to stdout or `E2E FAIL [<id>]: <reason>`
to stderr. The process exits 0 only if every check passed. Run it directly
with `mhook-test-app --e2e`, or with:

```
cmake -E env MHOOK_RUN_E2E_TESTS=1 ctest --test-dir build -C Debug -R mhook_e2e --output-on-failure
```

## Mocking the Win32 API

`mhook.cpp` makes its thread-suspension and memory-protection calls
(Toolhelp enumeration, `OpenThread`, `SuspendThread`/`ResumeThread`,
`GetThreadContext`, `Sleep`, `VirtualProtect`/`VirtualQuery`/`VirtualAlloc`/`VirtualFree`)
through `mhook::IWin32Api` (`mhook/include/mhook/win32_api.h`). The library
always uses `mhook::defaultWin32Api()`, which forwards to the real API; a test
passes its own implementation instead. See `ARCHITECTURE.md` §6.

- `tests/mock/mhook/fake_win32_api.h` provides `FakeWin32Api`, a behavioural fake
  with scripted fake threads (an id plus the instruction pointer each
  `GetThreadContext` reports) and per-thread call counters. It hands out real
  event handles because `mhook.cpp` closes them with the real `CloseHandle`.
  It also has an opt-in memory model (fake regions answering `VirtualQuery`
  and `VirtualAlloc`), `VirtualProtect` call logging, and failure injection;
  without the
  memory model, `VirtualQuery`/`VirtualAlloc` fail.
- The functions under test are declared in the private header
  `mhook/src/mhook_internal.h` (`namespace mhook::detail`, external linkage);
  `mhook_mock_tests` has `mhook/src` on its include path and calls them directly,
  for example `mhook::detail::suspendOtherThreads`. The `mhook` library is compiled identically whether or not `MHOOK_BUILD_TESTS` is
  on.
- `IWin32Api::sleep` is part of the seam, so `FakeWin32Api` records each
  call (`sleepCallCount()`, `sleepDurations()`) and a suspend retry costs no
  real time.
- `tests/mock/mhook/mock_win32_api.h` implements all 12 methods with
  `MOCK_METHOD`; `StrictMock<MockWin32Api>` verifies exact calls and order.

All GoogleTest targets build under the same `/W4 /WX` gate as the product
targets, and under `MHOOK_ENABLE_ASAN` like them (see
[sanitizers.md](sanitizers.md) for running an ASan build, which needs the
ASan runtime DLL on `PATH`).
