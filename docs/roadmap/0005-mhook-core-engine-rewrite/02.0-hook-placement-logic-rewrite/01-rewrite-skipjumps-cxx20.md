# 01 - Rewrite SkipJumps in C++20

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite `SkipJumps` — the function that follows existing jump stubs to the real function body, per `ARCHITECTURE.md` §4 step 2 (x86 `mov edi,edi` hot-patch pad and collapsed `push ebp; mov ebp,esp; pop ebp` frame, `FF 25` indirect jumps absolute on x86 / RIP-relative on x64 with optional REX prefix, `E9 rel32`, `EB rel8`) — into C++20: `std::span<const std::byte>` for the code it reads, `std::optional<std::byte*>`-style or a dedicated result type for "found a further jump to follow" vs. "this is the real body," and early-return/recursion expressed without the original's raw-pointer walking.

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  namespace mhook::detail {

  // Returns the address SkipJumps resolved to — may be the same address passed
  // in, if no further jump stub was found.
  [[nodiscard]] std::byte* SkipJumps(std::byte* pAddress) noexcept {
      // Recognize, in order (matching the original's recognized patterns exactly):
      //   1. x86 hot-patch pad: 8B FF 55 8B EC 5D  (mov edi,edi; push ebp; mov ebp,esp; pop ebp)
      //   2. FF 25 <...>        (indirect jump: absolute ptr on x86, RIP-relative disp32 on x64,
      //                          optionally preceded by a REX prefix on x64)
      //   3. E9 <rel32>         (near relative jump)
      //   4. EB <rel8>          (short relative jump)
      // On a match, recurse on the resolved target; otherwise return pAddress unchanged.
  }

  }  // namespace mhook::detail
  ```
- **Modify** call sites in `Mhook_SetHook` that invoke `SkipJumps` on both the target and the hook function (per `ARCHITECTURE.md` §4 step 2) to use the new signature.

## Functions and Classes

- `mhook::detail::SkipJumps(std::byte* pAddress) -> std::byte*` — rewritten, same recognized jump-stub patterns, same recursive resolution, now reading through `std::span<const std::byte>` views internally instead of raw pointer casts for each pattern check.

## Constraints

- Every jump-stub pattern the original recognizes must still be recognized, in the same priority order, with no new pattern added or existing one dropped.
- Recursion must still terminate the same way on the same inputs (e.g. a cycle of jump stubs pointing at each other must not infinite-loop in the rewrite any more than it would have in the original — if the original has no explicit cycle guard, note that fact rather than silently adding one, since adding a guard would be a behavior change out of this task's scope; file it as an observation for a future hardening task if discovered).
- `/W4 /WX` clean.

## Success criteria

- [ ] `SkipJumps` recognizes all four documented jump-stub patterns (hot-patch pad, `FF 25` absolute/RIP-relative with optional REX, `E9 rel32`, `EB rel8`) and resolves to the same final address the pre-rewrite implementation would for each, verified by the unit tests landed in task 04.
- [ ] `mhook` target builds clean under `/W4 /WX`.
- [ ] `Mhook_SetHook`'s call sites compile against the new `SkipJumps` signature with no behavior change at the call site.
