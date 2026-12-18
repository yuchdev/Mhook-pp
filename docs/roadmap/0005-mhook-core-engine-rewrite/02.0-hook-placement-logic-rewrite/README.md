# Story 02.0 - Hook placement logic rewrite

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 (needs the new byte-buffer/address types before the placement logic that reads/writes them can be rewritten) and [milestone 0004](/docs/roadmap/0004-disasm-pp-wrapper-library/plan.md) (needs `disasm-pp`, the new C++20 wrapper target, to call instead of the old C disasm functions)

## Scope

This story rewrites the three functions `ARCHITECTURE.md` §4 describes as `Mhook_SetHook`'s placement logic — `SkipJumps` (follows existing jump stubs: x86 hot-patch pads, `FF 25` indirect jumps, `E9 rel32`/`EB rel8`), `DisassembleAndSkip` (decodes instructions until `MHOOK_JMPSIZE` (5) bytes are covered, recognizing RIP-relative `mov`/`lea` on x64 and tracking up to `MHOOKS_MAX_RIPS` (4) such instructions), and `FixupIPRelativeAddressing` (rewrites each recorded RIP-relative displacement in the trampoline copy) — into C++20. `DisassembleAndSkip` now calls `disasmpp::Decode` from `disasm-pp` (milestone 0004's new C++20 wrapper target, declared in `disasm-pp/include/disasm-pp/disasm.hpp`) instead of the original's direct C `GetInstruction` call — never `disasm`'s C ABI directly. All three functions use `std::span<std::byte>` for the code buffers they operate on and `std::optional`/early-return patterns internally; the *public* `Mhook_SetHook`/`Mhook_Unhook` stay `BOOL`-returning, untouched until milestone 0006.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Rewrite SkipJumps in C++20](01-rewrite-skipjumps-cxx20.md) | ⬜ Not started | 02 |
| 02 | [Rewrite DisassembleAndSkip using the new disasm API](02-rewrite-disassembleandskip-using-new-disasm-api.md) | ⬜ Not started | 03 |
| 03 | [Rewrite FixupIPRelativeAddressing](03-rewrite-fixupiprelativeaddressing.md) | ⬜ Not started | 04 |
| 04 | [Tests](04-tests.md) | ⬜ Not started | - |

## Key constraints

- `DisassembleAndSkip` must still stop early on `RET`, `BRANCH`, `BRANCHCC`, `CALL`, `CALLCC` instruction categories exactly as today (`ARCHITECTURE.md` §4 step 3) — these cannot be relocated safely, and a hook attempt that can't cover 5 bytes without crossing one must still fail the same way it does today.
- The x64 RIP-relative recognition logic (supported case: `mov`/`lea` with `[rip+disp32]`; unsupported case: any other RIP-relative operand, which aborts; limit: more than `MHOOKS_MAX_RIPS` (4) such instructions also aborts) must be preserved exactly, now expressed through `disasmpp::DecodedInstruction` fields (notably `is_rip_relative`) instead of the old `INSTRUCTION` struct's fields.
- `SkipJumps`'s recursive jump-following (hot-patch pad, `FF 25`, `E9`/`EB`, including the REX-prefixed x64 `FF 25` RIP-relative form) must terminate on the same inputs it terminates on today and follow the same chain depth — this task does not change the jump-recognition rules, only the code's idiom.
- `FixupIPRelativeAddressing`'s displacement math (`old_displacement − (trampoline − target)`, per `ARCHITECTURE.md` §4 step 7) must produce bit-identical results to the pre-rewrite implementation.
- `/W4 /WX` and the C++20 standard (milestone 0002) apply throughout.

## Files or directories created or modified by this story

- `mhook/src/mhook.cpp` (modified: `SkipJumps`, `DisassembleAndSkip`, `FixupIPRelativeAddressing` rewritten)
- `mhook/tests/hook_placement_tests.cpp` (new)
