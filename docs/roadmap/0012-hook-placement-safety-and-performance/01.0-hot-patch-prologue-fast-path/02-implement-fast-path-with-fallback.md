# 02 - Implement the fast path with the existing fallback preserved

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement `DetectHotpatchPrologue` and the fast patch path it enables,
wired into `Mhook_SetHook` at the insertion point task 01 documented, with
the existing `DisassembleAndSkip` path preserved byte-for-byte as the
fallback when the pattern is absent.

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  //=========================================================================
  // Internal function:
  //
  // Detects the Microsoft /hotpatch prologue convention: a 2-byte
  // "mov edi,edi" (0x8B 0xFF) at pSystemFunction, immediately preceded by
  // at least 5 bytes of single-byte NOP (0x90) padding. See task 01 of
  // story 01.0 in docs/roadmap/0012-hook-placement-safety-and-performance/
  // for the full pattern rationale.
  //=========================================================================
  static BOOL DetectHotpatchPrologue(mhook::IWin32Api& api, PBYTE pSystemFunction) {
      if (pSystemFunction[0] != 0x8B || pSystemFunction[1] != 0xFF) {
          return FALSE;
      }

      MEMORY_BASIC_INFORMATION mbi{};
      if (api.virtualQuery(pSystemFunction - 5, &mbi, sizeof(mbi)) < sizeof(mbi)) {
          return FALSE;  // can't confirm the preceding bytes are safely readable
      }
      if (mbi.State != MEM_COMMIT || mbi.AllocationBase != /* pSystemFunction's own AllocationBase, re-queried or passed in */) {
          return FALSE;
      }

      for (int i = 0; i < 5; i++) {
          if (pSystemFunction[-5 + i] != 0x90) {
              return FALSE;
          }
      }
      return TRUE;
  }

  //=========================================================================
  // Internal function:
  //
  // Installs a hook via the hotpatch fast path: relocates the 2-byte
  // "mov edi,edi" plus a jump back to pSystemFunction+2 into the
  // trampoline's codeTrampoline, writes a 5-byte long jump to the hook
  // function into the 5 bytes of NOP padding before pSystemFunction, and
  // overwrites pSystemFunction's 2-byte "mov edi,edi" with a 2-byte short
  // jump to that padding. No disassembly, no RIP-relative fixups (mov
  // edi,edi has no memory operand) - cbOverwrittenCode is fixed at 2.
  //=========================================================================
  static BOOL PatchViaHotpatchFastPath(MHOOKS_TRAMPOLINE* pTrampoline, PBYTE pSystemFunction, PVOID pHookFunction) {
      // codeUntouched / cbOverwrittenCode record exactly the 2 bytes at
      // pSystemFunction, same bookkeeping contract DisassembleAndSkip's
      // path already upholds for Mhook_Unhook.
      memcpy(pTrampoline->codeUntouched, pSystemFunction, 2);
      pTrampoline->cbOverwrittenCode = 2;

      // Trampoline body: the relocated "mov edi,edi" followed by a long
      // jump back to pSystemFunction + 2.
      memcpy(pTrampoline->codeTrampoline, pSystemFunction, 2);
      EmitJump(pTrampoline->codeTrampoline + 2, pSystemFunction + 2);

      // Jump-to-hook-function code, written into the padding this time
      // instead of into a separately-allocated trampoline slot's own
      // codeJumpToHookFunction - the padding itself becomes the long jump.
      EmitJump(pSystemFunction - 5, (PBYTE)pHookFunction);

      // Overwrite the 2-byte "mov edi,edi" with a 2-byte short jump
      // (0xEB 0xF9 = jmp short -7, landing at pSystemFunction - 5).
      pSystemFunction[0] = 0xEB;
      pSystemFunction[1] = (BYTE)(-7);

      return TRUE;
  }
  ```
  `Mhook_SetHook`'s existing body gains, immediately after the existing
  `SkipJumps` call and before the existing `DisassembleAndSkip` call:
  ```cpp
  if (DetectHotpatchPrologue(api, (PBYTE)pSystemFunction)) {
      // ... allocate pTrampoline as today, then:
      if (PatchViaHotpatchFastPath(pTrampoline, (PBYTE)pSystemFunction, pHookFunction)) {
          // ... existing suspend/patch-pointer-swap/resume sequence, unchanged
          return TRUE;
      }
      // fall through to the existing path only if the fast path itself
      // somehow fails after detection succeeded - documented as should-not-happen
  }
  // existing DisassembleAndSkip call, completely unchanged below this point
  ```

## Functions and Classes

- `DetectHotpatchPrologue` - implemented per task 01's pattern and
  bounds-check design.
- `PatchViaHotpatchFastPath` - implemented: fills in the trampoline's
  relocated-code and jump-back bytes, writes the long jump into the
  existing padding, overwrites the entry point with a 2-byte short jump.

## Constraints

- The existing `SkipJumps`/`DisassembleAndSkip`/full-patch path is modified
  only by having the new check inserted before it - no line inside
  `DisassembleAndSkip` or `FixupIPRelativeAddressing` changes.
- `PatchViaHotpatchFastPath` writes to `pSystemFunction - 5` (the padding)
  and `pSystemFunction` (the entry point) only - never beyond `[pSystemFunction - 5, pSystemFunction + 2)`.
- The existing `SuspendOtherThreads`/`ResumeOtherThreads` calls around the
  actual patch write are reused unchanged for the fast path too - thread
  safety during the write is identical regardless of which path installed
  the hook.
- `/W4 /WX` clean.

## Tests

Covered by this story's final task (03 - Tests).

## Success criteria

- [ ] A target matching the hotpatch pattern is hooked via
      `PatchViaHotpatchFastPath` and its `cbOverwrittenCode` is exactly 2 -
      never falling through to `DisassembleAndSkip`.
- [ ] A target not matching the pattern falls through to the existing
      `DisassembleAndSkip` path with zero behavioral difference from before
      this task (verified by the existing milestone 0005 integration test
      continuing to pass unmodified).
- [ ] `Mhook_Unhook` restores a fast-path-installed hook's original 2 bytes
      correctly, using the same `codeUntouched`/`cbOverwrittenCode` fields
      the full-disassembly path already relies on.
- [ ] `mhook` target builds clean under `/W4 /WX`.
