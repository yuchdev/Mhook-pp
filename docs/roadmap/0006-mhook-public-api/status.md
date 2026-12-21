Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Stable C ABI surface | ✅ Complete | ✅ 10 new tests (`mhook_header_tests`, incl. a plain-C TU) |
| 02.0 | C++20 ergonomic wrapper | ✅ Complete | ✅ 7 new tests (`mhook_wrapper_tests`) |
| 03.0 | Integration tests: real in-process hooking through both interfaces | ⬜ Not started | ⬜ |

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

### Story 03.0 - Integration tests: real in-process hooking through both interfaces (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-integration-tests-real-in-process-hooking/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

## Milestone 6 - closing summary

Not yet reached. This milestone has not been started.
