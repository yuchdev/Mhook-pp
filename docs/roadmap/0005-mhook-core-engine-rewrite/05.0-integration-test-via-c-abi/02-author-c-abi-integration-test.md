# 02 - Author the C ABI integration test

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write the integration test itself, hooking the target function chosen in task 01 through the raw C ABI (`Mhook_SetHook`/`Mhook_Unhook` directly, no wrapper — milestone 0006's C++20 wrapper does not exist yet at this point in the roadmap, and this test does not need it, since the C ABI's signature never changes), calling it, asserting the hook fired, unhooking, and asserting the original behavior is restored. This is the first point in the roadmap where `Mhook_SetHook` actually patches live, executing code in the test process and a thread runs through the resulting trampoline for real.

This content was originally sketched under milestone 0006 (as `03.0-integration-tests-real-in-process-hooking/01-integration-test-c-api.md`) before the roadmap was reworked to pull C ABI integration coverage forward into this milestone, since the C ABI itself is already fully rewritten and stable by the end of story 04.0 — it does not need milestone 0006's new wrapper to exist first.

## Files

- **Create** `mhook/tests/integration/mhook_c_abi_integration_test.cpp` (or the equivalent standalone-executable source file, per task 01's judgment call):
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.h>

  namespace {

  int g_originalCallCount = 0;
  int g_hookCallCount = 0;

  // A locally-defined, statically-linked, __declspec(noinline) function —
  // or the well-known Windows API chosen in task 01 — specifically so
  // hooking it has no side effect beyond what this test observes, and so
  // it is definitely not inlined away by the optimizer.
  __declspec(noinline) int TargetFunction(int x) {
      ++g_originalCallCount;
      return x * 2;
  }

  using TargetFunctionPtr = int (*)(int);
  TargetFunctionPtr TrueTargetFunction = TargetFunction;

  int HookFunction(int x) {
      ++g_hookCallCount;
      return TrueTargetFunction(x) + 1;  // calls through the trampoline to the real original
  }

  }  // namespace

  TEST(MhookCAbiIntegrationTest, InstallsCallsAndRemovesRealHook) {
      g_originalCallCount = 0;
      g_hookCallCount = 0;

      PVOID original = reinterpret_cast<PVOID>(TargetFunction);
      ASSERT_TRUE(Mhook_SetHook(&original, reinterpret_cast<PVOID>(HookFunction)));
      TrueTargetFunction = reinterpret_cast<TargetFunctionPtr>(original);  // now points at the trampoline

      int result = TargetFunction(21);  // the patched entry point now jumps to HookFunction

      EXPECT_EQ(g_hookCallCount, 1);
      EXPECT_EQ(g_originalCallCount, 1);  // HookFunction called through to the real original via the trampoline
      EXPECT_EQ(result, 21 * 2 + 1);

      PVOID hooked = reinterpret_cast<PVOID>(TargetFunction);
      ASSERT_TRUE(Mhook_Unhook(&hooked));

      g_hookCallCount = 0;
      g_originalCallCount = 0;
      int restoredResult = TargetFunction(21);

      EXPECT_EQ(g_hookCallCount, 0);       // hook no longer fires
      EXPECT_EQ(g_originalCallCount, 1);   // original behavior restored
      EXPECT_EQ(restoredResult, 21 * 2);
  }
  ```
- **Modify** `mhook/tests/CMakeLists.txt`: wire the new file into whichever target task 01 chose — either add it as another source of the existing `mhook_tests` executable, or declare a new standalone executable target (mirroring `win32_api_teardown_test`'s `add_executable`/`add_test(NAME ... COMMAND ...)` pattern) and build with `-DMHOOK_BUILD_TESTS=ON`.

## Functions and Classes

- `TargetFunction`, `HookFunction`, `TrueTargetFunction` — test-local doubles, not production code; chosen as safe, side-effect-free (beyond local counters) hookable targets per task 01's decision.
- No new production function or class is introduced.

## Constraints

- `Mhook_SetHook`/`Mhook_Unhook` are called exactly as a real consumer would — no test-only bypass, no mocking.
- The target function must be `__declspec(noinline)` (or an equivalent compiler barrier) if a local function was chosen in task 01, to guarantee it has real, patchable machine code at a stable address rather than being inlined away.
- The test must restore the original, unhooked behavior before the test body returns — explicit `Mhook_Unhook` at the end of the test, not relying on process exit, since other tests may run afterward in the same binary (if task 01 chose the `mhook_tests`-integration route) or the same CTest invocation.
- `/W4 /WX` clean.

## Success criteria

- [ ] `MhookCAbiIntegrationTest.InstallsCallsAndRemovesRealHook` passes: the hook fires exactly once while installed, the original is called through the trampoline exactly once per hooked call, and after `Mhook_Unhook` the original behavior (no hook firing, correct return value) is fully restored.
- [ ] The test exercises a real `VirtualProtect`-patched function in the actual test process — not a mock, not a simulated address space.
- [ ] The test builds and registers with CTest per task 01's chosen isolation approach, built only when `-DMHOOK_BUILD_TESTS=ON` is passed to CMake.
