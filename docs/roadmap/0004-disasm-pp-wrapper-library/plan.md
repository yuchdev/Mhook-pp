# Milestone 0004 - disasm-pp C++20 Wrapper Library

`disasm/` is left exactly as milestone 0001 relocated it: a stateless, table-driven x86/x64 decoder with no resource lifetimes to manage and a 3,653-line vendored opcode/operand data table (`disasm_x86_tables.h`) that has zero control flow. There is no behavioral benefit to rewriting that kind of code in C++20 — `enum class`, `std::span`, and friends improve ownership, lifetime, and type-safety stories, and `disasm`'s logic has none of those problems to begin with. What it does lack is a modern calling surface: callers must zero-initialize a raw `struct _INSTRUCTION`, pair `X86_InitInstruction`/`X86_CloseInstruction` calls by hand, and inspect raw fields through the `VALID_INSTRUCTION`/`NEXT_INSTRUCTION` macros. This milestone adds `disasm-pp`, a brand-new, separate root-level target where all C++20 disassembly idioms live, implemented strictly as a translation layer over `disasm`'s existing, already-`extern "C"`-safe API (`disasm/include/disasm/disasm_x86.h`'s `X86_InitInstruction`/`X86_CloseInstruction`/`X86_TranslateInstruction`/`X86_GetInstruction`/`X86_FindFunctionByPrologue`). `disasm-pp` never duplicates a single byte of decode logic — it only translates calling convention and error signaling, exposing a `std::span`/`std::expected`-based surface that milestone 0005's rewritten `mhook` hook-placement code consumes instead of touching `disasm`'s C ABI directly.

This milestone depends on milestone 0001 (`disasm` is already relocated to `disasm/{src,include/disasm}` with the C ABI this wrapper calls) and on milestone 0003 ([docs/roadmap/0003-test-infrastructure-foundation/plan.md](/docs/roadmap/0003-test-infrastructure-foundation/plan.md), for the GoogleTest/GoogleMock `FetchContent` wiring and `MHOOK_BUILD_TESTS` convention story 03.0 reuses for `disasm_pp_tests`). It is sequenced before milestone 0005 ([docs/roadmap/0005-mhook-core-engine-rewrite/plan.md](/docs/roadmap/0005-mhook-core-engine-rewrite/plan.md)) because that milestone's hook-placement rewrite (its story 02.0) calls `disasmpp::Decode` from `disasm-pp` instead of calling `disasm`'s C functions directly — `disasm-pp` must exist and build first.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-scaffold-disasm-pp-target/README.md) | Scaffold the disasm-pp target | Build/Infra | `disasm-pp/CMakeLists.txt`, directory skeleton, root CMake registration |
| [02.0](./02.0-implement-cxx20-wrapper-surface/README.md) | Implement the C++20 wrapper surface | Feature | `disasm-pp/include/disasm-pp/disasm.hpp`, `disasm-pp/src/disasm.cpp` |
| [03.0](./03.0-disasm-pp-test-target-and-decode-battery/README.md) | disasm-pp test target and decode-battery tests | Testing | `disasm_pp_tests` target + passing decode battery |

## Rationale

Rewriting `disasm`'s own logic in C++20 was the original plan for this milestone slot, but it carried risk disproportionate to any benefit: `disasm_x86.c` (4,662 lines) and `disasm_x86_tables.h` (3,653 lines) together form a stateless decoder driven almost entirely by data tables, so there is no lifetime, ownership, or type-safety problem for `enum class`/RAII/`std::span` to solve inside `disasm` itself, and manually transcribing thousands of table rows during a "modernization" pass would risk silently corrupting decode results for rare opcodes for zero behavioral gain. The "wrap, don't rewrite" architecture adopted here keeps `disasm` frozen (beyond milestone 0001's move) and puts every C++20 idiom in a new, independent `disasm-pp` target that depends on `disasm` but never reaches into its internals or duplicates its logic — all genuine C++ ergonomics (a `std::expected`-based error model, a `std::span`-based byte view, and a small RAII guard around the one real init/close lifecycle pairing `X86_InitInstruction`/`X86_CloseInstruction` expose) live at the wrapper boundary, where they belong.

## Key constraints

- `disasm-pp` links `disasm` and calls only its public, already-`extern "C"`-safe header (`disasm/include/disasm/disasm_x86.h` plus `disasm/include/disasm/disasm.h`) — it never includes a `disasm` source file directly and never reaches past the public API into `disasm`'s internals.
- `disasm-pp` is a brand-new C++20 target from day one: it gets `target_compile_features(disasm-pp PUBLIC cxx_std_20)` directly in its own `CMakeLists.txt` (story 01.0), independent of whatever standard `disasm` itself builds under.
- The wrapper's public header (`disasm-pp/include/disasm-pp/disasm.hpp`) must not require a caller to touch `disasm`'s raw `_INSTRUCTION` struct, the `VALID_INSTRUCTION`/`NEXT_INSTRUCTION` macros, or any other `disasm.h`/`disasm_x86.h` type directly — translating that raw C surface into `std::span`/`std::expected` types is the entire point of this milestone.
- The one place RAII is introduced is the `X86_InitInstruction`/`X86_CloseInstruction` init/close pairing inside `disasmpp::Decode`'s implementation — a small local scope-exit guard, not a general RAII policy imposed on `disasm`.
- Target/directory naming is `disasm-pp` (hyphenated), matching the project's established hyphenated library/target naming (e.g. `mhook-test-app`); its GoogleTest binary target is `disasm_pp_tests` (underscore), matching the established `_tests` suffix convention (`mhook_tests`).

## Non-goals

- No file under `disasm/src/` or `disasm/include/disasm/` is modified by this milestone beyond what milestone 0001 already did — zero logic rewrite, zero struct changes, zero new tests inside `disasm/` itself. (`git diff` against `disasm/` must be empty after this milestone, beyond milestone 0001's already-landed relocation.)
- `disasm_x86_tables.h`'s vendored opcode/operand data is not touched (carried over from the project's original, still-valid convention).
- `disasm-pp` never reimplements or duplicates decode logic — every byte of actual disassembly happens inside `disasm`'s unmodified C functions; `disasm-pp` only translates calling convention and error signaling.
- `disasm-pp` is not retroactively applied to milestone 0002's scope — `disasm` itself still does NOT get `cxx_std_20` (see milestone 0002's fix, [docs/roadmap/0002-cxx20-toolchain-baseline/plan.md](/docs/roadmap/0002-cxx20-toolchain-baseline/plan.md)); only `disasm-pp` gets it, as a brand-new C++20 target from day one.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Scaffold the disasm-pp target"] --> B["Story 02.0<br/>Implement the C++20 wrapper surface"]
  B --> C["Story 03.0<br/>disasm-pp test target and decode-battery tests"]
  C --> M["Milestone exit:<br/>disasm-pp builds standalone linking unmodified disasm;<br/>ctest passes a decode battery through the wrapper;<br/>git diff disasm/ is empty beyond milestone 0001"]
```
