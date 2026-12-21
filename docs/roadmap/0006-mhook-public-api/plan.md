# Milestone 0006 - mhook Public API: C and C++20 Interfaces

With milestone 0005 having rewritten `mhook`'s internals in place while deliberately freezing the public surface, this milestone finalizes that surface: the stable `BOOL Mhook_SetHook(PVOID*, PVOID)` / `BOOL Mhook_Unhook(PVOID*)` C ABI (fixing the two known header defects — the `_M_IX86_X64` macro no-op bug and the "succef, favle" Doxygen typo), a new ergonomic C++20 wrapper (an RAII `mhook::Hook` class and/or a `std::expected`-returning `mhook::SetHook` factory, implemented strictly by calling the C ABI), and this milestone's own integration test, proving the new C++20 wrapper actually hooks and unhooks a real, in-process function — not a mock, not a unit test of internals, but the real Win32 patch-and-trampoline mechanism exercised end to end. The C ABI's equivalent integration test already exists from milestone 0005, so it is not duplicated here.

This milestone depends on milestone 0005 (the rewritten internals this surface sits on top of, and the already-existing C-ABI integration test and CI pipeline from its stories 05.0/06.0) and, transitively, on milestone 0004 (`disasm-pp`) and milestones 0001-0003 (layout, toolchain, test infrastructure).

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-stable-c-abi-surface/README.md) | Stable C ABI surface | Interface + Fix | Finalized `include/mhook/mhook.h`, both known defects fixed and regression-tested |
| [02.0](./02.0-cxx20-ergonomic-wrapper/README.md) | C++20 ergonomic wrapper | Interface | `include/mhook/mhook.hpp`: RAII `mhook::Hook` + `std::expected`-returning `mhook::SetHook` |
| [03.0](./03.0-integration-test-cxx20-wrapper/README.md) | Integration test: C++20 wrapper | Verification | `mhook/tests/` integration test hooking a real callable function through the C++20 wrapper |

## Rationale

The C ABI must be finalized before the C++20 wrapper can be built on top of it, and both must exist before this milestone's own integration test can exercise the wrapper — hence the strictly linear 01.0 -> 02.0 -> 03.0 ordering, unlike milestone 0005's parallelizable stories. Fixing the two known header defects here, rather than earlier, keeps milestone 0005's internals-only rewrite free of any public-surface change, so a regression anywhere in this milestone is unambiguously attributable to the surface work, not tangled up with the internals rewrite that preceded it. This milestone's own integration test proves the new C++20 wrapper actually hooks and unhooks a real, in-process function — the C ABI's equivalent integration test already exists from milestone 0005, since that surface's signature never changes and therefore did not need to wait for this milestone's wrapper to exist.

## Key constraints

- `Mhook_SetHook`/`Mhook_Unhook`'s signatures (`BOOL Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction)`, `BOOL Mhook_Unhook(PVOID *ppHookedFunction)`) are preserved verbatim for ABI/source compatibility and WinAPI naming/calling convention, per the user's explicit requirement — this milestone fixes defects and adds a new header, it does not change the existing function signatures.
- The `_M_IX86_X64` macro bug fix requires investigating actual usage first (does anything in the codebase consume the architecture distinction the macro is supposed to provide?) before deciding whether to make it correctly distinguish `_M_IX86`/`_M_X64` or remove it as dead code — this investigation is explicitly part of story 01.0's task 02, not assumed up front.
- `mhook.hpp`'s RAII `Hook` class and `SetHook` factory are implemented *only* by calling the finalized C ABI functions — never by reimplementing or duplicating hooking logic — so ABI stability is proven by construction.
- Story 03.0's integration test calls real Win32 APIs and a real in-process function — it is categorically different from every unit/mock test earlier in the roadmap and must be labeled/organized distinctly within `mhook/tests/` so it is not confused with the fast unit-test suite, consistent with how milestone 0005 story 05.0's C-ABI integration test is already organized.
- C++20 standard and `/W4 /WX` apply throughout.

## Non-goals

- Any further internals rewrite — milestone 0005 already completed that; this milestone touches only the public surface and its tests.
- The dedicated test-app rewrite and its one required end-to-end test — milestone 0007.
- A duplicate integration test for the C ABI — that already exists from milestone 0005 story 05.0, since the C ABI's signature never changes and did not need to wait for this milestone.
- The CI pipeline itself — it already exists from milestone 0005 story 06.0 and will pick up this milestone's new integration test automatically with no new CI work; milestone 0008 only adds narrower static-analysis/formatting gates on top of it.
- Documentation/examples describing how to use the new `mhook.hpp` wrapper for end users — milestone 0009.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Stable C ABI surface<br/>(defects fixed)"] --> B["Story 02.0<br/>C++20 ergonomic wrapper"]
  B --> C["Story 03.0<br/>Integration test:<br/>C++20 wrapper"]
  C --> M["Milestone exit:<br/>mhook_tests installs and removes a real in-process hook<br/>through the C++20 wrapper (the C ABI's equivalent already<br/>proven in milestone 0005); both known header defects<br/>fixed and regression-tested"]
```
