# Mhook++ Architecture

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
                                                │ disasmpp::Decode:
                                                │ instruction lengths,
                                                │ RIP-relative detection
                                  ┌─────────────▼─────────────┐
                                  │  disasm-pp (C++20)        │
                                  │  bounded Decode wrapper   │
                                  └─────────────┬─────────────┘
                                                │ wraps
                                  ┌─────────────▼─────────────┐
                                  │  disasm (C)               │
                                  │  Matt Conover's x86/x64   │
                                  │  disassembler             │
                                  └───────────────────────────┘
```

- **`mhook/include/mhook/mhook.h`** declares the public API (`Mhook_SetHook`, `Mhook_Unhook`) with C linkage (`extern "C"` under `__cplusplus`, since milestone 0006), so C and C++ callers link against the same unmangled symbols. It has `#pragma once` and defines no macros of its own. Both functions return `FALSE` on null arguments, before taking `hookLock()` (see §4 and §7).
- **`mhook/include/mhook/mhook.hpp`** (milestone 0006) is an optional header-only C++20 wrapper over those two functions; its bodies call nothing else. `mhook::SetHook(PVOID *slot, PVOID hook)` is `[[nodiscard]]` and returns `mhook::Expected<mhook::Hook, mhook::HookError>`, where `Expected`/`Unexpected` are aliases of the `disasmpp` types from `<disasm-pp/expected.hpp>` (so a later move to `std::expected` changes only the aliases) and `HookError` is `enum class { SetHookFailed }`. `mhook::Hook` is a move-only RAII object that stores both the caller's `PVOID*` slot and the trampoline `Mhook_SetHook` wrote into it. Unhooking (destructor, move-assignment, or the checked `[[nodiscard]] bool Reset() noexcept`) calls `Mhook_Unhook` on a local copy of the stored trampoline, so it always removes exactly this `Hook`'s hook whatever the slot holds by then, and writes the restored original into the slot only if the slot still holds that trampoline. `OriginalFunction()` returns the stored trampoline and never reads the slot. An overwritten slot is therefore harmless, but the slot must still outlive the `Hook` because of that read and write-back; since unhooked trampolines are never freed or reused, a slot left unrestored still points at callable code. `Reset()` returns true when the hook was removed or the `Hook` was empty; on failure it keeps ownership so the caller can retry, while the destructor and move-assignment ignore the result. A default-constructed, moved-from or successfully reset `Hook` owns nothing. Thread safety is that of the C functions (serialised by `hookLock()`).
- **`mhook/src/mhook.cpp`** (~1200 lines) holds the whole engine. Since milestone 0005 it is C++20: the internals live in `namespace mhook::detail` and are declared, with Doxygen comments, in the private header `mhook/src/mhook_internal.h`, which the unit tests include to call them directly (no test-only hooks). See §3 to §7.
- **`mhook/include/mhook/win32_api.h`** and **`mhook/src/win32_api.cpp`** define `mhook::IWin32Api`, the seam over the thread-suspension and memory-protection Win32 calls, and its default implementation `mhook::defaultWin32Api()` (see §6).
- **`disasm-pp/`** (milestone 0004) is a C++20 wrapper over `disasm`: `disasmpp::Decode` takes a `std::span<const std::byte>` and returns `disasmpp::Expected<DecodedInstruction, DecodeError>`. It copies at most 15 input bytes into a zero-padded buffer, so `disasm` never reads past the caller's span and never reaches its prefix-run assert. Since milestone 0005 it is the only way `mhook` decodes code: `mhook` links `disasm-pp` PUBLIC, `disasm-pp` links `disasm` PRIVATE, and `mhook.cpp` neither includes nor calls `disasm`.
- **`disasm/`** is vendored third-party code, unmodified except for two milestone-0004 fixes in `disasm_x86.c` that remove always-on asserts reachable from valid instructions: operands longer than 16 bytes skip the data-reference analysis, and an indirect call through a scale-1 index-only SIB no longer asserts. It is reached only through `disasm-pp`. Most of its size is the opcode tables in `disasm_x86_tables.h`.
- **`mhook-test-app/`** (C++20 since milestone 0007, built on `mhook.hpp`) has two modes. With no arguments it is a demo: it hooks five functions in sequence, calls them, and unhooks, printing each hooked call for you to check by eye (`src/demo.cpp`). With `--e2e` it runs the project's single end-to-end test (`tests/e2e/mhook-test-app/src/e2e_self_check.cpp`, ctest `mhook_e2e`, label `e2e`). It hooks `ntdll!NtOpenProcess` and `ws2_32!getaddrinfo`, calls them through the real APIs, and checks four things through an atomic side-channel and the code bytes: that the hook fires, that the trampoline returns correct results, that unhooking restores the original code, and that the hook no longer fires. The exit code reports the result.
- **`tests/`** owns all automated-test source and CTest registration. `tests/unit/disasm-pp/` builds `disasm_pp_tests`; `tests/unit/mhook/` builds `mhook_tests`; `tests/mock/mhook/` builds `mhook_mock_tests`; and `tests/integration/mhook/` builds `mhook_integration_tests`. The root `tests/CMakeLists.txt` also registers the single `mhook_e2e` entry. ctest labels: `unit`, `mock`, `integration`, and `e2e`.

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

All state lives in `mhook.cpp`; the types are declared in `mhook_internal.h` (`namespace mhook::detail`).

### `Trampoline`

One per hooked function (was `MHOOKS_TRAMPOLINE`). It is an implicit-lifetime aggregate: trampolines are carved from zero-filled `VirtualAlloc` blocks and cast in place, so the all-zero bit pattern is the default state. `static_assert`s pin its size (136 bytes on x64, 116 on x86) because the number of trampolines per block depends on it.

| Field | Purpose |
|---|---|
| `pSystemFunction` | `SystemFunctionAddress` of the real (jump-skipped) target. Non-null means the hook was installed. |
| `cbOverwrittenCode` | Number of bytes replaced at the target (≥ 5). |
| `pHookFunction` | `HookFunctionAddress` of the user's hook, after `skipJumps`. |
| `codeJumpToHookFunction` | `std::array<std::byte, 32>`. "Reverse trampoline": a long jump to the hook, used when the hook is more than 2 GB from the target. |
| `codeTrampoline` | `std::array<std::byte, 32>`. Copied original instructions plus the jump back. Its address is what callers get as the "original" function (`TrampolineAddress`). |
| `codeUntouched` | `std::array<std::byte, 32>`. Pristine copy of the original bytes, used by `Mhook_Unhook` to restore. Taken before RIP fix-ups. |
| `pPrevTrampoline`, `pNextTrampoline` | Links of a doubly linked list. The same fields serve the free list or the in-use list, never both. |

`cMaxCodeBytes` (was `MHOOKS_MAX_CODE_BYTES`) is 32.

`SystemFunctionAddress`, `HookFunctionAddress` and `TrampolineAddress` are tagged instances of the one-pointer wrapper `Address<Tag>`. They do not convert into each other, so the three kinds of code address cannot be mixed up without an explicit `get()`.

### `PatchData` / `RipInfo`

Scratch data produced by `disassembleAndSkip` for one hook operation (were `MHOOKS_PATCHDATA` / `MHOOKS_RIPINFO`):

- `rips` (a `std::array` of up to `cMaxRips` = 4, with `rip_count` valid entries): for each RIP-relative instruction, the byte offset of its disp32 inside the copied code and the original displacement.
- `limit_up` / `limit_down`: the largest and smallest (displacement + instruction offset) among those instructions. They narrow the window in which the trampoline may be allocated.

### Global state

| Name | Role |
|---|---|
| `hookLock()` | Returns the process-wide `CriticalSection` (was `g_cs` / `g_bVarsInitialized` / `EnterCritSec`). Created on first use through a function-local static, so initialisation is thread-safe, and never destroyed, so it works during static teardown. Every public call holds it through `std::scoped_lock`, so `SetHook`/`Unhook` are serialised against each other. |
| `gHooks` | List of trampolines currently in use (was `g_pHooks`). |
| `gFreeList` | Pre-carved trampolines available for new hooks (was `g_pFreeList`). |

There is no hook counter (`g_nHooksInUse` was removed) and no global thread-handle array: the suspended threads are stored in a preallocated array owned by the calling `Mhook_*` function (§6).

## 4. `Mhook_SetHook` step by step

0. **Reject null inputs.** A null `ppSystemFunction`, `*ppSystemFunction` or `pHookFunction` returns `FALSE` at once, before the lock is taken and before anything is dereferenced (milestone 0006).
1. **Lock** `hookLock()` (a `std::scoped_lock`, held until the function returns).
2. **`skipJumps`** on both target and hook. It follows, recursively:
   - x86 `mov edi,edi` hot-patch pad and the collapsed `push ebp; mov ebp,esp; pop ebp` frame
   - `FF 25` indirect jumps (absolute pointer on x86, RIP-relative on x64, also with a REX prefix)
   - `E9 rel32` and `EB rel8`

   This reaches the real code behind import thunks and compatibility shims, and it avoids hooking a stub that other code might bypass. It has no cycle guard (see §9).
3. **`decodableCodeSize` and `disassembleAndSkip(code, 5, patchdata)`.** `decodableCodeSize` first limits the span to at most `cMaxCodeBytes` bytes of readable memory at the target (it walks `VirtualQuery` regions, so code that straddles two committed regions still decodes, and an unreadable target makes the hook fail cleanly instead of faulting). `disassembleAndSkip` then decodes through `disasmpp::Decode` until at least `MHOOK_JMPSIZE` (5) bytes are covered, and returns `std::nullopt` if it stops first. It stops early on a decode error and on `Ret`, `Branch`, `ConditionalBranch`, `Call` and `ConditionalCall`. Such instructions cannot be relocated safely (their targets would change), so the hook fails. On x64 it also:
   - recognises `mov`/`lea` with a 64-bit operand and a `[rip+disp32]` source or destination, and records them (supported case);
   - stops on any other RIP-relative operand (unsupported case);
   - stops if more than `cMaxRips` (4) RIP-relative instructions are found.
4. **`suspendOtherThreads`** (see §6).
5. **`trampolineAlloc`** gets a trampoline in range (see §5).
6. **Make memory writable.** `virtualProtect(PAGE_EXECUTE_READWRITE)` on the target bytes and on the trampoline.
7. **Build the trampoline.** Copy the original bytes into both `codeUntouched` and `codeTrampoline`, then `EmitJump` back to `target + length`, then `fixupIpRelativeAddressing`, which rewrites each recorded disp32 in the copy as `old_displacement − (trampoline − target)`.
8. **Patch the target.**
   - If hook and target are within `0x7fff0000` bytes, the target gets a direct 5-byte `jmp rel32` to the hook.
   - Otherwise `codeJumpToHookFunction` gets the long jump to the hook, and the target gets a 5-byte `jmp rel32` to that stub. The trampoline is always within ±2 GB of the target, so the short jump works, and the stub performs the 14-byte x64 absolute jump.
9. **Finish.** Record `pSystemFunction`, `pHookFunction` and `cbOverwrittenCode`, call `FlushInstructionCache`, and restore the original page protections.
10. **Publish.** If `pSystemFunction` was set, `*ppSystemFunction = trampoline->codeTrampoline.data()`. Otherwise the trampoline goes back via `trampolineFree(…, true)`.
11. **Resume** the other threads (`resumeOtherThreads`) and unlock. A scope guard also resumes them if an early exit leaves the list non-empty, before the lock is released.

### `EmitJump`

Writes the shortest jump that reaches the destination:
- Distance ≤ `0x7fff0000`: `E9 rel32` (5 bytes).
- Otherwise `FF 25 <disp32> <abs ptr>`. On x86 the disp32 is the absolute address of the pointer slot; on x64 it is 0, so the pointer sits directly after the instruction. That makes 6 + 4 bytes on x86 and 6 + 8 = 14 bytes on x64.

## 5. Trampoline memory management

Allocating a tiny `VirtualAlloc` region per hook is wasteful, and on x64 the trampoline must also be reachable by a 32-bit displacement. The library therefore pools trampolines.

- **`trampolineAlloc`** computes `(lower, upper)` around the target. The base window is about ±2 GB (`0x7fff0000` below, `0x7ff80000` above), shifted by `limit_up`/`limit_down` so RIP-relative operands in the copied code still reach their data. It first asks `findTrampolineInRange` to take a fitting entry from `gFreeList`. If nothing fits, `blockAlloc` creates more, the new entries are spliced in front of the existing free list (the old head's back-pointer is set to the new block's last entry), and it scans again. On success the trampoline is prepended to `gHooks`. A failed `blockAlloc` leaves `gFreeList` unchanged.
- **`blockAlloc`** reserves and commits one block (`allocationBlockSize()`: `max(allocation granularity, 4096)`) as `PAGE_EXECUTE_READWRITE`. It starts at the target address rounded down to the block size and probes outward in a spiral: −1, +1, −2, +2, … blocks, using `virtualQuery` to skip regions that are not free. The block is carved into `Trampoline` entries chained in address order; splicing them into the free list is the caller's job.
- **`trampolineGet`** finds an in-use entry by its `codeTrampoline` address (`TrampolineAddress`), which is the value the caller holds.
- **`trampolineFree`** unlinks from `gHooks`. Only a trampoline that was *never used* (failed hook) goes back on the free list. A used trampoline is deliberately leaked: a thread might have a return address inside it, and recycling or freeing it could crash that thread. After an unhook the memory stays allocated but is not reused.

## 6. Thread safety

Overwriting code that another thread is executing can crash the process, so every patch is done with the rest of the process frozen.

- **`suspendOtherThreads(api, patch_range)`** raises the current thread to `THREAD_PRIORITY_TIME_CRITICAL`, snapshots the process's threads with Toolhelp, and calls `suspendOneThread` for each thread except the caller. It walks the snapshot twice (count, then suspend), stopping if the second pass would exceed the count. It returns a `SuspendAllResult`: a preallocated array of `SuspendedThread` slots and a used count, plus the original BOOL result.
- **`suspendOneThread`** opens the thread, suspends it and reads its instruction pointer (`Eip`/`Rip`). If the IP lies inside the bytes about to be patched, it resumes the thread, sleeps 100 ms (`api.sleep`) and suspends it again, up to `cSuspendRetryCount` = 3 times. After that the thread is given up on: it is resumed and left out. It reports a `SuspendOutcome` (`Suspended`, `OpenFailed`, `SuspendFailed`, `GivenUp`). Thread handles are held in the move-only RAII `UniqueHandle`.
- **Failures are tolerated.** A thread that cannot be opened or suspended is skipped, and the return value of `suspendOtherThreads` is ignored by its callers. The bet, inherited from the original: such failures are rare, and so is a thread being in the wrong place. A failing `getThreadContext` is also tolerated: the thread stays suspended and counts as suspended.
- **`resumeOtherThreads`** resumes and closes every kept handle in order, then resets the used count. The array is owned by the calling `Mhook_*` function, not global. It is allocated before suspension and accessed without checked-container operations until every thread is resumed; the second pass is bounded by the allocated size.

The critical section serialises concurrent `Mhook_*` calls. It does not stop other code from calling a function while it is being hooked — that is what thread suspension is for.

### The `IWin32Api` seam

The suspension and memory-protection calls go through `mhook::IWin32Api` (`mhook/include/mhook/win32_api.h`), which has 12 methods: `createToolhelp32Snapshot`, `thread32First`/`thread32Next`, `openThread`, `suspendThread`/`resumeThread`, `getThreadContext`, `sleep`, `virtualProtect`, `virtualQuery`, `virtualAlloc` and `virtualFree` (the last has no call site, since trampoline blocks are never freed). `Mhook_SetHook` and `Mhook_Unhook` take `mhook::defaultWin32Api()` once and pass it down to `decodableCodeSize`, `suspendOtherThreads`, `suspendOneThread`, `resumeOtherThreads`, `trampolineAlloc` and `blockAlloc`. The default implementation forwards every call unchanged. It resolves the three Toolhelp functions with `GetProcAddress` against kernel32 on the first `Mhook_*` call, and a missing export fails like the real function would instead of calling NULL. Every other Win32 call (`CloseHandle`, thread priority, `FlushInstructionCache`, `GetSystemInfo`, …) is still direct.

Mock tests under `tests/mock/mhook/` substitute either `FakeWin32Api`, which has an opt-in memory model and failure injection, or a strict GoogleMock implementation of all 12 methods. They drive retry, allocation, protection, transaction, and call-order behavior without real threads or memory, calling `mhook::detail` functions directly through `mhook/src/mhook_internal.h`.

## 7. `Mhook_Unhook`

0. A null `ppHookedFunction` or `*ppHookedFunction` returns `FALSE` at once, before the lock is taken and before anything is dereferenced (milestone 0006).
1. Lock, then find the trampoline from the pointer the caller holds (`trampolineGet`). If it is not found, the call returns `FALSE` with no change.
2. Suspend other threads, using the target address and `cbOverwrittenCode` as the protected range.
3. Make the target writable and copy `codeUntouched` back over the patched bytes.
4. Flush the instruction cache, restore protection, set `*ppHookedFunction = pSystemFunction` (the caller's pointer is the original function again).
5. `trampolineFree(…, false)`: unlink only, memory not recycled (see §5).
6. Resume threads, unlock.

## 8. Platform notes

- The code supports `_M_IX86` and `_M_X64` only. `skipJumps`, `EmitJump`, `fixupIpRelativeAddressing` and the trampoline sizing refuse to compile elsewhere (`#error unsupported platform`).
- RIP-relative handling is compiled only for x64. On x86 `fixupIpRelativeAddressing` is a no-op because x86 has no RIP addressing, and `disassembleAndSkip` runs no IP-relative logic.
- Debug builds define `ODPRINTF`, which formats with `vsnprintf`-style helpers and sends output to `OutputDebugString`. Release builds compile it away.
- `mhook.cpp` builds as C++20 with warnings as errors, and needs the Windows SDK headers including `<tlhelp32.h>`. `mhook` no longer includes any `disasm` header.

## 9. Known limitations and caveats

- **Prologue shape.** The first branch/call/return before byte 5 blocks hooking. Only `mov`/`lea` with `[rip+disp32]` are relocated on x64.
- **x64 targets with other RIP-relative instructions are refused.** If the patched bytes (at least the first 5) contain a RIP-relative instruction other than a 64-bit `mov`/`lea`, `Mhook_SetHook` returns `FALSE` on x64 (`isSupportedRipRelative`). For example, `inc dword ptr [rip+x]`, which a function that bumps a global counter can compile to, cannot be hooked. Relocating every RIP-relative form is deferred (milestone 0007 or later). The integration tests therefore count calls through a pointer argument, not a global.
- **Copy buffer size.** The three code buffers are `cMaxCodeBytes` (32) bytes. The copied bytes plus a 14-byte jump must fit, which is true for typical prologues but is not checked at runtime. The 14-byte long-jump form overflows the buffer for a copied prologue longer than 18 bytes; this is reachable only if `trampolineAlloc`'s ±2 GB window were violated (open, from milestone 0005 review).
- **Leaked trampolines.** Unhooked trampolines are never reused or freed (by design, see §5).
- **No cycle guard in `skipJumps`.** Stubs that jump to each other (or `EB FE`) recurse without end, as in the original, and it reads target memory without checking that it is readable (open).
- **Hardcoded RIP offset.** `disassembleAndSkip` records an x64 RIP-relative instruction's disp32 at instruction offset + 3 (REX + opcode + ModRM). That is wrong if a legacy prefix precedes the REX byte, because `disasm-pp` does not expose the displacement's real byte position (open).
- **Suspension is best effort.** Threads that cannot be suspended are ignored, and threads created after the snapshot are not suspended.
- **No duplicate detection.** Hooking an already-hooked function is not specifically handled.
- **Same-process only.** No injection facilities are provided.

### Fixed in milestone 0005

- **Free-list overwrite in `TrampolineAlloc` (formerly §9).** `g_pFreeList` used to be overwritten by the result of `BlockAlloc`, so a failed allocation dropped every entry on the old list. `trampolineAlloc` now leaves `gFreeList` unchanged on failure.
- **Missing back-pointer on splice.** When new entries were spliced in front of the free list, the old head's `pPrevTrampoline` was not updated. It now points at the new block's last entry.
- **Handle-array overflow between thread-snapshot passes.** The old fixed-size `g_hThreadHandles` array could be overrun when more threads appeared between the count pass and the suspend pass. The caller-owned array is bounded by the count from the first pass.
- **Unbounded disassembler reads and the 15-prefix abort.** `mhook` no longer calls `disasm` directly. `disasmpp::Decode`'s 15-byte input cap keeps the vendored disassembler's always-on prefix-run assert unreachable, and `decodableCodeSize` keeps the decode span inside readable memory.
