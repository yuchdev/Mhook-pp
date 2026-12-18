# Sanitizers

MhookPlus is a Windows/MSVC-only project (see `CLAUDE.md`). MSVC provides
AddressSanitizer (ASan) support via `/fsanitize=address`. It does **not** ship a
separate UndefinedBehaviorSanitizer, so this project's sanitizer coverage is
**ASan only** — there is no UBSan parity with a clang/GCC toolchain.

## Enabling ASan

```
cmake -S . -B build-asan -DMHOOK_ENABLE_ASAN=ON -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build-asan --config Debug
```

Add `-A x64` or `-A Win32` to the first command to pick the architecture (both
are supported). `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` is needed with CMake 4.0 or
newer (see `CLAUDE.md`, "Build").

`MHOOK_ENABLE_ASAN` (declared in the root `CMakeLists.txt`) applies
`/fsanitize=address` to the **Debug** configuration of all three targets
(`disasm`, `mhook`, `mhook-test-app`) through a `$<$<CONFIG:Debug>:...>`
generator expression. The option:

- defaults to `OFF`;
- has no effect on Release, RelWithDebInfo or MinSizeRel;
- is a no-op (not an error) on non-MSVC toolchains.

When it is on, `mhook-test-app` also links its Debug configuration with
`/INCREMENTAL:NO`, because the linker ignores incremental linking for
ASan-instrumented objects anyway (warning LNK4300).

## Running an ASan build

An ASan executable needs the ASan runtime DLL (`clang_rt.asan_dynamic-x86_64.dll`
for x64, `clang_rt.asan_dynamic-i386.dll` for Win32). Outside a Visual Studio
Developer prompt it is not on `PATH`, and the program fails to start with a
"DLL not found" error. Either run from a Developer prompt (x64 or x86 to match
the build), or put the MSVC tools directory on `PATH` first, for example:

```
set PATH=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Tools\MSVC\<version>\bin\Hostx64\x64;%PATH%
build-asan\mhook-test-app\Debug\mhook-test-app.exe
```

(use `...\bin\Hostx64\x86` for a Win32 build).

## Interpreting findings

A memory-safety violation (heap buffer overflow, use-after-free, stack buffer
overflow, …) is reported to stderr as a block starting with
`==<pid>==ERROR: AddressSanitizer: <classification>` (for example
`heap-buffer-overflow`), followed by a stack trace and a shadow-memory dump,
and the process then aborts with a non-zero exit code. A clean run prints no
`AddressSanitizer` text and exits normally.

A clean ASan run of `mhook-test-app` does **not** print exactly the same output
as the non-ASan build: ASan replaces the CRT's heap allocator, so fewer
allocations reach the hooked `HeapAlloc`, and the demo's
`***** Call to HeapAlloc(...)` trace lines are fewer. Every other line is the
same. Compare ASan runs with each other, not with a non-ASan baseline.

ASan is especially relevant to `mhook.cpp`'s thread-suspension and
trampoline-allocation code (see `ARCHITECTURE.md` §5 and §6). Milestone 0003's
`IWin32Api` mocking seam and milestone 0005's rewrite will exercise that code
under mock-driven unit tests. Running those tests in an ASan Debug build is the
intended way to catch a memory-safety regression early.

Any finding that ASan reports against the current (pre-rewrite) code is
recorded in the relevant milestone's `status.md`, not in this usage guide.
