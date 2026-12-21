# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

Mhook++ is a CMake-based fork of Mhook, a Windows x86/x64 API hooking library (inline hooking via trampolines). It is **Windows-only**: the code includes `<Windows.h>`, uses `GetProcAddress`/Toolhelp, and the test app links `ws2_32`. It cannot be built or run on macOS/Linux, so don't expect to verify changes by compiling here.

## Build

Top-level `CMakeLists.txt` adds four subdirectories (`disasm`, `disasm-pp`, `mhook`, `mhook-test-app`). Build on Windows with a Visual Studio toolchain (or a MinGW cross-compiler):

```
cmake -S . -B build            # add -A x64 or -A Win32 for the Visual Studio generator;
                               # with CMake >= 4.0 also add -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Debug
```

- `disasm/` → static library target `disasm` (globs `src/*.c`; headers in `include/disasm/`, included as `<disasm/disasm.h>`).
- `disasm-pp/` → static library target `disasm-pp`: a C++20 wrapper over `disasm` (`disasmpp::Decode(std::span<const std::byte>, Mode)` returning the in-house `disasmpp::Expected<DecodedInstruction, DecodeError>`, since `std::expected` is C++23-only). Headers in `include/disasm-pp/`. Links `disasm` PRIVATE; `mhook` links `disasm-pp` and is its only consumer (since milestone 0005). Tests in `disasm-pp/tests/` (`disasm_pp_tests`).
- `mhook/` → static library target `mhook` (globs `src/*.cpp`: `mhook.cpp` and `win32_api.cpp`; public header `include/mhook/mhook.h`, included as `<mhook/mhook.h>`, with C linkage and `#pragma once`; plus the header-only C++20 wrapper `include/mhook/mhook.hpp`, included as `<mhook/mhook.hpp>`; plus the internal seam header `include/mhook/win32_api.h`; private engine header `src/mhook_internal.h`, `namespace mhook::detail`); links `disasm-pp` PUBLIC (no `disasm` header is included by `mhook`).
- `mhook-test-app/` → executable `mhook-test-app` (`mhook-test-app.exe`), C++20 on `mhook.hpp` since milestone 0007: `src/mhook-test-application.cpp` (`main`), `src/demo.cpp`, `src/e2e_self_check.cpp`, and demo-local headers in `include/mhook-test-app/`. With no arguments it runs the manual demo, which hooks `NtOpenProcess`, `SelectObject`, `getaddrinfo`, `HeapAlloc` and `NtClose` and prints each call: run it and compare the console output. Its output must stay the same as the milestone-0001 baseline, after masking pointers and PIDs; the HeapAlloc/NtClose sections can occasionally vary between runs. With `--e2e` it runs the project's **only** end-to-end test, registered as ctest `mhook_e2e` (label `e2e`, needs `-DMHOOK_BUILD_TESTS=ON`). It hooks real `NtOpenProcess` and `getaddrinfo` and asserts through its exit code. Add new end-to-end scenarios as checks inside `--e2e`, never as a second e2e test.
- `mhook/tests/` → GoogleTest executable `mhook_tests` (`trampoline_struct_tests`, `hook_placement_tests`, `trampoline_alloc_tests`, `thread_safety_tests`, smoke test; plus `mhook_header_tests`, `mhook_wrapper_tests` and a plain-C ABI check `mhook_c_abi_check.c`; the engine tests call `mhook::detail` directly via `src/mhook_internal.h`), built only with `-DMHOOK_BUILD_TESTS=ON` (GoogleTest is fetched via `FetchContent`, pinned). Run with `ctest --test-dir build -C Debug --output-on-failure`; `ctest -L unit` and `ctest -L integration` select a suite. See `docs/dev/testing.md`.
- `mhook/tests/integration/` → GoogleTest executable `mhook_integration_tests` (label `integration`; `mhook_tests` and `disasm_pp_tests` are `unit`): installs real hooks on local functions and on `kernel32!GetCurrentProcessId` through the public C API and the C++ wrapper only, with no fake Win32 API. Test targets count calls through a pointer argument, not a global, because on x64 a target with a non-`mov`/`lea` RIP-relative instruction in the patched bytes is refused (ARCHITECTURE.md §9).
- Sources are picked up with `file(GLOB ...)`, so re-run CMake after adding or removing files.
- `_DEBUG` builds enable `ODPRINTF` (OutputDebugString tracing) in `mhook.cpp`.

## Architecture

The public API is two functions in `mhook/include/mhook/mhook.h`: `Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction)` and `Mhook_Unhook(PVOID *ppHookedFunction)`. Callers pass a pointer to their function pointer; on success it is rewritten to point at the trampoline, which calls the original code. Both functions return FALSE on null arguments before taking the lock, and the header has `extern "C"` so C programs can link them. `mhook/include/mhook/mhook.hpp` is an optional header-only C++20 wrapper: `mhook::SetHook(PVOID*, PVOID)` returns `mhook::Expected<mhook::Hook, mhook::HookError>` (`Expected` aliases `disasmpp::Expected`), and `Hook` is a move-only RAII object that unhooks on destruction or through the checked `[[nodiscard]] bool Reset()`. It stores both the caller's slot pointer and the installed trampoline, and unhooks through a copy of the trampoline, so an overwritten slot is harmless; the restored original is written back only if the slot still holds that trampoline, so the slot must still outlive the `Hook`.

`mhook/src/mhook.cpp` is the whole engine; `mhook/src/win32_api.cpp` holds only the default `IWin32Api` implementation:
- **Trampoline struct (`mhook::detail::Trampoline`)** holds the jump-to-hook code, the relocated copy of the overwritten original bytes plus a jump back, and an untouched copy of the original bytes (used by unhook), as three `std::array<std::byte, cMaxCodeBytes>` buffers; code addresses are tagged `Address<Tag>` types (`SystemFunctionAddress`, `HookFunctionAddress`, `TrampolineAddress`). Trampolines are carved from 4 KB blocks allocated near the target (`blockAlloc`, `trampolineAlloc`) so that 5-byte relative jumps (`MHOOK_JMPSIZE`) can reach on x64; unused ones live on a free list (`gFreeList`), in-use ones on `gHooks`. All global state is guarded by `hookLock()` (a never-destroyed `CriticalSection`, held with `std::scoped_lock`).
- **Hook placement** (`Mhook_SetHook`): `skipJumps` follows existing jump stubs to the real function body, `disassembleAndSkip` decodes through `disasmpp::Decode` (on a span limited by `decodableCodeSize` to readable memory) to find whole-instruction boundaries covering at least 5 bytes, and `fixupIpRelativeAddressing` patches RIP-relative operands (x64) in the relocated copy. Limits: `cMaxCodeBytes` (32) and `cMaxRips` (4).
- **Win32 seam**: thread-suspension, sleep and memory-protection calls (`createToolhelp32Snapshot`, `thread32First/Next`, `openThread`, `suspendThread`/`resumeThread`, `getThreadContext`, `sleep`, `virtualProtect/Query/Alloc/Free`; 12 methods) go through `mhook::IWin32Api` (`win32_api.h`). The public functions pass `mhook::defaultWin32Api()` down; tests pass `FakeWin32Api` (opt-in memory model and failure injection). Other Win32 calls stay direct.
- **Thread safety**: `suspendOtherThreads` enumerates threads via Toolhelp (dynamically bound from kernel32) and suspends them through `suspendOneThread`, checking whether any instruction pointer lies in the bytes being patched (if so, it resumes, sleeps 100 ms and retries up to 3 times, then gives up on that thread), before writing; the suspended threads are held in a caller-owned preallocated array of RAII `UniqueHandle`s, and `resumeOtherThreads` undoes this. Suspension failures are ignored. Unhooked trampolines are intentionally leaked (never reused) because a thread may still return into them.

See `README.md` (purpose, usage) and `ARCHITECTURE.md` (detailed design) for more.

`disasm/` is Matt Conover's third-party x86/x64 disassembler (C, ~10k lines, mostly tables in `disasm_x86_tables.h`). Treat it as vendored: it is reached only through `disasm-pp` (`disasmpp::Decode`, used by `disassembleAndSkip` for instruction lengths and RIP-relative detection), so avoid modifying it unless fixing a disassembly bug. It has `assert()` always on (`disasm.c`/`disasm_x86.c` `#undef NDEBUG`), so a reachable assert aborts the host process even in Release. Two such paths were fixed in milestone 0004 (`disasm_x86.c`: operands longer than 16 bytes, and indirect calls through a scale-1 index-only SIB). Another, a run of 15 prefixes, is avoided only by `disasmpp::Decode`'s 15-byte input cap. Since milestone 0005, `mhook.cpp`'s `disassembleAndSkip` goes through `Decode` and no longer calls disasm directly, so that exposure is closed. Any further change needs the same justification.

## Licensing

Mhook files carry an MIT-style header (Marton Anka 2007-2008, Yurii Cherkasov 2018); keep it on new Mhook source files. The disasm library is © 2003 Matt Conover.
