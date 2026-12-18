# 01 - RAII-wrap the critical section and handles

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Replace `mhook.cpp`'s manual `EnterCriticalSection`/`LeaveCriticalSection` pairing around `g_cs` (and the lazy-initialization dance in `EnterCritSec` guarded by `g_bVarsInitialized`, per `ARCHITECTURE.md` §3) with an RAII lock type — either a thin `CriticalSection` class wrapping the Win32 `CRITICAL_SECTION` with `std::scoped_lock`-compatible `lock()`/`unlock()` member functions, or a direct `std::scoped_lock<CriticalSection>` usage at every call site. Also RAII-wrap the per-operation thread-handle array (`g_hThreadHandles`/`g_nThreadHandles`) that `SuspendOtherThreads`/`ResumeOtherThreads` populate, so a handle leak cannot occur on an early-return path.

## Files

- **Modify** `mhook/src/mhook.cpp` (or **Create** a new internal header if the as-built layout separates internals, confirmed at implementation time): introduce the RAII types and replace every manual lock/unlock and handle-array alloc/free site.
  ```cpp
  namespace mhook::detail {

  class CriticalSection {
  public:
      CriticalSection() noexcept { InitializeCriticalSection(&cs_); }
      ~CriticalSection() { DeleteCriticalSection(&cs_); }
      CriticalSection(const CriticalSection&) = delete;
      CriticalSection& operator=(const CriticalSection&) = delete;

      void lock() noexcept { EnterCriticalSection(&cs_); }
      void unlock() noexcept { LeaveCriticalSection(&cs_); }

  private:
      CRITICAL_SECTION cs_{};
  };

  inline CriticalSection g_cs;  // replaces g_cs + g_bVarsInitialized lazy-init dance;
                                 // a function-local static or namespace-scope object
                                 // gives C++11+ thread-safe initialization for free.

  }  // namespace mhook::detail

  // At each former EnterCritSec()/LeaveCriticalSection(&g_cs) site:
  std::scoped_lock lock{mhook::detail::g_cs};
  ```
- **Modify** every function in `mhook.cpp` that previously called `EnterCritSec()`/`LeaveCriticalSection(&g_cs)` manually (`Mhook_SetHook`, `Mhook_Unhook`, and any internal helper that takes the lock) to instead construct a `std::scoped_lock` at the top of its locked region.

## Functions and Classes

- `mhook::detail::CriticalSection` — RAII wrapper exposing `lock()`/`unlock()`, constructs/destroys the underlying `CRITICAL_SECTION` automatically, replacing the manual `g_bVarsInitialized`-guarded lazy init.
- No new thread-handle RAII type is introduced in this task if story 04.0 is going to own that rewrite as part of its `IWin32Api` seam work — confirm the split during implementation: if the handle-array lifetime is entangled with the critical section's own RAII conversion, note it here; otherwise defer the thread-handle RAII wrapping fully to story 04.0 to avoid duplicating work. (Default assumption for this task: handle-array RAII is story 04.0's responsibility, since it is tied to `SuspendOtherThreads`/`ResumeOtherThreads`, not to `g_cs`.)

## Constraints

- The lock must still be acquired at exactly the same points in `Mhook_SetHook`/`Mhook_Unhook`'s control flow as before — this task changes *how* the lock is held, not *when*.
- Lazy initialization semantics (the effect of `g_bVarsInitialized`) must be preserved or proven unnecessary — C++11's thread-safe static local initialization makes the manual guard redundant for a namespace-scope/function-local static object, but this must be confirmed, not assumed, since the original flag may also have guarded something beyond the critical section itself (check `mhook.cpp`'s `EnterCritSec` body during implementation).
- No change to lock granularity: this task does not introduce finer-grained locking or remove any existing lock/unlock pairing's effective scope.
- `/W4 /WX` clean.

## Success criteria

- [ ] No remaining call to `EnterCriticalSection`/`LeaveCriticalSection` outside the `CriticalSection` RAII type's own implementation.
- [ ] `Mhook_SetHook`/`Mhook_Unhook` and every internal helper that locks now does so via `std::scoped_lock` (or equivalent RAII) construction, with no manual unlock call remaining.
- [ ] `mhook` target builds clean under `/W4 /WX`.
- [ ] Verified by the unit tests landed in task 03 that the RAII lock type correctly serializes two simulated concurrent critical-section entries (e.g. a test that spawns two threads each incrementing a shared counter under the lock and asserts no lost update).
