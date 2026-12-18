# 01 - Design the RAII Hook class and expected error type

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Design — as declarations in `include/mhook/mhook.hpp`, with the implementation deferred to task 02 — the `mhook::Hook` RAII class, the `mhook::HookError` enum, and the `mhook::SetHook` factory function's signature, settling the shape of the C++20 wrapper before task 02 fills in the bodies.

## Files

- **Create** `mhook/include/mhook/mhook.hpp` (declarations only in this task; bodies land in task 02):
  ```cpp
  #pragma once
  #include <mhook/mhook.h>
  #include <expected>  // or <optional>, per the milestone-0004-established fallback pattern
  #include <utility>

  namespace mhook {

  enum class HookError { SetHookFailed };

  class Hook {
  public:
      Hook() = default;
      ~Hook();  // implemented in task 02: calls Mhook_Unhook if owning a hook

      Hook(const Hook&) = delete;
      Hook& operator=(const Hook&) = delete;

      Hook(Hook&& other) noexcept;              // implemented in task 02
      Hook& operator=(Hook&& other) noexcept;   // implemented in task 02

      [[nodiscard]] PVOID OriginalFunction() const noexcept;  // the trampoline address callers use as "the original"

  private:
      friend std::expected<Hook, HookError> SetHook(PVOID* ppSystemFunction, PVOID pHookFunction);
      PVOID* ppSystemFunction_ = nullptr;  // null when not owning a hook (default-constructed or moved-from)
  };

  [[nodiscard]] std::expected<Hook, HookError> SetHook(PVOID* ppSystemFunction, PVOID pHookFunction);

  }  // namespace mhook
  ```

## Functions and Classes

- `mhook::HookError` — `enum class` with (at minimum) `SetHookFailed`, mirroring `Mhook_SetHook`'s single `BOOL` failure mode; extended only if the implementation in task 02 discovers a reason to distinguish failure causes (it currently cannot, since `Mhook_SetHook` returns a single `BOOL`).
- `mhook::Hook` — move-only RAII class; default-constructible (empty/non-owning state), owns the pointer-to-pointer slot (`ppSystemFunction_`) that `Mhook_Unhook` needs, exposes `OriginalFunction()` to retrieve the trampoline address a caller stores as "the original function."
- `mhook::SetHook(PVOID* ppSystemFunction, PVOID pHookFunction) -> std::expected<Hook, HookError>` — factory; declared here, implemented in task 02 by calling `Mhook_SetHook`.

## Constraints

- No implementation logic lands in this task — it is declarations and class shape only, so task 02's implementation diff is reviewable against an already-agreed interface.
- `Hook`'s private state must be sufficient for the destructor and `Mhook_Unhook` call in task 02 without needing any additional field beyond what's declared here (confirm during task 02 whether `ppSystemFunction_` alone suffices, given `Mhook_Unhook`'s signature takes `PVOID *ppHookedFunction`).
- `/W4 /WX` clean (declarations-only files can still trigger unused-parameter or missing-include warnings; verify clean compilation of the header standalone).

## Success criteria

- [ ] `mhook/include/mhook/mhook.hpp` exists with the declared shape above (or a documented, equivalent variant if task 02's implementation reveals a necessary adjustment — in which case this task's file is updated to match before task 02 closes).
- [ ] The header compiles standalone (included alone in a translation unit with no body yet implemented, using `= delete`/pure declarations) with no errors under `/W4 /WX`.
- [ ] `mhook::Hook` is confirmed move-only by a `static_assert(!std::is_copy_constructible_v<mhook::Hook>)` / `static_assert(std::is_move_constructible_v<mhook::Hook>)` pair.
