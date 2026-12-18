Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Scaffold the `disasm` library layout | 🔶 In progress (2/4 tasks) | ⬜ |
| 02.0 | Scaffold the `mhook` library layout | ⬜ Not started | ⬜ |
| 03.0 | Scaffold `mhook-test-app` and rewrite root CMake | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full MhookPlus C++20 rewrite roadmap. No implementation has started.
- **2026-12-18, pre-fix ratified (user ruling):** the pre-restructuring tree did not build against Windows SDK 10.0.26100 (`cpu.h` opened `#pragma pack(push,1)` before `#include <windows.h>`, tripping winnt.h's packing static-asserts). Fixed as a separate commit `ed8cf95` before any move: `<windows.h>` now precedes the pragma; disasm's own structs remain pack(1). Baseline and every later byte-diff reference `ed8cf95`, not the original tree. Doc impact: none (ARCHITECTURE.md does not describe this include order).
- **2026-12-18, CMake 4.x policy floor:** the root `cmake_minimum_required(VERSION 3.4)` (plan text says 3.0; actual is 3.4) is rejected by CMake ≥ 4.0. Per the plan it stays untouched; every build in this milestone configures with `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`. Raising the floor belongs to milestone 0002.
- **2026-12-18, baseline comparison is normalized, not byte-identical:** `mhook_example` prints PIDs, handles and pointers that vary run to run (two consecutive baseline runs differ byte-wise). "Byte-identical console output" (03.0/02, 03.0/04) is therefore checked after masking hex values and the PID (`.claude/state/0001-baseline/normalize.sh`); two normalized baseline runs are identical. Baseline captured from `ed8cf95`, Debug, both x64 and Win32 (40 lines each, exit 0).
- **2026-12-18, 01.0/04 test 2 interpretation:** migrated files must match their `ed8cf95` originals except for the `#include` lines rewritten by 01.0/03 (and 02.0/03 for `mhook.cpp`); the spec's "byte-identical" is read as "identical modulo the specified include rewrites".
- **2026-12-18, interim builds:** the root `CMakeLists.txt` changes only in 03.0, so after 01.0 the old `mhook/CMakeLists.txt` can no longer find `disasm-lib/`. Stories 01.0 and 02.0 verify their targets through a throwaway root `CMakeLists.txt` outside the repo (scratch directory); the repo-root build is expected to be broken between 01.0/02 and 03.0/03.

## Task details

### Story 01.0 - Scaffold the `disasm` library layout (⬜ Not started)

**Delivered:** Not yet — see [README.md](01.0-scaffold-disasm-layout/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `04-tests.md` task.

### Story 02.0 - Scaffold the `mhook` library layout (⬜ Not started)

**Delivered:** Not yet — see [README.md](02.0-scaffold-mhook-layout/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `04-tests.md` task.

### Story 03.0 - Scaffold `mhook-test-app` and rewrite root CMake (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-scaffold-mhook-test-app-and-root-cmake/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `04-tests.md` task.

## Milestone 1 - closing summary

Not yet reached. This milestone has not been started.
