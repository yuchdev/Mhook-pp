# 02 - Route existing ODPRINTF call sites through the callback

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement `Mhook_SetLogCallback` and make both `odprintf` overloads dispatch
their already-formatted message to the registered callback, with zero
formatting cost paid when no callback is registered — without changing any
existing `ODPRINTF(...)` call site's arguments.

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  #include <atomic>

  static std::atomic<MHOOK_LOG_CALLBACK> g_pLogCallback{nullptr};

  MHOOK_LOG_CALLBACK Mhook_SetLogCallback(MHOOK_LOG_CALLBACK pCallback) {
      return g_pLogCallback.exchange(pCallback, std::memory_order_acq_rel);
  }

  // odprintf(PCWSTR, ...) - used by every ODPRINTF call site except one.
  inline void __cdecl odprintf(PCWSTR format, ...) {
      MHOOK_LOG_CALLBACK pCallback = g_pLogCallback.load(std::memory_order_acquire);
  #ifndef _DEBUG
      if (!pCallback) {
          return;  // nothing would observe the formatted message - skip formatting entirely
      }
  #endif
      va_list args;
      va_start(args, format);
      int len = _vscwprintf(format, args);
      if (len > 0) {
          len += (1 + 2);
          PWSTR buf = (PWSTR) malloc(sizeof(WCHAR)*len);
          if (buf) {
              len = vswprintf_s(buf, len, format, args);
              if (len > 0) {
                  while (len && iswspace(buf[len-1])) len--;
                  buf[len++] = L'\r';
                  buf[len++] = L'\n';
                  buf[len] = 0;
  #ifdef _DEBUG
                  OutputDebugStringW(buf);
  #endif
                  if (pCallback) {
                      pCallback(buf);
                  }
              }
              free(buf);
          }
          va_end(args);
      }
  }

  // odprintf(PCSTR, ...) - used only by DisassembleAndSkip's per-instruction
  // trace. Converts to wide before reaching the callback (see task 01's
  // "why wide" rationale); OutputDebugStringA keeps its existing narrow path
  // in _DEBUG, unaffected by the callback's encoding choice.
  inline void __cdecl odprintf(PCSTR format, ...) {
      MHOOK_LOG_CALLBACK pCallback = g_pLogCallback.load(std::memory_order_acquire);
  #ifndef _DEBUG
      if (!pCallback) {
          return;
      }
  #endif
      va_list args;
      va_start(args, format);
      int len = _vscprintf(format, args);
      if (len > 0) {
          len += (1 + 2);
          PSTR buf = (PSTR) malloc(len);
          if (buf) {
              len = vsprintf_s(buf, len, format, args);
              if (len > 0) {
                  while (len && isspace(buf[len-1])) len--;
                  buf[len++] = '\r';
                  buf[len++] = '\n';
                  buf[len] = 0;
  #ifdef _DEBUG
                  OutputDebugStringA(buf);
  #endif
                  if (pCallback) {
                      int wideLen = MultiByteToWideChar(CP_ACP, 0, buf, -1, NULL, 0);
                      if (wideLen > 0) {
                          PWSTR wideBuf = (PWSTR) malloc(sizeof(WCHAR) * wideLen);
                          if (wideBuf) {
                              MultiByteToWideChar(CP_ACP, 0, buf, -1, wideBuf, wideLen);
                              pCallback(wideBuf);
                              free(wideBuf);
                          }
                      }
                  }
              }
              free(buf);
          }
          va_end(args);
      }
  }
  ```
  Also widen the `ODPRINTF` macro's own guard so `odprintf` is compiled (and
  reachable) in every build configuration, not only `_DEBUG` - the macro
  itself now always expands to a call (the zero-cost skip moves inside
  `odprintf`, gated on "no callback registered" rather than on
  `_DEBUG`/non-`_DEBUG`):
  ```cpp
  #ifndef ODPRINTF
  #define ODPRINTF(a) odprintf a
  #endif
  ```
- **Modify** `mhook/include/mhook/mhook.h`: no further change beyond task
  01's declaration.

## Functions and Classes

- `Mhook_SetLogCallback` - implemented: atomically exchanges
  `g_pLogCallback`, returns the previous value.
- `odprintf(PCWSTR, ...)` / `odprintf(PCSTR, ...)` - both overloads gain an
  early-out (outside `_DEBUG`, when no callback is registered, skip
  formatting entirely) and, when either a `_DEBUG` build or a registered
  callback requires the formatted message, dispatch it to `OutputDebugString*`
  (unchanged, `_DEBUG`-only, exactly as before) and/or the callback
  (new, any build configuration).

## Constraints

- No existing `ODPRINTF(...)` call site's arguments change - this task's
  diff outside the `ODPRINTF` macro definition and the two `odprintf` bodies
  must be empty.
- Outside `_DEBUG`, with no callback registered, each call site's cost is
  exactly one atomic load and one null check - no `_vscwprintf`/`_vscprintf`,
  no `malloc`, no formatting of any kind.
- Inside `_DEBUG`, behavior is unchanged from before this task
  (`OutputDebugStringA`/`OutputDebugStringW` still fire unconditionally) -
  this task adds the callback dispatch alongside that existing path, it
  does not replace or gate it.
- The narrow-to-wide conversion added to `odprintf(PCSTR, ...)` only runs
  when a callback is actually registered (or in a `_DEBUG` build that also
  has one registered) - a `_DEBUG` build with no callback registered must
  not pay the `MultiByteToWideChar` cost either.
- `/W4 /WX` clean; `<atomic>` is a standard C++20 header, consistent with
  this codebase's standard throughout.

## Tests

Covered by this story's final task (04 - Tests).

## Success criteria

- [ ] With no callback registered and a Release (`NDEBUG`) build, a
      synthetic benchmark or instruction-count inspection confirms no
      `_vscwprintf`/`_vscprintf`/`malloc` call happens at any `ODPRINTF`
      call site.
- [ ] With a callback registered, triggering any existing `ODPRINTF` call
      site (e.g. by calling `Mhook_SetHook`) invokes the callback with the
      exact message text `OutputDebugStringW` would have received in a
      `_DEBUG` build (modulo the narrow-to-wide conversion for the one
      narrow call site).
- [ ] `_DEBUG` builds' existing `OutputDebugString*` behavior is bit-for-bit
      unchanged by this task.
- [ ] `mhook` target builds clean under `/W4 /WX` in both Debug and Release
      configurations.
