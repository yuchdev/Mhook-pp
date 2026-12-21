# Story 03.0 - Scriptable end-to-end harness mode

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 02.0 (the e2e mode is added to the already-modernized, C++20 `mhook-test-app` source) — see [README.md](../02.0-port-demo-app-cxx20/README.md)

## Scope

This story adds a second, scriptable mode to the same `mhook-test-app` executable — invoked with a `--e2e` command-line flag — that performs the same real hooking operations as the manual demo (real `NtOpenProcess` and Winsock calls, no mocks) but instead of printing for a human to eyeball, asserts pass/fail programmatically: the hook installs successfully, the hooked call is observed to have fired via a side-channel (e.g. a global counter incremented by the hook callback, checked before exit, or a distinctive log line the harness itself greps from its own captured output), unhook restores original behavior, and the process exits `0` on success or nonzero on failure. This mode is registered as a single CTest entry, `add_test(NAME mhook_e2e COMMAND mhook-test-app --e2e)`, so `ctest` can run it like any other test in the suite.

**This is the project's ONLY end-to-end test.** Per the user's explicit requirement, exactly one e2e test exists in the entire MhookPlus roadmap, and it lives here. It is distinct from every unit/mock/integration test added in milestones 0003-0006 because those test library internals or the public API directly, in-process; `mhook_e2e` launches the real, separately-compiled `mhook-test-app.exe` as a black-box child process and exercises real, unmocked Windows APIs end-to-end. No future milestone or story may add a second e2e test — new end-to-end scenarios belong as additional assertions inside this one test, not as new CTest entries.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Add the e2e flag and self-check assertions](01-add-e2e-flag-and-self-check-assertions.md) | ⬜ Not started | 02 |
| 02 | [Register the e2e CTest entry](02-register-e2e-ctest-entry.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- Exactly one CTest entry is added by this story: `mhook_e2e`. This is the single e2e test for the entire roadmap — see this story's scope note above.
- The `--e2e` mode must use real Windows APIs end-to-end: real `NtOpenProcess`, real Winsock calls, hooked via the real `mhook`/`disasm` libraries, with zero mocks, fakes, or stubs. Mocked coverage of the same call sites already exists from milestone 0006's unit/mock tests; this story must not duplicate that — it validates the shipped binary, not library internals.
- The `--e2e` mode is additive to the same `mhook-test-app` binary and source tree from story 02.0; it must not alter the behavior of the default (no-argument) manual-demo invocation.
- Process exit code is the pass/fail signal CTest relies on: `0` means every assertion inside `--e2e` passed; any nonzero exit means at least one failed. A clear, specific message must still be written to stderr identifying which assertion failed, since `ctest --output-on-failure` surfaces stderr on failure.
- The side-channel used to observe "the hooked call fired" must not depend on the console output format relied on by the manual demo mode (story 02.0) — e.g. use a dedicated counter/flag or a distinctly-prefixed log line, so changes to the demo's human-facing output in the future cannot silently break the e2e assertions.

## Files or directories created or modified by this story

- `mhook-test-app/src/mhook-test-application.cpp` (modified: add `--e2e` argument parsing and the self-check code path), or a new sibling file such as `mhook-test-app/src/e2e-self-check.cpp` if splitting improves clarity
- `mhook-test-app/include/mhook-test-app/` (new header for the e2e self-check assertions, if split out)
- `mhook-test-app/CMakeLists.txt` (modified: `add_test(NAME mhook_e2e COMMAND mhook-test-app --e2e)`)
