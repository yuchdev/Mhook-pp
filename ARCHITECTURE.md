# MhookPlus Architecture

This document describes how the library works internally. For usage see [README.md](README.md).

## 1. Components

```
┌────────────────────────┐        ┌───────────────────────────┐
│  Your code / test app  │ calls  │  mhook/mhook.h            │
│  (hook functions)      ├───────►│  Mhook_SetHook / Unhook   │
└────────────────────────┘        └─────────────┬─────────────┘
                                                │ implemented by
                                  ┌─────────────▼─────────────┐
                                  │  mhook/src/mhook.cpp      │
                                  │  trampolines, patching,   │
                                  │  thread suspension        │
                                  └─────────────┬─────────────┘
                                                │ instruction lengths,
                                                │ RIP-relative detection
                                  ┌─────────────▼─────────────┐
                                  │  disasm (C)               │
                                  │  Matt Conover's x86/x64   │
                                  │  disassembler             │
                                  └───────────────────────────┘
```

- **`mhook/include/mhook/mhook.h`** declares the public API (`Mhook_SetHook`, `Mhook_Unhook`) and defines `_M_IX86_X64` for either supported architecture.
- **`mhook/src/mhook.cpp`** (~900 lines) holds the whole engine. Internal functions and types shared with the unit tests are declared in the private header `mhook/src/mhook_internal.h` (`namespace mhook::detail`); see §6.
- **`mhook/include/mhook/win32_api.h`** and **`mhook/src/win32_api.cpp`** define `mhook::IWin32Api`, the seam over the thread-suspension and memory-protection Win32 calls, and its default implementation `mhook::defaultWin32Api()` (see §6).
- **`disasm-pp/`** (milestone 0004) is a C++20 wrapper over `disasm`: `disasmpp::Decode` takes a `std::span<const std::byte>` and returns `disasmpp::Expected<DecodedInstruction, DecodeError>`. It copies at most 15 input bytes into a zero-padded buffer, so `disasm` never reads past the caller's span and never reaches its prefix-run assert. `mhook.cpp` does not use it yet; milestone 0005's rewrite will.
- **`disasm/`** is vendored third-party code, unmodified except for two milestone-0004 fixes in `disasm_x86.c` that remove always-on asserts reachable from valid instructions: operands longer than 16 bytes skip the data-reference analysis, and an indirect call through a scale-1 index-only SIB no longer asserts. `mhook.cpp` uses only `InitDisassembler`, `GetInstruction` and `CloseDisassembler`, reading `Length`, `Type`, `OperandCount`, `Operands[]` and `X86.*` fields from the returned `INSTRUCTION`. Most of its size is the opcode tables in `disasm_x86_tables.h`.
- **`mhook-test-app/`** is a demo: it hooks five functions in sequence, calls them, and unhooks. It has no assertions, so you check the console output by eye.
- **`mhook/tests/`** holds `mhook_tests`, the GoogleTest/ctest unit-test binary (built with `-DMHOOK_BUILD_TESTS=ON`; see `docs/dev/testing.md`).

## 2. Core idea: inline hook with a trampoline

Before hooking, the target function looks like this (x64 example):

```
Target:      [instr A][instr B][instr C] ...rest of function...
              └── ≥5 bytes, whole instructions ──┘
```

After hooking:

```
Target:      [jmp Hook ][nop-less remainder of C] ...rest of function...
                 │
                 ▼
Hook:        your code ── calls ──► Trampoline:  [instr A][instr B][instr C][jmp Target+len]
                                         ▲                                        │
                                         └── pointer you passed in now points here ┘
                                                                  jumps back into the untouched rest
```

- The **hook** is any function with the target's signature.
- The **trampoline** holds a copy of the instructions that were overwritten, plus a jump to the first untouched byte of the original function. Calling it behaves as calling the unhooked function.
- The caller's function pointer (`TrueXxx`) is rewritten to point to the trampoline. This is why `Mhook_SetHook` takes a pointer to a pointer.

## 3. Data structures

All state is in `mhook.cpp`.

### `MHOOKS_TRAMPOLINE`

One per hooked function. Size is a fixed multiple of three 32-byte code buffers plus pointers.

| Field | Purpose |
|---|---|
| `pSystemFunction` | Address of the real (jump-skipped) target. Non-NULL means the hook was installed. |
| `cbOverwrittenCode` | Number of bytes replaced at the target (≥ 5). |
| `pHookFunction` | The user's hook, after `SkipJumps`. |
| `codeJumpToHookFunction[32]` | "Reverse trampoline": a long jump to the hook, used when the hook is more than 2 GB from the target. |
| `codeTrampoline[32]` | Copied original instructions plus the jump back. This address is what callers get as the "original" function. |
| `codeUntouched[32]` | Pristine copy of the original bytes, used by `Mhook_Unhook` to restore. This copy is taken before RIP fix-ups. |
| `pPrevTrampoline`, `pNextTrampoline` | Links of a doubly linked list. The same fields serve the free list or the in-use list, never both. |

`MHOOKS_MAX_CODE_BYTES` is 32.

### `MHOOKS_PATCHDATA` / `MHOOKS_RIPINFO`

Scratch data produced by `DisassembleAndSkip` for one hook operation:

- `rips[]` (up to `MHOOKS_MAX_RIPS` = 4): for each RIP-relative instruction, the byte offset of its disp32 inside the copied code and the original displacement.
- `nLimitUp` / `nLimitDown`: the largest positive and most negative target displacement (relative to function start) among those instructions. They narrow the window in which the trampoline may be allocated.

### Globals

| Global | Role |
|---|---|
| `g_cs`, `g_bVarsInitialized` | Critical section, lazily initialised in `EnterCritSec`. Every public call holds it, so `SetHook`/`Unhook` are serialised against each other. |
| `g_pHooks` | List of trampolines currently in use. |
| `g_pFreeList` | Pre-carved trampolines available for new hooks. |
| `g_nHooksInUse` | Counter, decremented in `TrampolineFree`. |
| `g_hThreadHandles`, `g_nThreadHandles` | Handles of the threads suspended for the current operation. |

## 4. `Mhook_SetHook` step by step

1. **Lock** the global critical section.
2. **`SkipJumps`** on both target and hook. It follows, recursively:
   - x86 `mov edi,edi` hot-patch pad and the collapsed `push ebp; mov ebp,esp; pop ebp` frame
   - `FF 25` indirect jumps (absolute pointer on x86, RIP-relative on x64, also with a REX prefix)
   - `E9 rel32` and `EB rel8`

   This reaches the real code behind import thunks and compatibility shims, and it avoids hooking a stub that other code might bypass.
3. **`DisassembleAndSkip(target, 5, &patchdata)`** decodes instructions until at least `MHOOK_JMPSIZE` (5) bytes are covered. It stops early on `RET`, `BRANCH`, `BRANCHCC`, `CALL` and `CALLCC`. Such instructions cannot be relocated safely (their targets would change), so the result may be shorter than 5, and then the hook fails. On x64 it also:
   - recognises `mov`/`lea` with a 64-bit operand and a `[rip+disp32]` source or destination, and records them (supported case);
   - aborts on any other RIP-relative operand (unsupported case);
   - stops if more than 4 RIP-relative instructions are found.
4. **`SuspendOtherThreads`** (see §6).
5. **`TrampolineAlloc`** gets a trampoline in range (see §5).
6. **Make memory writable.** `VirtualProtect(PAGE_EXECUTE_READWRITE)` on the target bytes and on the trampoline.
7. **Build the trampoline.** Copy the original bytes into both `codeUntouched` and `codeTrampoline`, then `EmitJump` back to `target + length`, then `FixupIPRelativeAddressing`, which rewrites each recorded disp32 in the copy as `old_displacement − (trampoline − target)`.
8. **Patch the target.**
   - If hook and target are within `0x7fff0000` bytes, the target gets a direct 5-byte `jmp rel32` to the hook.
   - Otherwise `codeJumpToHookFunction` gets the long jump to the hook, and the target gets a 5-byte `jmp rel32` to that stub. The trampoline is always within ±2 GB of the target, so the short jump works, and the stub performs the 14-byte x64 absolute jump.
9. **Finish.** Record `pSystemFunction`, `pHookFunction` and `cbOverwrittenCode`, call `FlushInstructionCache`, and restore the original page protections.
10. **Publish.** If `pSystemFunction` was set, `*ppSystemFunction = &trampoline->codeTrampoline`. Otherwise the trampoline goes back via `TrampolineFree(…, TRUE)`.
11. **Resume** the other threads and unlock.

### `EmitJump`

Writes the shortest jump that reaches the destination:
- Distance ≤ `0x7fff0000`: `E9 rel32` (5 bytes).
- Otherwise `FF 25 <disp32> <abs ptr>`. On x86 the disp32 is the absolute address of the pointer slot; on x64 it is 0, so the pointer sits directly after the instruction. That makes 6 + 4 bytes on x86 and 6 + 8 = 14 bytes on x64.

## 5. Trampoline memory management

Allocating a tiny `VirtualAlloc` region per hook is wasteful, and on x64 the trampoline must also be reachable by a 32-bit displacement. The library therefore pools trampolines.

- **`TrampolineAlloc`** computes `[pLower, pUpper]` around the target. The base window is about ±2 GB (`0x7fff0000` below, `0x7ff80000` above). It is shifted by `nLimitUp`/`nLimitDown` so RIP-relative operands in the copied code still reach their data. It first asks `FindTrampolineInRange` to scan the free list. If nothing fits, `BlockAlloc` is called to create more, then it scans again. On success the trampoline is prepended to `g_pHooks`.
- **`BlockAlloc`** reserves and commits one block (`max(allocation granularity, 4096)`) as `PAGE_EXECUTE_READWRITE`. It starts at the target address rounded down to the block size and probes outward in a spiral: −1, +1, −2, +2, … blocks, using `VirtualQuery` to skip regions that are not free. The block is carved into `MHOOKS_TRAMPOLINE` entries chained into a free list.
- **`TrampolineGet`** finds an in-use entry by its `codeTrampoline` address, which is the value the caller holds.
- **`TrampolineFree`** unlinks from `g_pHooks`. Only a trampoline that was *never used* (failed hook) goes back on the free list. A used trampoline is deliberately leaked: a thread might have a return address inside it, and recycling or freeing it could crash that thread. After an unhook the memory stays allocated but is not reused.

## 6. Thread safety

Overwriting code that another thread is executing can crash the process, so every patch is done with the rest of the process frozen.

- **`SuspendOtherThreads(pbCode, cb)`** raises the current thread to `THREAD_PRIORITY_TIME_CRITICAL`, snapshots the process's threads with Toolhelp, and calls `SuspendOneThread` for each thread except the caller.
- **`SuspendOneThread`** opens the thread, suspends it and reads its instruction pointer (`Eip`/`Rip`). If the IP lies inside the bytes about to be patched, it resumes the thread, sleeps 100 ms and suspends it again, up to 3 times. After that the thread is given up on: it is resumed and left out.
- **Failures are tolerated.** A thread that cannot be suspended is ignored (the `bFailed` path is commented out), and the return value of `SuspendOtherThreads` is not checked by its callers. The comments explain the bet: such failures are rare, and so is a thread being in the wrong place.
- **`ResumeOtherThreads`** resumes and closes every handle that was kept, then empties the list. Since milestone 0005 the list is a `std::vector` owned by the calling `Mhook_*` function rather than a global array.

The critical section serialises concurrent `Mhook_*` calls. It does not stop other code from calling a function while it is being hooked — that is what thread suspension is for.

### The `IWin32Api` seam

The suspension and memory-protection calls go through `mhook::IWin32Api` (`mhook/include/mhook/win32_api.h`): `CreateToolhelp32Snapshot`, `Thread32First`/`Thread32Next`, `OpenThread`, `SuspendThread`/`ResumeThread`, `GetThreadContext`, `Sleep` (added in milestone 0005), `VirtualProtect`, `VirtualQuery`, `VirtualAlloc` and `VirtualFree` (the last has no call site, since trampoline blocks are never freed). `Mhook_SetHook` and `Mhook_Unhook` take `mhook::defaultWin32Api()` once and pass it down to `SuspendOtherThreads`, `SuspendOneThread`, `ResumeOtherThreads`, `TrampolineAlloc` and `BlockAlloc`. The default implementation forwards every call unchanged. It resolves the three Toolhelp functions with `GetProcAddress` against kernel32, as the file-level globals did before, but on the first `Mhook_*` call rather than at static initialisation. Every other Win32 call (`CloseHandle`, thread priority, `FlushInstructionCache`, …) is still direct.

Unit tests substitute `FakeWin32Api` (`mhook/tests/`) to drive the retry logic above without real threads. They call `mhook::detail::suspendOtherThreads` / `resumeOtherThreads` directly through `mhook/src/mhook_internal.h`.

## 7. `Mhook_Unhook`

1. Lock, then find the trampoline from the pointer the caller holds (`TrampolineGet`). If it is not found, the call returns `FALSE` with no change.
2. Suspend other threads, using the target address and `cbOverwrittenCode` as the protected range.
3. Make the target writable and copy `codeUntouched` back over the patched bytes.
4. Flush the instruction cache, restore protection, set `*ppHookedFunction = pSystemFunction` (the caller's pointer is the original function again).
5. `TrampolineFree(…, FALSE)`: unlink only, memory not recycled (see §5).
6. Resume threads, unlock.

## 8. Platform notes

- The code supports `_M_IX86` and `_M_X64` only. `SkipJumps`, `EmitJump` and the trampoline sizing refuse to compile elsewhere (`#error unsupported platform`).
- RIP-relative handling is compiled only for x64. On x86 `FixupIPRelativeAddressing` is a no-op because x86 has no RIP addressing.
- Debug builds define `ODPRINTF`, which formats with `vsnprintf`-style helpers and sends output to `OutputDebugString`. Release builds compile it away.
- `mhook.cpp` uses `assert`, `max`, `malloc`/`free` and Toolhelp types, so it needs the Windows SDK headers and `<tlhelp32.h>` available through its includes.

## 9. Known limitations and caveats

- **Prologue shape.** The first branch/call/return before byte 5 blocks hooking. Only `mov`/`lea` with `[rip+disp32]` are relocated on x64.
- **Copy buffer size.** `codeTrampoline` is 32 bytes. The copied bytes plus a 14-byte jump must fit, which is true for typical prologues but is not checked at runtime.
- **Leaked trampolines.** Unhooked trampolines are never reused or freed (by design, see §5).
- **Free-list handling in `TrampolineAlloc`.** `g_pFreeList` is overwritten by the result of `BlockAlloc`. If the call fails it becomes NULL, which drops entries that were on the old list.
- **Suspension is best effort.** Threads that cannot be suspended are ignored, and threads created after the snapshot are not suspended.
- **No duplicate detection.** Hooking an already-hooked function is not specifically handled.
- **Same-process only.** No injection facilities are provided.
