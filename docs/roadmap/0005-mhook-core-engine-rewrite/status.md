Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Global state and trampoline data structures | ✅ Complete | ✅ |
| 02.0 | Hook placement logic rewrite | ✅ Complete | ✅ |
| 03.0 | Trampoline memory management rewrite | ✅ Complete | ✅ |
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
  - **D15 (2026-12-21, found while planning 04.0, corrected by the 04.0 security review): bound the suspended-thread list.**
    - **What the old code did:** it counted the process's threads in a first Toolhelp pass, `malloc`ed exactly that many handle slots, and wrote them in a second pass with no bounds check.
    - **Why the overflow could not actually happen:** both passes walk the same snapshot, and a snapshot does not change once taken. So the second pass cannot see more threads than the first.
    - **What the rewrite does:** it reserves the counted capacity once, before any thread is suspended (as the original allocated before suspending), and stops at that bound. This is a defensive check, and a test covers it.
    - **Why the list never grows:** growing it would allocate from the heap while other threads are suspended, and one of them could hold the heap lock, which would deadlock the process.
    - Every other tolerance behaviour is unchanged.

## Task details

### Story 01.0 - Global state and trampoline data structures (✅ 2026-12-21)

**Delivered:**
- `mhook/src/mhook_internal.h` (new, private, `mhook::detail`, ruling D4):
  - `CriticalSection`, a BasicLockable RAII owner of a `CRITICAL_SECTION`;
  - `hookLock()`, a never-destroyed instance with thread-safe first-use initialisation (D5), which replaces `g_cs`, `g_bVarsInitialized` and `EnterCritSec`/`LeaveCritSec`;
  - `Address<Tag>` with `SystemFunctionAddress`, `HookFunctionAddress` and `TrampolineAddress`;
  - `cMaxCodeBytes`/`cMaxRips`, which replace the `MHOOKS_MAX_*` macros;
  - `Trampoline`, which replaces `MHOOKS_TRAMPOLINE`: three `std::array<std::byte, 32>` code buffers and the original field names and order. Its size is pinned by `static_assert` at 136 bytes on x64 and 116 on Win32, and it stays an implicit-lifetime aggregate.
- `mhook.cpp`: `Mhook_SetHook`/`Mhook_Unhook` hold the lock with `std::scoped_lock` over the same region as before, and use sites are converted mechanically. `TrampolineGet` is keyed by `TrampolineAddress`.
- A formatting-only commit (658c623) took `mhook.cpp` out of the format-gate exclusion list (D7). `mhook_tests` gains `mhook/src` on its include path.
- Commits: 658c623, 445cd90, 62d8869, d42aec2, plus the review follow-up.

**Tests / gate:**
- `mhook/tests/trampoline_struct_tests.cpp` has 7 tests plus `static_assert`s: the default state, buffer sizes, zeroed storage equal to the default state (field by field), the pairwise non-convertibility of the address types, `Address` equality, `CriticalSection` serialisation and recursion, and `hookLock()` identity and serialisation under contention.
- ctest passes 50/50 on x64 and Win32 in Debug, Release and ASan (the ASan runtime directory must be on `PATH`). `mhook-test-app` output matches the 0001 baseline in Debug and Release on both architectures, and the format gate is clean.
- Spec compliance: task 01 PASS. Reviews: feature-reviewer LGTM, security-auditor PASS. Both review suggestions are applied: a comment on the `/Zc:threadSafeInit` dependency, and a contention test of `hookLock()`.

**Reconciliation note:**
- Task 01: consumed, as amended by D4, D5 and D13. Thread-handle RAII moves to 04.0/01.
- Task 02: consumed, with names per D6 (`cMaxCodeBytes`). `Trampoline` keeps the original field names on purpose, and `cbOverwrittenCode` stays a `DWORD`, which keeps the size the same.
- Task 03: consumed, with extra tests beyond the spec.

**Follow-ups:**
- A security-auditor LOW finding goes to story 02.0: add a bound check that the copied prologue plus the emitted jump fit in `cMaxCodeBytes`. The 14-byte long-jump form would need 33 bytes, one over, and is reachable only if `TrampolineAlloc`'s ±2 GB bound is violated. The old code had the same limit.
- Docs that still say `MHOOKS_TRAMPOLINE`/`g_cs` (`ARCHITECTURE.md`, `CLAUDE.md`, `.claude/agents/*`, `docs/security/README.md`) are updated in one pass at milestone close, since stories 02.0-04.0 rename more.

### Story 02.0 - Hook placement logic rewrite (✅ 2026-12-21)

**Delivered:**
- `mhook::detail::skipJumps` (274502e): the same patterns, order and recursion as before (D3). Operands are read with `memcpy`, and there is still no cycle guard; that limitation is now documented.
- `mhook::detail::disassembleAndSkip(span, min_bytes, PatchData&) -> std::optional<size_t>` (89ea39c), built on `disasmpp::Decode`:
  - The category is checked before `is_rip_relative`, the `+3` offset is kept, and `PatchData`/`RipInfo` use 64-bit displacements.
  - `mhook` no longer includes or calls `disasm`. It links `disasm-pp` PUBLIC (D8), and `disasm-pp` now links `disasm` PRIVATE (a 0004 follow-up).
  - **The 0004 exposure is closed:** the 15-prefix disasm abort that `mhook` could reach now fails the hook cleanly instead.
- `mhook::detail::fixupIpRelativeAddressing(span, offset, PatchData)` (db94a5b): writes the same disp32 bits using unsigned arithmetic (D10), and is a no-op on x86.
- `mhook::detail::decodableCodeSize` (D9, review follow-up): limits the decoded span to readable memory, walking adjacent committed regions so code that straddles two regions still decodes. It falls back to `cMaxCodeBytes` if the first query fails.

**Tests / gate:**
- `mhook/tests/hook_placement_tests.cpp` (7c34512) has 43 tests on x64 and 33 on Win32.
- A throwaway differential test ran a verbatim copy of the old `DisassembleAndSkip` against the new one on 320,643 inputs per arch (the 0004 battery, hand-made RIP cases, and 300k seeded random inputs), at min 5 and at min 32. It found 0 mismatches. The old code aborted on 2 inputs on x64 and 1 on Win32; the new code rejects those inputs cleanly. A throwaway check of `skipJumps` against the old function matched in 10 cases on x64 and 15 on Win32.
- ctest passes 93/93 on x64 and 83/83 on Win32 in Debug, Release and ASan. Test-app parity holds in Debug and Release, and the format gate is clean.
- Reviews: feature-reviewer LGTM, security-auditor PASS (LOW findings only, all pre-existing).

**Reconciliation note:** Every task was consumed, with these amendments:
- Task 01: as-built pad semantics (D3).
- Task 02: camelCase names, the CMake link changes (D8), and the span clamp (D9).
- Task 03: unsigned arithmetic (D10).
- Task 04: corrected pad expectations; the `cMaxRips` test uses `min_bytes` 32; the `codeUntouched` test is not applicable (D14).

**Follow-ups:**
- `decodableCodeSize` tests need a scriptable fake `virtualQuery`, which story 03.0 adds; the tests go in 03.0/03.
- Hardening candidates for 0006 or later (pre-existing, kept by D3):
  - a cycle or depth guard in `skipJumps`;
  - derive the RIP disp32 offset from the decoder instead of the hardcoded `+3`, which is wrong if a legacy prefix precedes REX;
  - check that the copied prologue plus the emitted jump fit in `cMaxCodeBytes`. Only the 14-byte long-jump form can overflow, and only if `TrampolineAlloc`'s window is broken.

### Story 03.0 - Trampoline memory management rewrite (✅ 2026-12-21)

**Delivered (bf44c89):**
- `mhook::detail::blockAlloc(api, target, lower, upper, block_size)`: the same spiral search as before (0, −1, +1, −2, +2 blocks, strictly inside the window), with the same stop on a `virtualQuery` failure and the same `RegionSize` check (D3). Address arithmetic is done on `uintptr_t` with the same wrap-around. It returns the new block's entries without touching the free list.
- `trampolineAlloc`: identical window math, and the new block still goes in front of the existing free list. It also carries two fixes:
  - **ARCHITECTURE.md §9 fix:** a failed block allocation no longer replaces the free list with NULL.
  - **D2 fix:** when a new block is linked in front of the old list head, the old head's back-pointer is now set.
- `findTrampolineInRange` (strict bounds, unlinks the entry itself), `trampolineGet`, `trampolineFree(never_used)`, `listRemove`/`listPrepend` and the `gHooks`/`gFreeList` globals now live in `mhook::detail`. `allocationBlockSize()` is a separate function.
- `g_nHooksInUse` is removed (D11).
- The leaked-trampoline design is unchanged: unhook leaks, and only the never-patched `SetHook` failure path recycles a trampoline.

**Tests / gate:**
- `FakeWin32Api` gains an opt-in memory model: scripted regions, queued allocations, and call logs (bbd91a9).
- `mhook/tests/trampoline_alloc_tests.cpp` adds 39 tests on x64 and 35 on Win32. They include regression tests for both fixes and the `decodableCodeSize` tests deferred from 02.0.
- ctest 132/132 on x64 and 118/118 on Win32 in Debug, Release and ASan; test-app parity in Debug and Release; format clean.
- Reviews: feature-reviewer LGTM; security-auditor PASS (LOW findings only, all pre-existing).

**Reconciliation note:**
- Tasks 01 and 02 were consumed together in one commit, because both fixes sit in the block splice. The signatures follow D3 and D6 (the window stays a parameter; camelCase names). `trampolineAlloc` returns `nullptr` rather than `std::optional`. The free-list fix keeps the prepend order ("append" in the spec would have changed the success path).
- Task 03 was consumed, with the spec's helper names mapped to the real fake and functions.

**Notes:**
- A wrap-around test of the spiral was suggested but not added. Spiral candidates are always multiples of `block_size` from a block-aligned start, so they reach 0 or the window edge, and stop there because of the strict bounds, before they could wrap.
- `trampolineAlloc` stops as soon as either side of the spiral leaves the window. That only reduces availability; it is pre-existing and LOW.

### Story 04.0 - Thread-safety rewrite using the Win32 API seam (⬜ Not started)

**Delivered:** Not yet — see [README.md](04.0-thread-safety-rewrite-using-win32-api-seam/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

## Milestone 5 - closing summary

Not yet reached. This milestone has not been started.
