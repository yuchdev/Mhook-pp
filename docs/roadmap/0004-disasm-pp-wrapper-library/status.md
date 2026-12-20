Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Scaffold the disasm-pp target | ✅ Complete | ✅ |
| 02.0 | Implement the C++20 wrapper surface | ✅ Complete | ✅ |
| 03.0 | disasm-pp test target and decode-battery tests | ✅ Complete | ✅ |

## Notes & decisions

- **2026-12-18, milestone replaced:** This milestone replaces the original "disasm library rewrite" scope (a deep C++20 rewrite of `disasm`'s own logic files) per an explicit user architectural decision: wrap, don't rewrite. `disasm` is permanently frozen beyond milestone 0001's relocation — no internal rewrite, no new tests inside `disasm/` itself. Instead, a new root-level `disasm-pp` target wraps `disasm`'s existing, already-`extern "C"`-safe C API in a `std::span`/`std::expected`-based C++20 surface. No implementation has started under either the old or the new scope.
- **2026-12-20, user ruling: `std::expected` is C++23, so `disasm-pp` uses an in-house `Expected`.** The plan requires both `cxx_std_20` and `std::expected`, and the two contradict each other. MSVC 14.44 rejects `<expected>` under `/std:c++20` (STL4038 and C2039) and accepts it only under `/std:c++latest`. Ruling (AskUserQuestion): stay on C++20. Add a small header-only `disasmpp::Expected<T, E>` / `disasmpp::Unexpected<E>` that mirrors `std::expected`'s API (`has_value`, `operator bool`, `value`, `error`, `*`, `->`, `value_or`), so a future move to C++23 swaps it for `std::expected` with an alias change. Every spec reference to `std::expected` / `std::unexpected` reads as `disasmpp::Expected` / `disasmpp::Unexpected`. Rejected options: raising to C++23 (`/std:c++latest` would spread to `mhook` in 0005), vendoring `tl::expected`, and a plain variant or result struct.
- **2026-12-20, user ruling: patch disasm minimally (overrides the "`git diff disasm/` empty" non-goal).**
  - **Defect.** Fuzzing `Decode` found that disasm aborts the host process on about 1 in 7,000 random inputs. `disasm.c` and `disasm_x86.c` `#undef NDEBUG`, so `assert` is live in Release too.
  - **Where.** All hits are in the `DISASM_DECODE` data-reference analysis (`disasm_x86.c`: `Length <= 0xFF` and `tmpScale <= 16`). They are triggered by x87/SSE state save/restore forms (fldenv/fnstenv, frstor/fnsave, fxsave/fxrstor) with a single base or index register, whose memory operand is longer than 16 bytes.
  - **Why the flag must stay.** `DISASM_DECODE` cannot be dropped: without it disasm fills in neither `Displacement` nor `OP_IPREL`.
  - **Pre-existing exposure.** `mhook.cpp` has the same exposure today, so hooking a function that begins with `fxsave [rsp+20h]` would abort the target.
  - **Ruling (AskUserQuestion).** A one-condition fix: the analysis branch is skipped for operands longer than 16 bytes (`Operand->Length <= 16 &&`). Only `DataSrc`/`DataDst` bookkeeping is skipped, which neither disasm-pp nor mhook reads.
  - **Verification.** 2,000,000 fuzz inputs (prefix-heavy and uniform, both modes) produce zero asserts afterwards, against 54 per 400,000 before. Test-app parity is unchanged.
  - **Docs.** CLAUDE.md records the always-on asserts and the bar for further disasm changes.
- **2026-12-20, second disasm fix under the same ruling.** The security re-review of story 03.0 found another always-on assert in the same class: `assert(X86Instruction->Scale > 1)` at `disasm_x86.c:2216`.
  - It is reachable from a valid 7-byte `call [eax*1+disp32]` (`FF 14 05 ...`), and from any index-only SIB with scale 1, in both modes and in Release. Random fuzzing hits this pattern only about once per 2.5M inputs.
  - The user's ruling covers fixing disasm asserts that abort on valid input, so the assert is removed (one line, commented); the loop after it handles scale 1. `IndirectCallScaleOneIndexDecodes` is the regression test.
  - Afterwards the auditor's 13.9M-input structured sweep plus 20M random inputs reached no other assert. The `cpu.c` asserts are unreachable or Release-only.
  - The disasm diff is now two hunks in `disasm_x86.c`.
- **2026-12-20, security review of stories 01.0 and 02.0** (PASS_WITH_FOLLOWUP, both findings reproduced and fixed in `disasm-pp/src/disasm.cpp` without touching disasm):
  - **HIGH (CWE-617).** 15 prefix bytes plus a long ModRM/SIB/disp32/imm32 form reached disasm's failure path with `Length >= 25`, and its always-on `assert(Length < 25)` aborted the process.
  - **MEDIUM (CWE-125).** Interleaved REX and legacy prefixes made disasm's misplaced-REX check read one byte past the 25-byte local buffer.
  - **Residual exposure (for milestone 0005).** `mhook.cpp`'s `DisassembleAndSkip` still hands raw target memory to disasm with no cap, so the 15-prefix abort remains reachable there on hostile or patched prologues until 0005 switches it to `Decode`. The >16-byte operand path is fixed in disasm itself.
  - **Fix.** `Decode` now copies at most 15 caller bytes (`X86_MAX_INSTRUCTION_LEN`, which disasm also enforces) into a 64-byte zero-padded buffer. It reports an instruction needing more than 15 bytes as `InvalidInstruction`. Both inputs are regression tests, and ASan runs are clean.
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

### Story 02.0 - Implement the C++20 wrapper surface (✅ 2026-12-20)

**Delivered:**
- `disasm-pp/include/disasm-pp/expected.hpp`: the in-house `disasmpp::Expected<T, E>`, `Unexpected<E>` (with CTAD) and `BadExpectedAccess<E>`. They mirror `std::expected`'s member names so that moving to C++23 is an alias swap (per the user ruling).
- `disasm-pp/include/disasm-pp/disasm.hpp`: `Mode`, `DecodeError`, `Category`, `DecodedInstruction`, and `[[nodiscard]] Expected<DecodedInstruction, DecodeError> Decode(std::span<const std::byte>, Mode) noexcept`.
  - It includes no disasm header and names no disasm type. The spec's grep for `_INSTRUCTION|VALID_INSTRUCTION|NEXT_INSTRUCTION|X86_` finds 0 matches.
- `disasm-pp/src/disasm.cpp`: `Decode` over the public `InitDisassembler`/`GetInstruction`/`CloseDisassembler` API.
  - Its one RAII guard is `DisassemblerCloseGuard`, which holds the only `CloseDisassembler` call.
  - It decodes from a zero-padded 25-byte copy, so it never reads past the span.
  - It passes `DISASM_DECODE | DISASM_SUPPRESSERRORS`.
  - Every `DecodedInstruction` field is copied from `INSTRUCTION`, `INSTRUCTION::X86` or `Operands[]`.

**Tests / gate:**
- x64 and Win32 Debug: zero warnings.
- A scratch harness (not committed) decoded 18 cases on both architectures through `Decode`, and cross-checked each one against `GetInstruction` with `mhook.cpp`'s flags (`DECODE|DISASSEMBLE|ALIGNOUTPUT`). Length, operand count, operand size, displacement and `OP_IPREL` matched in every case, so dropping `DISASM_DISASSEMBLE` changes no field.
- Task 03's checks: NOP gives length 1; an empty span gives `BufferTooShort`. Also observed: truncated `B8 01` gives `BufferTooShort`, `06` in x64 gives `InvalidInstruction`, and `0F FF` gives `InvalidInstruction`. No disasm debug assert fired.
- `git diff -- disasm/` is empty. The format gate reports 11 files clean.
- **disasm semantics found and documented in the header:** `OP_IPREL` is set on relative branch and call targets too (`jmp rel32`, `call rel32`, `jz rel8`, in x86 as well), not only on x64 `[rip+disp]` operands. `Operands[i].Register == AMD64_REG_RIP` is false for a 32-bit-operand `cmp dword [rip+8], 0`. `mhook.cpp` is unaffected, because it stops at branches before checking `OP_IPREL` and uses the RIP-register test only in its MOV/LEA path.

**Reconciliation note:**
- 01 *consumed*, using `Expected` in place of `std::expected` (ruling). `Category`, `operand_count`, `operand_size`, `is_relative`, `displacement`, `rip_relative_operand` and `rip_relative_operand_uses_rip` were added as the fields mhook reads today.
- 02 *consumed*, but the implementation is *superseded by* the public `InitDisassembler`/`GetInstruction`/`CloseDisassembler` API (Phase R). The spec's `X86_*` calls would dereference a NULL `Instruction->Disassembler`. `ModeToDisasmFlags` became `toArchitecture` (`ARCH_X86`/`ARCH_X64`). The "one `X86_CloseInstruction` call site" criterion is met by the one `CloseDisassembler` call site.
- 03 *consumed* by the scratch harness described above.

### Story 03.0 - disasm-pp test target and decode-battery tests (✅ 2026-12-20)

**Delivered:**
- `disasm-pp/tests/CMakeLists.txt`: `disasm_pp_tests`, linking `disasm-pp GTest::gtest_main GTest::gmock`, at `/W4 /WX`, with the ASan block and `gtest_discover_tests(... DISCOVERY_MODE PRE_TEST)`. `disasm-pp/CMakeLists.txt` adds it only when `MHOOK_BUILD_TESTS` is on.
- `smoke_test.cpp` (`Smoke.TrueIsTrue`).
- `expected_test.cpp`: 12 `Expected` cases covering value and error, CTAD, `value()` throwing, `value_or` on lvalue and rvalue, move-only types, `Expected<int,int>`, error conversion, `constexpr` use, and the type aliases.
- `decode_battery_test.cpp`: 20 cases (33 `disasm_pp_tests` cases in all with smoke and Expected; ctest's 37 includes the 4 `mhook_tests`).
  - **Spec cases (a)–(d)**, plus RIP-relative LEA and CMP, the control-flow categories, an x64 prologue, `ud2`, and `fxsave`/`fnstenv`.
  - **Error paths:** empty, truncated, invalid x64 opcode, unknown `Mode`, and never reading past the span.
  - **Robustness:** an opcode sweep and a seeded 20,000-input fuzz.
  - **Security regressions:** the two inputs from the review.
- From the 01.0/02.0 feature review:
  - `Expected::value()` is constrained on a copyable `E` (std mandates the same).
  - An rvalue `value_or` overload was added.
  - `T` is checked not to be an `Unexpected`.
  - The alias-swap note now covers `BadExpectedAccess`.
  - The header documents that `InvalidInstruction` and `BufferTooShort` can be ambiguous because of the zero padding, and that at most one operand can be IP-relative.
- The disasm fix (Notes above). Docs: `docs/dev/testing.md` (both test binaries), `CLAUDE.md` (`disasm-pp` target, and disasm's always-on asserts), and `ARCHITECTURE.md` §1.

**Tests / gate:**
- `ctest` passes 37/37 in x64 and Win32 Debug, x64 and Win32 Release (the first time Release has been exercised), and x64 and Win32 ASan Debug, with no AddressSanitizer report.
- `mhook-test-app` matches the 0001 baseline in Debug and Release on both architectures (3/3 runs each); `mhook` links the patched disasm.
- `check_format` reports 14 files clean.

**Reconciliation note:**
- 01 *consumed*, adding `expected_test.cpp` and the project's `/W4 /WX`, ASan and `PRE_TEST` conventions.
- 02 *consumed*. Each expected value cites the MASM plus `dumpbin /disasm` listing instead of objdump, which is not installed (Phase R). Cases beyond (a)–(d) were added for milestone 0005's needs and for the review findings.
- 03 *consumed*.
- Plan non-goal "`git diff disasm/` empty" is *superseded by* the user ruling: one guarded condition in `disasm_x86.c`.

**Gate status (2026-12-20):** all three stories ✅.
- ctest passes 40/40 (36 `disasm_pp_tests` plus 4 `mhook_tests`) in x64 and Win32 Debug, Release and ASan Debug, with no AddressSanitizer report.
- `mhook-test-app` matches the 0001 baseline in Debug and Release on both architectures.
- `/verify-task` PASS for every story. `/pr-review`: feature LGTM on stories 01.0/02.0 and on 03.0; security PASS_WITH_FOLLOWUP, all findings fixed.
- `/link-check` reports 0 problems, and `check_format` 14 files clean.
- Built and run: x64 and Win32, Debug and Release (Release for the first time in the roadmap). Not exercised: the non-MSVC `-Werror` branch.

## Milestone 4 - closing summary

**Delivered:**
- `disasm-pp`, a C++20 static library (`disasmpp::Decode(std::span<const std::byte>, Mode) noexcept` returning `disasmpp::Expected<DecodedInstruction, DecodeError>`) over disasm's public C API. It has one RAII close guard, a 15-byte input cap and a 64-byte padded buffer, and every field is copied from disasm.
- The in-house `disasmpp::Expected`.
- `disasm_pp_tests`: 12 `Expected` cases and 23 decode-battery cases, each length citing MASM plus `dumpbin /disasm`, plus an opcode sweep, a seeded fuzz and security regressions.

**Decisions ratified during the run** (all recorded above):
- An in-house `Expected` instead of `std::expected`, which is C++23-only (user ruling).
- A minimal disasm patch for asserts that abort on valid input, two of them (user ruling, overriding the empty-`git diff disasm/` non-goal).
- The public `InitDisassembler`/`GetInstruction`/`CloseDisassembler` API instead of `X86_*`.
- `DISASM_DECODE|DISASM_SUPPRESSERRORS`.
- MASM/dumpbin as the reference disassembler.
- `.clang-format` `LineEnding: DeriveLF`, a gate fix.

**Follow-ups for milestone 0005:**
- Move `mhook.cpp`'s `DisassembleAndSkip` onto `disasmpp::Decode`. Until then it hands raw target memory to disasm, so the 15-prefix abort stays reachable there.
- Keep `DisassembleAndSkip`'s hardcoded `+3` displacement offset (the wrapper does not expose the displacement byte position).
- Branch on `category` before reading `is_rip_relative`, since `OP_IPREL` is also set on branch targets.
- Optionally make `disasm-pp`'s link to `disasm` `PRIVATE` once `mhook` stops including disasm directly.

**Follow-ups for milestone 0008:**
- Run `disasm_pp_tests` under ASan in CI.
- Optionally add the auditor's structured opcode × ModRM × SIB sweep (about 14M inputs, about 4 s) as a long-running job.
