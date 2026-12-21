# 03 - Add the C++20 wrapper

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add a `std::function`-based `mhook::SetLogCallback` to `mhook.hpp`,
implemented by adapting a `std::function<void(std::wstring_view)>` down to
the C ABI's raw `MHOOK_LOG_CALLBACK` function pointer.

## Files

- **Modify** `mhook/include/mhook/mhook.hpp`:
  ```cpp
  #include <functional>
  #include <string_view>

  namespace mhook {

  using LogCallback = std::function<void(std::wstring_view)>;

  namespace detail {
  // A std::function cannot itself be passed as a C-style function pointer
  // (it may capture state), so the C++ wrapper keeps exactly one
  // process-wide std::function and registers a single, fixed, capture-less
  // trampoline with the C ABI that forwards into it. Mirrors how mhook.cpp's
  // own C++ rewrite already keeps file-local state behind free functions -
  // this is the same pattern, one layer up.
  inline LogCallback& activeLogCallback() {
      static LogCallback instance;
      return instance;
  }

  inline VOID CALLBACK ForwardToActiveLogCallback(LPCWSTR pMessage) {
      if (activeLogCallback()) {
          activeLogCallback()(std::wstring_view{pMessage});
      }
  }
  }  // namespace detail

  /// @brief Registers (or clears, with an empty std::function) a C++20
  ///        callable to receive mhook's trace messages. Only one callback
  ///        is active at a time, consistent with the C ABI's single-slot
  ///        Mhook_SetLogCallback; registering a new one replaces the
  ///        previous one (no composition/chaining).
  inline void SetLogCallback(LogCallback callback) {
      detail::activeLogCallback() = std::move(callback);
      Mhook_SetLogCallback(callback ? &detail::ForwardToActiveLogCallback : nullptr);
  }

  }  // namespace mhook
  ```

## Functions and Classes

- `mhook::LogCallback` - `std::function<void(std::wstring_view)>` alias,
  the idiomatic C++20 callable type a caller provides.
- `mhook::detail::activeLogCallback()` / `ForwardToActiveLogCallback` -
  the fixed, capture-less adapter registered with the C ABI; forwards into
  the process-wide `std::function`.
- `mhook::SetLogCallback(LogCallback)` - the public entry point; calls
  `Mhook_SetLogCallback` exactly once per invocation.

## Constraints

- Exactly one `MHOOK_LOG_CALLBACK`-shaped trampoline (`ForwardToActiveLogCallback`)
  is ever registered with the C ABI - the `std::function` indirection lives
  entirely on the C++ side, so the C ABI's contract (a single raw function
  pointer, no captured state) is never violated.
- `SetLogCallback` is implemented strictly by calling `Mhook_SetLogCallback`
  - it never touches `g_pLogCallback` or any other C-ABI-internal state
    directly.
- Passing an empty `std::function` (e.g. `mhook::SetLogCallback({})`)
  clears the registration (`Mhook_SetLogCallback(nullptr)`), mirroring the
  C ABI's own "NULL clears it" contract.
- Same reentrancy hazard as the C ABI (task 01's "## Design decision:
  thread-safety contract") applies unchanged - documented again on
  `mhook::SetLogCallback` itself so a C++-only reader doesn't have to cross
  -reference `mhook.h`.
- `/W4 /WX` and C++20 standard apply.

## Tests

Covered by this story's final task (04 - Tests).

## Success criteria

- [ ] `mhook::SetLogCallback` registers a callable that is invoked with the
      exact text an equivalent raw `MHOOK_LOG_CALLBACK` registration would
      have received for the same triggering call.
- [ ] Calling `mhook::SetLogCallback({})` stops further invocations (verified
      by registering, triggering one message, clearing, triggering another,
      and confirming only one invocation total).
- [ ] `mhook` target builds clean under `/W4 /WX` with the new wrapper code.
