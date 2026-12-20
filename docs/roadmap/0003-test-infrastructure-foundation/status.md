Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Wire GoogleTest/GoogleMock as a dependency | ✅ Complete | ✅ |
| 02.0 | mhook test target scaffolding | ✅ Complete | ✅ |
| 03.0 | Win32 API mocking seam in `mhook` | ✅ Complete | ✅ |

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full MhookPlus C++20 rewrite roadmap. No implementation has started.
- **2026-12-20, Phase R audit (implement-milestone run):** status NEW; no story artifact pre-existed (no `tests/`, no GoogleTest wiring, no `IWin32Api`). Every story has a README and one spec per task row; no spec was missing. These spec defects were found against the as-built `mhook.cpp`. All are implementation-level, so the loop corrects them in place instead of raising a contract fork:
  - 01.0 README and 01.0/02 mention a `disasm/tests/` target that story 02.0 rules out. Corrected to `mhook/tests/` only.
  - 03.0/02 says to thread `IWin32Api&` into `BlockAlloc`. Its only caller is `TrampolineAlloc`, so the reference is threaded through `TrampolineAlloc` too.
  - 03.0/02 says `Mhook_SetHook`'s failure-path `VirtualFree` becomes `api.virtualFree`. `mhook.cpp` has no `VirtualFree` call at all, because trampoline blocks are never freed (ARCHITECTURE.md §5). `IWin32Api::virtualFree` is kept as specified but has no call site yet.
  - 03.0/04 `GivesUpAfterThreeRetries` expects `resumeCallCount == 3`. `SuspendOneThread` resumes once per retry (3) and once more on give-up, so the real count is 4. The test asserts 4, because the spec's own constraint forbids changing the algorithm.
  - 03.0/03 suggests synthetic `HANDLE` values (`threadId + 1`) for fake threads. `SuspendOneThread`, `SuspendOtherThreads` and `ResumeOtherThreads` call the real `CloseHandle` (outside the seam), so a synthetic value could close an unrelated live handle in the test process. `FakeWin32Api` instead hands out real, owned event handles that `CloseHandle` can close safely.
  - 03.0/04 needs a link-time entry point into the `static` `SuspendOtherThreads`. It is provided under `#ifdef MHOOK_BUILD_TESTS` in `mhook.cpp`, a compile definition the `mhook` target gets only when the option is ON, as the spec allows. `ResumeOtherThreads` is exposed the same way so the test can release the global handle list it suspended into.

## Task details

### Story 01.0 - Wire GoogleTest/GoogleMock as a dependency (✅ 2026-12-20)

**Delivered:**
- Root `CMakeLists.txt`: `MHOOK_BUILD_TESTS` option (default `OFF`). Inside its guard: a CMake ≥ 3.18 check, `FetchContent_Declare(googletest)` pinned to commit `b514bdc898e2951020cbdca1304b75f5950d1f59` (`v1.15.2`), `gtest_force_shared_crt=ON`, `INSTALL_GTEST=OFF`, `FetchContent_MakeAvailable`, and `enable_testing()`. When `MHOOK_ENABLE_ASAN` is also on, the GoogleTest targets get `/fsanitize=address` in Debug. The `/RTC` stripping now runs before GoogleTest is configured.
- `docs/dev/testing.md` (new): the FetchContent decision, the pin and how to upgrade it, the requirements, the link targets, and build/run commands.

**Tests / gate:**
- Configure with `-DMHOOK_BUILD_TESTS=ON` (x64, Win32): the fetch lands at `b514bdc`, and a root `CTestTestfile.cmake` is generated.
- Default configure: no `_deps/`, and `mhook/tests` is not configured.
- A scratch target (not committed) linking `GTest::gtest_main` + `GTest::gmock` built and passed one `MOCK_METHOD` test.
- `/verify-task` PASS. `/pr-review`: feature LGTM, security PASS.

**Reconciliation note:** the spec's `GIT_TAG v1.15.2` criterion is *superseded by* a commit-hash pin with a `# v1.15.2` comment, per the security review (MEDIUM, CWE-494: tags are mutable). The spec's CMake 3.14 floor is *superseded by* 3.18, because `DISCOVERY_MODE` needs it.

### Story 02.0 - mhook test target scaffolding (✅ 2026-12-20)

**Delivered:**
- `mhook/tests/CMakeLists.txt`: the `mhook_tests` executable, linking `mhook GTest::gtest_main GTest::gmock`, at `/W4 /WX`, with the same opt-in ASan Debug block as `mhook-test-app`, registered with `gtest_discover_tests(... DISCOVERY_MODE PRE_TEST)`.
- `mhook/tests/smoke_test.cpp`: `TEST(Smoke, TrueIsTrue)`.
- `mhook/CMakeLists.txt`: `add_subdirectory(tests)` guarded by `MHOOK_BUILD_TESTS`.
- Docs: `docs/dev/testing.md` gains "Running the full test suite"; `docs/dev/sanitizers.md` covers the tests and GoogleTest under ASan.

**Tests / gate:**
- Clean x64 and Win32 builds with tests ON: zero warnings, and `ctest -C Debug` gives `100% tests passed, 0 tests failed out of 1`.
- ASan + tests (x64 Debug): links and passes. Before the fix it failed with LNK2038 `annotate_string`/`annotate_vector`, so GoogleTest is now instrumented too.
- `mhook-test-app` parity against the milestone 0001 baseline: identical on x64 and Win32, ignoring the HeapAlloc/NtClose lines that vary by design.
- Task 02 (register ctest at root): no root change was needed. The single `enable_testing()` reaches `mhook/tests`.

**Reconciliation note:** `DISCOVERY_MODE PRE_TEST` was added to the spec's plain `gtest_discover_tests(${TARGET})`, so that an ASan build does not need the ASan runtime DLL on `PATH` just to build.

### Story 03.0 - Win32 API mocking seam in `mhook` (✅ 2026-12-20)

**Delivered:**
- `mhook/include/mhook/win32_api.h`: `mhook::IWin32Api` with exactly the 11 specified methods (Doxygen-documented), plus the `mhook::defaultWin32Api()` declaration.
- `mhook/src/win32_api.cpp`: the default `Win32Api`, which forwards unchanged. Toolhelp is resolved with `GetProcAddress(GetModuleHandleA("kernel32"), ...)`.
- `mhook/src/mhook.cpp`: `IWin32Api&` threaded through `SuspendOneThread`, `SuspendOtherThreads`, `ResumeOtherThreads`, `TrampolineAlloc` and `BlockAlloc`. `Mhook_SetHook`/`Mhook_Unhook` take `defaultWin32Api()` once. The `fn*` Toolhelp globals are removed. The diff is 43 lines changed one-for-one, all call-site redirection or parameter threading. Test-only `mhook::test::CallSuspendOtherThreadsForTest`/`CallResumeOtherThreadsForTest` are compiled under `#ifdef MHOOK_BUILD_TESTS`.
- `mhook/tests/`: `FakeWin32Api` (`.h`/`.cpp`), `mhook_test_hooks.h`, `suspend_other_threads_mock_test.cpp` (2 cases), and the `CMakeLists.txt` sources. `mhook/CMakeLists.txt` adds `target_compile_definitions(mhook PRIVATE MHOOK_BUILD_TESTS)` under the option.
- Docs: `ARCHITECTURE.md` §1, §3 and §6 (the new subsection "The `IWin32Api` seam"), `CLAUDE.md` (build and architecture bullets), and `docs/dev/testing.md` ("Mocking the Win32 API").

**Tests / gate:**
- x64 and Win32 Debug builds with tests on: zero warnings, and `ctest -C Debug` reports 3/3 passing (`Smoke.TrueIsTrue` plus both `SuspendOtherThreadsMock` cases).
- ASan Debug (x64 and Win32): 3/3 passing, and `mhook-test-app` prints no AddressSanitizer report.
- `mhook-test-app` parity against the 0001 baseline, ignoring HeapAlloc/NtClose lines: 5/5 runs identical on x64 and 5/5 on Win32.
- Format gate: `scripts/check_format.sh` reports 7 files clean (all new files are gated).
- `/verify-task` PASS. `/pr-review`: feature LGTM, security PASS (no CRITICAL/HIGH). Applied from review:
  - The default `Win32Api` Toolhelp forwarders fail like the real API (`INVALID_HANDLE_VALUE`/`FALSE`, `ERROR_PROC_NOT_FOUND`) instead of calling a NULL pointer (MEDIUM, CWE-476; the old globals had the same gap).
  - Configure prints a `STATUS` notice when the `mhook` library contains test-only entry points (MEDIUM, CWE-489). A configure-time Release ban was not added, because a multi-config generator does not know the configuration when it configures.
  - `FakeWin32Api::thread32First/Next` reject unknown snapshot handles.
  - After these fixes: 3/3 tests pass on x64 and Win32, and test-app parity is OK on both.

**Reconciliation note:**
- 01 *consumed*. Parameter names and private members follow the coding standard (`snake_case`, `_snake_case`) rather than the spec snippet's camelCase. The header also declares `defaultWin32Api()`, which the spec snippet omitted.
- 02 *consumed*, with the Phase R corrections: `TrampolineAlloc` is threaded too, and there is no `VirtualFree` call site. Toolhelp resolution now happens on the first `Mhook_*` call instead of at static initialisation. It is the same lookup through the same module, only later.
- 03 *consumed*, with these departures: `FakeThread` fields are `thread_id`/`ip_sequence` and the unused `suspendCount` field is dropped, since the fake tracks it internally. Handles are real owned events, not synthetic values (Phase R). `virtualQuery`/`virtualAlloc` fail rather than "always succeed", because a fake success pointer would be written through by `BlockAlloc`. `getThreadContextCallCount` was added.
- 04 *consumed*. `GivesUpAfterThreeRetries` asserts `resumeCallCount == 4`, not the spec's 3 (Phase R). Both tests also call `CallResumeOtherThreadsForTest`, which releases the global handle list and asserts the post-resume count.

**Gate status (2026-12-20):** all three stories ✅. ctest passes `mhook_tests` 3/3 in x64 and Win32 Debug, plain and ASan. A default configure fetches nothing and does not configure `mhook/tests`. `mhook-test-app` output matches the 0001 baseline on x64 and Win32. `/pr-review` passed for every story: feature LGTM, security PASS. `/link-check` found 0 problems. Architectures built and run: x64 and Win32 (Debug). Not exercised: Release builds, and the non-MSVC `-Werror` branch.

## Milestone 3 - closing summary

**Delivered:**
- GoogleTest/GoogleMock v1.15.2 via `FetchContent`, pinned by commit hash, behind `MHOOK_BUILD_TESTS` (default OFF). It is ASan-compatible.
- `mhook_tests`, registered with ctest per case (`DISCOVERY_MODE PRE_TEST`), at `/W4 /WX`.
- The `mhook::IWin32Api` seam, threaded through `mhook.cpp`'s suspension and allocation paths with no behaviour change.
- `FakeWin32Api` and two demonstrative mock tests of `SuspendOneThread`'s retry and give-up branches.

**Decisions ratified during the run** (no user fork was needed; all are recorded above):
- Six Phase R spec corrections.
- The hash pin instead of a tag pin.
- A CMake 3.18 floor.
- GoogleTest is instrumented under ASan.
- The fake hands out real owned handles.
- Toolhelp is resolved lazily on the first `Mhook_*` call (ARCHITECTURE.md §6).

**Follow-ups for later milestones:**
- 0005, from the review: tests for a `createToolhelp32Snapshot` failure, a zero-thread process, and a failed `suspendThread`.
- 0005: a fixture teardown that always resumes, and a handle-count check (`GetProcessHandleCount`).
- 0005: consider seaming `Sleep`, so that retry tests do not cost 100 ms each.
- 0008: in CI, pre-populate the GoogleTest source with `FETCHCONTENT_FULLY_DISCONNECTED`, and run test jobs without secrets.
- 0008: consider `/guard:cf`.
- Before any packaging or install rule exists, make it refuse a library built with `MHOOK_BUILD_TESTS=ON`.
