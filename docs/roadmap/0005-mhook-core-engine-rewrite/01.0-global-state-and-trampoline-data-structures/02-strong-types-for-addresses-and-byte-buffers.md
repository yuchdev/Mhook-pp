# 02 - Strong types for addresses and byte buffers

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Replace `MHOOKS_TRAMPOLINE`'s raw `BYTE[32]` buffer fields (`codeJumpToHookFunction`, `codeTrampoline`, `codeUntouched`, per `ARCHITECTURE.md` §3) with `std::array<std::byte, MHOOKS_MAX_CODE_BYTES>`, and introduce strong/distinct address types (a tagged wrapper, or at minimum a set of non-interchangeable type aliases enforced via a thin wrapper struct) so that `pSystemFunction`, `pHookFunction`, and a trampoline's own address are not silently assignable to one another as bare `PVOID` the way they are today. This directly targets the kind of accidental pointer-arithmetic bug the milestone's plan calls out as a risk in hand-written address math.

## Files

- **Modify** `mhook/src/mhook.cpp` (or the internal header from task 01, if introduced): rewrite the `MHOOKS_TRAMPOLINE` struct.
  ```cpp
  namespace mhook::detail {

  template <typename Tag>
  class Address {
  public:
      constexpr Address() noexcept = default;
      constexpr explicit Address(std::byte* p) noexcept : ptr_{p} {}

      [[nodiscard]] constexpr std::byte* get() const noexcept { return ptr_; }
      [[nodiscard]] constexpr explicit operator bool() const noexcept { return ptr_ != nullptr; }

  private:
      std::byte* ptr_ = nullptr;
  };

  struct SystemFunctionTag {};
  struct HookFunctionTag {};
  struct TrampolineTag {};

  using SystemFunctionAddress = Address<SystemFunctionTag>;
  using HookFunctionAddress   = Address<HookFunctionTag>;
  using TrampolineAddress     = Address<TrampolineTag>;

  inline constexpr std::size_t kMaxCodeBytes = 32;  // was MHOOKS_MAX_CODE_BYTES
  inline constexpr std::size_t kMaxRips = 4;         // was MHOOKS_MAX_RIPS

  struct Trampoline {
      SystemFunctionAddress pSystemFunction;
      std::size_t cbOverwrittenCode = 0;
      HookFunctionAddress pHookFunction;
      std::array<std::byte, kMaxCodeBytes> codeJumpToHookFunction{};
      std::array<std::byte, kMaxCodeBytes> codeTrampoline{};
      std::array<std::byte, kMaxCodeBytes> codeUntouched{};
      Trampoline* pPrevTrampoline = nullptr;
      Trampoline* pNextTrampoline = nullptr;
  };

  }  // namespace mhook::detail
  ```
- **Modify** every `mhook.cpp` function that previously read/wrote `MHOOKS_TRAMPOLINE`'s `BYTE[32]` fields via raw pointer arithmetic (e.g. `memcpy` into `codeTrampoline`) to instead operate on the `std::array`'s `.data()`/iterators or, where a view is more appropriate, a `std::span<std::byte>` over the array.

## Functions and Classes

- `mhook::detail::Address<Tag>` — tagged-pointer wrapper template; `SystemFunctionAddress`, `HookFunctionAddress`, `TrampolineAddress` are its three instantiations, each a distinct type so a value of one cannot be assigned to a variable of another without an explicit, visible conversion.
- `mhook::detail::Trampoline` — rewritten `MHOOKS_TRAMPOLINE`, field names preserved where practical for reviewability against the original, byte-buffer fields now `std::array<std::byte, kMaxCodeBytes>`.
- `kMaxCodeBytes`, `kMaxRips` — `constexpr` replacements for the `#define MHOOKS_MAX_CODE_BYTES 32` / `#define MHOOKS_MAX_RIPS 4` macros.

## Constraints

- The strong address types must not add runtime overhead over a raw pointer in a release build — the wrapper's `get()`/`operator bool()` must be trivially inlinable, verified by the implementing agent checking generated code is not materially larger, though no specific codegen test is mandated here.
- `std::array` replaces `BYTE[32]` with the exact same byte count (`MHOOKS_MAX_CODE_BYTES`/`kMaxCodeBytes` = 32) — no buffer is resized as part of this task; `ARCHITECTURE.md` §9's note that the 32-byte size is not checked at runtime for how much a copied prologue plus a 14-byte jump needs is **not** addressed by this task (it is out of scope here — flag it as a candidate for a future task if the implementing session judges it necessary, but do not silently change the buffer size).
- Existing struct field order and (to the extent practical) size/alignment should not change in a way that breaks any code outside `mhook.cpp` that assumes `MHOOKS_TRAMPOLINE`'s layout — confirm nothing outside `mhook.cpp` depends on this struct's layout (it should be fully internal; the public API never exposes it) before finalizing field order changes.
- `/W4 /WX` clean.

## Success criteria

- [ ] `Trampoline`'s three code-buffer fields are `std::array<std::byte, kMaxCodeBytes>`, not raw `BYTE[32]`.
- [ ] `SystemFunctionAddress`, `HookFunctionAddress`, `TrampolineAddress` are distinct types; a test (landed in task 03) attempting to assign one to another fails to compile (verified via a `static_assert(!std::is_convertible_v<...>)` check or an intentionally-commented-out negative compile case documented in the test file).
- [ ] `mhook` target builds clean under `/W4 /WX`.
- [ ] No change to `MHOOKS_MAX_CODE_BYTES`'s (32) or `MHOOKS_MAX_RIPS`'s (4) effective numeric value.
