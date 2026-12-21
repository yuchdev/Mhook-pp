# Milestone 0005 - mhook Core Engine Rewrite with Complete Test Coverage and CI Pipeline

`mhook/src/mhook.cpp` (915 lines) is the entire hooking engine: the `MHOOKS_TRAMPOLINE` struct, the global critical-section-guarded hook/free lists, hook-placement logic (`SkipJumps`, `DisassembleAndSkip`, `FixupIPRelativeAddressing`), trampoline memory management (`BlockAlloc`, `TrampolineAlloc`/`TrampolineFree`), and thread safety (`SuspendOtherThreads`/`ResumeOtherThreads`). This milestone rewrites every one of those internals into C++20 — RAII for the critical section, strong/distinct types for addresses and byte buffers, `std::span`/`std::optional` for the placement logic, `disasm-pp` (the new C++20 wrapper target from milestone 0004) in place of direct C disasm calls, and the milestone-0003 `IWin32Api` seam in place of direct Toolhelp/Win32 calls — while deliberately **not** touching the public `Mhook_SetHook`/`Mhook_Unhook` signatures (that is milestone 0006's job). The existing external behavior — what a caller observes through the two public functions — must be unchanged at the end of this milestone.

Beyond the rewrite itself, this milestone now also closes out the core engine's test coverage completely and stands up the project's CI pipeline, both pulled forward from where they were originally planned (milestones 0006 and 0008 respectively). Story 05.0 adds the roadmap's first real, in-process integration test — through the existing, never-changing `Mhook_SetHook`/`Mhook_Unhook` C ABI — and story 06.0 stands up `.github/workflows/ci.yml` to build and test every matrix leg on every push/PR. Validating the core rewrite immediately, rather than three-plus milestones later, catches regressions where they are introduced instead of long after the fact; a project that already has four real root-level targets and a freshly rewritten core deserves continuous CI from that point forward, not only after every later surface (the public API, the test app, documentation) has also been finished.

This milestone depends on milestone 0004 (`disasm-pp`, the new C++20 wrapper library it will call into — not `disasm` itself, which this milestone never calls directly) and milestone 0003 (the `IWin32Api`/`FakeWin32Api` mocking seam it uses to make thread-suspension and memory-probing logic unit-testable without real OS calls).

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-global-state-and-trampoline-data-structures/README.md) | Global state and trampoline data structures | Rewrite | RAII-wrapped critical section, strong address/byte-buffer types, `MHOOKS_TRAMPOLINE` rewritten onto them |
| [02.0](./02.0-hook-placement-logic-rewrite/README.md) | Hook placement logic rewrite | Rewrite | C++20 `SkipJumps`/`DisassembleAndSkip`/`FixupIPRelativeAddressing`, consuming `disasm-pp` (milestone 0004's C++20 wrapper target) |
| [03.0](./03.0-trampoline-memory-management-rewrite/README.md) | Trampoline memory management rewrite | Rewrite | C++20 `BlockAlloc`/`TrampolineAlloc`/`TrampolineFree`, free-list-overwrite bug fixed |
| [04.0](./04.0-thread-safety-rewrite-using-win32-api-seam/README.md) | Thread-safety rewrite using the Win32 API seam | Rewrite | C++20 `SuspendOtherThreads`/`ResumeOtherThreads` routed through `IWin32Api`, deterministically mock-testable |
| [05.0](./05.0-integration-test-via-c-abi/README.md) | Integration test: real in-process hooking via the existing C ABI | Verification | `mhook/tests/integration/mhook_c_abi_integration_test.cpp` (or standalone executable), the roadmap's first real, unmocked hook test |
| [06.0](./06.0-ci-pipeline-build-and-test-workflow/README.md) | CI pipeline: GitHub Actions build-and-test workflow | CI | `.github/workflows/ci.yml` building the `{x86,x64}`×`{Debug,Release}` matrix and running the full `ctest` suite (unit + mock + integration) |

## Rationale

`mhook.cpp`'s internals are tightly coupled — the trampoline struct underlies the placement logic, the memory manager, and the thread-safety routines all at once — but the four concerns are not coupled to *each other* in a way that forces sequential rewriting. Once the base data structures and types (story 01.0) are settled, hook placement (02.0), memory management (03.0), and thread safety (04.0) can all be rewritten independently and in parallel, since none of the three calls into either of the others' internals (per `ARCHITECTURE.md` §4's `Mhook_SetHook` step sequence, they are siblings invoked in order by the same orchestrating function, not callers of each other). Keeping the public API frozen during this milestone is what makes that parallelism safe to verify: every story's tests operate on internals directly, so a regression is caught story-by-story.

Testing and CI were originally planned to land much later: comprehensive integration tests were deferred to milestone 0006 (after the public API surface existed) and the CI pipeline itself was deferred all the way to milestone 0008. On review, that left the core rewrite — the riskiest, most invasive part of the whole project — validated only by unit/mock tests for three-plus milestones, with no automated pipeline running any of it on every push. Story 05.0 and story 06.0 close that gap right here: the C ABI's signature (`Mhook_SetHook`/`Mhook_Unhook`) never changes anywhere in this roadmap, so a real, in-process integration test against it does not need to wait for milestone 0006's new C++20 wrapper, and the CI workflow does not need to wait for milestone 0008 either — it only needs a test suite worth running, which exists the moment story 05.0 lands. Milestone 0006 keeps its own integration test for the new wrapper it introduces (since that genuinely cannot exist before the wrapper does), and milestone 0008 is left with only the narrower static-analysis/formatting gates that are its own, later concern.

## Key constraints

- `Mhook_SetHook`/`Mhook_Unhook`'s existing external behavior (what a caller observes: return value, `*ppSystemFunction`/`*ppHookedFunction` mutation, the fact that a hooked function's trampoline behaves as calling the original) is unchanged at this milestone's exit. The two functions' *bodies* may be adjusted only insofar as needed to call the rewritten internals — their signatures are milestone 0006's concern, not this one's.
- The deliberate "leaked trampoline, never reused" design (`ARCHITECTURE.md` §5) is preserved exactly — this is documented as intentional, not a bug, and no story in this milestone changes it.
- The known free-list-overwrite risk in `TrampolineAlloc` (`ARCHITECTURE.md` §9: "`g_pFreeList` is overwritten by the result of `BlockAlloc`. If the call fails it becomes NULL, which drops entries that were on the old list.") is fixed as part of story 03.0, with a regression test.
- Story 02.0's `DisassembleAndSkip` calls `disasmpp::Decode` from `disasm-pp` (milestone 0004's new C++20 wrapper target), not the old C `GetInstruction` call directly, and not `disasm` itself — `mhook` never calls `disasm`'s C ABI directly after this milestone. This is the first real consumer of milestone 0004's output.
- Story 04.0's `SuspendOtherThreads`/`ResumeOtherThreads` call through the milestone-0003 `IWin32Api` seam so their retry logic (suspend, check IP against patch range, resume+sleep 100ms+retry up to 3 times) can be exercised deterministically with `FakeWin32Api`, without real threads.
- `mhook/CMakeLists.txt` adds `target_link_libraries(mhook PUBLIC disasm-pp)` in place of (or alongside) its existing `disasm` link — `mhook` calls `disasmpp::Decode` directly, so it must link `disasm-pp`; it may still receive `disasm`'s symbols transitively through `disasm-pp`'s own `PUBLIC` link to `disasm`, but `mhook.cpp` itself never calls a `disasm` C function directly.
- C++20 standard and `/W4 /WX` apply to every changed file in `mhook/`.

## Non-goals

- Changing `Mhook_SetHook`/`Mhook_Unhook`'s public signatures, calling convention, or header location — milestone 0006.
- Any C++20 ergonomic wrapper (RAII `mhook::Hook` class, `std::expected`-returning factory) — milestone 0006.
- An integration test for milestone 0006's new C++20 wrapper — that test genuinely cannot exist before the wrapper does, so it stays in milestone 0006 (story 03.0 there). Story 05.0 in this milestone covers only the existing C ABI, whose signature never changes, so it does not need to wait.
- CI static-analysis/formatting gates (`clang-format`, `clang-tidy`) — those remain milestone 0008's narrower "minor improvement" scope, layered on top of the workflow story 06.0 creates here.
- Any change to `disasm`'s public surface, or to `disasm` itself at all — that is permanently out of scope per milestone 0004's "wrap, don't rewrite" architecture; this milestone only consumes `disasm-pp`, never `disasm` directly.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Global state and<br/>trampoline data structures"] --> B["Story 02.0<br/>Hook placement logic rewrite"]
  A --> C["Story 03.0<br/>Trampoline memory<br/>management rewrite"]
  A --> D["Story 04.0<br/>Thread-safety rewrite<br/>using Win32 API seam"]
  B --> E["Story 05.0<br/>Integration test via<br/>the existing C ABI"]
  C --> E
  D --> E
  E --> F["Story 06.0<br/>CI pipeline:<br/>build-and-test workflow"]
  F --> M["Milestone exit:<br/>mhook_tests passes trampoline-invariant,<br/>hook-placement, free-list, and mock<br/>thread-suspension/block-allocation tests<br/>with no real OS thread suspension,<br/>AND a GitHub Actions workflow builds all four targets<br/>across the {x86,x64}x{Debug,Release} matrix and runs<br/>the full ctest suite — disasm_pp_tests, mhook_tests,<br/>win32_api_teardown_test, and the new real in-process<br/>integration test — on every push/PR"]
```
