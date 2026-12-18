# 01 - Define IWin32Api abstraction

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Define the `IWin32Api` pure-virtual interface covering the thread-suspension and memory-protection Win32 calls `mhook.cpp` makes, and its production implementation `Win32Api` that forwards to the real OS APIs (including the existing dynamically-bound Toolhelp calls). This task only defines and implements the interface — it is not yet wired into `mhook.cpp`'s actual logic (task 02).

## Files

- **Create** `mhook/include/mhook/win32_api.h`:
  ```cpp
  #pragma once

  #include <Windows.h>
  #include <tlhelp32.h>

  namespace mhook {

  // Abstracts the Win32 calls mhook.cpp makes for thread suspension and
  // memory protection, so they can be swapped for a test double. Covers only
  // the calls enumerated in docs/roadmap/0003-test-infrastructure-foundation/
  // plan.md: Toolhelp enumeration, thread suspend/resume/context, and
  // VirtualProtect/VirtualQuery/VirtualAlloc/VirtualFree.
  class IWin32Api {
  public:
      virtual ~IWin32Api() = default;

      virtual HANDLE createToolhelp32Snapshot(DWORD flags, DWORD processId) = 0;
      virtual BOOL thread32First(HANDLE snapshot, LPTHREADENTRY32 entry) = 0;
      virtual BOOL thread32Next(HANDLE snapshot, LPTHREADENTRY32 entry) = 0;

      virtual HANDLE openThread(DWORD access, BOOL inheritHandle, DWORD threadId) = 0;
      virtual DWORD suspendThread(HANDLE thread) = 0;
      virtual DWORD resumeThread(HANDLE thread) = 0;
      virtual BOOL getThreadContext(HANDLE thread, LPCONTEXT context) = 0;

      virtual BOOL virtualProtect(LPVOID address, SIZE_T size, DWORD newProtect, PDWORD oldProtect) = 0;
      virtual SIZE_T virtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length) = 0;
      virtual LPVOID virtualAlloc(LPVOID address, SIZE_T size, DWORD allocationType, DWORD protect) = 0;
      virtual BOOL virtualFree(LPVOID address, SIZE_T size, DWORD freeType) = 0;
  };

  }  // namespace mhook
  ```
- **Create** `mhook/src/win32_api.cpp`:
  ```cpp
  #include <mhook/win32_api.h>

  namespace mhook {

  namespace {

  // Preserves the existing dynamic-binding behavior from mhook.cpp: Toolhelp
  // functions are resolved via GetProcAddress against kernel32 rather than
  // statically imported (see ARCHITECTURE.md).
  class Win32Api final : public IWin32Api {
  public:
      Win32Api() {
          HMODULE kernel32 = GetModuleHandleA("kernel32");
          _createToolhelp32Snapshot = reinterpret_cast<decltype(_createToolhelp32Snapshot)>(
              GetProcAddress(kernel32, "CreateToolhelp32Snapshot"));
          _thread32First = reinterpret_cast<decltype(_thread32First)>(
              GetProcAddress(kernel32, "Thread32First"));
          _thread32Next = reinterpret_cast<decltype(_thread32Next)>(
              GetProcAddress(kernel32, "Thread32Next"));
      }

      HANDLE createToolhelp32Snapshot(DWORD flags, DWORD processId) override {
          return _createToolhelp32Snapshot(flags, processId);
      }
      BOOL thread32First(HANDLE snapshot, LPTHREADENTRY32 entry) override {
          return _thread32First(snapshot, entry);
      }
      BOOL thread32Next(HANDLE snapshot, LPTHREADENTRY32 entry) override {
          return _thread32Next(snapshot, entry);
      }
      HANDLE openThread(DWORD access, BOOL inheritHandle, DWORD threadId) override {
          return OpenThread(access, inheritHandle, threadId);
      }
      DWORD suspendThread(HANDLE thread) override { return SuspendThread(thread); }
      DWORD resumeThread(HANDLE thread) override { return ResumeThread(thread); }
      BOOL getThreadContext(HANDLE thread, LPCONTEXT context) override {
          return GetThreadContext(thread, context);
      }
      BOOL virtualProtect(LPVOID address, SIZE_T size, DWORD newProtect, PDWORD oldProtect) override {
          return VirtualProtect(address, size, newProtect, oldProtect);
      }
      SIZE_T virtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length) override {
          return VirtualQuery(address, buffer, length);
      }
      LPVOID virtualAlloc(LPVOID address, SIZE_T size, DWORD allocationType, DWORD protect) override {
          return VirtualAlloc(address, size, allocationType, protect);
      }
      BOOL virtualFree(LPVOID address, SIZE_T size, DWORD freeType) override {
          return VirtualFree(address, size, freeType);
      }

  private:
      HANDLE(WINAPI* _createToolhelp32Snapshot)(DWORD, DWORD) = nullptr;
      BOOL(WINAPI* _thread32First)(HANDLE, LPTHREADENTRY32) = nullptr;
      BOOL(WINAPI* _thread32Next)(HANDLE, LPTHREADENTRY32) = nullptr;
  };

  }  // namespace

  IWin32Api& defaultWin32Api() {
      static Win32Api instance;
      return instance;
  }

  }  // namespace mhook
  ```

## Functions and Classes

- `mhook::IWin32Api` — pure-virtual interface covering Toolhelp enumeration, thread suspend/resume/context, and `VirtualProtect`/`VirtualQuery`/`VirtualAlloc`/`VirtualFree`.
- `mhook::Win32Api` (anonymous-namespace, `win32_api.cpp`-internal) — production implementation forwarding to the real Win32 APIs, preserving the existing dynamically-bound Toolhelp resolution.
- `mhook::defaultWin32Api()` — accessor returning the process-wide singleton `Win32Api` instance; this is what task 02 wires into `mhook.cpp`'s default (non-test) code path.

## Constraints

- Method names mirror the Win32 function names in camelCase per the project's `.clang-tidy` naming convention (`readability-identifier-naming.MethodCase: camelBack`) rather than copying the PascalCase Win32 names verbatim — reason: this interface is new project code, not vendored, so it follows the coding standard established in `.clang-tidy`/`docs/dev/cpp_coding_standard.md`.
- The production `Win32Api` class must resolve Toolhelp functions exactly as the current `mhook.cpp` globals do (`GetProcAddress(GetModuleHandle("kernel32"), "...")`) — no change to which module or lookup mechanism is used, since `ARCHITECTURE.md` documents this as deliberate dynamic binding.
- No call site inside `mhook.cpp` is changed by this task — defining the interface and its production implementation is fully additive; task 02 is where `mhook.cpp` starts using it.
- `IWin32Api` has no method for anything outside the explicitly enumerated Win32 call set (no `GetProcAddress`, no `CloseHandle`, no `Sleep`) — scope discipline per the story's Key constraints.

## Tests

Compile `mhook/src/win32_api.cpp` as part of the `mhook` target and confirm it builds cleanly at the project's `/W4 /WX` gate (milestone 0002). Write a throwaway scratch call to `mhook::defaultWin32Api().virtualQuery(...)` against a known address and confirm it returns a sane result, proving the production forwarding implementation is wired correctly, ahead of task 02's actual integration.

## Success criteria

- [ ] `mhook/include/mhook/win32_api.h` defines `IWin32Api` with exactly the 11 methods enumerated above, no more, no fewer.
- [ ] `mhook/src/win32_api.cpp` builds cleanly at `/W4 /WX` and its `Win32Api::createToolhelp32Snapshot`/`thread32First`/`thread32Next` resolve via `GetProcAddress` against `kernel32`, matching the existing `mhook.cpp` globals' resolution mechanism.
- [ ] No existing line in `mhook/src/mhook.cpp` is modified by this task.
