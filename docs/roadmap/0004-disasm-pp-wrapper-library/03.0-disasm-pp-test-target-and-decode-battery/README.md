# Story 03.0 - disasm-pp test target and decode-battery tests

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 02.0 (needs `disasmpp::Decode` already implemented); [docs/roadmap/0003-test-infrastructure-foundation/plan.md](/docs/roadmap/0003-test-infrastructure-foundation/plan.md) (needs the GoogleTest/GoogleMock `FetchContent` wiring and `MHOOK_BUILD_TESTS` guard convention already established)

## Scope

This story stands up `disasm-pp/tests/`, mirroring the `MHOOK_BUILD_TESTS`-guarded pattern milestone 0003 established for `mhook/tests/`, and authors the real decode-correctness battery for `disasmpp::Decode`. This is the ONLY place decode correctness gets regression-tested anywhere in this roadmap: `disasm` itself gets no dedicated test target (per milestone 0003's corrected scope — [docs/roadmap/0003-test-infrastructure-foundation/02.0-mhook-test-target-scaffolding/README.md](/docs/roadmap/0003-test-infrastructure-foundation/02.0-mhook-test-target-scaffolding/README.md)), so `disasm`'s decoder is tested only transitively, through this wrapper's `disasm_pp_tests` battery.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Create disasm-pp tests target](01-create-disasm-pp-tests-target.md) | ⬜ Not started | 02 |
| 02 | [Author decode battery tests](02-author-decode-battery-tests.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- The GoogleTest binary target is named `disasm_pp_tests` (underscore suffix), matching the project's established `_tests` convention (`mhook_tests`) even though the library/directory itself is hyphenated (`disasm-pp`).
- `disasm-pp/tests/CMakeLists.txt` is only added to the build when `MHOOK_BUILD_TESTS` is `ON`, via a conditional `add_subdirectory(tests)` inside `disasm-pp/CMakeLists.txt`, identical in shape to `disasm/CMakeLists.txt`'s and `mhook/CMakeLists.txt`'s existing guards.
- Every hand-verified byte sequence in the decode battery must be documented with a comment citing the reference disassembler output (e.g. objdump or IDA) used to confirm the expected decode result — an assertion with no documented provenance is not acceptable for this battery, since it is the roadmap's sole decode-correctness gate.
- `gtest_discover_tests` (not plain `add_test`) registers `disasm_pp_tests`' individual cases with `ctest`, matching `mhook_tests`' existing registration mechanism.

## Files or directories created or modified by this story

- `disasm-pp/tests/CMakeLists.txt` (new)
- `disasm-pp/tests/decode_battery_test.cpp` (new — the hand-verified x86/x64 byte-sequence battery)
- `disasm-pp/CMakeLists.txt` (modified — adds a conditional `add_subdirectory(tests)` guarded by `MHOOK_BUILD_TESTS`)
