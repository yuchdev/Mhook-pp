# 02 - Rewrite DisassembleAndSkip using the new disasm API

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite `DisassembleAndSkip` — per `ARCHITECTURE.md` §4 step 3, the function that decodes instructions from the target until at least `MHOOK_JMPSIZE` (5) bytes are covered, stopping early on `RET`/`BRANCH`/`BRANCHCC`/`CALL`/`CALLCC`, and on x64 recognizing `mov`/`lea` with `[rip+disp32]` operands (recording up to `MHOOKS_MAX_RIPS` = 4 of them, aborting on any other RIP-relative operand or on exceeding the limit) — to call `disasmpp::Decode` from `disasm-pp` (milestone 0004's new C++20 wrapper target, declared in `disasm-pp/include/disasm-pp/disasm.hpp`) instead of the original's direct C `InitDisassembler`/`GetInstruction`/`CloseDisassembler` calls, and instead of calling `disasm`'s C ABI directly at all. This is the first real consumer of `disasm-pp` (milestone 0004's output).

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  namespace mhook::detail {

  struct RipInfo {
      std::size_t offsetInCopy;    // byte offset of the disp32 inside the copied code
      std::int32_t originalDisplacement;
  };

  struct PatchData {
      std::array<RipInfo, kMaxRips> rips{};
      std::size_t ripCount = 0;
      std::ptrdiff_t limitUp = 0;
      std::ptrdiff_t limitDown = 0;
  };

  [[nodiscard]] std::optional<std::size_t> DisassembleAndSkip(
      std::span<const std::byte> targetBytes, std::size_t minBytes, PatchData& outPatchData) noexcept {
      std::size_t covered = 0;
      while (covered < minBytes) {
          auto result = disasmpp::Decode(targetBytes.subspan(covered), /* appropriate disasmpp::Mode */);
          if (!result) {
              return std::nullopt;  // undecodable / unsupported — hook must fail, same as original
          }
          // ... stop early on RET/BRANCH/BRANCHCC/CALL/CALLCC (mirrors original's early-exit set);
          // on x64, recognize supported RIP-relative mov/lea and record into outPatchData.rips,
          // aborting (return std::nullopt) on an unsupported RIP-relative operand or on
          // outPatchData.ripCount exceeding kMaxRips.
          covered += result->length;
      }
      return covered;
  }

  }  // namespace mhook::detail
  ```
- **Modify** the call site in `Mhook_SetHook` (per `ARCHITECTURE.md` §4 step 3) to use the new `DisassembleAndSkip` signature and `PatchData` type in place of `MHOOKS_PATCHDATA`/`MHOOKS_RIPINFO`.

## Functions and Classes

- `mhook::detail::RipInfo` — rewritten `MHOOKS_RIPINFO`: byte offset of a recorded RIP-relative instruction's disp32 within the copied code, plus its original displacement.
- `mhook::detail::PatchData` — rewritten `MHOOKS_PATCHDATA`: fixed-capacity (`kMaxRips` = 4) array of `RipInfo`, a count, and `limitUp`/`limitDown` (rewritten `nLimitUp`/`nLimitDown`) narrowing the trampoline allocation window for story 03.0's `TrampolineAlloc`.
- `mhook::detail::DisassembleAndSkip(std::span<const std::byte> targetBytes, std::size_t minBytes, PatchData& outPatchData) -> std::optional<std::size_t>` — returns the number of bytes covered on success, `std::nullopt` on any failure case the original would have failed on (undecodable instruction, early-exit category hit before covering `minBytes`, unsupported RIP-relative operand, RIP count exceeding `kMaxRips`).

## Constraints

- Every call to the disassembler goes through `disasmpp::Decode` (`disasm-pp`, milestone 0004's C++20 wrapper target) — no direct call to `InitDisassembler`/`GetInstruction`/`CloseDisassembler`, and no direct call to any `disasm` C function at all, remains in this function.
- The early-exit instruction-category set (`RET`, `BRANCH`, `BRANCHCC`, `CALL`, `CALLCC`) must map correctly from whatever category field `disasmpp::DecodedInstruction` exposes — confirm the mapping is complete and exhaustive during implementation, since a missed category here would silently relocate an instruction that cannot be safely relocated.
- `limitUp`/`limitDown` tracking (narrows story 03.0's `TrampolineAlloc` window) must produce the same numeric bounds as the original's `nLimitUp`/`nLimitDown` for the same input.
- `/W4 /WX` clean.

## Success criteria

- [ ] `DisassembleAndSkip` contains no direct call to the old C disasm functions — all decoding goes through `disasmpp::Decode`.
- [ ] For every instruction-byte sequence in milestone 0004's decode battery that is reachable from `mhook`'s use case, `DisassembleAndSkip`'s stop/continue decision and `PatchData` output match the pre-rewrite implementation's, verified by the unit tests landed in task 04.
- [ ] `mhook` target builds clean under `/W4 /WX` and links against `disasm-pp` (milestone 0004's C++20 wrapper target).
