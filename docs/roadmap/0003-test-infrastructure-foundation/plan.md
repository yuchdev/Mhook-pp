# Milestone 0003 - Test Infrastructure Foundation

MhookPlus has no test framework anywhere in its real product code today — `test-application` (renamed `mhook-test-app` by milestone 0001) is a manual, eyeball-the-console-output demo with zero assertions. This milestone stands up GoogleTest/GoogleMock as a build dependency, adds a per-library test target for `mhook` (`mhook_tests`) registered with `ctest`, and defines a Win32-API mocking seam inside `mhook` so that thread-suspension and memory-protection calls can be swapped out for a fake implementation in unit tests. It is infrastructure only: `mhook_tests` ships with exactly one trivial smoke test, proving the harness runs top-to-bottom, not a real regression suite. `disasm` gets no test target here — it is tested only transitively, through `disasm_pp_tests` once the `disasm-pp` wrapper target exists (milestone 0004), since `disasm` itself is never modified by this roadmap beyond milestone 0001's relocation.

This milestone is sequenced after milestone 0002 (C++20 toolchain baseline) because GoogleTest/GoogleMock's headers assume a modern C++ standard and the project's own warning/sanitizer gates should already be in place before test binaries start getting built under them. It is sequenced before milestones 0004-0007 (the disasm-pp wrapper library, mhook core engine rewrite, public API, and test-app rewrite) because every one of those milestones' own unit/mock tests need the `mhook_tests` target and the `IWin32Api` mocking seam to already exist — this milestone is the enabler, not the consumer, of real test cases.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-wire-googletest-googlemock-as-a-dependency/README.md) | Wire GoogleTest/GoogleMock as a dependency | Test infrastructure | GTest/GMock available to all `tests/` subdirectories via `FetchContent` |
| [02.0](./02.0-mhook-test-target-scaffolding/README.md) | mhook test target scaffolding | Test infrastructure | `mhook_tests` target registered with `ctest`, with one smoke test (`disasm` gets no test target here — see the story's Scope) |
| [03.0](./03.0-win32-api-mocking-seam-in-mhook/README.md) | Win32 API mocking seam in `mhook` | Test infrastructure | `IWin32Api` abstraction + `FakeWin32Api` test double, proven swappable by a mock test |

## Rationale

Without this milestone, milestone 0005 (the mhook core engine rewrite) would have no way to unit-test `SuspendOtherThreads`'s retry logic (suspend, check instruction pointers, resume-sleep-retry up to 3 times, give up) without actually spawning and suspending real OS threads in a test run — slow, flaky, and unable to deterministically exercise the retry-exhaustion path. Standing up the `IWin32Api` seam now, against the restructured-and-C++20-baselined `mhook.cpp` from milestones 0001-0002, means the rewrite milestones inherit a working mocking mechanism from day one rather than inventing one mid-rewrite. `disasm` gets no equivalent test target here, since it is never rewritten: milestone 0004 gives `disasm-pp` (not `disasm`) a dedicated `disasm_pp_tests` target, which is where instruction-length and RIP-relative-detection tests land instead.

**Dependency-manager decision:** GoogleTest/GoogleMock is pulled in via CMake `FetchContent`, pinned to a specific GoogleTest release tag, rather than via vcpkg or Conan. Rationale: MhookPlus is a small, Windows-only library (per `CLAUDE.md`) whose entire build today needs nothing beyond CMake and a Visual Studio toolchain (or a MinGW cross-compiler); introducing a system-level package manager purely to obtain a test framework would raise the barrier to building the project at all, for every contributor, even those who never touch the test targets. `FetchContent` is built into CMake itself, requires no additional tool installation, and pinning to a release tag (not a floating branch) keeps the dependency reproducible across machines and across time, which matters once milestone 0008 wires `ctest` into CI.

## Key constraints

- Depends on [docs/roadmap/0002-cxx20-toolchain-baseline/plan.md](/docs/roadmap/0002-cxx20-toolchain-baseline/plan.md): GoogleTest/GoogleMock headers assume a modern C++ standard, and this milestone's test binaries should build under the same `/W4 /WX` gate milestone 0002 established, so that milestone must have reached its exit condition first.
- GoogleTest/GoogleMock is wired via CMake `FetchContent`, pinned to a specific release tag — chosen over requiring vcpkg/Conan, since this is a small Windows-only library (per `CLAUDE.md`) and adding a package-manager dependency for a single third-party test framework would be disproportionate overhead. This decision and its rationale are recorded in story 01.0's README.
- `mhook_tests` starts with exactly one `TEST(Smoke, TrueIsTrue)`-style placeholder — this milestone does not author real regression tests for existing mhook logic; that begins alongside the rewrite in milestones 0005-0007. `disasm` has no equivalent target in this milestone (see Non-goals).
- The `IWin32Api` seam only covers the specific Win32 calls `mhook.cpp` makes for thread suspension and memory protection (`CreateToolhelp32Snapshot`/`Thread32First`/`Thread32Next`, `OpenThread`, `SuspendThread`/`ResumeThread`, `GetThreadContext`, `VirtualProtect`, `VirtualQuery`, `VirtualAlloc`/`VirtualFree`) — it does not attempt to abstract every Win32 API `mhook.cpp` touches.
- No logic change to `mhook.cpp`'s actual behavior — injecting the seam means routing existing direct Win32 calls through an interface/function-pointer indirection whose default (production) implementation calls the exact same APIs the same way; it is not a rewrite of `SuspendOtherThreads` or any other function's algorithm.

## Non-goals

- No real regression test suite for existing mhook logic — one smoke test for `mhook_tests` is the entire deliverable test content of this milestone.
- No `disasm_tests` target — `disasm` is never modified by this roadmap beyond milestone 0001's relocation (per milestone 0004's "wrap, don't rewrite" architecture), so there is nothing library-specific to regression-test inside `disasm` itself; its decoder is exercised only transitively, through `disasm_pp_tests` once `disasm-pp` exists.
- No C++20 modernization of `mhook.cpp` beyond what milestone 0002 already established — the seam is injected into the existing code shape.
- No CI wiring (`ctest` running in a GitHub Actions workflow is milestone 0008's job) — this milestone only makes `ctest` work locally.
- No test coverage for `mhook-test-app` itself — milestone 0007 owns the one required end-to-end test for the test application.
- No change to the public `Mhook_SetHook`/`Mhook_Unhook` signatures to accommodate the mocking seam — the seam is injected as an internal, swappable dependency, not exposed through the public API.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Wire GoogleTest/GoogleMock"] --> B["Story 02.0<br/>Per-library test target scaffolding"]
  A --> C["Story 03.0<br/>Win32 API mocking seam in mhook"]
  B --> M["Milestone exit:<br/>ctest passes mhook_tests' GoogleTest smoke test;<br/>a mock test proves IWin32Api is injectable"]
  C --> M
```
