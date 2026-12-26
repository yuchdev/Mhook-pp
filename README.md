# Mhook++ — Windows API hooking library

Mhook++ is a fixed and updated version of the [Mhook](http://codefromthe70s.org/mhook22.aspx) library. 
It intercepts calls to arbitrary Windows functions (Win32 API, NT native API, Winsock, or your own functions) inside the current process by patching the function's machine code at run time. The build is based on CMake, so it can be built with any version of Visual Studio or with a cross-compiler.

Disasm library (c) 2003 Matt Conover, Mhook library (c) 2007-2008 Marton Anka (c) 2018-2026 Yurii Cherkasov

## Purpose

Inline hooking replaces the first few bytes of a target function with a jump to a function of your own (the *hook*). The hook can inspect or modify arguments, block the call, log it, or forward it to the original function. This is useful for:

- API tracing and debugging tools
- Sandboxing and behaviour monitoring
- Instrumentation and test harnesses that need to fake or observe system calls
- Research on how Windows components call into each other

Unlike import-table (IAT) hooking, inline hooking also catches calls made through `GetProcAddress`, delayed imports and calls from any module in the process.

## Features

- x86 and x64 support
- Hooks and unhooks at run time, with a two-function API
- Relocates the overwritten instructions into a trampoline, so the original function stays callable
- Fixes up RIP-relative instructions (`mov`/`lea` with `[rip+disp32]`) on x64
- Follows existing jump stubs (import thunks, `jmp` chains, hot-patch prologues) to hook the real function body
- Suspends other threads while patching, so nobody executes half-written code
- Small: one source file for the hooker plus a bundled disassembler

## Usage

```cpp
#include <mhook/mhook.h>

typedef ULONG (WINAPI* _NtClose)(HANDLE);

// Pointer to the original function. After a successful Mhook_SetHook it points
// at the trampoline, so calling it runs the original code.
_NtClose TrueNtClose = (_NtClose)GetProcAddress(GetModuleHandle("ntdll"), "NtClose");

ULONG WINAPI HookNtClose(HANDLE h) {
    printf("NtClose(%p)\n", h);
    return TrueNtClose(h);          // forward to the original
}

int main() {
    if (Mhook_SetHook((PVOID*)&TrueNtClose, HookNtClose)) {
        CloseHandle(NULL);          // now routed through HookNtClose
        Mhook_Unhook((PVOID*)&TrueNtClose);   // TrueNtClose points at the real function again
    }
}
```

### API

| Function | Description |
|---|---|
| `BOOL Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction)` | Hooks the function that `*ppSystemFunction` points to. On success `*ppSystemFunction` is replaced with the address of a trampoline that runs the original code. Returns `TRUE` on success. |
| `BOOL Mhook_Unhook(PVOID *ppHookedFunction)` | Restores the original bytes. Pass the pointer that `Mhook_SetHook` rewrote. On success it is set back to the original function address. |

The hook function must use the same signature and calling convention as the target. Both functions return `FALSE` for null arguments, and `mhook.h` can be included from C.

### C++20 wrapper

`<mhook/mhook.hpp>` (header only) adds `mhook::SetHook`, which returns a move-only `mhook::Hook` that unhooks when it goes out of scope. The result type is `mhook::Expected<Hook, HookError>`. The slot you pass in (`TrueNtClose` below) must outlive the `Hook`, which writes the original address back into it on unhook if it still holds the trampoline. `hook->OriginalFunction()` returns the trampoline the `Hook` recorded. To find out whether unhooking worked (for example before unloading the DLL that holds your hook function), call `hook->Reset()`, which returns `false` if it failed; the destructor cannot report a failure.

```cpp
#include <mhook/mhook.hpp>

if (auto hook = mhook::SetHook((PVOID*)&TrueNtClose, (PVOID)HookNtClose)) {
    CloseHandle(NULL);              // routed through HookNtClose
}                                   // unhooked here
```

## Building

Windows only. Requires CMake 3.0+ (with CMake 4.0 or newer, also pass `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`) and a Visual Studio (or compatible) toolchain.

```
cmake -S . -B build            # add -A x64 or -A Win32 for the Visual Studio generator;
                               # with CMake >= 4.0 also add -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Debug
```

This produces the static libraries `disasm`, `disasm-pp` and `mhook` and the example executable `mhook-test-app`. The example hooks `NtOpenProcess`, `SelectObject`, `getaddrinfo`, `HeapAlloc` and `NtClose`, triggers each one and then unhooks it. Run as `mhook-test-app --e2e`, it instead checks its own hooks and exits 0 on success; this is the project's end-to-end test, `mhook_e2e` in ctest. Debug builds (`_DEBUG`) write trace output to `OutputDebugString`.

Automated tests are built by default. Plain `ctest --test-dir build -C Debug`
runs the unit and mock suites; integration and E2E entries are skipped unless
`MHOOK_RUN_INTEGRATION_TESTS` and `MHOOK_RUN_E2E_TESTS` are set, respectively.
Set `-DMHOOK_BUILD_TESTS=OFF` for a library-only build.

## Repository layout

| Path | Contents |
|---|---|
| `mhook/include/mhook/`, `mhook/src/` | `mhook.h` (public C API), `mhook.hpp` (C++20 wrapper) and `mhook.cpp` (the hooking engine) |
| `disasm/` | Third-party x86/x64 disassembler by Matt Conover (`include/disasm/`, `src/`), used to find instruction boundaries |
| `disasm-pp/` | C++20 wrapper over `disasm` (`disasmpp::Decode`); the only way `mhook` decodes instructions |
| `mhook-test-app/` | Example program that hooks several system functions; `--e2e` runs it as the end-to-end self-check |

## How it works, in brief

1. **Find the real function.** Jump stubs at the target address are followed to the actual code.
2. **Measure the patch zone.** The disassembler walks the function prologue until at least 5 bytes (the size of a `jmp rel32`) are covered, stopping at instruction boundaries only.
3. **Build a trampoline.** The overwritten instructions are copied into a small executable block near the target, followed by a jump back to the rest of the original function. RIP-relative operands in the copy are adjusted.
4. **Patch.** All other threads are suspended, and the target's first bytes are overwritten with a jump to your hook (directly, or through a stub in the trampoline block when the hook is more than 2 GB away).
5. **Call through.** Your hook calls the original via the pointer that now refers to the trampoline.

See [ARCHITECTURE.md](ARCHITECTURE.md) for the full design, data structures and limitations.

## Limitations

- Windows only; x86 and x64 only (other architectures hit `#error unsupported platform`).
- The target's prologue must contain at least 5 bytes before the first branch, call or return. Functions that start with such an instruction, or with unsupported RIP-relative instructions, cannot be hooked.
- Hooking is per process. It does not inject into other processes.
- Trampoline memory is never returned to the OS after unhooking (see ARCHITECTURE.md).
