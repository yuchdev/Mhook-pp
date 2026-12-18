---
name: doxygen-documentation
description: MhookPlus Doxygen completeness standard and documentation pass for C++ declarations. Holds the canonical comment templates and completeness contract (params, return/error semantics, ownership, lifetime, thread-safety) every agent must follow, and runs an audit + comment-only fix pass (via the cpp-code-documenter subagent). Use before writing any Doxygen comment, on a module with thin docs, or after a feature lands with thin comments. Argument - path (default mhook/mhook-lib and test-application).
---

#### Doxygen Documentation

This skill has two jobs:
1. It is the **reference** that `cpp-expert` and `cpp-code-documenter` read before writing any Doxygen comment.
2. It is the **pass** you run to bring a path up to the standard.

The default scope is `mhook/mhook-lib/` and `test-application/`. `mhook/disasm-lib/` is vendored third-party code: leave it alone unless explicitly asked.

##### "Present" is not "complete"

A `@brief` that just restates the name in prose is worse than no comment at all: it shows up in a grep as documented, but the reader still has to open the `.cpp` to learn anything. In MhookPlus the details that matter are rarely obvious from the signature. A caller needs to know:
- what `Mhook_SetHook` does to `*ppSystemFunction` on success and on failure
- why `FALSE` can come back
- that the hook must match the target's calling convention
- that used trampolines are never freed
- which global state (`g_cs`, `g_pHooks`, `g_pFreeList`) a helper touches, and what lock it assumes

##### Completeness contract

| Entity | Required |
|---|---|
| Class / struct / interface | A `@brief` saying what it represents. If it owns a lock, thread or atomic, or captures references, state the thread-safety and lifetime contract here. |
| Public method / free function | A `@brief`. A `@param` for every parameter (meaning, units, valid range). A `@return` covering every distinct return value. `@throws` if it can throw. `@note` for noexcept, blocking, or ownership-transfer behavior that isn't obvious. |
| `BOOL`/`bool` return (+ optional `*error` out-param) | `@return` must enumerate the failure conditions that produce `FALSE`/`false`. For `@param[out] error`, say *when* it is written (only on failure) and that it is untouched on success. Also state what a failure leaves unchanged, for example "target bytes and `*ppSystemFunction` are unchanged". |
| Enum | A `@brief`, plus one `///<` per enumerator, on the line above it, saying what the value means to the caller. |
| Struct fields | Document a field when its name doesn't convey its units (bytes, ms), a non-obvious default, an invariant (e.g. "≤ `MHOOKS_MAX_CODE_BYTES`"), or its relationship to a sibling field. Applies to the `MHOOKS_TRAMPOLINE`, `MHOOKS_PATCHDATA` and `MHOOKS_RIPINFO` fields. |
| Reference- or pointer-capturing constructor | State the lifetime explicitly: "must outlive this object; not owned". |
| Template parameter | A `@tparam` stating the constraint the template relies on. |
| Meaningful type alias | Document what the alias guarantees beyond its underlying type. Skip pure shorthands. |
| Private / `static` helper | A `@brief` only if it is non-trivial: a retry loop, a non-obvious invariant, or a global-state or lock assumption. |

**Don't:**
- restate the signature
- invent behavior you haven't verified in the definition (flag it instead)
- change logic, signatures, or code formatting
- downgrade an existing comment that is already complete

##### Member placement (house style)

Put `///<` comments on the line(s) **above** a member or enumerator, never trailing on the same line, and wrap at 80 columns. Private members are documented too: their role, what guards them, their units or invariants, and for references, "not owned, must outlive".

```cpp
    ///< Guards `queue_`, `enqueued_total_` and `stop_`. `mutable` so that
    ///< const methods such as `GetStats()` can lock it.
    mutable std::mutex mutex_;
```

(Doxygen itself attaches `///<` to the *preceding* entity. Putting it above the member is a deliberate house style.)

##### Reference files

`references/*.hpp` are compliant example headers, kept as shape templates. They were taken from a generic template codebase (an analytics module), are not MhookPlus code, and are not compiled. Copy their *shape*, not their content:

| File | Demonstrates |
|---|---|
| `analytics_error.hpp` | an enum with per-enumerator meaning, error struct fields, documented `operator<<` |
| `bounded_click_event_queue.hpp` | a class-level thread-safety contract; noexcept, blocking and drop behavior; documented private mutex, condition variable and counters |
| `analytics_worker.hpp` | a lifecycle enum, a reference-capturing constructor, lifecycle call rules, private atomic and thread members |
| `i_click_event_repository.hpp` | the `bool` + `[out] error` interface convention |
| `retention_cleanup_job.hpp` | result-struct invariants, an injectable clock alias, noexcept `Run()` outcomes |

If a reference file and a template below disagree, the reference file wins.

##### Templates

Class:
```cpp
/**
 * @brief <What this type represents or coordinates.>
 *
 * Thread-safety: <e.g. "All public methods are safe to call concurrently;
 * state is guarded by a mutex.">  Lifetime: <e.g. "Does not own `repo`; the
 * caller must keep it alive for the lifetime of this object.">
 */
```

`BOOL` API in MhookPlus style:
```cpp
/**
 * @brief Installs an inline hook that redirects `*ppSystemFunction` to
 * `pHookFunction`.
 * @param ppSystemFunction In/out. On entry, the address of the function to
 * hook. On success it is overwritten with the trampoline address, which calls
 * the original. Unchanged on failure.
 * @param pHookFunction Replacement with the identical signature and calling
 * convention as the target.
 * @return `TRUE` if the hook was installed; `FALSE` if <enumerate verified
 * failure conditions, e.g. no trampoline within ±2 GB, prologue too short or
 * contains an unsupported branch/RIP-relative form>. On `FALSE` the target's
 * bytes are left unmodified.
 * @note Serialized by an internal critical section; suspends all other threads
 * in the process while patching.
 */
```

`bool` + error out-param:
```cpp
/**
 * @brief <What it does.>
 * @param[out] error If non-null and the call fails, receives the reason;
 * left untouched on success.
 * @return `true` if <...>; `false` if <condition 1>, or <condition 2>.
 */
```

Enum:
```cpp
/** @brief <What the enum classifies.> */
enum class Example {
    ///< <What this value means for the caller.>
    first,
};
```

Struct with constrained fields:
```cpp
/** @brief Per-hook trampoline record (one per installed hook). */
struct Example {
    ///< Number of prologue bytes overwritten in the target; always
    ///< >= MHOOK_JMPSIZE and <= MHOOKS_MAX_CODE_BYTES.
    DWORD cbOverwrittenCode;
};
```

Reference-capturing constructor:
```cpp
/**
 * @param queue Destination for events; must outlive this object (not owned).
 */
```

##### Steps for a documentation pass

1. **Inventory.** `grep -rnE "^\s*(class|struct|enum class|enum|typedef struct)\s+\w+" <path>`, plus the function declarations. Note which files already have comments: they still need the completeness check.
2. **Delegate** to the `cpp-code-documenter` subagent (`.junie/agents/cpp-code-documenter.md`) with the path. It makes comment-only edits against this contract and flags anything it can't verify.
3. **Verify** that the affected targets still build (`cmake --build <build-dir>`). A malformed `/**` is a compile error. The library builds only on Windows; on another host, say that the build check wasn't possible.
4. Report:

```
## Doxygen Documentation - <path>
Scanned: N files, M entities (classes/structs C, enums E, methods/functions F)
Documented: X new/upgraded
Skipped (already complete): <list | none>
Flagged (needs SME input): <entity -> what's unclear>
Verification: <command> -> <pass/fail/not possible>
```

If the build fails, hand the failure to `cpp-expert` before re-running.

##### Checklist

- [ ] The inventory ran before any edit.
- [ ] Every touched entity meets the contract, not just "has a `@brief`".
- [ ] Every `BOOL`/`bool` return lists its failure conditions and what a failure leaves unchanged.
- [ ] Every capturing constructor states the lifetime rule.
- [ ] The diff contains comments only.
- [ ] The build was verified, or you said why it couldn't be.
- [ ] Flagged items are reported, not guessed.
