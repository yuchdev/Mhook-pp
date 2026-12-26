# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out the C++20 batch wrapper story with tests proving `mhook::SetHooks`
correctly installs and owns N real hooks, correctly reports the
all-or-nothing failure case, and that destroying the returned
`std::vector<Hook>` unhooks everything - extending milestone 0006 story
03.0's existing "real, in-process hook via the C++20 wrapper" integration
pattern to the batch case.

## Files

- **Create** `tests/integration/mhook/mhook_sethooks_cxx_integration_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.hpp>

  namespace mhook::test {
  namespace {

  TEST(MhookSetHooksCxxIntegration, InstallsNHooksAndOwnsThemViaRaii) {
      PVOID targetA = /* a real, hookable function */;
      PVOID targetB = /* a second, distinct real, hookable function */;

      std::vector<mhook::HookRequest> requests{
          {&targetA, /* HookFnA */},
          {&targetB, /* HookFnB */},
      };

      {
          auto result = mhook::SetHooks(requests);
          ASSERT_TRUE(result.has_value());
          EXPECT_EQ(result->size(), 2u);
          // ... call through targetA/targetB, assert each hook's own
          //     effect is observed ...
      }  // result's vector<Hook> destroyed here - both hooks removed

      // ... call through targetA/targetB again, assert original behavior
      //     restored for both ...
  }

  TEST(MhookSetHooksCxxIntegration, AllOrNothingFailureReturnsUnexpectedAndInstallsNothing) {
      PVOID targetA = /* a real, hookable function */;
      PVOID targetB = targetA;  // deliberate collision - same resolved target

      std::vector<mhook::HookRequest> requests{
          {&targetA, /* HookFnA */},
          {&targetB, /* HookFnB - rejected: same target as the first entry */},
      };

      auto result = mhook::SetHooks(requests);
      ASSERT_FALSE(result.has_value());
      EXPECT_EQ(result.error(), mhook::HookError::SetHookFailed);

      // ... call through the real function targetA/targetB point to,
      //     assert original (unhooked) behavior - nothing was left
      //     installed ...
  }

  }  // namespace
  }  // namespace mhook::test
  ```
- **Modify** `tests/unit/mhook/CMakeLists.txt`: add the new test file.

## Functions and Classes

N/A - this task adds test code only.

## Tests

- `MhookSetHooksCxxIntegration.InstallsNHooksAndOwnsThemViaRaii` - real,
  in-process batch install through the C++20 wrapper, proving both hooks
  fire correctly and the RAII vector's destruction unhooks both.
- `MhookSetHooksCxxIntegration.AllOrNothingFailureReturnsUnexpectedAndInstallsNothing`
  - the wrapper-level proof of the all-or-nothing contract, mirroring
  story 01.0's C-ABI-level equivalent test.

## Success criteria

- [ ] Both tests pass using the real C ABI (through the C++20 wrapper) and
      real OS hooking.
- [ ] The RAII vector's scope-exit destruction is confirmed to unhook every
      entry (verified by observing original behavior restored immediately
      after the enclosing scope ends, with no explicit unhook call made by
      the test).
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`, picked up by the
      existing CI workflow with no new CI work needed.
- [ ] Milestone `0013-batch-hooking-api/status.md`'s `## Current status`
      table row for Story 02.0 is updated to `✅ Complete` once this gate
      passes.
