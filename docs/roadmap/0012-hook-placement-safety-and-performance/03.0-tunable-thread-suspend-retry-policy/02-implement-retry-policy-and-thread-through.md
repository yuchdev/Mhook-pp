# 02 - Implement Mhook_SetThreadSuspendRetryPolicy and thread the values through

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement `Mhook_SetThreadSuspendRetryPolicy`, storing the configured
values in process-wide atomics defaulting to `3`/`100`, and change
`SuspendOneThread` to read them instead of the literals `3` and `100`.

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  #include <atomic>

  static std::atomic<DWORD> g_nMaxSuspendRetries{3};
  static std::atomic<DWORD> g_dwSuspendRetryDelayMs{100};

  VOID Mhook_SetThreadSuspendRetryPolicy(DWORD maxRetries, DWORD retryDelayMs) {
      g_nMaxSuspendRetries.store(maxRetries, std::memory_order_relaxed);
      g_dwSuspendRetryDelayMs.store(retryDelayMs, std::memory_order_relaxed);
  }

  static HANDLE SuspendOneThread(mhook::IWin32Api& api, DWORD dwThreadId, PBYTE pbCode, DWORD cbBytes) {
      const DWORD maxRetries = g_nMaxSuspendRetries.load(std::memory_order_relaxed);
      const DWORD retryDelayMs = g_dwSuspendRetryDelayMs.load(std::memory_order_relaxed);
      // ... open/suspend thread exactly as today ...
      int nTries = 0;
      while (api.getThreadContext(hThread, &ctx)) {
          // ... compute pIp exactly as today ...
          if (pIp >= pbCode && pIp < (pbCode + cbBytes)) {
              if ((DWORD)nTries < maxRetries) {
                  ODPRINTF((L"mhooks: SuspendOneThread: suspended thread %d - IP is at %p - IS COLLIDING WITH CODE", dwThreadId, pIp));
                  api.resumeThread(hThread);
                  Sleep(retryDelayMs);
                  api.suspendThread(hThread);
                  nTries++;
              } else {
                  // ... give up exactly as today ...
              }
          } else {
              // ... success exactly as today ...
          }
      }
      // ... unchanged below ...
  }
  ```
- **Modify** `mhook/include/mhook/mhook.h`: no further change beyond task
  01's declaration.

## Functions and Classes

- `Mhook_SetThreadSuspendRetryPolicy` - implemented: stores both values
  into process-wide atomics.
- `SuspendOneThread` - modified only to read `g_nMaxSuspendRetries`/
  `g_dwSuspendRetryDelayMs` once at the top of the function instead of
  using the literals `3`/`100` inline; the retry loop's shape, the
  `ODPRINTF` call sites, and the give-up branch are otherwise byte-for-byte
  unchanged.

## Constraints

- `SuspendOtherThreads` (the caller of `SuspendOneThread`) is not modified
  - the policy is read entirely inside `SuspendOneThread`, so callers of
    `SuspendOtherThreads` need no change.
- The atomics use `std::memory_order_relaxed` - this is a best-effort
  tuning knob, not a synchronization point; a thread reading a
  being-updated value mid-call sees either the old or the new value, never
  a torn read (guaranteed by `std::atomic<DWORD>`), and either outcome is
  an acceptable, documented race (same rationale as milestone 0011's log
  -callback pointer).
- `maxRetries == 0` is a valid policy (immediately give up on any
  collision, no retries, no sleep) - task 03's tests cover this boundary.
- `/W4 /WX` clean.

## Tests

Covered by this story's final task (03 - Tests).

## Success criteria

- [ ] With the default policy (never calling
      `Mhook_SetThreadSuspendRetryPolicy`), `SuspendOneThread`'s behavior is
      bit-for-bit identical to before this task (3 retries, 100 ms sleeps)
      - verified by the existing `tests/mock/mhook/thread_safety_tests.cpp`
      tests from milestone 0005 continuing to pass unmodified.
- [ ] After calling `Mhook_SetThreadSuspendRetryPolicy(1, 10)`, a
      colliding thread is retried exactly once with a 10 ms sleep before
      being given up on.
- [ ] After calling `Mhook_SetThreadSuspendRetryPolicy(0, 0)`, a colliding
      thread is given up on immediately, with zero `Sleep` calls.
- [ ] `mhook` target builds clean under `/W4 /WX`.
