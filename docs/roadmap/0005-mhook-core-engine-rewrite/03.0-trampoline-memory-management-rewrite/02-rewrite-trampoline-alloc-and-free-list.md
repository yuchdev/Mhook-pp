# 02 - Rewrite TrampolineAlloc and free-list bookkeeping

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite `TrampolineAlloc` (computes the `[pLower, pUpper]` window around the target, shifted by `DisassembleAndSkip`'s `limitUp`/`limitDown`, scans the free list via `FindTrampolineInRange`, calls `BlockAlloc` if nothing fits, then prepends the result to `g_pHooks`, per `ARCHITECTURE.md` §5) and `TrampolineFree` (unlinks from `g_pHooks`; only a never-used trampoline returns to the free list, per §5 and §7 step 5) into C++20 — **and fix the known free-list-overwrite bug** (`ARCHITECTURE.md` §9: `g_pFreeList` is overwritten by `BlockAlloc`'s result, dropping prior entries if `BlockAlloc` fails) as part of this rewrite.

## Files

- **Modify** `mhook/src/mhook.cpp`:
  ```cpp
  namespace mhook::detail {

  [[nodiscard]] Trampoline* FindTrampolineInRange(std::byte* pLower, std::byte* pUpper) noexcept {
      // Scans g_pFreeList for an entry whose address falls in [pLower, pUpper]. Unchanged search logic.
  }

  [[nodiscard]] std::optional<Trampoline*> TrampolineAlloc(
      IWin32Api& winApi, std::byte* pTarget, std::ptrdiff_t limitUp, std::ptrdiff_t limitDown) noexcept {
      auto [pLower, pUpper] = /* computed window, shifted by limitUp/limitDown, per ARCHITECTURE.md §5 */;
      if (Trampoline* found = FindTrampolineInRange(pLower, pUpper)) {
          Unlink(g_pFreeList, found);
          Link(g_pHooks, found);
          return found;
      }
      // FIX (ARCHITECTURE.md §9): do not unconditionally replace g_pFreeList with
      // BlockAlloc's result. Append the newly carved entries to the existing free
      // list instead of overwriting it, so a failed or partial BlockAlloc call
      // never drops pre-existing free-list entries.
      auto newEntries = BlockAlloc(winApi, pTarget, kBlockSize);
      if (!newEntries) {
          return std::nullopt;  // g_pFreeList is untouched — the fix's key property
      }
      AppendToFreeList(g_pFreeList, *newEntries);  // append, never assign/overwrite
      if (Trampoline* found = FindTrampolineInRange(pLower, pUpper)) {
          Unlink(g_pFreeList, found);
          Link(g_pHooks, found);
          return found;
      }
      return std::nullopt;
  }

  void TrampolineFree(Trampoline* pTrampoline, bool wasUsed) noexcept {
      Unlink(g_pHooks, pTrampoline);
      if (!wasUsed) {
          Link(g_pFreeList, pTrampoline);  // only a never-used trampoline is recycled
      }
      // A used trampoline (wasUsed == true, e.g. called from Mhook_Unhook per
      // ARCHITECTURE.md §7 step 5) is intentionally leaked — never linked anywhere.
  }

  }  // namespace mhook::detail
  ```

## Functions and Classes

- `mhook::detail::FindTrampolineInRange(std::byte* pLower, std::byte* pUpper) -> Trampoline*` — unchanged search semantics, rewritten onto the new `Trampoline`/address types.
- `mhook::detail::TrampolineAlloc(IWin32Api& winApi, std::byte* pTarget, std::ptrdiff_t limitUp, std::ptrdiff_t limitDown) -> std::optional<Trampoline*>` — rewritten; **fixed** to append `BlockAlloc`'s new entries to `g_pFreeList` rather than overwrite it, so a `BlockAlloc` failure (or partial success) can never drop pre-existing free-list entries.
- `mhook::detail::TrampolineFree(Trampoline* pTrampoline, bool wasUsed)` — rewritten `TrampolineFree(..., BOOL bUsed)`; preserves the leaked-trampoline design exactly (a used trampoline is unlinked from `g_pHooks` and never linked anywhere else).

## Constraints

- The free-list-overwrite fix must not change `TrampolineAlloc`'s *success-path* behavior at all — only the failure/partial-failure path changes (pre-existing free-list entries survive a `BlockAlloc` failure that would previously have dropped them).
- The leaked-trampoline design is not touched: `TrampolineFree(pTrampoline, /*wasUsed=*/true)` must still never return the trampoline to any list.
- `[pLower, pUpper]` window computation (base ±2 GB window shifted by `limitUp`/`limitDown`) must produce the same numeric bounds as the pre-rewrite implementation for the same inputs.
- `/W4 /WX` clean.

## Tests

- The regression test specifically proving the free-list-overwrite fix (a `BlockAlloc` failure must leave pre-existing `g_pFreeList` entries intact) is written and run as part of this story's closeout task, [03-tests.md](03-tests.md) — not duplicated here — but this task is not considered done until that regression test, once written, passes against this task's implementation.

## Success criteria

- [ ] `TrampolineAlloc` appends newly carved free-list entries rather than overwriting `g_pFreeList`, verified by the regression test in [03-tests.md](03-tests.md).
- [ ] `TrampolineFree`'s leaked-trampoline behavior (never-used -> free list; used -> unlinked and leaked) is unchanged from the pre-rewrite implementation, verified by unit tests in task 03.
- [ ] `mhook` target builds clean under `/W4 /WX`.
