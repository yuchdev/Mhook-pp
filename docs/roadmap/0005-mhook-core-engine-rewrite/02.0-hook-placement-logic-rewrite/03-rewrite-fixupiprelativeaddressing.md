# 03 - Rewrite FixupIPRelativeAddressing

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite `FixupIPRelativeAddressing` — per `ARCHITECTURE.md` §4 step 7, the function that rewrites each recorded RIP-relative displacement in the trampoline's copied code as `old_displacement − (trampoline − target)` — into C++20, operating on `std::span<std::byte>` over the trampoline's code buffer and the `PatchData`/`RipInfo` records produced by task 02's `DisassembleAndSkip`. On x86 this remains a no-op (per `ARCHITECTURE.md` §8: "RIP-relative handling is compiled only for x64").

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  namespace mhook::detail {

  #if defined(_M_X64)
  void FixupIPRelativeAddressing(std::span<std::byte> trampolineCode, std::ptrdiff_t trampolineToTargetOffset,
                                  const PatchData& patchData) noexcept {
      for (std::size_t i = 0; i < patchData.ripCount; ++i) {
          const auto& rip = patchData.rips[i];
          const std::int32_t newDisplacement =
              rip.originalDisplacement - static_cast<std::int32_t>(trampolineToTargetOffset);
          // Write newDisplacement into trampolineCode at rip.offsetInCopy, 4 bytes, little-endian.
          std::memcpy(trampolineCode.data() + rip.offsetInCopy, &newDisplacement, sizeof(newDisplacement));
      }
  }
  #else
  void FixupIPRelativeAddressing(std::span<std::byte>, std::ptrdiff_t, const PatchData&) noexcept {
      // No-op on x86 — there is no RIP-relative addressing to fix up.
  }
  #endif

  }  // namespace mhook::detail
  ```
- **Modify** the call site in `Mhook_SetHook` (`ARCHITECTURE.md` §4 step 7, "Build the trampoline") to pass the new `std::span`/`PatchData` types.

## Functions and Classes

- `mhook::detail::FixupIPRelativeAddressing(std::span<std::byte> trampolineCode, std::ptrdiff_t trampolineToTargetOffset, const PatchData& patchData)` — rewritten, same displacement formula (`old_displacement − (trampoline − target)`), same x64-only compilation, x86 no-op preserved.

## Constraints

- The displacement formula and byte-write (4-byte little-endian disp32 at the recorded offset) must be bit-identical to the pre-rewrite implementation for the same inputs.
- x86 builds must still compile this function as a no-op, matching `ARCHITECTURE.md` §8's platform note, not simply omit it (omitting it would require conditional call sites, which is a larger and unnecessary change).
- `codeUntouched` (the pristine copy used by `Mhook_Unhook`) must still be taken *before* this fixup runs, per `ARCHITECTURE.md` §3's note that the untouched copy predates RIP fix-ups — this task must not reorder that relative to `Mhook_SetHook`'s step 7 "Build the trampoline" sequence.
- `/W4 /WX` clean.

## Success criteria

- [ ] `FixupIPRelativeAddressing` produces the identical rewritten displacement bytes as the pre-rewrite implementation for every RIP-relative case in milestone 0004's decode battery that `mhook` can encounter, verified by the unit tests landed in task 04.
- [ ] The x86 build path compiles this function as a verified no-op (no trampoline byte is modified when called on an x86 build/code path).
- [ ] `codeUntouched` is confirmed (by test) to still hold the pre-fixup bytes after this function runs.
