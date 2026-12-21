Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Rename project to Mhook++ and repository to Mhook-pp | ✅ Complete | ✅ |
| 02.0 | Port the demo app to C++20 under the new layout | ✅ Complete | ✅ |
| 03.0 | Scriptable end-to-end harness mode | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full Mhook++ C++20 rewrite roadmap. No implementation has started.
- **2026-12-21, rename story inserted:** At the user's explicit request, a new Story 01.0 was inserted to rename the project ("MhookPlus" → "Mhook++") and the GitHub repository (slug → `Mhook-pp`), documentation and source comments only, with zero code/build impact. The two stories that previously were 01.0/02.0 were renumbered to 02.0/03.0 to make room, with every internal cross-reference updated accordingly.
- **2026-12-21, Phase R state:** The bulk of task 01.0/01 had already landed in commit `bcd1850` ("Rename project"), a literal `MhookPlus` → `Mhook++` replace across 73 Markdown/agent files. It also rewrote the rename story's own text, so its specs read "Mhook++ → Mhook++"; they were restored from `582b6cb`, and the same mangled lines in plan.md and here were fixed by hand. The GitHub repository was already renamed (`gh repo view yuchdev/Mhook-pp` resolves) and this clone's `origin` already points at `git@github.com:yuchdev/Mhook-pp.git`, so task 02's manual follow-up is done. The pre-rename clone at `~/Projects/MhookPlus` still uses the old remote URL and works only through GitHub's redirect.
- **2026-12-21, historical narration adopts the new name:** Dated notes in earlier milestones' status.md files say "Mhook++" even when describing events before the rename. That follows `bcd1850`, which made this choice repository-wide; this milestone keeps it rather than reverting part of the user's commit. The only remaining `MhookPlus` text is in documents that describe the rename itself (this file, plan.md, and the story 01.0 specs), where the old name must be visible.
- **2026-12-21, tooling strings renamed too:** The user-visible prefix strings in `.claude/hooks/*.py`, `.junie/skills/secret-scan/scripts/secret_scan.py` and `scripts/doc_registry.py` (for example "Blocked by MhookPlus bash-guard") were renamed. Task 02's "flag user-visible strings" rule targets runtime strings in the shipped C/C++ sources, and none there named the project. These are developer tooling, and the user asked to complete the rename.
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

### Story 03.0 - Scriptable end-to-end harness mode (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-scriptable-e2e-harness/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

## Milestone 7 - closing summary

Not yet reached. This milestone has not been started.
