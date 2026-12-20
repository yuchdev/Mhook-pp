Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Scaffold the disasm-pp target | ✅ Complete | ✅ |
| 02.0 | Implement the C++20 wrapper surface | ⬜ Not started | ⬜ |
| 03.0 | disasm-pp test target and decode-battery tests | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-18, milestone replaced:** This milestone replaces the original "disasm library rewrite" scope (a deep C++20 rewrite of `disasm`'s own logic files) per an explicit user architectural decision: wrap, don't rewrite. `disasm` is permanently frozen beyond milestone 0001's relocation — no internal rewrite, no new tests inside `disasm/` itself. Instead, a new root-level `disasm-pp` target wraps `disasm`'s existing, already-`extern "C"`-safe C API in a `std::span`/`std::expected`-based C++20 surface. No implementation has started under either the old or the new scope.
- **2026-12-20, user ruling: `std::expected` is C++23, so `disasm-pp` uses an in-house `Expected`.** The plan requires both `cxx_std_20` and `std::expected`, and the two contradict each other. MSVC 14.44 rejects `<expected>` under `/std:c++20` (STL4038 and C2039) and accepts it only under `/std:c++latest`. Ruling (AskUserQuestion): stay on C++20. Add a small header-only `disasmpp::Expected<T, E>` / `disasmpp::Unexpected<E>` that mirrors `std::expected`'s API (`has_value`, `operator bool`, `value`, `error`, `*`, `->`, `value_or`), so a future move to C++23 swaps it for `std::expected` with an alias change. Every spec reference to `std::expected` / `std::unexpected` reads as `disasmpp::Expected` / `disasmpp::Unexpected`. Rejected options: raising to C++23 (`/std:c++latest` would spread to `mhook` in 0005), vendoring `tl::expected`, and a plain variant or result struct.
- **2026-12-20, Phase R audit (implement-milestone run):** status NEW; no `disasm-pp/` existed. Every story has a README and one spec per task row. Spec defects found against the as-built `disasm` and corrected in place. All are implementation-level and do not change scope:
  - **The wrong disasm entry points.** 02.0/02 (and plan.md's summary) build `Decode` on `X86_InitInstruction`/`X86_GetInstruction`/`X86_CloseInstruction` over a zeroed `_INSTRUCTION`. Those are the x86 backend's dispatch-table functions, not the public API. `X86_GetInstruction` calls `X86_InitInstruction` itself and dereferences `Instruction->Disassembler`, which a zeroed struct leaves NULL. The public, `extern "C"` API is `InitDisassembler`/`GetInstruction`/`CloseDisassembler` (`disasm.h`), the same calls `mhook.cpp`'s `DisassembleAndSkip` makes. `Decode` uses them, and its one RAII guard pairs `InitDisassembler` with `CloseDisassembler`. That is the same narrow init/close guard the plan intends, on the correct pair. The `X86_*` names, `ModeToDisasmFlags`, and the `X86_CloseInstruction` grep criterion are superseded accordingly.
  - **No bounds parameter.** disasm takes no buffer length and may read up to `MAX_INSTRUCTION_LENGTH` (25) bytes. `Decode` copies at most 25 input bytes into a zero-padded local buffer, decodes from it, and reports `BufferTooShort` when the decoded length exceeds `code.size()`. It never reads past the caller's span. The original address is passed as `VirtualAddress`, as `mhook.cpp` does. This translates the calling convention; it is not decode logic.
  - **Flags.** `X86_GetInstruction` needs `DISASM_DECODE` for operand data (`OP_IPREL`). `Decode` passes `DISASM_DECODE | DISASM_SUPPRESSERRORS` and omits `DISASM_DISASSEMBLE` (no text output, no `printf` from the library). This is the follow-up milestone 0002 recorded.
  - **`DecodedInstruction` fields.** Beyond `length`, `opcode_length` and `is_rip_relative`, it surfaces only fields `mhook.cpp` reads today, each copied from an existing `INSTRUCTION` field: the instruction category for 0005's RET/BRANCH/BRANCHCC/CALL/CALLCC/MOV/LEA checks, the operand count, `X86.OperandSize`, `X86.Relative`, `X86.Displacement`, and the index of the first `OP_IPREL` operand. The spec allows this growth.
  - **Reference disassembler.** The 03.0 battery cites "objdump", which is not installed. Expected values are hand-verified with MSVC's own `ml`/`ml64` plus `dumpbin /disasm` (14.44), an independent disassembler, and each case's comment cites that output.
  - **Project conventions the specs omit.** `disasm-pp` and `disasm_pp_tests` get the same `/W4 /WX` and opt-in ASan blocks as the other targets, `disasm_pp_tests` uses `DISCOVERY_MODE PRE_TEST` like `mhook_tests`, and `disasm-pp/` joins the format gate's product directories. `disasm.h` is included under the same `#pragma warning(disable: 4324)` push/pop `mhook.cpp` uses, since disasm is frozen.
  - **Stale wording.** 03.0 README says `disasm/CMakeLists.txt` has an `MHOOK_BUILD_TESTS` guard. It does not (disasm has no tests); only `mhook/` does.

## Task details

### Story 01.0 - Scaffold the disasm-pp target (✅ 2026-12-20)

**Delivered:**
- `disasm-pp/{src,include/disasm-pp}`, and `disasm-pp/CMakeLists.txt`. It defines the static library `disasm-pp` (glob `src/*.cpp include/disasm-pp/*.hpp`), with `PUBLIC` include dir, `PUBLIC` link to `disasm`, and `PUBLIC cxx_std_20`, plus the project's `/W4 /WX` and opt-in ASan blocks.
- A comment-only placeholder, `src/disasm.cpp`, replaced in story 02.0.
- Root `CMakeLists.txt`: `add_subdirectory(disasm-pp)` between `disasm` and `mhook`.
- `disasm-pp` is added to the product dirs of `scripts/check_format.{sh,ps1}` and `scripts/check_tidy.{sh,ps1}`.
- **Pre-existing tooling fix.** `.clang-format` used `DeriveLineEnding: false` and `UseCRLF: false`, so both format gates failed on every file a `core.autocrlf=true` checkout writes as CRLF, including all of milestone 0003's files on current master. It now uses `LineEnding: DeriveLF`. The committed blobs stay LF.

**Tests / gate:**
- x64 and Win32 Debug with tests on: zero warnings; `disasm-pp.lib` builds and links `disasm`.
- The existing ctest suite (4 tests, including master's `win32_api_teardown_test`) passes on both architectures.
- `git diff -- disasm/` is empty.
- `check_format.sh` and `check_format.ps1` both report 9 files clean.

### Story 02.0 - Implement the C++20 wrapper surface (⬜ Not started)

**Delivered:** Not yet — see [README.md](02.0-implement-cxx20-wrapper-surface/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 03.0 - disasm-pp test target and decode-battery tests (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-disasm-pp-test-target-and-decode-battery/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

## Milestone 4 - closing summary

Not yet reached. This milestone has not been started.
