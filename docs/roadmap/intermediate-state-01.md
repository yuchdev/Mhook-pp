# Roadmap intermediate state 01 (2026-12-23)

A snapshot of where the Mhook++ roadmap stands after milestone 0007 merged. It is
written for an agent or developer who picks up the roadmap next.

- It says what is done and what is still open.
- It explains why there is still **no CI** (no automatic build and test on push or PR),
  even though the plans of milestones 0007, 0008 and 0009 assume CI already exists.
- It lists what a CI implementer must know that the existing task specs get wrong or
  leave out.

This file is a point-in-time record, not a tracker. The trackers are each milestone's
`status.md` and [docs/roadmap/README.md](/docs/roadmap/README.md). Where this file and
a `status.md` disagree, check the code and git history, then fix whichever is wrong.

## 1. Snapshot

| Item | Value |
|---|---|
| Date | 2026-12-23 |
| Branch / HEAD | `master` at `a92d30a` ("Format fix"), on top of `19178ef` (merge of PR #7, milestone 0007) |
| Remote | `yuchdev/Mhook-pp` (renamed from `MhookPlus` in milestone 0007) |
| CI | **None.** There is no `.github/` directory in the repository |
| Format gate on HEAD | **Fails.** `scripts/check_format.sh` (clang-format 19.1.5) reports 15 violations in `disasm-pp/include/disasm-pp/expected.hpp`, the only file `a92d30a` changed. See §4.2 |

### Milestone status

| # | Milestone | State | Open items |
|---|---|---|---|
| 0001 | Repository restructuring | ✅ Complete | - |
| 0002 | C++20 toolchain and quality-gate baseline | ✅ Complete | - |
| 0003 | Test infrastructure foundation | ✅ Complete | - |
| 0004 | disasm-pp wrapper library | ✅ Complete | - |
| 0005 | mhook core engine rewrite, test coverage and CI | 🔶 **5 of 6 stories** | **Story 06.0, the CI workflow, has not started** |
| 0006 | mhook public API (C and C++20) | ✅ Complete | - |
| 0007 | Test app modernization and e2e test | ✅ Complete (PR #7, merged 2026-12-22) | - |
| 0008 | CI quality gates (format and tidy jobs) | ⬜ Not started | **Blocked by 0005 story 06.0** |
| 0009 | Documentation and multi-language examples | ⬜ Not started | Can start; only story 02.0's compile-smoke step wants CI |
| 0010 | Cross-language worked examples | ⬜ Not started | Depends on 0006 only |
| 0011-0013 | Post-rewrite features | ⬜ Not started | Depend on 0001-0010 being complete |

## 2. What exists today

**Build.** CMake with Visual Studio 2022 on x64 and Win32. CMake 4.x needs
`-DCMAKE_POLICY_VERSION_MINIMUM=3.5`, because the root `CMakeLists.txt` declares
`cmake_minimum_required(VERSION 3.4)`. All targets build at `/W4 /WX`, except the
vendored `disasm`.

**Tests.** All tests are registered with CTest, and only when
`-DMHOOK_BUILD_TESTS=ON`. The option defaults to OFF, and `enable_testing()` runs only
when it is ON.

| Label | What | Registered by | Count (x64 / Win32) |
|---|---|---|---|
| `unit` | `disasm_pp_tests`, `mhook_tests` (GoogleTest cases, one CTest entry each) | `gtest_discover_tests(... DISCOVERY_MODE PRE_TEST)` | 177 / 163 |
| (none) | `Win32Api.StaticTeardown` (standalone `win32_api_teardown_test`) | `add_test` in `mhook/tests/CMakeLists.txt` | 1 / 1 |
| `integration` | `mhook_integration_tests`: real hooks through the C API and the C++ wrapper | `gtest_discover_tests` | 3 / 3 |
| `e2e` | `mhook_e2e`: runs `mhook-test-app.exe --e2e`, which hooks the real `ntdll!NtOpenProcess` and `ws2_32!getaddrinfo` and makes 23 checks | `add_test` in `mhook-test-app/CMakeLists.txt` (TIMEOUT 30) | 1 / 1 |

The `unit` row is 176 on x64 and 162 on Win32 if `Win32Api.StaticTeardown` is not
counted under it. The totals on the last verified run (2026-12-22, Debug) were
**181/181 on x64 and 167/167 on Win32**.

**Local gates.** These exist as scripts but nothing runs them automatically:
- `scripts/check_format.{sh,ps1}` is a blocking gate. It covers `mhook/`,
  `mhook-test-app/` and `disasm-pp/`, and excludes `disasm/`.
- `scripts/check_tidy.{sh,ps1}` is informational only. It reported 122 findings at the
  end of 0007.
- `scripts/check_doc_links.py` checks documentation links.
- The manual demo is `mhook-test-app.exe` with no arguments. It is compared by eye, or
  with the gitignored 0001 baseline in `.claude/state/0001-baseline/`. Its
  HeapAlloc/NtClose sections vary in about 1 run in 8, so it must **not** become an
  automated test.

"Test automation" therefore exists in the sense that one `ctest` command runs every test
unattended. What is missing is a trigger: nothing runs that command on a push or PR, so
every result above comes from a developer's machine.

## 3. Why CI has not been implemented

There was no decision to defer CI. The CI story fell into a gap between a roadmap rework
and milestone execution that were happening in parallel. Each step below is
reasonable on its own; together they left CI unowned.

### 3.1 Timeline

| When | Commit | Event |
|---|---|---|
| 2026-12-18 | `c7959aa` | Roadmap authored. CI is **milestone 0008 story 01.0**, at the end of the rewrite. |
| 2026-12-21 | `658c623` … `5a7ac56` | Milestone 0005 executed on `master` against its **original four stories** (engine rewrite only). `5a7ac56` writes 0005's closing summary and closes it. Merged as PR #5 (`65caa36`). |
| 2026-12-21 | PR #6 (`634b755`) | Milestone 0006 executed and merged. Its story 03.0 adds the C API integration test. |
| 2026-12-21 | `582b6cb` "Update roadmap" | **Separately, on a local branch:** following the user's instruction to "implement complete unit-mock-integration C++ test coverage and CI after Milestone 4, within milestone 5", the roadmap is reworked. 0005 gains story 05.0 (C API integration test) and **story 06.0 (CI workflow, moved here from 0008)**. 0008 shrinks to format and tidy jobs. The plans of 0007 and 0009 are rewritten to say CI "already exists from milestone 0005". |
| 2026-12-21 | `056df93` "Merge roadmap fix" | The rework is merged into a `master` where 0005 and 0006 are **already closed**. The reconciliation note in 0005's `status.md` marks 05.0 ✅ (delivered by 0006 story 03.0) and leaves **06.0 ⬜**. It states that 0005 "stays open until 06.0 lands". Nothing schedules 06.0. |
| 2026-12-21 | `bcd1850` | The project is renamed to Mhook++ / `Mhook-pp`. |
| 2026-12-21 → 22 | PR #7 → `19178ef` | Milestone 0007 executed with `/implement-milestone 0007-test-app-and-e2e` and merged. |
| 2026-12-22 | `a92d30a` | A formatting commit goes straight to `master`. It leaves `expected.hpp` failing the format gate (§4.2). |

### 3.2 Causes

1. **The CI story was moved into a milestone that was already closed.** Story 06.0 moved
   from 0008 into 0005 *after* 0005 had been executed and closed under its old scope.
   Milestones run in order, and execution had already moved past 0005, so the story
   was not in any active run's queue. 0005's `status.md` now contradicts itself: its
   table shows 06.0 ⬜ and its reconciliation note says the milestone is open, but its
   "Milestone 5 - closing summary" still reads as if the milestone is finished.

2. **The rework recorded CI as done in the documents that depend on it.** The plans of
   0007, 0008 and 0009 and [docs/roadmap/README.md](/docs/roadmap/README.md) (items 5, 7
   and 8 of "Program overview") all say the workflow "already exists". Because CI
   appears done in every document read after 0005, no later milestone run sees that
   it is missing.

3. **Milestone 0007 was right to leave CI alone.** Its plan states the non-goal "No new
   CI wiring". The `implement-milestone` run was scoped to 0007, and its rules say an
   execution loop "never quietly extends the milestone's scope". So 0007 registered
   `mhook_e2e` with CTest and recorded in its `status.md` that "`mhook_e2e` runs only
   locally until 06.0 lands". Doing 0005's story 06.0 inside 0007 would have been the
   kind of unratified cross-milestone scope change that the process forbids.

4. **The execution tooling still assumes the project has no CI and no tests.**
   `.claude/commands/implement-milestone.md` says "There is no CTest or test framework"
   (line 194) and "The repository has no coverage floor, CI, or deployment stage"
   (line 343). Its exit gate is therefore a local Windows build plus a run of the test
   app. Nothing in the milestone-close process checks that a workflow exists or is
   green, so CI being missing never fails a gate.

5. **The 0005 exit condition was never re-checked.** 0005's plan now says its exit
   requires "a GitHub Actions workflow [that] builds all four targets ... and runs the
   full ctest suite ... on every push/PR". That condition was added after the milestone
   was closed and has not been evaluated since.

6. **A workflow cannot be fully verified locally.** Its last step, a green run on
   GitHub-hosted runners for all four matrix legs (06.0 task 03), requires pushing to
   the remote. That is an outward-facing action, and in agent sessions it needs explicit
   user approval. No session so far has been asked to do it.

### 3.3 Consequences so far

- PRs #1-#7 were merged on local evidence alone: test counts and gate results
  recorded in each `status.md`, plus agent reviews.
- `master` currently **fails its own format gate** (§4.2). CI with the format job from
  milestone 0008 would have rejected that change before it was merged.
- Milestone 0008 cannot start. It only adds jobs to `.github/workflows/ci.yml` and does
  not create the file (0008 `plan.md`, "Non-goals").

## 4. Before implementing CI (0005 story 06.0)

The specs are in
[docs/roadmap/0005-mhook-core-engine-rewrite/06.0-ci-pipeline-build-and-test-workflow/README.md](/docs/roadmap/0005-mhook-core-engine-rewrite/06.0-ci-pipeline-build-and-test-workflow/README.md)
(tasks 01-03). They were written before the code they describe existed. Read them
together with the corrections below.

### 4.1 Gaps and stale statements in the 06.0 specs

| # | Spec says | Reality | What to do |
|---|---|---|---|
| G1 | Configure with `cmake -S . -B build -A <arch> -DMHOOK_BUILD_TESTS=ON` (task 01 YAML) | The root declares `cmake_minimum_required(VERSION 3.4)`. CMake ≥ 4.0 refuses to configure it without `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`. Which CMake `windows-latest` ships was **not checked**. | Add `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` to the configure step. It is harmless on 3.x. Raising `cmake_minimum_required` would be a separate, out-of-story change, because 06.0 is YAML-only. |
| G2 | `ctest -N` lists `disasm_pp_tests`, `mhook_tests`, `Win32Api.StaticTeardown` and the integration test (task 03, step 1, and task 02) | `gtest_discover_tests` registers **each test case** as its own CTest entry: 181 on x64 and 167 on Win32, including `mhook_e2e`. | Check that the counts match, and that `ctest -N -L e2e` and `-L integration` are non-empty. Don't look for an entry named after an executable. |
| G3 | The tests to expect "at authoring time" are unit, mock and integration | `mhook_e2e` (0007) already exists. The first CI run will include it. | Treat the e2e test as part of the first run. Its `TIMEOUT 30` sits under the spec's global `--timeout 120`. |
| G4 | (not mentioned) | `FetchContent` clones GoogleTest v1.15.2 (pinned SHA) from GitHub **at configure time**. | Hosted runners have network access. Caching `build/_deps` is optional; it saves time but isn't required. |
| G5 | (not mentioned) | `mhook_e2e` inline-patches `ntdll!NtOpenProcess` and `ws2_32!getaddrinfo` in its own process, and resolves `127.0.0.1` with `AI_NUMERICHOST` (no DNS). Endpoint protection on a runner could react to the `ntdll` patching. This has **not been observed**; it is an open risk from the PR #7 security review. | If `mhook_e2e` fails only in CI, check for Defender interference before suspecting the code. Never exclude the test with `-E`, because the spec requires an unfiltered `ctest`. |
| G6 | Matrix `{x86, x64}` × `{Debug, Release}` | All four combinations were verified locally at some point, but not all on HEAD. The last full Release ctest run on both architectures was at 0006. 0007 ran Release only on x64, and only `--e2e` plus the demo. | Run all four legs locally before pushing (task 03, step 1). |
| G7 | (not mentioned) | The ASan configuration (`MHOOK_ENABLE_ASAN=ON`) exists but is not in the matrix. On a local run, the ASan runtime directory must be on `PATH`. | Leave it out, as the spec does. A fifth leg would be a scope change that needs a ruling. |

### 4.2 Fix the format gate first

On `a92d30a`, `scripts/check_format.sh` exits 1 with 15 violations in
`disasm-pp/include/disasm-pp/expected.hpp`. The problems include trailing whitespace
(lines 143 and 155), split `requires` clauses, and one-line accessors over the column
limit. Story 06.0 does not run the format gate; 0008 adds that job. Even so, fix it
first in its own commit (`clang-format --style=file -i disasm-pp/include/disasm-pp/expected.hpp`
with clang-format **19.1.5**, the version the gate reports). Otherwise 0008's first
format job fails on an unrelated file. The user wrote `a92d30a` by hand, so confirm
with them before reformatting it.

### 4.3 Out of scope for 06.0 (do not add)

- No format or tidy jobs; those belong to 0008.
- No branch-protection settings. That is a repository-administration step, a manual
  follow-up in 0008's tests task.
- No changes to `CMakeLists.txt`, sources or tests.
- No non-Windows runners and no packaging or release jobs.
- No demo-output diff job (the output varies, see §2).

## 5. Stale documents to reconcile when 06.0 lands

These describe CI as present, or tests as absent, and will be wrong until 06.0
lands, or are wrong now.

| File | Stale content | Fix |
|---|---|---|
| [docs/roadmap/README.md](/docs/roadmap/README.md) | "Program overview" items 5, 7 and 8 say the 0005 workflow exists and already runs | True only after 06.0 lands; until then, read them as intent |
| [docs/roadmap/0005-mhook-core-engine-rewrite/status.md](/docs/roadmap/0005-mhook-core-engine-rewrite/status.md) | "Milestone 5 - closing summary" lists four stories as if the milestone is closed | When 06.0 lands, add the 06.0 story record and a new gate-status line, and update the closing summary to six stories |
| [docs/roadmap/0007-test-app-and-e2e/status.md](/docs/roadmap/0007-test-app-and-e2e/status.md) | The gate-status line says the changes are "not yet pushed" and that `/pr-review` was not run | Both are out of date: PR #7 was reviewed with `/pr-review` (APPROVE, review comment on the PR) and merged as `19178ef` |
| [docs/roadmap/0007-test-app-and-e2e/plan.md](/docs/roadmap/0007-test-app-and-e2e/plan.md), [docs/roadmap/0008-ci-pipeline/plan.md](/docs/roadmap/0008-ci-pipeline/plan.md), [docs/roadmap/0009-documentation-and-examples/plan.md](/docs/roadmap/0009-documentation-and-examples/plan.md) | Say CI "already exists" | They become accurate when 06.0 lands; no edit is needed if 06.0 is next |
| `.claude/commands/implement-milestone.md` (lines 194 and 343) | "There is no CTest or test framework" and "no ... CI" | Change the Mhook++ exit gate to "full `ctest` with `-DMHOOK_BUILD_TESTS=ON` on x64 and Win32, plus the demo baseline". Once 06.0 lands, add "the CI workflow is green on the PR". This keeps a future milestone close from passing while CI is red or missing |
| [docs/dev/testing.md](/docs/dev/testing.md) | Describes local `ctest` only | Add a short "CI" section pointing to `.github/workflows/ci.yml` and its matrix |

## 6. Recommended next steps (in order)

1. **Restore the format gate on `master`** (§4.2), after confirming with the user.
2. **Run 0005 story 06.0** with `/implement-story` (or `/implement-milestone 0005`,
   which resumes at the only open story). Apply corrections G1-G3 when authoring. Run
   the four legs locally, then push a branch and open a PR with user approval, so the
   first workflow run is a PR check and not a push to `master`.
3. **Close 0005 properly:** add the story record, the gate line and the closing-summary
   update in its `status.md` (§5).
4. **Update the execution tooling** (`implement-milestone.md`) so future exit gates
   require `ctest`, and require CI once it exists.
5. **Run milestone 0008** (format and tidy jobs). Its dependency is now met.
6. Continue with 0009 and 0010. Both can start before 0008; only 0009 story 02.0's
   compile-smoke step needs the workflow.

## 7. Quick verification commands

Run these from the repository root on Windows. A `bash` shell is needed for the `.sh`
scripts.

```bash
ls .github/workflows/ 2>/dev/null || echo "no CI workflow"   # §1
bash scripts/check_format.sh; echo "format exit=$?"          # §4.2

for A in x64 Win32; do
  cmake -S . -B build-$A -A $A -DMHOOK_BUILD_TESTS=ON -DCMAKE_POLICY_VERSION_MINIMUM=3.5
  for C in Debug Release; do
    cmake --build build-$A --config $C
    ctest --test-dir build-$A -C $C --output-on-failure --timeout 120
  done
done
ctest --test-dir build-x64 -C Debug -N | tail -1                # expect "Total Tests: 181"
ctest --test-dir build-x64 -C Debug -N -L e2e                   # expect mhook_e2e only
```
