Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Stable C ABI surface | ✅ Complete | ✅ 10 new tests (`mhook_header_tests`, incl. a plain-C TU) |
| 02.0 | C++20 ergonomic wrapper | ✅ Complete | ✅ 7 new tests (`mhook_wrapper_tests`) |
| 03.0 | Integration test: C++20 wrapper | ✅ Complete | ✅ 3 integration tests (`mhook_integration_tests`, label `integration`); the C API ones also deliver [0005 story 05.0](../0005-mhook-core-engine-rewrite/status.md) |

**Gate status (2026-12-21):** all three stories ✅.
- ctest passes 180/180 on x64 and 166/166 on Win32 in Debug, Release and ASan Debug, built with `/W4 /WX` and zero warnings. That is 177 unit and 3 integration tests on x64, and 163 and 3 on Win32.
- `mhook_integration_tests` and the wrapper tests pass 20 times out of 20 with `--gtest_shuffle` in Release on both architectures.
- `mhook-test-app` output matches the 0001 baseline in Debug and Release on x64 and Win32.
- The format gate is clean (25 files, now including `mhook.h`), and the doc link check finds 0 problems in the project docs.
- The feature review returned LGTM. The security review passed with follow-ups; its two MEDIUM findings are fixed (D10).

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full MhookPlus C++20 rewrite roadmap. No implementation has started.
- **2026-12-21, run started:** branch `milestone/0006-mhook-public-api` from master 65caa36 (milestone 0005 merged, plus the review-fix commit ce5a048). The Phase R audit found every story folder, README and task spec present, so no spec gaps needed authoring. The decisions below were taken before any code changed.
- **D1 (user ruling, 2026-12-21): the wrapper's result type is `mhook::Expected`, not `std::expected`.** `std::expected` is C++23 and the project stays on C++20 (the 0004 ruling). `mhook.hpp` declares `mhook::Expected<T, E>` and `mhook::Unexpected<E>` as aliases of `disasmpp::Expected` and `disasmpp::Unexpected` from `<disasm-pp/expected.hpp>`; `mhook` already links `disasm-pp` PUBLIC. Moving to C++23 later changes only the aliases. This affects the 02.0 specs and README, which name `std::expected`/`std::unexpected`.
- **D2 (user ruling, 2026-12-21): `mhook.h` gets C linkage and an include guard.** Before this, the header had no `extern "C"` and no include guard, and `mhook.cpp` is C++, so both functions were exported under C++-mangled names and a C program could not link to them. Both declarations are now wrapped in `#ifdef __cplusplus extern "C" {` and the header has `#pragma once`. The signatures and calling convention are unchanged; C++ consumers only recompile, since `mhook` is a static library. A plain-C translation unit that includes `mhook.h` and calls both functions is added to the tests. This is beyond story 01.0's two listed defects and affects `ARCHITECTURE.md` (public API).
- **D3 (user ruling, 2026-12-21): `Mhook_SetHook` and `Mhook_Unhook` return FALSE on null arguments.** Before this, a null `ppSystemFunction`, `*ppSystemFunction` or `ppHookedFunction` crashed: `skipJumps` read through the null target, and `Mhook_Unhook` dereferenced its argument unconditionally. Both functions now check these up front, plus a null `pHookFunction`, and return FALSE before taking the lock. This is the one deliberate behaviour change in the C functions, and it has regression tests. It affects `ARCHITECTURE.md` §4 and §7.
- **D4 (task 01.0/02 investigation): `_M_IX86_X64` is removed (Option B).** Its only consumers are the two `#ifdef _M_IX86_X64` presence checks in `mhook/src/mhook.cpp` (in `skipJumps` and `EmitJump`). No code reads the macro's value, and nothing in `disasm/`, `disasm-pp/` or `mhook-test-app/` uses it. Both guards become `#if defined(_M_IX86) || defined(_M_X64)`. The name was also an implementation-reserved identifier (`_M_` prefix).
- **D5 (spec correction, story 03.0): `Mhook_Unhook` takes the pointer that `Mhook_SetHook` wrote back.** That pointer is the trampoline. `trampolineGet` looks up the trampoline, not the target. The 03.0/01 spec sample passes the target's own address (`hooked = TargetFunction`), which would make `Mhook_Unhook` fail. The test passes `&original` instead, as `mhook-test-app` does.
- **D6 (spec adjustment, story 01.0/03): the header-typo check is a GoogleTest, not a Python script.** It reads `mhook.h` through a path compiled in by CMake. That runs it under `ctest` with no Python dependency, which the spec allows ("confirm against milestone 0003's as-built CMake test wiring").
- **D7 (spec choice, story 03.0): integration tests are a separate executable.** It is called `mhook_integration_tests`, and `ctest` labels it `integration`. `mhook_tests` and `disasm_pp_tests` are labelled `unit`.
- **D8 (spec reading, story 02.0): `mhook::Hook` stores the caller's `PVOID*` slot**, as the spec says. `Mhook_Unhook` writes the original pointer back through that slot, so the slot must outlive the `Hook`; this is documented on the class. The 02.0 wrapper tests hook a local `noinline` test function in `mhook_tests`, as specced. The real-function proof is story 03.0.
- **D9 (found in story 02.0, 2026-12-21): on x64, targets with a RIP-relative counter cannot be hooked.** A function whose first 5+ bytes contain a RIP-relative instruction other than a 64-bit `mov`/`lea` is refused by `Mhook_SetHook` on x64 (`isSupportedRipRelative`). This existing engine limit was carried over unchanged from milestone 0005. A test target that increments a global counter compiles to `inc dword ptr [rip+x]` in Release and `mov eax,[rip+x]` in ASan Debug, so hooking it fails on x64. Test targets therefore count calls through a pointer argument, not a global. This applies to story 03.0's targets, whose spec samples use globals. Relocating every RIP-relative form is a follow-up for 0007 or later; this milestone does not touch the engine.
- **D10 (security review, 2026-12-21): `mhook::Hook` now stores the trampoline it installed. This supersedes D8's storage rule.** The review found two MEDIUM issues with the D8 design (the wrapper stored only the caller's slot):
  - The destructor and move-assignment unhooked whatever the slot held at that moment, so an overwritten slot removed the wrong hook or failed silently and left a live patch.
  - A dangling slot was read and written.
  
  `Hook` now stores the slot and the trampoline, and it unhooks through a local copy of the trampoline, so it always removes exactly its own hook. It writes the original back only if the slot still holds that trampoline. `OriginalFunction()` returns the stored trampoline. A new `[[nodiscard]] bool Reset()` reports whether removal worked, and on failure the `Hook` keeps ownership. The slot still has to outlive the `Hook` for the restoring write, but an overwritten slot is now harmless. Six regression tests were added. In the same commit, `Mhook_SetHook` now reads `*ppSystemFunction` only once (a LOW finding). Still open and deferred:
  - the engine does not refuse a trampoline as a hook target;
  - non-null invalid pointers are not validated.
  Both are recorded in `docs/security/README.md`.

## Task details

### Story 01.0 - Stable C ABI surface (✅ 2026-12-21)

**Delivered:**
- `mhook.h` now has `#pragma once` and an `extern "C"` block (D2). The two signatures are unchanged.
- `_M_IX86_X64` is removed (D4). The two guards in `mhook.cpp` now test `_M_IX86`/`_M_X64` directly.
- The `@return` typo is fixed ("TRUE on success, FALSE otherwise").
- The Doxygen is corrected: `Mhook_Unhook` named the wrong parameter and had no `@return`, and the docs now say what happens to the caller's pointer and to null arguments.
- `Mhook_SetHook` and `Mhook_Unhook` return FALSE on null arguments before taking the lock (D3).
- `mhook.h` is clang-formatted (only the whitespace in the licence comment changed, not its text) and is no longer excluded from `scripts/check_format.{sh,ps1}`.
- `ARCHITECTURE.md` §1, §4 and §7, `docs/dev/testing.md` and the `app-architect` agent files are updated.

**Tests / gate:**
- `mhook/tests/mhook_header_tests.cpp` adds 10 tests:
  - signature `static_assert`s;
  - the macro is gone;
  - the typo is gone (a GoogleTest that reads the header, D6);
  - five null-input tests;
  - a test that the null checks never take the lock, run against a held `hookLock()`.
- `mhook/tests/mhook_c_abi_check.c` compiles `mhook.h` as C (`/TC`) and calls both functions through their C-linkage symbols.
- ctest passes 164/164 on x64 and 150/150 on Win32, in Debug, Release and ASan.
- `mhook-test-app` matches the 0001 baseline in Debug and Release on both architectures.
- The format check is clean (21 files).

**Reconciliation note:**
- Task 01 was consumed.
- In task 02, Option B (removing the macro) was chosen; the evidence is in D4.
- In task 03, the Python typo lint was replaced by a GoogleTest (D6). The per-architecture macro value check does not apply, because the macro was removed; a check that the macro is undefined takes its place.
- Spec 01 says `TrampolineFree(..., wasUsed=true)`, but the real parameter is `never_used`, and the code correctly passes `false`.

### Story 02.0 - C++20 ergonomic wrapper (✅ 2026-12-21)

**Delivered:**
- New header-only `mhook/include/mhook/mhook.hpp` declaring `mhook::Expected` and `mhook::Unexpected` (aliases of the disasm-pp types, D1), `enum class HookError { SetHookFailed }`, and `[[nodiscard]] Expected<Hook, HookError> SetHook(PVOID*, PVOID)`.
- A move-only RAII `mhook::Hook` with `OriginalFunction()`.
- The bodies call only `Mhook_SetHook` and `Mhook_Unhook`.
- Self-move-assignment is a no-op, and move-assignment unhooks the hook the target already owned.
- The class Doxygen states the slot-lifetime rule (D8), thread safety, and what an empty or moved-from `Hook` does.
- `static_assert`s in the header pin the type as move-only and nothrow-movable.
- `mhook/CMakeLists.txt` globs `include/mhook/*.hpp`.

**Tests / gate:**
- `mhook/tests/mhook_wrapper_tests.cpp` has 7 tests: the spec's 4, plus move-assignment unhooking the old hook, a default-constructed `Hook` owning nothing, and failure on a null hook function.
- Each test hooks its own `noinline` probe and checks behaviour: the hook fires while installed, the original runs again after unhooking, and the caller's slot is restored.
- I deliberately broke the move constructor and the self-move guard, and 4 of the 7 tests failed, so the tests catch those bugs.
- ctest passes 171/171 on x64 and 157/157 on Win32, in Debug, Release and ASan.
- `mhook-test-app` output matches the baseline in Debug and Release on both architectures, and the format check is clean (23 files).

**Reconciliation note:**
- Tasks 01 to 03 were consumed. `std::expected` became `mhook::Expected` (D1).
- The private member is `_system_function_slot` rather than `ppSystemFunction_`, per the coding standard.
- The bodies are inline in the header, which the spec allows, so there is no `mhook_cxx.cpp`.
- Test targets count through a pointer argument (D9).

### Story 03.0 - Integration test: C++20 wrapper (✅ 2026-12-21)

**Scope note:** this story was implemented as "Integration tests: real in-process hooking through both interfaces", covering the C API and the C++20 wrapper. The roadmap rework merged afterwards (see the 0005 status notes) moved the C API half to [milestone 0005 story 05.0](../0005-mhook-core-engine-rewrite/05.0-integration-test-via-c-abi/README.md) and renamed this story to cover only the wrapper ([README.md](03.0-integration-test-cxx20-wrapper/README.md)). The record below is kept as built; the C API test it lists is what 0005/05.0 counts as delivered.

**Delivered:**
- A new GoogleTest executable, `mhook_integration_tests`, built from `mhook/tests/integration/`. It links only `mhook`, so it uses only the public API.
- `mhook_c_api_integration_test.cpp`:
  - It hooks a local `noinline` function through raw `Mhook_SetHook`/`Mhook_Unhook`, calls it, checks that the hook fired once and that the original ran once through the trampoline, then unhooks and checks the original behaviour is back.
  - It hooks the real `kernel32!GetCurrentProcessId` on both architectures, called through its `GetProcAddress` pointer and through the import. The hook is armed only on the test thread, because mhook itself calls this function while it enumerates threads.
- `mhook_cxx_wrapper_integration_test.cpp` does the same through `mhook::SetHook`, with the `Hook` scoped so that its destructor unhooks it.
- The ctest label `unit` is on `mhook_tests`, `disasm_pp_tests` and `Win32Api.StaticTeardown`, and `integration` is on the new executable. `ctest -L unit` and `ctest -L integration` split the suite exactly.
- `docs/dev/testing.md` documents the labels.

**Tests / gate:**
- The 3 integration tests pass in all six configurations, and 20 out of 20 repeated, shuffled runs pass per configuration.
- For the label counts, the plain-ctest total equals the unit plus integration totals: 174 = 171 + 3 on x64, and 160 = 157 + 3 on Win32, both before D10.

**Reconciliation note:**
- Tasks 01 to 03 were consumed.
- `Mhook_Unhook` is passed `&original` (D5), not the target's own address.
- The targets count through a pointer argument (D9), not globals.
- The separation is a second executable with labels (D7).
- The `GetCurrentProcessId` test is additional, as the README allowed ("a safe well-known API").

## Milestone 6 - closing summary

Milestone 0006 is complete (2026-12-21). `mhook_tests` and `mhook_integration_tests` install and remove real in-process hooks through both the C ABI and the C++20 wrapper. Both known header defects are fixed and regression-tested.

- **C ABI:** `mhook.h` now has C linkage and an include guard (D2), and is checked by a plain-C translation unit. `_M_IX86_X64` is removed (D4), and the typo is fixed. Both functions return FALSE on null arguments (D3).
- **C++20 wrapper:** `mhook.hpp` declares `mhook::SetHook` returning `mhook::Expected<Hook, HookError>` (D1), and a move-only RAII `mhook::Hook` that unhooks by its stored trampoline and has a checked `Reset()` (D10).
- **Tests:** ctest goes from 153/139 to 180/166. The integration suite is separate and labelled (D7).
- **Follow-ups for 0007 or later:**
  - The engine refuses x64 targets with RIP-relative instructions other than `mov`/`lea` (D9).
  - `Mhook_SetHook` accepts a trampoline as a hook target.
  - Non-null invalid pointers are not validated, and a fault inside the lock would leave it held.
  - The low-severity engine items listed in milestone 0005's closing summary are still open.
  - New test files carry no MIT header, matching the existing GoogleTest files; `CLAUDE.md` asks for one on new source files, so this inconsistency is still unresolved.
