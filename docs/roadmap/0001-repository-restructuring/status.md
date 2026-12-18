Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Scaffold the `disasm` library layout | ✅ Complete | ✅ standalone `disasm` build x64+Win32; blob diff vs `ed8cf95` |
| 02.0 | Scaffold the `mhook` library layout | ✅ Complete | ✅ scratch-root `disasm`+`mhook` build x64+Win32; blob diff vs `ed8cf95` |
| 03.0 | Scaffold `mhook-test-app` and rewrite root CMake | 🔶 In progress (4/4 tasks, review pending) | ⬜ |

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full MhookPlus C++20 rewrite roadmap. No implementation has started.
- **2026-12-18, pre-fix ratified (user ruling):** the pre-restructuring tree did not build against Windows SDK 10.0.26100 (`cpu.h` opened `#pragma pack(push,1)` before `#include <windows.h>`, tripping winnt.h's packing static-asserts). Fixed as a separate commit `ed8cf95` before any move: `<windows.h>` now precedes the pragma; disasm's own structs remain pack(1). Baseline and every later byte-diff reference `ed8cf95`, not the original tree. Doc impact: none (ARCHITECTURE.md does not describe this include order).
- **2026-12-18, CMake 4.x policy floor:** the root `cmake_minimum_required(VERSION 3.4)` (plan text says 3.0; actual is 3.4) is rejected by CMake ≥ 4.0. Per the plan it stays untouched; every build in this milestone configures with `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`. Raising the floor belongs to milestone 0002.
- **2026-12-18, baseline comparison is normalized, not byte-identical:** `mhook_example` prints PIDs, handles and pointers that vary run to run (two consecutive baseline runs differ byte-wise). "Byte-identical console output" (03.0/02, 03.0/04) is therefore checked after masking hex values and the PID (`.claude/state/0001-baseline/normalize.sh`); two normalized baseline runs are identical. Baseline captured from `ed8cf95`, Debug, both x64 and Win32 (40 lines each, exit 0).
- **2026-12-18, 01.0/04 test 2 interpretation:** migrated files must match their `ed8cf95` originals except for the `#include` lines rewritten by 01.0/03 (and 02.0/03 for `mhook.cpp`); the spec's "byte-identical" is read as "identical modulo the specified include rewrites".
- **2026-12-18, interim builds:** the root `CMakeLists.txt` changes only in 03.0, so after 01.0 the old `mhook/CMakeLists.txt` can no longer find `disasm-lib/`. Stories 01.0 and 02.0 verify their targets through a throwaway root `CMakeLists.txt` outside the repo (scratch directory); the repo-root build is expected to be broken between 01.0/02 and 03.0/03.

## Task details

### Story 01.0 - Scaffold the `disasm` library layout (✅ 2026-12-18)

**Delivered:**
- 9 vendored files moved with `git mv` (all R100) from `mhook/disasm-lib/` to `disasm/src/` (4 `.c`) and `disasm/include/disasm/` (5 `.h`); commit `bb52f9c`.
- 9 same-directory includes rewritten to `<disasm/x.h>`; `disasm/CMakeLists.txt` defines static target `disasm` with a PUBLIC `include/` path; commit `2a3680b`.
- `mhook/disasm-lib/` removed (no tracked or on-disk files left).

**Tests / gate:** Standalone `disasm` build via a scratch root, VS 2022 Debug, x64 and Win32: 0 errors, unique warning set identical to the `ed8cf95` baseline (9 on x64, 7 on Win32). All 9 files have zero non-include line differences vs `ed8cf95`; zero quoted disasm-header includes remain. `/verify-task` PASS (task 03); `/pr-review` APPROVE (feature LGTM, security PASS with no HIGH/CRITICAL).

**Reconciliation note:** 01.0/03's success criterion says "exactly 7" rewritten include lines, but its Files section enumerates 9 (the actual count); this is a spec erratum, and the task's spec is otherwise *consumed* as written. 01.0/04 test 1 (repo-root build) was run through a scratch root, per the interim-builds decision above.

### Story 02.0 - Scaffold the `mhook` library layout (✅ 2026-12-18)

**Delivered:**
- `mhook.cpp` → `mhook/src/`, `mhook.h` → `mhook/include/mhook/` via `git mv` (both R100); `mhook/mhook-lib/` removed; commit `dc752ae`.
- `mhook.cpp` includes rewritten to `<disasm/disasm.h>` and `<mhook/mhook.h>`; `mhook/CMakeLists.txt` replaced by target `mhook` with PUBLIC `include/` and `target_link_libraries(mhook PUBLIC disasm)`; commit `69cebec`.

**Tests / gate:** Scratch-root build of `disasm`+`mhook`, VS 2022 Debug, x64 and Win32: 0 errors, warning set identical to the `ed8cf95` baseline. `mhook.cpp` differs from `ed8cf95` only in the 2 include lines, and `mhook.h` is identical. No old include forms or `mhook-lib` files remain. `/verify-task` PASS (task 03). `/pr-review` APPROVE: feature LGTM, and security CONCERNS with one MEDIUM finding. That finding is that the root `CMakeLists.txt` doesn't add `disasm` yet, so the `disasm` link name could fall back to a library search. It is the recorded interim state, and story 03.0 task 03 resolves it. Reviewers' non-blocking suggestions (drop the redundant `include_directories`, add `STATIC`, use an alias target) contradict the spec's verbatim CMake blocks, so they are left for milestone 0002.

### Story 03.0 - Scaffold `mhook-test-app` and rewrite root CMake (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-scaffold-mhook-test-app-and-root-cmake/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `04-tests.md` task.

## Milestone 1 - closing summary

Not yet reached. This milestone has not been started.
