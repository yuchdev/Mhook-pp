Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Global state and trampoline data structures | ⬜ Not started | ⬜ |
| 02.0 | Hook placement logic rewrite | ⬜ Not started | ⬜ |
| 03.0 | Trampoline memory management rewrite | ⬜ Not started | ⬜ |
| 04.0 | Thread-safety rewrite using the Win32 API seam | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full MhookPlus C++20 rewrite roadmap. No implementation has started.
- **2026-12-21, Phase R audit:** The task specs predate milestones 0003 and 0004. An audit against the code found stale names (for example `mhook_internal.hpp`, `fake_win32_api.hpp`, PascalCase seam methods, `FakeVirtualAlloc`, `kMaxCodeBytes`, and `ITYPE_*`-style `disasmpp` categories) and several snippets that would change behaviour if copied literally. The plan's first key constraint (unchanged external behaviour) outranks a task spec's snippet. Rulings D1-D2 are the user's; D3-D14 apply the plan and the code as it stands.
  - **D1 (user ruling): `IWin32Api` gains `sleep(DWORD)`.** This takes the seam from 11 methods to 12; `FakeWin32Api` records sleep calls and does not sleep. `CloseHandle`, `GetCurrentThreadId`, `GetCurrentProcessId` and `Get/SetThreadPriority` stay direct calls. Story 04.0's "zero direct Win32 calls" therefore means zero direct Toolhelp, thread-control and `Sleep` calls.
  - **D2 (user ruling): story 03.0 also fixes the missing back-pointer.** When `BlockAlloc` puts a new block in front of the free list, the old first entry's `pPrevTrampoline` is never set, so a later `ListRemove` of that entry leaves a dangling link. 03.0 fixes it, adds a regression test, and updates `ARCHITECTURE.md` §9.
  - **D3: preserve the code's behaviour where the spec differs.**
    - Retries: a colliding thread gets 3 retries, then is given up (4 IP probes, 4 resumes, 3 sleeps). This is plan.md's "up to 3 retries", already ruled in 0003.
    - Thread handles: each thread is opened once with `THREAD_ALL_ACCESS`; a failed `suspendThread` or `getThreadContext` keeps the existing exit paths; the `th32OwnerProcessID` filter stays; `ResumeOtherThreads` keeps raising thread priority.
    - `SkipJumps`: the x86 `8B FF` and `55 8B EC 5D` skips are independent and optional. The function returns the original address when no jump follows. The REX form is exactly `48 FF 25`, and x86 `FF 25` is a double dereference.
    - `BlockAlloc`: the `[lower, upper]` window stays a parameter and bounds the spiral (0, −1, +1, −2, +2 …). A `virtualQuery` failure ends the search. The `RegionSize` check and `MEM_COMMIT|MEM_RESERVE` stay.
    - `FindTrampolineInRange`: the range test stays strict, and the function still unlinks the entry itself.
    - The hardcoded `+3` RIP displacement offset stays (a 0004 follow-up).
  - **D4: internal layout.** Internal declarations go in a private header, `mhook/src/mhook_internal.h`. It is not under `include/`, so it is not public. Its contents (types, constants, internal functions, and the trampoline lists) are in `namespace mhook::detail` with external linkage. `mhook_tests` adds `mhook/src` to its include path and calls internals directly, which replaces the `mhook::test::Call*ForTest` hooks and `MHOOK_BUILD_TESTS`-only code in `mhook.cpp`.
  - **D5: the critical section is never destroyed,** matching the code: no `DeleteCriticalSection`, and it is safe to use during static teardown (the same pattern as 0003's `defaultWin32Api()`). Locking is RAII (`std::scoped_lock` or `std::lock_guard`), taken at the same two sites as today.
  - **D6: naming follows `docs/dev/cpp_coding_standard.md`** (`cPascalCase` constants, `gPascalCase` globals, `camelCase` functions, `_snake_case` members, `snake_case.h` files), overriding the spec's `kMaxCodeBytes`, `g_cs` and `cs_` spellings.
  - **D7: `mhook.cpp` leaves the format-gate exclusion in this milestone,** as `scripts/check_format.{sh,ps1}` already plan. A formatting-only commit runs first, so each rewrite diff is reviewable.
  - **D8: `mhook` links `disasm-pp` PUBLIC instead of `disasm`,** and `mhook.cpp` stops including `<disasm/disasm.h>`. This adds `mhook/CMakeLists.txt` to story 02.0 task 02.
  - **D9: limit how far decoding reads into the target.** `Mhook_SetHook` passes `DisassembleAndSkip` a span of `min(cMaxCodeBytes, end of the target's region)` bytes; the region end comes from `api.virtualQuery`, falling back to `cMaxCodeBytes` if the query fails. `disasmpp::Decode`'s 15-byte cap turns the old 15-prefix disasm abort into an ordinary hook failure, which the plan accepts.
  - **D10: `FixupIPRelativeAddressing` produces bit-identical output.** The offset is `codeTrampoline − target`, and the arithmetic is 32-bit unsigned (the same truncation as today), not signed `int32` subtraction, which can overflow.
  - **D11: `g_nHooksInUse` is dead.** It is only ever decremented, so it wraps, and nothing reads it. Story 03.0 removes it.
  - **D12: 0003 already delivered story 04.0's seam plumbing and two retry tests.** Task 04.0/02 moves them to `thread_safety_tests.cpp` with `sleep` assertions and the D3 counts. Task 04.0/03 adds 0003's follow-up tests: a failed snapshot, zero threads, a failed `suspendThread`, and resuming in teardown.
  - **D13: 01.0/01's thread-handle RAII is delivered in 04.0/01** as an owning handle type. Handle lifetimes are unchanged; no leak is fixed silently.
  - **D14: 02.0/03's `codeUntouched` test is not applicable unless the trampoline-copy step is factored out.** The copy is inline in `Mhook_SetHook`, and end-to-end coverage is a 0006/0007 non-goal for this milestone.

## Task details

### Story 01.0 - Global state and trampoline data structures (⬜ Not started)

**Delivered:** Not yet — see [README.md](01.0-global-state-and-trampoline-data-structures/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 02.0 - Hook placement logic rewrite (⬜ Not started)

**Delivered:** Not yet — see [README.md](02.0-hook-placement-logic-rewrite/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `04-tests.md` task.

### Story 03.0 - Trampoline memory management rewrite (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-trampoline-memory-management-rewrite/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 04.0 - Thread-safety rewrite using the Win32 API seam (⬜ Not started)

**Delivered:** Not yet — see [README.md](04.0-thread-safety-rewrite-using-win32-api-seam/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

## Milestone 5 - closing summary

Not yet reached. This milestone has not been started.
