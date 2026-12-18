# 02 - Write the disasm-pp architecture doc

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write `docs/architecture/disasm-pp.md` describing `disasm-pp`'s wrapper design: what it translates (calling convention and error signaling over `disasm`'s existing, already-`extern "C"`-safe C API — never decode logic itself), why `disasm` itself was deliberately left untouched (the "wrap, don't rewrite" decision from milestone 0004 — a stateless, table-driven decoder with no resource lifetimes to manage and no behavioral benefit from C++20 idioms), the one place RAII is introduced (the `X86_InitInstruction`/`X86_CloseInstruction` init/close guard inside `disasmpp::Decode`'s implementation), and the `std::expected`-based error model (`DecodeError`, `std::unexpected`, no thrown exceptions).

## Files

- **Create** `docs/architecture/disasm-pp.md`: illustrative section outline (spec sketch, not final prose):

  ```markdown
  # disasm-pp Architecture

  ## Purpose
  <a thin C++20 wrapper over disasm's existing C API, giving mhook a
  std::span/std::expected-based decode surface without touching or
  duplicating disasm's own decode logic>

  ## Source layout
  <disasm-pp/src/disasm.cpp, disasm-pp/include/disasm-pp/disasm.hpp,
  post-milestone-0004 layout; a brand-new C++20 target, independent of
  whatever standard disasm itself builds under>

  ## Why disasm itself was left untouched
  <disasm is a stateless, table-driven decoder with no resource lifetimes
  to manage; disasm_x86.c and disasm_x86_tables.h together have no
  ownership/lifetime problem for C++20 idioms to solve, and a rewrite would
  risk silently corrupting rare-opcode decoding for zero behavioral gain —
  link to docs/architecture/disasm.md for disasm's own (unchanged) design>

  ## Public API
  <namespace disasmpp; Mode, DecodeError, DecodedInstruction;
  [[nodiscard]] std::expected<DecodedInstruction, DecodeError>
  Decode(std::span<const std::byte>, Mode) noexcept — the sole entry point;
  callers never touch disasm's raw _INSTRUCTION struct or macros>

  ## The std::expected-based error model
  <DecodeError's closed set (BufferTooShort, InvalidInstruction,
  UnsupportedMode); why Decode never throws; how a C sentinel/bool return
  from disasm's API translates into std::unexpected>

  ## The one RAII exception: the init/close guard
  <InstructionCloseGuard, pairing X86_InitInstruction with
  X86_CloseInstruction on every return path including early-return error
  paths; explicitly scoped as the one place RAII adds genuine value in this
  wrapper, not a general policy applied to disasm>

  ## Relationship to mhook
  <mhook's DisassembleAndSkip (milestone 0005) calls disasmpp::Decode
  instead of disasm's C ABI directly; mhook/CMakeLists.txt links disasm-pp,
  which transitively provides disasm's symbols>

  ## Testing
  <disasm_pp_tests (milestone 0004 story 03.0): the hand-verified decode
  battery that is the ONLY place decode correctness is regression-tested
  anywhere in this roadmap, since disasm itself has no dedicated test
  target>
  ```

## Functions and Classes

N/A - this task is documentation authorship; it introduces no new C++ function, class, or type. It documents `disasmpp::Decode` and its supporting types from milestone 0004.

## Constraints

- Must reflect the actual implemented source under `disasm-pp/src/`/`disasm-pp/include/disasm-pp/` as it exists at the time this task is executed (post-milestone-0004), not a projection from this roadmap's specs — read the real files before writing.
- Must explicitly state why `disasm` itself was never rewritten, cross-referencing `docs/architecture/disasm.md` rather than re-explaining `disasm`'s own (unchanged) internals here.
- Must call out the `X86_InitInstruction`/`X86_CloseInstruction` RAII guard as a narrow, deliberate exception — not evidence that `disasm` needs RAII generally.
- Depth should match the other three architecture documents in this story, even though `disasm-pp` is the smallest of the four targets.

## Success criteria

- [ ] `docs/architecture/disasm-pp.md` exists and documents the actual post-milestone-0004 `disasm-pp/src/`/`disasm-pp/include/disasm-pp/` structure, verified by a side-by-side read of the doc against the real source tree.
- [ ] The document explicitly explains why `disasm` was left unmodified and cross-references `docs/architecture/disasm.md`.
- [ ] The document describes the `std::expected`-based error model and the one RAII init/close guard as distinct, clearly labeled sections.
- [ ] Every internal link in the document resolves (verified in task 05 via a link-check pass).
