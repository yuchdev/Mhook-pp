# Story 02.0 - Implement the C++20 wrapper surface

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 (needs the `disasm-pp` target already scaffolded and linking against `disasm`)

## Scope

This story designs and implements `disasmpp::Decode`, the wrapper's entire public surface: a `std::span<const std::byte>`-in, `std::expected<DecodedInstruction, DecodeError>`-out function in namespace `disasmpp`, declared in `disasm-pp/include/disasm-pp/disasm.hpp` and implemented in `disasm-pp/src/disasm.cpp` strictly as a translation layer over `disasm`'s existing C API (`X86_InitInstruction`, `X86_GetInstruction`, `X86_CloseInstruction`, the `VALID_INSTRUCTION`/`NEXT_INSTRUCTION` macros, and the `_INSTRUCTION` struct, all from `disasm/include/disasm/disasm_x86.h`). No decode logic is written here — every byte of actual disassembly happens inside `disasm`'s unmodified functions; this story only translates calling convention (zero-init a local `_INSTRUCTION`, call the C functions, read back fields) and error signaling (C sentinel/bool returns become `std::expected`).

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Design C++20 decode result and error types](01-design-cxx20-decode-result-and-error-types.md) | ⬜ Not started | 02 |
| 02 | [Implement wrapper over disasm C ABI](02-implement-wrapper-over-disasm-c-abi.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- `disasmpp::Decode`'s caller never touches `disasm`'s raw `_INSTRUCTION` struct, the `VALID_INSTRUCTION`/`NEXT_INSTRUCTION` macros, or any other `disasm.h`/`disasm_x86.h` type directly — the whole point of this story is that those live only inside `disasm-pp/src/disasm.cpp`'s implementation, never in the public header.
- The `X86_InitInstruction`/`X86_CloseInstruction` pairing is the one place in this wrapper where RAII adds genuine value — a small local scope-exit guard ensures `X86_CloseInstruction` runs on every return path from `disasmpp::Decode`, including early-return error paths — and this is called out explicitly as a narrow exception, not a general "wrap everything in RAII" policy applied to `disasm`.
- `disasmpp::Decode` is `noexcept` and `[[nodiscard]]` — a decode failure is communicated through `std::unexpected(DecodeError::...)`, never a thrown exception, matching the allocation-free, hot-path nature of instruction decoding that milestone 0005's `DisassembleAndSkip` will call in a loop.
- No decode logic is reimplemented: if a `DecodedInstruction` field cannot be derived from a field `disasm`'s `_INSTRUCTION` struct already exposes, that is a signal to add the missing data by reading more of `_INSTRUCTION`'s existing fields, never by computing it independently in `disasm-pp`.

## Files or directories created or modified by this story

- `disasm-pp/include/disasm-pp/disasm.hpp` (new — `Mode`, `DecodeError`, `DecodedInstruction`, `disasmpp::Decode`)
- `disasm-pp/src/disasm.cpp` (new — `disasmpp::Decode`'s implementation over `disasm`'s C ABI, plus the local RAII close-guard)
- `disasm-pp/CMakeLists.txt` (modified — `file(GLOB ...)` now matches real, non-placeholder sources)
