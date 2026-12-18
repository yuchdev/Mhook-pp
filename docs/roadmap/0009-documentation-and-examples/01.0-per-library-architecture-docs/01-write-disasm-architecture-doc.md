# 01 - Write the disasm architecture doc

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write `docs/architecture/disasm.md` describing `disasm` as it actually is at this point in the roadmap: an unmodified, relocated-only vendored library. Per milestone 0004's "wrap, don't rewrite" architectural decision, `disasm` is never rewritten — only moved, by milestone 0001, to its current `disasm/src/` + `disasm/include/disasm/` layout. This document covers `disasm`'s role as the x86/x64 instruction-length and RIP-relative-operand decoder consumed (indirectly, via `disasm-pp`) by `mhook`, its C source layout, its public `disasm.h` C ABI, a brief pointer to the original upstream disassembler's design (Matt Conover, 2003) for readers who want the decode internals, and an explicit note that `disasm_x86_tables.h`'s opcode/operand table data is vendored and intentionally never touched. Readers wanting the C++20 story cross-reference `docs/architecture/disasm-pp.md` (task 02), since every C++20 idiom around disassembly lives there, not in `disasm` itself.

## Files

- **Create** `docs/architecture/disasm.md`: illustrative section outline (spec sketch, not final prose):

  ```markdown
  # disasm Architecture

  ## Purpose
  <what disasm decodes and why mhook needs it (indirectly, via disasm-pp) —
  instruction-length determination for trampoline carving, RIP-relative
  operand detection>

  ## Source layout
  <disasm/src/*.c, disasm/include/disasm/*.h — the milestone-0001 relocated
  layout; file extensions stay .c/.h permanently, since disasm is never
  converted to C++>

  ## Public API
  <disasm.h / disasm_x86.h's C ABI: X86_InitInstruction, X86_GetInstruction,
  X86_CloseInstruction, X86_TranslateInstruction, X86_FindFunctionByPrologue,
  the _INSTRUCTION struct, VALID_INSTRUCTION/NEXT_INSTRUCTION macros — already
  extern "C"-safe, unchanged since before this roadmap began>

  ## Why disasm is never rewritten
  <the "wrap, don't rewrite" decision from milestone 0004: a stateless,
  table-driven decoder with no resource lifetimes to manage and no
  behavioral benefit from C++20 idioms; link to
  docs/architecture/disasm-pp.md for where the C++20 story actually lives>

  ## Upstream design (brief)
  <a short pointer to Matt Conover's original x86/x64 disassembler design —
  table-driven opcode dispatch via disasm_x86_tables.h — for readers who
  want the decode internals; this is not a full internals walkthrough,
  since disasm's own logic is unchanged and already described by its
  original author's documentation/comments>

  ## Vendored data: disasm_x86_tables.h
  <explicit callout: table contents are Matt Conover's 2003 data, left
  byte-for-byte unchanged by every milestone in this roadmap, per
  CLAUDE.md>

  ## Testing
  <disasm has no dedicated test target of its own; it is exercised only
  transitively, through disasm-pp's decode-battery tests
  (disasm_pp_tests, milestone 0004) — link to
  docs/architecture/disasm-pp.md's Testing section>
  ```

## Functions and Classes

N/A - this task is documentation authorship; it introduces no new C++ function, class, or type. It documents `disasm`'s existing, unmodified C API.

## Constraints

- Must reflect the actual, unmodified-beyond-milestone-0001 source under `disasm/src/`/`disasm/include/disasm/` as it exists at the time this task is executed — read the real files before writing. The document must not describe any rewritten internals, C++20 types, or `.cpp`/`.hpp` files inside `disasm/`, since none exist.
- Must explicitly state that `disasm_x86_tables.h` is vendored and unchanged, per `CLAUDE.md`'s guidance to treat the disassembler as vendored, and that this applies to the entire library, not just the tables file.
- Must cross-reference `docs/architecture/disasm-pp.md` for the C++20 wrapper story — this document is not where a reader learns about `std::span`/`std::expected`-based disassembly, since none of that lives inside `disasm`.
- Depth should match or exceed the disasm-relevant portion of the current root `ARCHITECTURE.md`, even though the content itself emphasizes "unchanged" rather than "rewritten."

## Success criteria

- [ ] `docs/architecture/disasm.md` exists and documents the actual, unmodified `disasm/src/`/`disasm/include/disasm/` structure, verified by a side-by-side read of the doc against the real source tree.
- [ ] The document explicitly states that `disasm_x86_tables.h` (and the library as a whole) is vendored, unchanged data/code.
- [ ] The document contains no claim of a C++20 rewrite, `.cpp`/`.hpp` file, or namespace inside `disasm/` — and cross-references `docs/architecture/disasm-pp.md` for readers wanting the C++ story.
- [ ] Every internal link in the document resolves (verified in task 05 via a link-check pass).
