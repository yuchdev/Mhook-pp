# 01 - Design the SetHooks wrapper shape

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Design - as declarations added to `mhook.hpp`, implementation deferred to
task 02 - `mhook::HookRequest` and `mhook::SetHooks`'s signature, matching
milestone 0006's `mhook::Hook`/`mhook::SetHook` style exactly.

## Files

- **Modify** `mhook/include/mhook/mhook.hpp` (declarations only in this
  task):
  ```cpp
  #include <span>
  #include <vector>

  namespace mhook {

  /// @brief One hook request for SetHooks - the C++20-facing mirror of
  ///        MHOOK_ENTRY, mirroring SetHook's existing (PVOID*, PVOID)
  ///        parameter pair.
  struct HookRequest {
      PVOID *system_function;
      PVOID hook_function;
  };

  /// @brief Installs every request in requests under exactly one
  ///        suspend-all/resume-all pass (Mhook_SetHooks), returning
  ///        ownership of every installed Hook on success.
  ///
  /// All-or-nothing, exactly as Mhook_SetHooks: on failure, returns
  /// unexpected(HookError::SetHookFailed) and zero hooks from this call
  /// remain active (the underlying Mhook_SetHooks call already unwound
  /// them) - there is nothing partial to express, reusing the same
  /// HookError SetHook's single-hook overload already uses.
  [[nodiscard]] std::expected<std::vector<Hook>, HookError> SetHooks(std::span<const HookRequest> requests);

  }  // namespace mhook
  ```

## Functions and Classes

- `mhook::HookRequest` - plain struct, two fields, the C++20-facing mirror
  of `MHOOK_ENTRY`, following this header's existing `snake_case` field
  convention (established by `mhook::Stats` in milestone 0011).
- `mhook::SetHooks(std::span<const HookRequest>) -> std::expected<std::vector<Hook>, HookError>`
  - declared here, implemented in task 02.

## Constraints

- No implementation logic lands in this task - declarations only.
- `std::span<const HookRequest>` (not `std::vector<HookRequest>&` or a raw
  pointer+count pair) is the parameter type, following modern C++20
  idiom and letting a caller pass a `std::vector`, `std::array`, or
  C array without an extra copy or conversion.
- The return type reuses `mhook::HookError` from milestone 0006's
  `mhook.hpp` verbatim - this task does not add a new error enum.
- `/W4 /WX` clean; the header must compile standalone.

## Success criteria

- [ ] `mhook/include/mhook/mhook.hpp` declares `HookRequest` and
      `SetHooks` exactly as above (or a documented equivalent if task 02's
      implementation reveals a necessary adjustment).
- [ ] The header compiles standalone under `/W4 /WX` with the declaration
      alone.
- [ ] `static_assert(std::is_trivially_copyable_v<mhook::HookRequest>)`
      holds, confirming it stays a plain data struct like `MHOOK_ENTRY`.
