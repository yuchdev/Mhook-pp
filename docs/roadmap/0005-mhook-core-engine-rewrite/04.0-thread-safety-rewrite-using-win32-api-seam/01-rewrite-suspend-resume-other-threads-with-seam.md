# 01 - Rewrite SuspendOtherThreads/ResumeOtherThreads with the seam

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite `SuspendOtherThreads`, `SuspendOneThread`, and `ResumeOtherThreads` — per `ARCHITECTURE.md` §6 — to take an `IWin32Api&` (the milestone-0003 mocking seam) and route every Toolhelp/thread-control call through it: `CreateToolhelp32Snapshot`, `Thread32First`/`Thread32Next` (snapshot the process's threads), `OpenThread`/`SuspendThread`/`GetThreadContext` (suspend each thread except the caller and read its IP), `ResumeThread`/`Sleep` (the resume-sleep-retry cycle when a thread's IP lies in the patch range).

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  namespace mhook::detail {

  enum class SuspendOutcome { Suspended, GivenUpAfterRetries, OpenOrSuspendFailed };

  struct SuspendedThread {
      HANDLE handle;
      DWORD threadId;
  };

  [[nodiscard]] SuspendOutcome SuspendOneThread(
      IWin32Api& winApi, DWORD threadId, std::span<const std::byte> patchRange, HANDLE& outHandle) noexcept {
      for (int attempt = 0; attempt < 3; ++attempt) {
          HANDLE h = winApi.OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, threadId);
          if (h == nullptr) {
              return SuspendOutcome::OpenOrSuspendFailed;  // tolerated — best effort, per ARCHITECTURE.md §6
          }
          winApi.SuspendThread(h);
          CONTEXT ctx{};
          ctx.ContextFlags = CONTEXT_CONTROL;
          winApi.GetThreadContext(h, &ctx);
          std::byte* ip = /* Eip (x86) or Rip (x64) extracted from ctx */;
          if (ip < patchRange.data() || ip >= patchRange.data() + patchRange.size()) {
              outHandle = h;
              return SuspendOutcome::Suspended;  // IP clear of the patch range — keep it suspended
          }
          winApi.ResumeThread(h);
          winApi.CloseHandle(h);
          winApi.Sleep(100);  // retry after 100ms, per ARCHITECTURE.md §6
      }
      return SuspendOutcome::GivenUpAfterRetries;  // 3 retries exhausted — thread is left running, not suspended
  }

  [[nodiscard]] std::vector<SuspendedThread> SuspendOtherThreads(
      IWin32Api& winApi, std::span<const std::byte> patchRange) noexcept {
      // Raise THREAD_PRIORITY_TIME_CRITICAL on the caller, snapshot via
      // CreateToolhelp32Snapshot/Thread32First/Thread32Next, call SuspendOneThread
      // for every thread ID except the caller's, collect successfully suspended handles.
  }

  void ResumeOtherThreads(IWin32Api& winApi, std::span<const SuspendedThread> suspended) noexcept {
      for (const auto& t : suspended) {
          winApi.ResumeThread(t.handle);
          winApi.CloseHandle(t.handle);
      }
  }

  }  // namespace mhook::detail
  ```
- **Modify** call sites in `Mhook_SetHook`/`Mhook_Unhook` (per `ARCHITECTURE.md` §4 step 4 and §7 step 2) to pass an `IWin32Api&` (a real implementation in production code, `FakeWin32Api` in tests).

## Functions and Classes

- `mhook::detail::SuspendOutcome` — named outcome of one suspend attempt, replacing the original's implicit `BOOL`/commented-out `bFailed` path with an explicit, test-observable result.
- `mhook::detail::SuspendedThread` — a suspended thread's handle and ID, replacing the parallel `g_hThreadHandles`/`g_nThreadHandles` arrays with a `std::vector` the caller owns and passes to `ResumeOtherThreads`.
- `mhook::detail::SuspendOneThread(IWin32Api&, DWORD threadId, std::span<const std::byte> patchRange, HANDLE& outHandle) -> SuspendOutcome` — rewritten, same resume-sleep-retry-up-to-3 policy.
- `mhook::detail::SuspendOtherThreads(IWin32Api&, std::span<const std::byte> patchRange) -> std::vector<SuspendedThread>` — rewritten, same Toolhelp-based enumeration excluding the caller.
- `mhook::detail::ResumeOtherThreads(IWin32Api&, std::span<const SuspendedThread>)` — rewritten, same resume + close-handle behavior.

## Constraints

- Every Toolhelp/thread-control call in these three functions goes through `IWin32Api&` — zero direct Win32 call remains.
- The retry count (3), the sleep duration (100ms), and the "give up and leave the thread running, unsuspended" terminal behavior are unchanged.
- Suspension failures stay tolerated — `SuspendOutcome::OpenOrSuspendFailed` and `::GivenUpAfterRetries` are both non-fatal to the overall `SuspendOtherThreads` call, matching the original's best-effort philosophy.
- `/W4 /WX` clean.

## Success criteria

- [ ] `SuspendOtherThreads`, `SuspendOneThread`, `ResumeOtherThreads` contain no direct Toolhelp/thread-control Win32 call — all go through `IWin32Api&`.
- [ ] `mhook` target builds clean under `/W4 /WX`.
- [ ] `Mhook_SetHook`/`Mhook_Unhook`'s call sites compile against the new signatures with the same overall suspend/patch/resume sequencing as before.
