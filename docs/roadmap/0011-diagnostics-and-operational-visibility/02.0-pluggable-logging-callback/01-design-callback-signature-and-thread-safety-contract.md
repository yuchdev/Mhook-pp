# 01 - Design the callback signature and thread-safety contract

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Decide and document, before any implementation lands in task 02: the exact
callback function-pointer signature, the single string encoding it receives,
and whether/when it may be changed while hooks are active.

## Design decision: callback signature

```c
/// @brief Receives one already-formatted trace message mhook would
///        otherwise send only to OutputDebugString (and, outside _DEBUG,
///        discard entirely). Called synchronously, on whatever thread
///        triggered the trace - typically the thread calling
///        Mhook_SetHook/Mhook_Unhook, but SuspendOtherThreads's per-thread
///        trace messages are all emitted from that same calling thread too
///        (mhook never logs from a thread it has suspended).
/// @param pMessage: NUL-terminated wide string, valid only for the duration
///        of the call - the callback must copy it if it needs to outlive
///        the call.
typedef VOID (CALLBACK *MHOOK_LOG_CALLBACK)(LPCWSTR pMessage);

/// @brief Registers (or clears, with NULL) the process-wide log callback.
/// @param pCallback: NULL to stop receiving messages.
/// @return the previously registered callback (NULL if none), so a caller
///         can save-and-restore around a scoped region if desired.
MHOOK_LOG_CALLBACK Mhook_SetLogCallback(MHOOK_LOG_CALLBACK pCallback);
```

**Why wide (`LPCWSTR`), not narrow:** `mhook.cpp`'s existing `odprintf` has
two overloads - `odprintf(PCWSTR, ...)`, used by every `ODPRINTF` call site
except one, and `odprintf(PCSTR, ...)`, used only by
`DisassembleAndSkip`'s per-instruction trace
(`ODPRINTF(("mhooks: DisassembleAndSkip: %p:(0x%2.2x) %s", pLoc,
pins->Length, pins->String))`). Rather than giving callback registrants two
signatures to implement (or a tagged union) for one call site's sake, the
public callback takes a single wide string; the narrow overload's already
-formatted `PSTR` buffer is converted to wide (`MultiByteToWideChar`, CP_ACP
- the same code page `OutputDebugStringA` implicitly assumes) immediately
before invoking the callback, inside `odprintf(PCSTR, ...)` itself. This
keeps every external caller of `Mhook_SetLogCallback` dealing with exactly
one string type, matching the convention the *majority* of existing trace
call sites already use.

**Why `VOID`-returning, not `BOOL`:** a logging callback has no meaningful
failure mode mhook could act on - the message was already formatted and
already sent to `OutputDebugString` in `_DEBUG`; a callback's return value
would have nothing to control.

**Why `MHOOK_LOG_CALLBACK Mhook_SetLogCallback(MHOOK_LOG_CALLBACK)` (returns
the previous callback) rather than `VOID`:** this is a small, free
addition (the old value is already in hand at the moment it's overwritten)
that lets a host library save-and-restore a previous registration around a
scoped region, a pattern common to Win32's own callback-registration APIs
(e.g. `SetUnhandledExceptionFilter`).

## Design decision: thread-safety contract

The registered callback pointer is stored in a single
`std::atomic<MHOOK_LOG_CALLBACK>` (or, if the file stays C-style internally,
a `volatile`-qualified pointer swapped with `InterlockedExchangePointer`) -
**not** behind `g_cs`. Rationale:

- `g_cs` is already held across large sections of `Mhook_SetHook`/
  `Mhook_Unhook` (placement, memory management, thread suspension). Routing
  every `ODPRINTF` call site's callback dispatch through `g_cs` as well would
  mean a callback registered from another thread could block for the
  duration of an entire hook installation just to swap a function pointer -
  disproportionate for a diagnostic nicety.
- `Mhook_SetLogCallback` may be called at any time, including while hooks
  are actively being installed or removed on another thread. The atomic
  swap guarantees no call site ever reads a torn/partial pointer; it does
  **not** guarantee a trace message already "in flight" (callback pointer
  already loaded by a call site, message not yet formatted) will or won't
  reflect a registration that raced with it - that race is benign for a
  best-effort diagnostic stream and is explicitly documented as such, not
  treated as a bug.
- **Reentrancy hazard, explicitly documented and left to the caller:** the
  callback must never call back into `Mhook_SetHook`, `Mhook_Unhook`,
  `Mhook_GetStats`, or `Mhook_SetLogCallback` itself. `Mhook_GetStats` (story
  01.0) and `Mhook_SetHook`/`Mhook_Unhook` take `g_cs`; if a trace call site
  inside one of those functions is itself holding `g_cs` when it invokes the
  callback, and the callback calls back into any `g_cs`-taking function, the
  thread deadlocks against itself (a non-reentrant `CRITICAL_SECTION`
  entered twice by the same thread does not deadlock on Windows - but a
  second thread blocked on `g_cs` while this thread is inside the callback
  would stall until the callback returns, which is the documented hazard: a
  slow or blocking callback stalls every other thread calling into mhook).
  The callback contract requires it to return quickly and never re-enter
  mhook.

## Files

- **Modify** `mhook/include/mhook/mhook.h` (declaration only in this task,
  per the signature above).

## Functions and Classes

- `MHOOK_LOG_CALLBACK` - function-pointer typedef, `CALLBACK` (i.e. `__stdcall`)
  calling convention, matching the existing header's Win32-style
  conventions.
- `Mhook_SetLogCallback` - declared here, implemented in task 02.

## Constraints

- No implementation logic lands in this task - declaration and documented
  contract only.
- The documented reentrancy hazard must be stated in the header's own Doxygen
  comment on `Mhook_SetLogCallback`, not only in this task file, so a
  consumer reading `mhook.h` alone sees the warning.
- `/W4 /WX` clean.

## Success criteria

- [ ] `mhook/include/mhook/mhook.h` declares `MHOOK_LOG_CALLBACK` and
      `Mhook_SetLogCallback` exactly as above (or a documented equivalent),
      with the wide-string and reentrancy decisions stated in the header's
      own comments.
- [ ] The header compiles standalone under `/W4 /WX` with the declaration
      alone.
- [ ] This task file's rationale section is cited by task 02 before any
      call-site change lands, so the "why wide" and "why atomic, not
      `g_cs`" decisions are not re-litigated mid-implementation.
