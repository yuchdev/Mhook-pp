# 02 - Implement the g_pHooks scan and rejection

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement task 01's designed scan and rejection inside `Mhook_SetHook`,
exactly at the documented insertion point (immediately after `SkipJumps`,
before any disassembly, hotpatch detection, or patching).

## Files

- **Modify** `mhook/src/mhook.cpp`: insert the scan from task 01's design
  into `Mhook_SetHook`'s existing body, immediately after the existing
  `SkipJumps` call resolves `pSystemFunction`:
  ```cpp
  BOOL Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction) {
      // ... existing parameter validation, api instance, etc., unchanged ...
      PBYTE pSystemFunction = SkipJumps(api, (PBYTE)*ppSystemFunction);

      EnterCriticalSection(&g_cs);
      for (MHOOKS_TRAMPOLINE* p = g_pHooks; p; p = p->pNextTrampoline) {
          if (p->pSystemFunction == pSystemFunction) {
              ODPRINTF((L"mhooks: Mhook_SetHook: target %p already hooked - rejecting", pSystemFunction));
              LeaveCriticalSection(&g_cs);
              return FALSE;
          }
      }
      LeaveCriticalSection(&g_cs);

      // ... existing DisassembleAndSkip / hotpatch fast-path (story 01.0) /
      //     trampoline allocation / thread suspension / patch / resume
      //     sequence, completely unchanged below this point ...
  }
  ```

## Functions and Classes

- `Mhook_SetHook` - gains the scan described above; no other change to its
  existing logic, parameter validation, or return paths.

## Constraints

- The scan's critical section is entered and left once, around the list
  walk only - it is not held across any of `Mhook_SetHook`'s later,
  existing `EnterCriticalSection`/`LeaveCriticalSection` pairs (if any
  exist further down in the existing implementation; this task does not
  merge or restructure those).
- A rejected call makes no further Win32 call (no `VirtualQuery`, no
  `VirtualProtect`, no thread suspension) beyond what the scan itself
  needed - confirmed by inspection and by the test in task 03.
- If story 01.0 (hot-patch fast path) and this story land in either order,
  the scan must run before *both* the hotpatch detection and the existing
  `DisassembleAndSkip` path - whichever story lands second rebases its
  insertion point to preserve "scan first, then either patch path."
- `/W4 /WX` clean.

## Tests

Covered by this story's final task (03 - Tests).

## Success criteria

- [ ] A second `Mhook_SetHook` call on an already-hooked target returns
      `FALSE` and makes no Win32 call beyond the scan itself.
- [ ] The first, already-active hook's trampoline is byte-for-byte
      unchanged after the second call's rejection (verified by re-reading
      its `MHOOKS_TRAMPOLINE` fields, or equivalently by observing its
      hooked behavior is still correct, in the test in task 03).
- [ ] A `Mhook_SetHook` call on a target resolving (after `SkipJumps`) to
      the same real function body as an already-hooked target, but via a
      different `ppSystemFunction` call-site pointer, is also rejected.
- [ ] `mhook` target builds clean under `/W4 /WX`.
