Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Raise language standard and compiler flags | 🔶 In progress (3/3 tasks, review pending) | ⬜ |
| 02.0 | Static analysis and formatting gate alignment | ⬜ Not started | ⬜ |
| 03.0 | Sanitizer-enabled Debug configuration | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full MhookPlus C++20 rewrite roadmap. No implementation has started.
- **2026-12-18, Phase R - prerequisite:** milestone 0001 is merged (PR #1). Its Win32 output-parity gate was re-verified over 200 runs and closed ✅ (`de5c429`, on this branch).
- **2026-12-18, disasm `/W4 /WX` ruling (user):** the plan's exit gate ("all 3 targets at zero warnings under `/W4 /WX`") conflicts with its non-goal ("no change to any file under `disasm/`"). At `/W4`, disasm has ~30 distinct vendored warnings (C4245, C4702, C4477/C4474, C4100, C4324, C4201, …). Ruling: disasm compiles at `/W4 /WX`, and `disasm/CMakeLists.txt` carries a commented, target-scoped `/wd` list for exactly the warning IDs the vendored code triggers today. There are no source edits, and any new warning class still fails the build. This supersedes 01.0/02's "suppression scoped to the tables file only" constraint for disasm.
- **2026-12-18, Phase R - C++20 implies `/permissive-`:** with `cxx_std_20`, MSVC rejects `char* ip = "localhost"` (C2440) in `mhook-test-application.cpp`, so 01.0/01 ("no source file modified") cannot build alone. Disposition: a minimal `const char*` fix lands with 01.0/01 as its precursor, with no behaviour change.
- **2026-12-18, Phase R - measured `/W4` fixups:** `mhook.cpp` is clean on x64. On Win32 it has C4310 (constant truncation at lines 409-410, in the x64 range arithmetic of `TrampolineAlloc`) and C4100 (unused `FixupIPRelativeAddressing` parameters). The test app has C4477 printf-format mismatches at lines 83 and 113. All are fixable without behaviour change, and the C4310 truncation is pre-existing Win32 behaviour, which is kept and flagged for milestone 0005.
- **2026-12-18, Phase R - gaps:** no 0002 task raises the root `cmake_minimum_required(VERSION 3.4)`, despite 0001's note. It is left as is (not added to scope), and builds keep `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`. `clang-format`/`clang-tidy` come from the VS 2022 bundled LLVM (`VC/Tools/Llvm/x64/bin`), as neither is on `PATH`.

## Task details

### Story 01.0 - Raise language standard and compiler flags (⬜ Not started)

**Delivered:** Not yet — see [README.md](01.0-raise-language-standard-and-compiler-flags/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 02.0 - Static analysis and formatting gate alignment (⬜ Not started)

**Delivered:** Not yet — see [README.md](02.0-static-analysis-and-formatting-gate-alignment/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 03.0 - Sanitizer-enabled Debug configuration (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-sanitizer-enabled-debug-configuration/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

## Milestone 2 - closing summary

Not yet reached. This milestone has not been started.
