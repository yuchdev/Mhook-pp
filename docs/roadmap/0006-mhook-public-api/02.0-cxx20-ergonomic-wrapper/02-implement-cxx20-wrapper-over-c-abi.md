# 02 - Implement the C++20 wrapper over the C ABI

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement task 01's declared `mhook::Hook` class and `mhook::SetHook` factory, calling only `Mhook_SetHook`/`Mhook_Unhook` from the finalized C ABI (`mhook.h`) — the destructor, move constructor/assignment, and `SetHook` factory body all land here.

## Files

- **Modify** `mhook/include/mhook/mhook.hpp` (filling in the bodies declared in task 01, or **Create** a paired `mhook/src/mhook_cxx.cpp` if the implementation is non-trivial enough to not be header-only `inline`):
  ```cpp
  namespace mhook {

  std::expected<Hook, HookError> SetHook(PVOID* ppSystemFunction, PVOID pHookFunction) {
      if (!Mhook_SetHook(ppSystemFunction, pHookFunction)) {
          return std::unexpected(HookError::SetHookFailed);
      }
      Hook hook;
      hook.ppSystemFunction_ = ppSystemFunction;
      return hook;
  }

  Hook::~Hook() {
      if (ppSystemFunction_ != nullptr) {
          Mhook_Unhook(ppSystemFunction_);
      }
  }

  Hook::Hook(Hook&& other) noexcept : ppSystemFunction_{std::exchange(other.ppSystemFunction_, nullptr)} {}

  Hook& Hook::operator=(Hook&& other) noexcept {
      if (this != &other) {
          if (ppSystemFunction_ != nullptr) {
              Mhook_Unhook(ppSystemFunction_);  // release whatever this Hook currently owns first
          }
          ppSystemFunction_ = std::exchange(other.ppSystemFunction_, nullptr);
      }
      return *this;
  }

  PVOID Hook::OriginalFunction() const noexcept {
      return ppSystemFunction_ != nullptr ? *ppSystemFunction_ : nullptr;
  }

  }  // namespace mhook
  ```
- **Modify** `mhook/CMakeLists.txt`: add `mhook.hpp` (and `mhook_cxx.cpp`, if introduced) to the `mhook` target.

## Functions and Classes

- `mhook::SetHook` — implemented: calls `Mhook_SetHook`, returns `std::unexpected(HookError::SetHookFailed)` on `FALSE`, otherwise returns a `Hook` owning `ppSystemFunction`.
- `mhook::Hook::~Hook`, `::Hook(Hook&&)`, `::operator=(Hook&&)`, `::OriginalFunction()` — implemented per the move-only, owns-at-most-one-hook contract from task 01.

## Constraints

- The destructor, move constructor, and move assignment operator must contain no call other than `Mhook_Unhook` (and, for move assignment, releasing a previously-owned hook before taking ownership of the moved-from one) — no direct Win32 call, no `mhook::detail` internal call.
- A moved-from `Hook` must have `ppSystemFunction_ == nullptr`, so its destructor is a no-op — verified by the tests in task 03.
- Self-move-assignment (`h = std::move(h)`) must not double-unhook or crash — the `this != &other` guard above exists specifically for this.
- `/W4 /WX` clean.

## Success criteria

- [ ] `mhook::SetHook`'s body contains exactly one call to `Mhook_SetHook` and no other hooking logic.
- [ ] `mhook::Hook`'s destructor/move operations contain at most one call to `Mhook_Unhook` per owned-hook release, and zero calls when not owning a hook.
- [ ] `mhook` target builds clean under `/W4 /WX` with the new implementation.
- [ ] Move semantics (ownership transfer, moved-from state is non-owning, self-move-assignment is safe) are verified by the unit tests landed in task 03.
