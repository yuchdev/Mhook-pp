# Security

Threat models, security review outputs, and posture documentation for MhookPlus.

The `security-auditor` agent owns this directory. Every change touching auth,
secrets, external integrations, or untrusted-input ingestion triggers a security
review whose output is stored here.

## Naming convention

`threat-model-<scope>.md` for threat models, `review-<scope>-<YYYY-MM-DD>.md`
for point-in-time reviews.

## What a threat model must contain

1. **Scope** - which components and trust boundaries are in scope.
2. **Assets** - what secrets, PII, and data are handled.
3. **Threat actors** - attacker profiles considered.
4. **STRIDE analysis** - Spoofing, Tampering, Repudiation, Info Disclosure, DoS, Elevation.
5. **Mitigations** - existing controls and open gaps.
6. **Verdict** - CRITICAL (merge blocked) / HIGH / MEDIUM / LOW / INFO.

## Security rules (non-negotiable)

- Never log secrets; rely on this project's log-redaction mechanism (if any)
  and verify it covers new sinks.
- Never hard-code credentials. Read from settings/env.
- Treat all untrusted external input as sensitive - no unredacted raw input
  in logs, exceptions, stored reports, or API error bodies.
- Untrusted input must never reach a shell, SQL string, `eval`, or an AI
  prompt without sanitisation/parameterisation.

## Initial threat model - MhookPlus hooking engine

> **SME REVIEW NEEDED (AI-drafted - verify before relying on this):**
>
> **Scope.** `mhook/src/mhook.cpp`, `mhook/include/mhook/mhook.h`, the vendored
> `disasm/`, and `mhook-test-app/`. The library runs inside the host process
> and rewrites that process's own code. The trust boundary is between the caller (and
> whatever code already lives in the process) and the engine that writes executable memory.
>
> **Assets.** The integrity of the host process's code (system DLLs such as `ntdll`,
> `kernel32`, `gdi32` and `ws2_32`, plus the caller's own modules); control flow through
> hooked functions; the stability of every thread frozen during patching; the
> confidentiality of address-space layout. The library handles no credentials, secrets
> or PII.
>
> **Threat actors.** (1) Hostile or buggy code in the same process: other hooking
> libraries, injected modules, and malware that pre-patches functions a monitor/sandbox
> built on MhookPlus intends to hook. (2) An exploit author looking for writable+executable
> memory in a process that uses MhookPlus. (3) A careless caller passing invalid pointers.
> Cross-process attackers are out of scope: the library performs no injection.
>
> **STRIDE findings (draft):**
>
> - **Tampering / Elevation - persistent RWX memory (proposed HIGH).** `blockAlloc` commits
>   trampoline blocks as `PAGE_EXECUTE_READWRITE`. `Mhook_SetHook` later "restores" the
>   trampoline's protection to the value returned by its own `VirtualProtect`, which is
>   still RWX. Unhooked trampolines are never freed (`trampolineFree(…, false)`). Every
>   process that uses MhookPlus therefore keeps RWX pages within ±2 GB of system DLLs for
>   its whole lifetime, which an exploit can write into. This also conflicts with
>   Arbitrary Code Guard–style process mitigations. CWE-732.
> - **Tampering - hook redirection by pre-existing patches (proposed MEDIUM).** `skipJumps`
>   follows any `E9`/`EB`/`FF 25` sequence at the target (and, on x86, `mov edi,edi`
>   and collapsed-frame pads). If hostile code has already placed a jump at the function
>   start, MhookPlus hooks the attacker's chosen destination instead of the real API. A
>   monitor would then silently observe the wrong code.
> - **DoS - unbounded recursion in `skipJumps` (proposed MEDIUM, still open after milestone 0005).** There is no depth or
>   cycle limit. A self-jump `EB FE` (`pbCode + 2 - 2 == pbCode`) or any jump cycle
>   recurses until the stack overflows. `FF 25` pointers are dereferenced without
>   validation, so a bad pointer causes an access violation inside the critical section.
>   CWE-674. Milestone 0005 ported `skipJumps` with identical behaviour and documented the
>   missing cycle guard; adding one is a recorded follow-up.
> - **DoS / Tampering - best-effort thread suspension (proposed MEDIUM).**
>   `suspendOtherThreads` (was `SuspendOtherThreads`) ignores per-thread suspension failures
>   (the original `bFailed = TRUE` path was commented out), and its return value is
>   unchecked. Threads created after the
>   Toolhelp snapshot are not suspended. A thread whose IP stays in the patch zone after 3
>   retries is resumed and left running. `EmitJump` writes the opcode and the rel32 as
>   separate stores, so an unsuspended thread can execute a half-written jump.
>   CWE-362. (Milestone 0005 fixed one related defect: the fixed-size handle array could be
>   overrun when more threads appeared between the two snapshot passes; the suspended
>   threads are now stored in a caller-owned preallocated array.)
> - **Tampering - unchecked trampoline buffer bounds (proposed LOW, verify).** The
>   relocated prologue plus the jump back must fit in `codeTrampoline[32]`. This is not
>   checked at runtime (`ARCHITECTURE.md` §9). The adjacent `codeUntouched` and the next
>   pooled `mhook::detail::Trampoline` (was `MHOOKS_TRAMPOLINE`) are the overflow targets.
>   Still open after milestone 0005: the three buffers are `std::array`s of `cMaxCodeBytes`,
>   but no bound check was added; only the 14-byte long-jump form can overflow, and only
>   if the allocation window is violated.
> - **DoS - unvalidated inputs and bindings (proposed LOW).** `Mhook_SetHook` dereferences
>   `*ppSystemFunction` and reads code at caller-supplied addresses without validation.
>   Since milestone 0006 null arguments (`ppSystemFunction`, `*ppSystemFunction`,
>   `pHookFunction`, and `ppHookedFunction` for `Mhook_Unhook`) are rejected with `FALSE`
>   before the lock is taken; non-null but invalid addresses are still not validated.
>   `fnCreateToolhelp32Snapshot`/`fnThread32First`/`fnThread32Next` were called without a
>   NULL check after `GetProcAddress` (resolved since milestone 0003: the default
>   `IWin32Api` returns the failure the real function would). On a failed `BlockAlloc`,
>   `TrampolineAlloc` overwrote `g_pFreeList` with NULL, so earlier free entries were
>   leaked (fixed in milestone 0005: `trampolineAlloc` leaves `gFreeList` unchanged).
> - **Information disclosure - address leaks (proposed INFO).** `_DEBUG` builds emit
>   function, trampoline and thread IP addresses through `ODPRINTF` → `OutputDebugString`,
>   which any local debugger or DebugView instance can read. `mhook-test-app` prints
>   handles and pointers. Release builds compile `ODPRINTF` away.
> - **Repudiation.** The library keeps no record of which hooks are installed beyond the
>   in-memory `gHooks` list (was `g_pHooks`). This is acceptable for a library; integrators that need an
>   audit trail must log in their own hook code.
>
> **Disassembler exposure (closed in milestone 0005).** `DisassembleAndSkip` used to call the
> vendored `disasm` directly on raw target memory, so a run of 15 instruction prefixes
> would hit an always-on `assert` and abort the host process (see milestone 0004). `mhook`
> now decodes only through `disasmpp::Decode`, whose 15-byte input cap makes that path
> unreachable, and `decodableCodeSize` keeps the decoded span inside readable memory.
>
> **Existing mitigations.** All public calls are serialised by `hookLock()` (was `g_cs`). Patch writes are
> bracketed by `VirtualProtect` and `FlushInstructionCache`. The target's original
> protection is restored. Prologues containing ret/branch/call or unsupported RIP-relative
> operands are refused rather than relocated. Used trampolines are never recycled, which
> prevents use-after-free on return.
>
> **Draft verdict.** PASS_WITH_FOLLOWUP. No CRITICAL finding is proposed, but the RWX
> persistence and `skipJumps` recursion findings need an owner decision. Severity ratings
> above are AI proposals and need confirmation by someone who knows how MhookPlus is
> deployed (debugging tool vs. security monitor).

## Milestone 0006 review - public C API and C++20 wrapper (2026-12-21)

> **SME REVIEW NEEDED (AI-drafted).** Verdict PASS_WITH_FOLLOWUP; no CRITICAL.
>
> - **MEDIUM - `mhook::Hook` identifies its hook by the slot's *current* value (CWE-672).**
>   The destructor and move-assignment call `Mhook_Unhook(_system_function_slot)`, so the hook
>   removed is whatever trampoline the slot holds at that moment, not the one this `Hook`
>   installed. `hook = mhook::SetHook(&slot, B).value();` while `hook` already owns `A` on the
>   same slot hooks A's trampoline (chaining), then unhooks B and keeps A live, the reverse of
>   the intent. If the slot is overwritten, `Mhook_Unhook` returns FALSE and the destructor
>   drops that silently. In both cases a live patch can keep jumping into hook code whose module
>   the owner then unloads. Follow-up: store the installed trampoline in `Hook`, unhook through a
>   local copy of it, write back to the slot only if it still holds that trampoline, and
>   `assert`/`OutputDebugString` on a FALSE result. Make `Mhook_SetHook` refuse a target that
>   is an existing trampoline.
>
>   **Status: FIXED** (branch `milestone/0006-mhook-public-api`). `Hook` stores `_trampoline`
>   next to `_system_function_slot` and unhooks through a local copy of it, so it removes
>   exactly its own hook; the restored original is written back only if
>   `*_system_function_slot == _trampoline`. Instead of `assert`/`OutputDebugString` (the
>   wrapper makes no Win32 call by design), `[[nodiscard]] bool Hook::Reset() noexcept` reports
>   a FALSE from `Mhook_Unhook` and keeps ownership so the caller can retry; the destructor and
>   move-assignment still ignore it, and the class comment tells callers to `Reset()` before
>   unloading hook code. Regression tests in `mhook/tests/mhook_wrapper_tests.cpp`. Still open:
>   `Mhook_SetHook` accepting an existing trampoline as its target is an engine change,
>   deferred to a later milestone.
> - **MEDIUM - slot lifetime (D8) is caller-enforced only (CWE-825/CWE-562).** A slot that is a
>   local returned past, or an element of a `std::vector<PVOID>` that reallocates, leaves the
>   `Hook` writing the original address through a dangling pointer, and `OriginalFunction()`
>   reading through it. Follow-up: the stored-trampoline design above makes `OriginalFunction()`
>   and the unhook independent of the slot, and leaves only the write-back exposed. A debug
>   check (`*slot == trampoline` before writing) catches most misuse.
>
>   **Status: FIXED** with the design above. `OriginalFunction()` returns the stored trampoline
>   and never reads the slot, and the unhook does not depend on it. The `*slot == trampoline`
>   check runs in every build before the write-back, so an overwritten slot is left as the
>   caller set it. Residual, documented on the class: the slot is still read and possibly
>   written when unhooking, so it must outlive the `Hook`, and a dangling slot remains undefined
>   behaviour. Unhooked trampolines are never freed or reused, so a slot that is not restored
>   still points at callable code that runs the original.
> - **LOW - null checks cover only null.** Non-null invalid `ppSystemFunction`/`pHookFunction`
>   values are still read by `skipJumps` inside `hookLock()`. An access violation there leaves
>   the lock held under `/EHsc`. Unchanged from the initial model (DoS, CWE-476/CWE-833).
>
>   **Status: partly fixed.** `Mhook_SetHook` now reads `*ppSystemFunction` exactly once, into a
>   local, before its null check, and hooks that checked value (the double read is closed).
>   Non-null invalid pointers remain open as described.
