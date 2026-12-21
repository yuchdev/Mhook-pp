# 01 - Confirm the current constants and design the policy API

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Confirm, by direct inspection, the exact hardcoded retry-count and
sleep-interval values in `mhook.cpp` today, and document the policy API's
shape before any implementation lands.

## Confirmation

Reading `mhook/src/mhook.cpp`'s `SuspendOneThread` directly: the collision
-retry loop reads

```cpp
int nTries = 0;
while (api.getThreadContext(hThread, &ctx)) {
    // ...
    if (pIp >= pbCode && pIp < (pbCode + cbBytes)) {
        if (nTries < 3) {
            // ...
            api.resumeThread(hThread);
            Sleep(100);
            api.suspendThread(hThread);
            nTries++;
        } else {
            // give up
        }
    } else {
        break;  // success
    }
}
```

confirming the two hardcoded values this story exposes: **3** retries
(`nTries < 3`) and **100 ms** between them (`Sleep(100)`). Both are also
already documented in [ARCHITECTURE.md](/ARCHITECTURE.md) §6 ("...sleeps
100 ms and suspends it again, up to 3 times") and `CLAUDE.md`, so this
story's default values are a restatement of already-documented behavior,
not new discovery.

## Design: policy API

```c
//=========================================================================
/// @brief Overrides the retry policy SuspendOneThread/SuspendOtherThreads
/// use when a thread's instruction pointer collides with the bytes about
/// to be patched. Global, process-wide - not a per-call parameter (see
/// docs/roadmap/0012-hook-placement-safety-and-performance/plan.md's
/// "Design decision - retry-policy API shape" for the rationale).
/// Defaults to maxRetries = 3, retryDelayMs = 100 (today's hardcoded
/// values) until this function is called; calling it affects every
/// subsequent Mhook_SetHook/Mhook_Unhook call process-wide, including
/// ones already in flight on another thread at the moment this is called
/// (the new values take effect for that call's next retry, not
/// retroactively for retries already completed).
/// @param maxRetries: number of times to retry a colliding thread before
///        giving up on suspending it (0 disables retrying entirely - the
///        thread is given up on immediately upon the first collision).
/// @param retryDelayMs: milliseconds to sleep between retries (passed
///        directly to Sleep()).
VOID Mhook_SetThreadSuspendRetryPolicy(DWORD maxRetries, DWORD retryDelayMs);
```

**Why global, not per-call:** restated from [../plan.md](../plan.md)'s
`## Key constraints` - `mhook` already manages all of its state globally,
with no existing per-call options struct anywhere in the API; a per-call
`Mhook_SetHookEx` would mean a second C ABI entry point to keep in sync
with `Mhook_SetHook` for a knob that is an environment-level tuning
decision (e.g. "this host process runs under a slow hypervisor"), not a
per-hook one.

**Why a plain `VOID`-returning setter, not something returning the
previous policy (unlike `Mhook_SetLogCallback`'s "return the previous
callback" convenience from milestone 0011):** there are two values here
(count and delay), so a "return the previous one" convenience would need
an output struct or two output parameters - a disproportionate addition for
a tuning knob that, unlike a log callback, has no natural "scoped
save/restore around a region" use case (a caller interested in restoring
the default simply calls this again with `3, 100`).

## Files

This task adds no source changes beyond the declaration — **Modify**
`mhook/include/mhook/mhook.h` with the declaration above.

## Functions and Classes

- `Mhook_SetThreadSuspendRetryPolicy` - declared here, implemented in task
  02.

## Constraints

- No implementation logic lands in this task - declaration and documented
  contract only.
- The default values stated in the header's own Doxygen comment (3, 100)
  must match the confirmation above exactly - this task does not round,
  approximate, or "improve" the defaults.
- `/W4 /WX` clean.

## Success criteria

- [ ] `mhook/include/mhook/mhook.h` declares
      `Mhook_SetThreadSuspendRetryPolicy` exactly as above, with the
      confirmed default values stated in its own comment.
- [ ] The header compiles standalone under `/W4 /WX` with the declaration
      alone.
- [ ] Task 02's implementation is reviewed against this task's confirmed
      constants (3, 100) before being considered correct.
