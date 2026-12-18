# 03 - Provide fake implementation for tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement `FakeWin32Api`, an in-memory `IWin32Api` test double modeling a small set of fake threads with controllable instruction pointers and suspend state, so a test can deterministically simulate `SuspendOneThread`'s collision-and-retry behavior (IP inside the patched region, then moving outside it after N simulated resume/sleep/suspend cycles) without any real OS thread.

## Files

- **Create** `mhook/tests/fake_win32_api.h`:
  ```cpp
  #pragma once

  #include <mhook/win32_api.h>

  #include <unordered_map>
  #include <vector>

  namespace mhook::test {

  // In-memory IWin32Api test double. Models a fixed set of fake threads,
  // each with a thread ID, a simulated instruction pointer, and a suspend
  // count. A thread's simulated IP can be scripted to change on each
  // simulated resume, so a test can walk it out of a "colliding" region
  // after a chosen number of SuspendOneThread retries.
  class FakeWin32Api final : public IWin32Api {
  public:
      struct FakeThread {
          DWORD threadId;
          std::vector<PBYTE> ipSequence;  // IP reported on each successive getThreadContext call
          int suspendCount = 0;
      };

      explicit FakeWin32Api(std::vector<FakeThread> threads);

      HANDLE createToolhelp32Snapshot(DWORD flags, DWORD processId) override;
      BOOL thread32First(HANDLE snapshot, LPTHREADENTRY32 entry) override;
      BOOL thread32Next(HANDLE snapshot, LPTHREADENTRY32 entry) override;

      HANDLE openThread(DWORD access, BOOL inheritHandle, DWORD threadId) override;
      DWORD suspendThread(HANDLE thread) override;
      DWORD resumeThread(HANDLE thread) override;
      BOOL getThreadContext(HANDLE thread, LPCONTEXT context) override;

      BOOL virtualProtect(LPVOID address, SIZE_T size, DWORD newProtect, PDWORD oldProtect) override;
      SIZE_T virtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION buffer, SIZE_T length) override;
      LPVOID virtualAlloc(LPVOID address, SIZE_T size, DWORD allocationType, DWORD protect) override;
      BOOL virtualFree(LPVOID address, SIZE_T size, DWORD freeType) override;

      // Test introspection: how many times resumeThread/suspendThread was
      // called for a given thread id, so a test can assert the retry count.
      int resumeCallCount(DWORD threadId) const;
      int suspendCallCount(DWORD threadId) const;

  private:
      std::vector<FakeThread> _threads;
      std::unordered_map<HANDLE, size_t> _handleToThreadIndex;
      std::unordered_map<DWORD, int> _ipSequencePosition;
      std::unordered_map<DWORD, int> _resumeCalls;
      std::unordered_map<DWORD, int> _suspendCalls;
  };

  }  // namespace mhook::test
  ```
- **Create** `mhook/tests/fake_win32_api.cpp`: implements the above. `createToolhelp32Snapshot`/`thread32First`/`thread32Next` enumerate `_threads` as if they were the process's real thread list; `openThread` returns a synthetic, uniquely-valued `HANDLE` per thread id (e.g. `reinterpret_cast<HANDLE>(static_cast<uintptr_t>(threadId) + 1)` to guarantee a non-null, non- `INVALID_HANDLE_VALUE` value) and records the mapping in `_handleToThreadIndex`; `getThreadContext` writes the next IP in that thread's `ipSequence` into `context->Rip` (x64) / `context->Eip` (x86) and advances `_ipSequencePosition`, so repeated calls walk through the scripted sequence; `suspendThread`/`resumeThread` increment the corresponding call-count map and return a success sentinel (`0` suspend count, consistent with a never-previously-suspended thread); `virtualProtect`/`virtualQuery`/`virtualAlloc`/`virtualFree` return simple always-succeed fakes sufficient for `BlockAlloc`'s needs (a real allocation test is out of scope for this story's smoke-level proof — see Constraints).

## Functions and Classes

- `mhook::test::FakeWin32Api` — in-memory `IWin32Api` test double; models fake threads with scriptable instruction-pointer sequences and tracks suspend/resume call counts for test assertions.
- `mhook::test::FakeWin32Api::FakeThread` — plain data struct describing one fake thread's id, scripted IP sequence, and suspend count.
- `mhook::test::FakeWin32Api::resumeCallCount` / `suspendCallCount` — test-only introspection accessors, not part of `IWin32Api`, used by task 04's mock test to assert the retry loop ran the expected number of times.

## Constraints

- `FakeWin32Api` lives under `mhook/tests/` (test-only code), not under `mhook/src/` or `mhook/include/mhook/` — it must never be linked into the production `mhook` library target, only into `mhook_tests`.
- The fake's `virtualProtect`/`virtualQuery`/`virtualAlloc`/`virtualFree` implementations only need to be good enough to not crash code paths that call them incidentally during a `SuspendOtherThreads`-focused test (e.g. if a test indirectly reaches `BlockAlloc`) — a fully faithful memory-allocation simulation is not required by this story, since the demonstrative mock test (task 04) targets the suspend/resume retry logic specifically, per the milestone's plan.md.
- `openThread`'s synthetic handle must be stable and distinguishable across threads within one `FakeWin32Api` instance, since `SuspendOneThread`'s real logic closes and nulls out `hThread` on certain paths — the fake must support that same handle lifecycle without aliasing two different thread ids to the same handle value.
- No GoogleMock `MOCK_METHOD` is required for this specific test double (a hand-written fake, per the story's own naming — "FakeWin32Api," not "MockWin32Api" — is sufficient and matches the milestone's own terminology); GoogleMock remains available via `GTest::gmock` for any later milestone that prefers strict call-expectation mocking instead of this behavioral fake.

## Tests

Build `mhook_tests` with `fake_win32_api.cpp` added to its sources and confirm it compiles cleanly at `/W4 /WX`. Write a throwaway scratch test instantiating `FakeWin32Api` with one fake thread whose `ipSequence` starts inside a chosen `[pbCode, pbCode+cbBytes)` range and later moves outside it, call `SuspendOneThread` (via a small test-only forwarding declaration, or by testing `SuspendOtherThreads` end to end) and confirm `resumeCallCount`/`suspendCallCount` match the expected retry count — this scratch check is superseded by task 04's committed mock test but proves the fake's mechanics work before that test is written.

## Success criteria

- [ ] `mhook/tests/fake_win32_api.h`/`.cpp` exist, compile cleanly at `/W4 /WX`, and are only referenced from `mhook/tests/CMakeLists.txt`, never from `mhook/CMakeLists.txt` or `mhook/src/`.
- [ ] `FakeWin32Api`'s `getThreadContext` correctly walks a fake thread's scripted `ipSequence` across repeated calls.
- [ ] `FakeWin32Api::resumeCallCount`/`suspendCallCount` accurately reflect the number of times those methods were invoked for a given fake thread id.
