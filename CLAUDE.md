# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

MhookPlus is a CMake-based fork of Mhook, a Windows x86/x64 API hooking library (inline hooking via trampolines). It is **Windows-only**: the code includes `<Windows.h>`, uses `GetProcAddress`/Toolhelp, and the test app links `ws2_32`. It cannot be built or run on macOS/Linux, so don't expect to verify changes by compiling here.

## Build

Top-level `CMakeLists.txt` adds four subdirectories (`disasm`, `disasm-pp`, `mhook`, `mhook-test-app`). Build on Windows with a Visual Studio toolchain (or a MinGW cross-compiler):

```
cmake -S . -B build            # add -A x64 or -A Win32 for the Visual Studio generator;
                               # with CMake >= 4.0 also add -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Debug
```

- `disasm/` → static library target `disasm` (globs `src/*.c`; headers in `include/disasm/`, included as `<disasm/disasm.h>`).
- `disasm-pp/` → static library target `disasm-pp`: a C++20 wrapper over `disasm` (`disasmpp::Decode(std::span<const std::byte>, Mode)` returning the in-house `disasmpp::Expected<DecodedInstruction, DecodeError>`, since `std::expected` is C++23-only). Headers in `include/disasm-pp/`. Links `disasm` PUBLIC. Not yet used by `mhook`; milestone 0005 switches `mhook` to it. Tests in `disasm-pp/tests/` (`disasm_pp_tests`).
- `mhook/` → static library target `mhook` (globs `src/*.cpp`: `mhook.cpp` and `win32_api.cpp`; public header `include/mhook/mhook.h`, included as `<mhook/mhook.h>`, plus the internal seam header `include/mhook/win32_api.h`); links `disasm` PUBLIC.
- `mhook-test-app/` → executable `mhook-test-app` (`mhook-test-app.exe`; source `src/mhook-test-application.cpp`; hooks `NtOpenProcess` and several Winsock calls and exercises them); a demo with no assertions. Run it manually and compare its console output.
- `mhook/tests/` → GoogleTest executable `mhook_tests`, built only with `-DMHOOK_BUILD_TESTS=ON` (GoogleTest is fetched via `FetchContent`, pinned). Run with `ctest --test-dir build -C Debug --output-on-failure`. See `docs/dev/testing.md`.
- Sources are picked up with `file(GLOB ...)`, so re-run CMake after adding or removing files.
- `_DEBUG` builds enable `ODPRINTF` (OutputDebugString tracing) in `mhook.cpp`.

## Architecture

The public API is two functions in `mhook/include/mhook/mhook.h`: `Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction)` and `Mhook_Unhook(PVOID *ppHookedFunction)`. Callers pass a pointer to their function pointer; on success it is rewritten to point at the trampoline, which calls the original code.

`mhook/src/mhook.cpp` is the whole engine; `mhook/src/win32_api.cpp` holds only the default `IWin32Api` implementation:
- **Trampoline struct (`MHOOKS_TRAMPOLINE`)** holds the jump-to-hook code, the relocated copy of the overwritten original bytes plus a jump back, and an untouched copy of the original bytes (used by unhook). Trampolines are carved from 4 KB blocks allocated near the target (`BlockAlloc`, `TrampolineAlloc`) so that 5-byte relative jumps (`MHOOK_JMPSIZE`) can reach on x64; unused ones live on a free list (`g_pFreeList`), in-use ones on `g_pHooks`. All global state is guarded by a critical section.
- **Hook placement** (`Mhook_SetHook`): `SkipJumps` follows existing jump stubs to the real function body, `DisassembleAndSkip` uses the bundled disassembler to find whole-instruction boundaries covering at least 5 bytes, and `FixupIPRelativeAddressing` patches RIP-relative operands (x64) in the relocated copy. Limits: `MHOOKS_MAX_CODE_BYTES` (32) and `MHOOKS_MAX_RIPS` (4).
- **Win32 seam**: thread-suspension and memory-protection calls (Toolhelp, `OpenThread`, `Suspend/ResumeThread`, `GetThreadContext`, `Virtual*`) go through `mhook::IWin32Api` (`win32_api.h`). The public functions pass `mhook::defaultWin32Api()` down; tests pass `FakeWin32Api`. Other Win32 calls stay direct.
- **Thread safety**: `SuspendOtherThreads` enumerates threads via Toolhelp (dynamically bound from kernel32) and suspends them, checking whether any instruction pointer lies in the bytes being patched (if so, it resumes, sleeps 100 ms and retries up to 3 times, then gives up on that thread), before writing; `ResumeOtherThreads` undoes this. Suspension failures are ignored. Unhooked trampolines are intentionally leaked (never reused) because a thread may still return into them.

See `README.md` (purpose, usage) and `ARCHITECTURE.md` (detailed design) for more.

`disasm/` is Matt Conover's third-party x86/x64 disassembler (C, ~10k lines, mostly tables in `disasm_x86_tables.h`). Treat it as vendored: it is only used by `DisassembleAndSkip` for instruction lengths and RIP-relative detection, so avoid modifying it unless fixing a disassembly bug. It has `assert()` always on (`disasm.c`/`disasm_x86.c` `#undef NDEBUG`), so a reachable assert aborts the host process even in Release. Two such paths were fixed in milestone 0004 (`disasm_x86.c`: operands longer than 16 bytes, and indirect calls through a scale-1 index-only SIB). Another, a run of 15 prefixes, is avoided only by `disasmpp::Decode`'s 15-byte input cap. `mhook.cpp`'s `DisassembleAndSkip` still calls disasm directly on raw target memory, so it remains exposed until milestone 0005 moves it onto `Decode`. Any further change needs the same justification.

## Licensing

Mhook files carry an MIT-style header (Marton Anka 2007-2008, Yurii Cherkasov 2018); keep it on new Mhook source files. The disasm library is © 2003 Matt Conover.
