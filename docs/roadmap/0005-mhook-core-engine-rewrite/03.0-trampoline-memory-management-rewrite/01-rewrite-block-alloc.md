# 01 - Rewrite BlockAlloc

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite `BlockAlloc` — per `ARCHITECTURE.md` §5, the function that reserves and commits one `PAGE_EXECUTE_READWRITE` block (sized `max(allocation granularity, 4096)`), starting at the target address rounded down to the block size and probing outward in a spiral (−1, +1, −2, +2, … blocks) using `VirtualQuery` to skip non-free regions, then carving the block into `Trampoline` entries chained into a free list — into C++20, routing its `VirtualAlloc`/`VirtualQuery` calls through the milestone-0003 `IWin32Api` seam so the probing logic becomes deterministically testable.

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  namespace mhook::detail {

  [[nodiscard]] std::optional<std::span<Trampoline>> BlockAlloc(
      IWin32Api& winApi, std::byte* pTargetAddress, std::size_t blockSize) noexcept {
      std::byte* base = /* pTargetAddress rounded down to blockSize */;
      for (std::ptrdiff_t spiralStep = 0; /* bounded spiral search */; ) {
          std::byte* candidate = /* base + spiralStep * blockSize, alternating -1,+1,-2,+2,... */;
          MEMORY_BASIC_INFORMATION mbi{};
          if (winApi.VirtualQuery(candidate, &mbi, sizeof(mbi)) == 0) {
              continue;  // or abort the spiral per the original's bound, confirmed at implementation time
          }
          if (mbi.State != MEM_FREE) {
              continue;  // skip non-free regions, as the original does
          }
          void* block = winApi.VirtualAlloc(candidate, blockSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
          if (block != nullptr) {
              // Carve `block` into Trampoline-sized entries, chain them into a
              // free list, and return a span over the new entries.
              return /* span over carved entries */;
          }
      }
      return std::nullopt;  // spiral exhausted its search bound with no usable block
  }

  }  // namespace mhook::detail
  ```
- **Modify** the call site in `TrampolineAlloc` (task 02) to pass the `IWin32Api&` instance through.

## Functions and Classes

- `mhook::detail::BlockAlloc(IWin32Api& winApi, std::byte* pTargetAddress, std::size_t blockSize) -> std::optional<std::span<Trampoline>>` — rewritten, same spiral search order and same `VirtualQuery`-based free-region filtering, now calling through the `IWin32Api` seam instead of the raw Win32 functions directly, returning `std::nullopt` instead of a null pointer on exhaustion.

## Constraints

- The spiral probing order (−1, +1, −2, +2, …) and its search bound (however the original limits the spiral — confirm the exact bound in the current `mhook.cpp` during implementation; it must not become unbounded in the rewrite) are preserved exactly.
- All Win32 calls this function makes (`VirtualAlloc`, `VirtualQuery`) go through the injected `IWin32Api&`, with no direct Win32 API call remaining in this function's body, so story 04.0's and this story's own tests can substitute `FakeWin32Api`.
- The carved block's entry count and per-entry layout must match the pre-rewrite behavior (same number of `Trampoline`-sized slots per block, same chaining into a free list).
- `/W4 /WX` clean.

## Success criteria

- [ ] `BlockAlloc` contains no direct `VirtualAlloc`/`VirtualQuery` call — both go through `IWin32Api&`.
- [ ] A mock test (landed in task 03) using `FakeWin32Api` proves the spiral search visits candidate addresses in the documented −1,+1,−2,+2,… order and stops at the first address `FakeWin32Api` reports as free and successfully allocatable.
- [ ] `mhook` target builds clean under `/W4 /WX`.
