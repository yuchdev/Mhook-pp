# 02 - Implement the C++20 batch wrapper

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Implement task 01's declared `mhook::SetHooks`, calling only
`Mhook_SetHooks` from the C ABI and constructing one `mhook::Hook` per
successfully-installed entry, reusing milestone 0006's existing `Hook`
class unchanged in shape.

## Files

- **Modify** `mhook/include/mhook/mhook.hpp`:
  ```cpp
  namespace mhook {

  // Hook's constructor is private, accessible only to its declared
  // friends (milestone 0006). SetHooks needs the same access SetHook
  // already has, to wrap each of Mhook_SetHooks's installed entries in
  // its own owning Hook - this is the one change to Hook's existing
  // declaration this story makes:
  //
  //   friend std::expected<Hook, HookError> SetHook(PVOID*, PVOID);
  //   friend std::expected<std::vector<Hook>, HookError> SetHooks(std::span<const HookRequest>);
  //
  // (added alongside the existing SetHook friend declaration in Hook's
  // class body, not replacing it.)

  std::expected<std::vector<Hook>, HookError> SetHooks(std::span<const HookRequest> requests) {
      if (requests.empty()) {
          return std::vector<Hook>{};  // mirrors Mhook_SetHooks's own count==0 no-op contract
      }

      std::vector<MHOOK_ENTRY> rawEntries;
      rawEntries.reserve(requests.size());
      for (const auto& request : requests) {
          rawEntries.push_back(MHOOK_ENTRY{request.system_function, request.hook_function});
      }

      if (!Mhook_SetHooks(rawEntries.data(), rawEntries.size())) {
          return std::unexpected(HookError::SetHookFailed);
      }

      std::vector<Hook> hooks;
      hooks.reserve(requests.size());
      for (const auto& request : requests) {
          Hook hook;
          hook.ppSystemFunction_ = request.system_function;
          hooks.push_back(std::move(hook));
      }
      return hooks;
  }

  }  // namespace mhook
  ```
- **Modify** `mhook/CMakeLists.txt`: no new file if this lands header-only
  alongside milestone 0006's existing `mhook.hpp` placement (confirm
  whether milestone 0006 ultimately used a header-only `inline` function or
  a paired `mhook_cxx.cpp`, and match that choice here rather than
  introducing a second pattern).

## Functions and Classes

- `mhook::SetHooks` - implemented: converts `HookRequest`s to `MHOOK_ENTRY`
  values, calls `Mhook_SetHooks` exactly once, and on success constructs
  one owning `Hook` per request (each independently unhooking itself via
  `Hook`'s existing destructor if destroyed, with no shared/batch state
  between them).

## Constraints

- `SetHooks`'s body contains exactly one call to `Mhook_SetHooks` and no
  other hooking logic - each returned `Hook` is a plain, independent
  owner; there is no new "batch" ownership type, and destroying one
  returned `Hook` does not affect the others (each wraps exactly one
  `ppSystemFunction` slot, exactly like a `Hook` from `SetHook`).
- The one addition to `Hook`'s existing class body (the new `SetHooks`
  friend declaration) must not change `Hook`'s existing public interface,
  size, or any of its move/destructor semantics from milestone 0006 -
  verified by milestone 0006's existing wrapper tests continuing to pass
  unmodified.
- If `Mhook_SetHooks` returns `FALSE`, no `Hook` object is constructed at
  all (the C ABI call already unwound everything; the C++ layer must not
  attempt to construct owning wrappers over hooks that no longer exist).
- `/W4 /WX` and C++20 standard apply.

## Tests

Covered by this story's final task (03 - Tests).

## Success criteria

- [ ] `SetHooks`'s body contains exactly one call to `Mhook_SetHooks`.
- [ ] On success, the returned `std::vector<Hook>`'s size equals
      `requests.size()`, and each `Hook`'s `OriginalFunction()` reports the
      expected trampoline address for its corresponding request.
- [ ] On failure, the returned `std::expected` holds
      `HookError::SetHookFailed` and no `Hook` object was ever constructed.
- [ ] Destroying the returned vector (or moving individual `Hook`s out of
      it and destroying those) unhooks every entry correctly, verified by
      the tests in task 03.
- [ ] `mhook` target builds clean under `/W4 /WX`, and milestone 0006's
      existing `mhook::Hook`/`mhook::SetHook` tests continue to pass
      unmodified.
