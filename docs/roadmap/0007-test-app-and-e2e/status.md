Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Rename project to Mhook++ and repository to Mhook-pp | ✅ Complete | ✅ |
| 02.0 | Port the demo app to C++20 under the new layout | ✅ Complete | ✅ |
| 03.0 | Scriptable end-to-end harness mode | ✅ Complete | ✅ |

**Gate status (2026-12-21):** milestone exit gates passed. Both architectures were built and run: VS 2022 17, Debug, x64 and Win32, `-DMHOOK_BUILD_TESTS=ON`. Full `ctest` passed 181/181 on x64 and 167/167 on Win32 (`unit` 177/163, `integration` 3/3, `e2e` 1/1). `ctest -N` lists `mhook_e2e` exactly once. The default-mode demo output matches the milestone-0001 baseline after normalization on both architectures. An x64 Release build was also run: `--e2e` passes, and the demo output is identical to the original pre-port source built in Release. `scripts/check_format.sh` is clean on 31 files, now including `mhook-test-app/`. `scripts/check_tidy.sh` ran without a tooling error (informational gate). Code review: `feature-reviewer` over `master...HEAD` returned **LGTM** with no blocking issues. Two low-severity suggestions were applied: unbuffered stdout in `--e2e`, so passed checks survive a crash in the CTest log, and a documented limit on `code-restored` for exports that begin with a jump stub. The full `/pr-review` (with `security-auditor`) was not run; the test app adds no new security surface. The changes are on branch `milestone/0007-test-app-and-e2e` and are not yet pushed.

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full Mhook++ C++20 rewrite roadmap. No implementation has started.
- **2026-12-21, rename story inserted:** At the user's explicit request, a new Story 01.0 was inserted to rename the project ("MhookPlus" → "Mhook++") and the GitHub repository (slug → `Mhook-pp`), documentation and source comments only, with zero code/build impact. The two stories that previously were 01.0/02.0 were renumbered to 02.0/03.0 to make room, with every internal cross-reference updated accordingly.
- **2026-12-21, Phase R state:** The bulk of task 01.0/01 had already landed in commit `bcd1850` ("Rename project"), a literal `MhookPlus` → `Mhook++` replace across 73 Markdown/agent files. It also rewrote the rename story's own text, so its specs read "Mhook++ → Mhook++"; they were restored from `582b6cb`, and the same mangled lines in plan.md, here and `docs/roadmap/README.md` were fixed by hand. The GitHub repository was already renamed (`gh repo view yuchdev/Mhook-pp` resolves) and this clone's `origin` already points at `git@github.com:yuchdev/Mhook-pp.git`, so task 02's manual follow-up is done. The pre-rename clone at `~/Projects/MhookPlus` still uses the old remote URL and works only through GitHub's redirect.
- **2026-12-21, historical narration adopts the new name:** Dated notes in earlier milestones' status.md files say "Mhook++" even when describing events before the rename. That follows `bcd1850`, which made this choice repository-wide; this milestone keeps it rather than reverting part of the user's commit. The only remaining `MhookPlus` text is in documents that describe the rename itself (this file, plan.md, and the story 01.0 specs), where the old name must be visible.
- **2026-12-21, tooling strings renamed too:** The user-visible prefix strings in `.claude/hooks/*.py`, `.junie/skills/secret-scan/scripts/secret_scan.py` and `scripts/doc_registry.py` (for example "Blocked by MhookPlus bash-guard") were renamed. Task 02's "flag user-visible strings" rule targets runtime strings in the shipped C/C++ sources, and none there named the project. These are developer tooling, and the user asked to complete the rename.
- **2026-12-21, demo baseline parity is statistical for two sections:** About 1 run in 8 differs from the baseline in the HeapAlloc and NtClose sections, by a few extra or missing lines, while those hooks are live and other threads (CRT, Winsock) allocate or close handles. The original pre-port binary (`bcd1850`) does the same at the same rate, so this is pre-existing nondeterminism, not a regression. Parity was judged across repeated runs: 7/8 matched for both old and new, and the final runs matched 5/5 on x64 and 4/5 on Win32. Capture output by redirecting to a file, as the baseline was. A pipe changes the CRT's stdout buffering, and with it the HeapAlloc lines.
- **2026-12-21, format-gate exclusion lifted:** `mhook-test-app/src/mhook-test-application.cpp` was removed from the legacy exclusion list in `scripts/check_format.{sh,ps1}`, as `docs/dev/clang_tooling.md` scheduled for 0007. All test-app sources are clang-format clean. Doc impact: `docs/dev/clang_tooling.md` was updated.
- **2026-12-21, CTest registration is gated:** `enable_testing()` runs only under `MHOOK_BUILD_TESTS=ON` (milestone 0003), so `mhook_e2e` is registered inside the same guard. It is labelled `e2e`, so `ctest -L unit` and `ctest -L integration` keep selecting only their suites.

## Task details

### Story 01.0 - Rename project to Mhook++ and repository to Mhook-pp (✅ 2026-12-21)

**Delivered:**
- Markdown (task 01): the rename was in `bcd1850`. This story restored the mangled rename specs and fixed plan.md and status.md. `README.md`, `ARCHITECTURE.md` and `CLAUDE.md` all name the project "Mhook++".
- Source comments (task 02): four comment-only lines changed: `disasm-pp/include/disasm-pp/expected.hpp`, `disasm/src/disasm_x86.c` (×2) and `mhook/include/mhook/mhook.hpp`. No string literal, identifier or macro in C/C++ named the project. The `.gitignore` header and the tooling strings listed in Notes & decisions were renamed too.
- Manual rename follow-up (task 02 `## Tests`), already done by the user. On GitHub: Settings → Repository name → `Mhook-pp`. Then, in every clone: `git remote set-url origin git@github.com:yuchdev/Mhook-pp.git`. The old `~/Projects/MhookPlus` clone still needs that second step.

**Tests / gate:** Comment-only hunks confirmed in the source diff; no CMake, identifier, namespace, macro, path or `#include` change. Built with VS 2022, Debug, x64, before (`bcd1850`) and after. `dumpbin /disasm` of `disasm.lib`, `disasm-pp.lib`, `mhook.lib` and `mhook-test-app.exe` is identical. No new warnings: the only warnings are MSB8029, because the scratch build directory is under `%TEMP%`. Public symbols (`Mhook_SetHook`, `Mhook_Unhook`, `mhook::Hook`, `mhook::SetHook`) and the targets (`disasm`, `disasm-pp`, `mhook`, `mhook-test-app`) are unchanged.

### Story 02.0 - Port the demo app to C++20 under the new layout (✅ 2026-12-21)

**Delivered:**
- `mhook-test-app/src/demo.cpp` with `include/mhook-test-app/demo.h`: the demo, as `mhook_test_app::runDemo()`. All five hooks (NtOpenProcess, SelectObject, getaddrinfo, HeapAlloc, NtClose) are installed through `mhook::SetHook`. Each `mhook::Hook` is scoped to the `if` block that used to end in `Mhook_Unhook`, so unhook timing is unchanged and no call site falls back to the C ABI. Hook order, targets and printed lines are the same as before.
- `mhook-test-app/include/mhook-test-app/native_api.h` holds:
  - the hooked functions' signatures;
  - `resolveExport`;
  - `HookSlot<Fn>`, a PVOID slot with a typed `function()` accessor, which replaces the old `(PVOID*)&fnptr` type-pun;
  - the `WinsockSession` RAII pair (WSAStartup/WSACleanup).
- `mhook-test-app/src/mhook-test-application.cpp` is now only `main`.
- `CMakeLists.txt` adds a PRIVATE include directory for `include/`; there is no new target.
- Kept on purpose: `printf`, not iostreams. The HeapAlloc hook prints every heap allocation, so a different output path would change which lines appear.
- Behaviour-neutral fixes: the getaddrinfo result is now freed (`freeaddrinfo`), and `WSACleanup` runs only after a successful `WSAStartup`. DWORD values print with `%lu`, not `%d`/`%u`, which gives the same output and is correct for GCC `-Wformat` too.

**Tests / gate:** VS 2022 Debug, built `mhook-test-app` on x64 and Win32: 0 errors, and no warnings except MSB8029 (scratch build directory under `%TEMP%`) under `/W4 /WX`. The no-argument output was normalized with `.claude/state/0001-baseline/normalize.sh` from the milestone-0001 baseline; it masks PIDs, handles and pointers, the only run-variant fields. The result is identical to `baseline-x64.norm` and `baseline-Win32.norm` (40 lines each), and the exit code is 0.

### Story 03.0 - Scriptable end-to-end harness mode (✅ 2026-12-21)

**Delivered:**
- `tests/e2e/mhook-test-app/src/e2e_self_check.cpp` and `tests/e2e/mhook-test-app/include/mhook-test-app/e2e_self_check.h` provide `runE2eSelfCheck()`, which returns `E2eExitCode`. They originally landed under `mhook-test-app/` and moved when all automated tests were centralized under root `tests/`. The self-check hooks real `ntdll!NtOpenProcess` (through `OpenProcess`) and real `ws2_32!getaddrinfo` (`"127.0.0.1"`, `AI_NUMERICHOST`, so no network is needed) with `mhook::SetHook`. It makes 23 checks in all: 11 for NtOpenProcess, and 12 for getaddrinfo, including WSAStartup.
  - **Install:** the hook installs, and the slot holds a distinct trampoline.
  - **Fire:** the hook fires and sees the call's arguments, observed through atomic counters and flags, never console text.
  - **Trampoline result:** the call through the trampoline returns a correct result (a handle to this process; `127.0.0.1`).
  - **Unhook:** `Hook::Reset()` succeeds, the slot holds the original export address again, and the first 16 code bytes equal their pre-hook snapshot.
  - **Original restored:** a second call works and no longer reaches the hook.
- Each check prints `E2E ok   [<id>]` to stdout or `E2E FAIL [<id>]: <reason>` to stderr. A scenario stops at its first failure; both scenarios always run. The exit code is 0 on pass and 1 on any failure.
- `main` dispatches on `argv[1] == "--e2e"`. Every other invocation runs the unchanged demo, so the change is purely additive.
- The root `tests/CMakeLists.txt` now owns the single `add_test(NAME mhook_e2e COMMAND mhook-test-app --e2e)`, with `TIMEOUT 30` and `LABELS e2e`; it is added only when `MHOOK_BUILD_TESTS=ON`. The registration originally landed in `mhook-test-app/CMakeLists.txt`.
- `HandleCloser`/`UniqueHandle` and `AddrinfoDeleter`/`UniqueAddrinfo` moved into `native_api.h`, shared by the demo and the self-check.
- Docs: `CLAUDE.md`, `ARCHITECTURE.md` §1, `README.md`, `docs/dev/testing.md` (new "End-to-end test" section and a third label) and `docs/dev/clang_tooling.md`.

**Tests / gate:**
- `ctest -R mhook_e2e --output-on-failure` reports 1/1 passed on x64 and Win32.
- Two deliberate breakages were applied and reverted, each failing the test (ctest exit 8) with the specific check named on stderr:
  - with the hook's counter increment removed: `E2E FAIL [ntopenprocess.hook-fired]`;
  - with `SetHook` replaced by an error value: `E2E FAIL [ntopenprocess.set-hook]`.
- `ctest -N` lists `mhook_e2e` exactly once. It is the only entry that launches the shipped binary; every other entry is a GoogleTest case or `Win32Api.StaticTeardown`.
- clang-tidy (informational) reports 122 findings in the test app, down from 210 before the rewrite.

## Milestone 7 - closing summary

Milestone 0007 is complete (2026-12-21).

- **Rename (01.0):** The project is "Mhook++" and the repository `yuchdev/Mhook-pp` throughout the docs, source comments and tooling strings. The object code is unchanged.
- **Demo port (02.0):** `mhook-test-app` is C++20 and installs every hook through `mhook::SetHook` / `mhook::Hook`. Its no-argument output matches the milestone-0001 baseline on x64 and Win32.
- **End-to-end test (03.0):** `mhook-test-app --e2e` is the roadmap's single end-to-end test, registered once as ctest `mhook_e2e` (label `e2e`). It hooks real NtOpenProcess and getaddrinfo with no mocks and fails loudly, naming the failed check, when the hook path is broken.
- **ctest counts:** 180/166 before this milestone, 181/167 after.
- **Deferrals and open items:**
  - Only `feature-reviewer` was run (LGTM). The full `/pr-review` with `security-auditor` is still open before merge.
  - There is no CI workflow file in the repository yet: no `.github/workflows/`. Milestone 0005 story 06.0, the GitHub Actions workflow, has not started, although plan.md assumes it already exists. So `mhook_e2e` runs only locally until 06.0 lands. Its unfiltered `ctest` will then pick the test up with no further change.
  - The old clone at `~/Projects/MhookPlus` still uses the pre-rename remote URL.
