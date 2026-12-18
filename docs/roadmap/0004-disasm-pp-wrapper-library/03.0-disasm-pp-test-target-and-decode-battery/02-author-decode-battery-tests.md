# 02 - Author decode battery tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Author `disasm-pp/tests/decode_battery_test.cpp`: a battery of real, hand-verified x86/x64 byte sequences decoded through `disasmpp::Decode`, each asserting the specific fields a reference disassembler confirms for that instruction. This is the only place in the whole roadmap that exercises `disasm`'s decode correctness with real assertions (`disasm` itself has no dedicated test target per milestone 0003's corrected scope), so every expected value here must be documented as hand-verified against a reference disassembler, not asserted blind.

## Files

- **Create** `disasm-pp/tests/decode_battery_test.cpp`:
  ```cpp
  #include <disasm-pp/disasm.hpp>

  #include <gtest/gtest.h>

  #include <array>
  #include <cstddef>

  namespace {

  std::span<const std::byte> AsBytes(const std::uint8_t* raw, std::size_t count) {
    return std::span<const std::byte>(reinterpret_cast<const std::byte*>(raw), count);
  }

  }  // namespace

  // (a) A single-byte x86 NOP.
  // Reference: `objdump -D -b binary -m i386 --start-address=0` on byte 0x90
  // disassembles to `nop` (1 byte), the shortest possible x86 instruction.
  TEST(DecodeBattery, X86Nop) {
    static constexpr std::array<std::uint8_t, 1> kBytes = {0x90};
    auto result = disasmpp::Decode(AsBytes(kBytes.data(), kBytes.size()), disasmpp::Mode::X86);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 1u);
    EXPECT_FALSE(result->is_rip_relative);
  }

  // (b) A short, unambiguous x86 instruction: `mov eax, 1`.
  // Reference: `objdump -D -b binary -m i386 --start-address=0` on bytes
  // `B8 01 00 00 00` disassembles to `mov eax, 0x1` (5 bytes: 1-byte opcode
  // 0xB8 + 4-byte little-endian immediate 0x00000001).
  TEST(DecodeBattery, X86MovEaxImmediate) {
    static constexpr std::array<std::uint8_t, 5> kBytes = {0xB8, 0x01, 0x00, 0x00, 0x00};
    auto result = disasmpp::Decode(AsBytes(kBytes.data(), kBytes.size()), disasmpp::Mode::X86);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 5u);
    EXPECT_FALSE(result->is_rip_relative);
  }

  // (c) An x64 RIP-relative load: `mov rax, [rip+disp32]`.
  // Reference: `objdump -D -b binary -m i386:x86-64` on bytes
  // `48 8B 05 00 00 00 00` disassembles to `mov rax, QWORD PTR [rip+0x0]`
  // (7 bytes: REX.W prefix 0x48 + opcode 0x8B + ModRM 0x05 selecting
  // RIP-relative addressing + 4-byte disp32). This is exactly the case
  // milestone 0005's FixupIPRelativeAddressing consumer depends on
  // disasm-pp correctly flagging.
  TEST(DecodeBattery, X64MovRaxRipRelative) {
    static constexpr std::array<std::uint8_t, 7> kBytes = {0x48, 0x8B, 0x05, 0x00, 0x00, 0x00, 0x00};
    auto result = disasmpp::Decode(AsBytes(kBytes.data(), kBytes.size()), disasmpp::Mode::X64);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 7u);
    EXPECT_TRUE(result->is_rip_relative);
  }

  // (d) A multi-prefix instruction: 16-bit operand-size-prefixed `mov ax, 1`.
  // Reference: `objdump -D -b binary -m i386` on bytes `66 B8 01 00`
  // disassembles to `mov ax, 0x1` (4 bytes: operand-size override prefix
  // 0x66 + opcode 0xB8 + 2-byte immediate, shortened from the 32-bit form's
  // 4-byte immediate by the same prefix).
  TEST(DecodeBattery, X86MovAxImmediateWithOperandSizePrefix) {
    static constexpr std::array<std::uint8_t, 4> kBytes = {0x66, 0xB8, 0x01, 0x00};
    auto result = disasmpp::Decode(AsBytes(kBytes.data(), kBytes.size()), disasmpp::Mode::X86);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->length, 4u);
    EXPECT_FALSE(result->is_rip_relative);
  }
  ```
- **Modify** `disasm-pp/tests/CMakeLists.txt`: confirm `decode_battery_test.cpp` is listed in the `add_executable(${TARGET} ...)` source list (added provisionally by task 01; this task is where the file's real content lands).

## Functions and Classes

- `TEST(DecodeBattery, X86Nop)` — the single-byte NOP case (a).
- `TEST(DecodeBattery, X86MovEaxImmediate)` — the short, unambiguous x86 instruction case (b).
- `TEST(DecodeBattery, X64MovRaxRipRelative)` — the x64 RIP-relative load case (c); the case most directly tied to milestone 0005's needs.
- `TEST(DecodeBattery, X86MovAxImmediateWithOperandSizePrefix)` — the multi-prefix instruction case (d).
- `(anonymous namespace)::AsBytes(const std::uint8_t*, std::size_t)` — small test-local helper converting a raw byte array into the `std::span<const std::byte>` `disasmpp::Decode` expects.

## Constraints

- Every expected `length` value and the `is_rip_relative` expectation must be traceable to a comment citing the reference disassembler output used to hand-verify it (objdump output in the examples above) — an uncited expected value is not acceptable for this battery, per the story's Key constraints.
- Case (c)'s RIP-relative assertion (`EXPECT_TRUE(result->is_rip_relative)`) is the single most important assertion in this file: it is the one piece of decode-correctness coverage milestone 0005's `FixupIPRelativeAddressing` consumer directly depends on existing and passing before that milestone starts.
- No test in this file calls into `disasm`'s C API directly (`X86_GetInstruction` or any other `disasm_x86.h` function) — every case goes through `disasmpp::Decode` exclusively, since this battery exists to validate the wrapper end to end, not to re-test `disasm` directly.
- Byte sequences use a zero `disp32` placeholder for the RIP-relative case (`00 00 00 00`) since the decoded displacement *value* is not what this battery is checking — the `is_rip_relative` flag and the 7-byte length are; if a future task adds displacement-value assertions, use a non-zero, documented value instead.

## Tests

Build `disasm_pp_tests` with `decode_battery_test.cpp` included and run `ctest --test-dir build -R DecodeBattery`. Confirm all four cases pass.

## Success criteria

- [ ] `cmake --build build --target disasm_pp_tests` succeeds with `decode_battery_test.cpp` compiled in.
- [ ] `ctest --test-dir build -R DecodeBattery` reports 4 passing tests: `X86Nop`, `X86MovEaxImmediate`, `X64MovRaxRipRelative`, `X86MovAxImmediateWithOperandSizePrefix`.
- [ ] Every expected value in `decode_battery_test.cpp` has an adjacent comment citing the reference disassembler output it was hand-verified against.
- [ ] `X64MovRaxRipRelative` specifically asserts `is_rip_relative == true`.
