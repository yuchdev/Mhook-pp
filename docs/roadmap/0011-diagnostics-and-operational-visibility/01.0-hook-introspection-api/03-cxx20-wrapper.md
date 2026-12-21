# 03 - Add the C++20 wrapper

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add `mhook::Stats` and `mhook::GetStats()` to `mhook.hpp`, implemented
strictly by calling `Mhook_GetStats` — a plain struct return, not
`std::expected`, since the underlying call cannot fail.

## Files

- **Modify** `mhook/include/mhook/mhook.hpp`:
  ```cpp
  namespace mhook {

  /// @brief C++20-facing mirror of MHOOKS_STATS. Plain struct - GetStats()
  ///        cannot fail, so there is no error type to wrap it in (unlike
  ///        SetHook's std::expected<Hook, HookError>).
  struct Stats {
      std::size_t active_hook_count;
      std::size_t trampoline_blocks_allocated;
      std::size_t free_list_count;
      std::size_t trampoline_bytes_in_use;
  };

  [[nodiscard]] inline Stats GetStats() noexcept {
      MHOOKS_STATS raw{};
      Mhook_GetStats(&raw);
      return Stats{
          .active_hook_count = raw.ActiveHookCount,
          .trampoline_blocks_allocated = raw.TrampolineBlocksAllocated,
          .free_list_count = raw.FreeListCount,
          .trampoline_bytes_in_use = raw.TrampolineBytesInUse,
      };
  }

  }  // namespace mhook
  ```

## Functions and Classes

- `mhook::Stats` - plain, copyable, `snake_case`-field struct (matching this
  codebase's existing C++ naming for new C++20-only types, distinct from the
  C ABI's `PascalCase` `MHOOKS_STATS` fields).
- `mhook::GetStats() -> Stats` - the only logic is the one `Mhook_GetStats`
  call and the field-by-field copy into the C++-facing struct.

## Constraints

- `GetStats()`'s body contains exactly one call to `Mhook_GetStats` and no
  other logic beyond the struct-to-struct field copy.
- `noexcept` - `Mhook_GetStats` cannot throw (it is a C function) and this
  wrapper allocates nothing, so it is safe to mark `noexcept`.
- `/W4 /WX` and C++20 standard apply.

## Tests

Covered by this story's final task (04 - Tests): the C++20 wrapper is
exercised by at least one test case using `mhook::SetHook`/the RAII `Hook`
destructor instead of the raw C ABI, confirming the field-by-field copy is
correct end to end (not just that `Mhook_GetStats` itself works, which task
02 already covers).

## Success criteria

- [ ] `mhook::GetStats()` returns a `Stats` whose fields exactly match a
      concurrently-taken `MHOOKS_STATS` snapshot from `Mhook_GetStats`
      (field-for-field, no transformation beyond the copy).
- [ ] `mhook` target builds clean under `/W4 /WX` with `mhook.hpp`'s new
      declarations.
- [ ] `static_assert(std::is_trivially_copyable_v<mhook::Stats>)` holds,
      confirming no hidden ownership/resource semantics crept into the
      struct.
