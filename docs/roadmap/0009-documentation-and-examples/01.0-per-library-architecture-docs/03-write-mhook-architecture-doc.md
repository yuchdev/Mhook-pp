# 03 - Write the mhook architecture doc

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write `docs/architecture/mhook.md` describing the post-rewrite `mhook` library in the same depth as the current root `ARCHITECTURE.md`, but updated for every C++20 internal introduced by milestones 0003 and 0005: the RAII critical-section wrapper, span-based byte buffers for trampoline/relocation data, the Win32 API seam that makes thread-suspension and `VirtualProtect` calls substitutable in tests, and the finalized public API split between `mhook.h` (C ABI) and `mhook.hpp` (C++20 RAII wrapper) from milestone 0006.

## Files

- **Create** `docs/architecture/mhook.md`: illustrative section outline (spec sketch, not final prose):

  ```markdown
  # mhook Architecture

  ## Purpose
  <inline hooking via trampolines — unchanged purpose from the pre-rewrite library>

  ## Source layout
  <mhook/src/mhook.cpp, mhook/include/mhook/{mhook.h, mhook.hpp}, post-milestone-0001 layout>

  ## Public API
  ### mhook.h (C ABI)
  <Mhook_SetHook / Mhook_Unhook, finalized signatures and defect fixes from milestone 0006>
  ### mhook.hpp (C++20 wrapper)
  <mhook::Hook RAII class, mhook::SetHook std::expected-returning free function>

  ## Trampoline management
  <MHOOKS_TRAMPOLINE struct, span-based byte buffers replacing raw pointer+length
  pairs, BlockAlloc/TrampolineAlloc, free list vs. in-use list>

  ## Hook placement
  <SkipJumps, DisassembleAndSkip (via disasm-pp, not disasm's C ABI directly),
  FixupIPRelativeAddressing; MHOOKS_MAX_CODE_BYTES / MHOOKS_MAX_RIPS limits,
  unchanged from pre-rewrite; cross-reference docs/architecture/disasm-pp.md
  for the wrapper's own design>

  ## Thread safety
  ### RAII critical section
  <replacing manual EnterCriticalSection/LeaveCriticalSection pairing>
  ### Win32 API seam
  <the substitutable interface over Toolhelp thread enumeration, suspend/resume,
  and VirtualProtect introduced in milestone 0003, used by milestone 0005's rewrite
  and exercised by milestone 0006's mock tests>
  ### SuspendOtherThreads / ResumeOtherThreads
  <retry/give-up semantics, unchanged behavior from pre-rewrite>

  ## Testing
  <link to tests/unit/mhook/, tests/mock/mhook/, and tests/integration/mhook/ tests from milestones 0003/0006>
  ```

- **Modify**: none — this task only creates the new document; it does not yet retire the old root `ARCHITECTURE.md` (that is story 03.0's job, after this story's three documents all exist).

## Functions and Classes

N/A - this task is documentation authorship; it introduces no new C++ function, class, or type. It documents existing ones from milestone 0005's rewrite and milestone 0006's API finalization.

## Constraints

- Must reflect the actual rewritten source under `mhook/src/`/`mhook/include/mhook/` as it exists at the time this task is executed (post-milestone-0006), not a projection from this roadmap's specs — read the real files before writing.
- Must explicitly describe the RAII critical-section wrapper, span-based byte buffers, and the Win32 API seam as distinct subsections, per this story's key constraints — a reader should be able to find each by heading.
- Must cover the finalized `mhook.h` C ABI and the `mhook.hpp` C++20 wrapper (`mhook::Hook`, `mhook::SetHook`) as two clearly separated subsections of "Public API," matching how milestone 0006 scoped them.
- Depth should match or exceed the current root `ARCHITECTURE.md`, which today covers only `mhook`.

## Success criteria

- [ ] `docs/architecture/mhook.md` exists and documents the actual post-milestone-0006 `mhook/src/`/`mhook/include/mhook/` structure, verified by a side-by-side read of the doc against the real source tree.
- [ ] The document has distinct subsections for the RAII critical-section wrapper, span-based byte buffers, and the Win32 API seam.
- [ ] The document covers both `mhook.h` (C ABI) and `mhook.hpp` (C++20 RAII wrapper) as separate, clearly labeled subsections.
- [ ] Every internal link in the document resolves (verified in task 05 via a link-check pass).
