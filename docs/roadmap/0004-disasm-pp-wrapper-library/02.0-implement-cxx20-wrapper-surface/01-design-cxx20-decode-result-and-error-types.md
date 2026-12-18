# 01 - Design C++20 decode result and error types

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Define the public, header-only type surface of `disasm-pp` in `disasm-pp/include/disasm-pp/disasm.hpp`: a `Mode` enum selecting x86 vs. x64 decoding, a `DecodeError` enum enumerating the ways a decode attempt fails, a `DecodedInstruction` struct carrying enough information for both a smoke test (story 02.0, task 03) and milestone 0005's `FixupIPRelativeAddressing` consumer to do their jobs, and the `disasmpp::Decode` function signature itself. This task is declaration-only — no implementation body is written here; task 02 implements `Decode` against `disasm`'s C ABI.

## Files

- **Create** `disasm-pp/include/disasm-pp/disasm.hpp`:
  ```cpp
  #pragma once

  #include <cstddef>
  #include <cstdint>
  #include <expected>
  #include <span>

  namespace disasmpp {

  /// Target instruction-set width for a decode attempt. Maps to the
  /// `DISASM_MODE`-style flags disasm's C API expects `X86_GetInstruction` to
  /// receive; disasm-pp never exposes those raw flag values to callers.
  enum class Mode {
    X86,
    X64,
  };

  /// Every way `disasmpp::Decode` can fail to produce a `DecodedInstruction`.
  /// Each value corresponds to a condition observable through disasm's
  /// existing `_INSTRUCTION::ErrorOccurred` field or a precondition disasm-pp
  /// itself checks before ever calling into disasm (e.g. an empty span).
  enum class DecodeError {
    BufferTooShort,      // fewer bytes were supplied than the decoder needed
    InvalidInstruction,   // disasm set ErrorOccurred for this byte sequence
    UnsupportedMode,      // Mode value disasm-pp does not know how to map
  };

  /// A decoded instruction's disasm-pp-facing summary. Every field here is
  /// read directly from disasm's existing `_INSTRUCTION`/`INSTRUCTION_OPERAND`
  /// structs by disasm-pp's implementation (task 02) — none is computed
  /// independently of disasm's own decode result.
  struct DecodedInstruction {
    std::size_t length = 0;            // from _INSTRUCTION::Length
    bool is_rip_relative = false;      // derived from the operand(s) disasm
                                        // reports as using RIP-relative
                                        // addressing; this is exactly what
                                        // milestone 0005's
                                        // FixupIPRelativeAddressing consumer
                                        // depends on
    std::uint32_t opcode_length = 0;   // from _INSTRUCTION::OpcodeLength
    // Additional fields (operand count/kinds, instruction category for the
    // RET/BRANCH/BRANCHCC/CALL/CALLCC early-exit set milestone 0005 needs)
    // are added here as story 03.0's decode battery and milestone 0005's
    // consumer requirements make concrete which disasm fields must be
    // surfaced — this task defines the shape, not necessarily every field
    // on day one.
  };

  /// Decode exactly one instruction starting at `code[0]`, using disasm's
  /// existing, unmodified C decoder. `code` only needs to contain at least
  /// as many bytes as the instruction occupies; `code.size()` is the upper
  /// bound disasm-pp will read from, never a buffer it writes to.
  ///
  /// Never throws. A decode failure (short buffer, an instruction disasm
  /// itself flags as invalid, or an unrecognized `Mode`) returns
  /// `std::unexpected(DecodeError::...)` rather than a thrown exception.
  [[nodiscard]] std::expected<DecodedInstruction, DecodeError> Decode(
      std::span<const std::byte> code, Mode mode) noexcept;

  }  // namespace disasmpp
  ```

## Functions and Classes

- `enum class disasmpp::Mode` — `X86`, `X64`; selects which disasm decode-flag set `Decode`'s implementation (task 02) passes to `X86_GetInstruction`.
- `enum class disasmpp::DecodeError` — `BufferTooShort`, `InvalidInstruction`, `UnsupportedMode`; the closed set of failure reasons `Decode` can report.
- `struct disasmpp::DecodedInstruction` — `length`, `is_rip_relative`, `opcode_length`; the caller-facing decode result, with no field requiring the caller to know anything about disasm's own types.
- `std::expected<DecodedInstruction, DecodeError> disasmpp::Decode(std::span<const std::byte>, Mode) noexcept` — the wrapper's sole public entry point.

## Constraints

- This header must not `#include` any `disasm/include/disasm/*.h` file, and must not forward-declare or reference `_INSTRUCTION`, `INSTRUCTION_OPERAND`, `VALID_INSTRUCTION`, or `NEXT_INSTRUCTION` — those stay entirely inside `disasm-pp/src/disasm.cpp`'s implementation (task 02), confirmed by the fact that nothing in this header needs `disasm`'s headers to compile.
- `Decode` is declared `[[nodiscard]]` and `noexcept` — a caller that ignores the result, or an implementation that lets a C++ exception escape, is both a bug this signature is designed to make visible at compile time (for `[[nodiscard]]`) or a contract violation (for `noexcept`).
- `DecodedInstruction`'s field list is allowed to grow as story 03.0's decode battery and milestone 0005's `FixupIPRelativeAddressing` consumer concretely need more disasm-reported data (e.g. an instruction-category enum for the RET/BRANCH/BRANCHCC/CALL/CALLCC set) — but every such field must trace back to a field disasm's own `_INSTRUCTION`/`INSTRUCTION_OPERAND` structs already expose, never a newly-computed value.
- No logic lives in this file beyond enum/struct definitions and one function declaration — this task is declaration-only; `Decode`'s body is task 02's responsibility.

## Success criteria

- [ ] `disasm-pp/include/disasm-pp/disasm.hpp` compiles standalone (e.g. via a trivial translation unit that only `#include`s it) with no dependency on any `disasm/include/disasm/*.h` header.
- [ ] `grep -n '_INSTRUCTION\|VALID_INSTRUCTION\|NEXT_INSTRUCTION' disasm-pp/include/disasm-pp/disasm.hpp` returns no match.
- [ ] `disasmpp::Decode` is declared `[[nodiscard]]`, `noexcept`, and returns `std::expected<DecodedInstruction, DecodeError>` taking `std::span<const std::byte>` and `Mode`.
- [ ] `DecodedInstruction` includes at minimum a decoded length and a RIP-relative-addressing flag, per this task's Objective.
