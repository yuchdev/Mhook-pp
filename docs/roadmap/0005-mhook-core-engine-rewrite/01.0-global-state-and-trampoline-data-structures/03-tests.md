# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 01.0 with unit tests of the rewritten `Trampoline` struct's invariants and the RAII critical-section wrapper, in isolation, with no OS calls beyond the critical section itself (no `VirtualAlloc`/`VirtualQuery`/Toolhelp — those are stories 03.0/04.0's concern).

## Files

- **Create** `mhook/tests/trampoline_struct_tests.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include "mhook_internal.hpp"  // or wherever Trampoline/Address/CriticalSection land

  TEST(TrampolineStructTests, DefaultConstructedTrampolineHasNullAddresses) {
      mhook::detail::Trampoline t;
      EXPECT_FALSE(static_cast<bool>(t.pSystemFunction));
      EXPECT_FALSE(static_cast<bool>(t.pHookFunction));
  }

  TEST(TrampolineStructTests, CodeBuffersAreExactlyMaxCodeBytesLong) {
      mhook::detail::Trampoline t;
      EXPECT_EQ(t.codeJumpToHookFunction.size(), mhook::detail::kMaxCodeBytes);
      EXPECT_EQ(t.codeTrampoline.size(), mhook::detail::kMaxCodeBytes);
      EXPECT_EQ(t.codeUntouched.size(), mhook::detail::kMaxCodeBytes);
  }

  static_assert(!std::is_convertible_v<mhook::detail::SystemFunctionAddress, mhook::detail::HookFunctionAddress>,
                "distinct address types must not be implicitly interconvertible");

  TEST(CriticalSectionTests, SerializesConcurrentIncrements) {
      mhook::detail::CriticalSection cs;
      int counter = 0;
      auto increment = [&] {
          for (int i = 0; i < 100000; ++i) {
              std::scoped_lock lock{cs};
              ++counter;
          }
      };
      std::thread t1(increment), t2(increment);
      t1.join();
      t2.join();
      EXPECT_EQ(counter, 200000);
  }
  ```
- **Modify** `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt`: add the new test file to `mhook_tests`.

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `TrampolineStructTests.DefaultConstructedTrampolineHasNullAddresses` — a default-constructed `Trampoline`'s three address fields are all null/falsy.
- `TrampolineStructTests.CodeBuffersAreExactlyMaxCodeBytesLong` — each of the three code buffers is exactly `kMaxCodeBytes` (32) long.
- A `static_assert` (compile-time, not a runtime `TEST`) proving `SystemFunctionAddress`/`HookFunctionAddress`/`TrampolineAddress` are not implicitly interconvertible.
- `CriticalSectionTests.SerializesConcurrentIncrements` — a real-thread test (using `std::thread`, not the `IWin32Api` seam, since this is testing the RAII wrapper's correctness against the actual OS primitive, not mocking it) proving the lock serializes access with no lost updates across two threads incrementing a shared counter 100,000 times each.

## Success criteria

- [ ] All listed `TEST`s pass; the `static_assert` compiles (i.e., the negative-convertibility check holds).
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`.
- [ ] No test in this file performs any `VirtualAlloc`, `VirtualQuery`, or Toolhelp call — confirmed by inspection, since this story is explicitly scoped to data-structure invariants only.
- [ ] Story 01.0's row in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
