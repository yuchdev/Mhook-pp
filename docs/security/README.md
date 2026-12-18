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
> **Scope.** `mhook/mhook-lib/mhook.cpp`, `mhook/mhook-lib/mhook.h`, the vendored
> `mhook/disasm-lib/`, and `test-application/`. The library runs inside the host process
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
> - **Tampering / Elevation - persistent RWX memory (proposed HIGH).** `BlockAlloc` commits
>   trampoline blocks as `PAGE_EXECUTE_READWRITE`. `Mhook_SetHook` later "restores" the
>   trampoline's protection to the value returned by its own `VirtualProtect`, which is
>   still RWX. Unhooked trampolines are never freed (`TrampolineFree(…, FALSE)`). Every
>   process that uses MhookPlus therefore keeps RWX pages within ±2 GB of system DLLs for
>   its whole lifetime, which an exploit can write into. This also conflicts with
>   Arbitrary Code Guard–style process mitigations. CWE-732.
> - **Tampering - hook redirection by pre-existing patches (proposed MEDIUM).** `SkipJumps`
>   follows any `E9`/`EB`/`FF 25` sequence at the target (and, on x86, `mov edi,edi`
>   and collapsed-frame pads). If hostile code has already placed a jump at the function
>   start, MhookPlus hooks the attacker's chosen destination instead of the real API. A
>   monitor would then silently observe the wrong code.
> - **DoS - unbounded recursion in `SkipJumps` (proposed MEDIUM).** There is no depth or
>   cycle limit. A self-jump `EB FE` (`pbCode + 2 - 2 == pbCode`) or any jump cycle
>   recurses until the stack overflows. `FF 25` pointers are dereferenced without
>   validation, so a bad pointer causes an access violation inside the critical section.
>   CWE-674.
> - **DoS / Tampering - best-effort thread suspension (proposed MEDIUM).**
>   `SuspendOtherThreads` ignores per-thread suspension failures (the `bFailed = TRUE`
>   path is commented out), and its return value is unchecked. Threads created after the
>   Toolhelp snapshot are not suspended. A thread whose IP stays in the patch zone after 3
>   retries is resumed and left running. `EmitJump` writes the opcode and the rel32 as
>   separate stores, so an unsuspended thread can execute a half-written jump.
>   CWE-362.
> - **Tampering - unchecked trampoline buffer bounds (proposed LOW, verify).** The
>   relocated prologue plus the jump back must fit in `codeTrampoline[32]`. This is not
>   checked at runtime (`ARCHITECTURE.md` §9). The adjacent `codeUntouched` and the next
>   pooled `MHOOKS_TRAMPOLINE` are the overflow targets.
> - **DoS - unvalidated inputs and bindings (proposed LOW).** `Mhook_SetHook` dereferences
>   `*ppSystemFunction` and reads code at caller-supplied addresses without validation.
>   `fnCreateToolhelp32Snapshot`/`fnThread32First`/`fnThread32Next` are called without a
>   NULL check after `GetProcAddress`. On a failed `BlockAlloc`, `TrampolineAlloc`
>   overwrites `g_pFreeList` with NULL, so earlier free entries are leaked.
> - **Information disclosure - address leaks (proposed INFO).** `_DEBUG` builds emit
>   function, trampoline and thread IP addresses through `ODPRINTF` → `OutputDebugString`,
>   which any local debugger or DebugView instance can read. `test-application` prints
>   handles and pointers. Release builds compile `ODPRINTF` away.
> - **Repudiation.** The library keeps no record of which hooks are installed beyond the
>   in-memory `g_pHooks` list. This is acceptable for a library; integrators that need an
>   audit trail must log in their own hook code.
>
> **Existing mitigations.** All public calls are serialised by `g_cs`. Patch writes are
> bracketed by `VirtualProtect` and `FlushInstructionCache`. The target's original
> protection is restored. Prologues containing ret/branch/call or unsupported RIP-relative
> operands are refused rather than relocated. Used trampolines are never recycled, which
> prevents use-after-free on return.
>
> **Draft verdict.** PASS_WITH_FOLLOWUP. No CRITICAL finding is proposed, but the RWX
> persistence and `SkipJumps` recursion findings need an owner decision. Severity ratings
> above are AI proposals and need confirmation by someone who knows how MhookPlus is
> deployed (debugging tool vs. security monitor).
