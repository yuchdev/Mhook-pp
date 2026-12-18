# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Prove, with a single trivial smoke test, that `disasmpp::Decode` compiles, links, and round-trips end to end through `disasm`'s unmodified C decoder before story 03.0 authors the fuller decode-correctness battery. This test decodes a single-byte x86 NOP (`0x90`) and asserts the reported length is `1` — the simplest possible instruction, chosen so a failure here points unambiguously at the wrapper's plumbing (init/decode/close call sequence, field translation) rather than at any opcode-specific decode subtlety.

## Files

- **Create** (temporary, inline in this task's verification — promoted into `disasm-pp/tests/` properly once story 03.0 stands up the `disasm_pp_tests` target) a minimal ad hoc check, e.g. a small `main()` or an existing scratch harness:
  ```cpp
  #include <disasm-pp/disasm.hpp>

  #include <cassert>
  #include <cstddef>

  int main() {
    const std::byte nop[] = {std::byte{0x90}};
    auto result = disasmpp::Decode(std::span<const std::byte>(nop, 1), disasmpp::Mode::X86);
    assert(result.has_value());
    assert(result->length == 1);
    return 0;
  }
  ```
  This ad hoc harness is not a permanent repository file — story 03.0, task 02 authors the real, permanent `TEST(...)` case covering this exact NOP scenario (plus the fuller battery) inside `disasm_pp_tests`. This task's version exists only to prove end-to-end plumbing before that GoogleTest target is stood up.

## Functions and Classes

N/A - this is a verification task; it calls the `disasmpp::Decode` function implemented in task 02, introducing no new production function or type.

## Tests

1. **Compile and link:** Build the ad hoc harness (or a temporary executable target) against `disasm-pp`, confirming `disasmpp::Decode` resolves and links cleanly end to end through `disasm`.
2. **NOP round-trip:** Run the harness and confirm `disasmpp::Decode` on the single byte `0x90` returns a populated `DecodedInstruction` (not `std::unexpected`) with `length == 1`.
3. **Failure path sanity:** Separately call `disasmpp::Decode` with an empty `std::span` and confirm it returns `std::unexpected(DecodeError::BufferTooShort)` without crashing — a minimal check that the `code.empty()` guard in task 02's implementation actually triggers.

## Success criteria

- [ ] A build of the ad hoc harness against `disasm-pp` succeeds with zero link errors.
- [ ] Decoding `0x90` through `disasmpp::Decode(..., Mode::X86)` returns a value (not an error) with `length == 1`.
- [ ] Decoding an empty `std::span<const std::byte>` returns `std::unexpected(DecodeError::BufferTooShort)`.
- [ ] `git diff -- disasm/` remains empty after this task.
