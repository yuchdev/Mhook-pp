# 01 - Add the e2e flag and self-check assertions

**Parent story:** [README.md](README.md)
**Status:** ✅ Complete

## Objective

Add `--e2e` command-line argument parsing to `mhook-test-app`, and a self-check code path that performs the same real hooking operations as the manual demo (real `NtOpenProcess` and Winsock calls via the real `mhook`/`disasm` libraries, no mocks) but asserts pass/fail programmatically instead of printing for a human: hook installation succeeds, the hooked call is observed to have fired via a side-channel, unhook restores the original, unhooked behavior, and the process exits `0` on success or a nonzero code with a clear stderr message on any failure.

## Files

- **Modify** `mhook-test-app/src/mhook-test-application.cpp` and **Create** `tests/e2e/mhook-test-app/src/e2e_self_check.cpp` plus `tests/e2e/mhook-test-app/include/mhook-test-app/e2e_self_check.h`: add `--e2e` argument handling in `main`, dispatching to a self-check entry point. The implementation originally landed under `mhook-test-app/` and moved during test centralization. Illustrative shape (spec sketch, not committed code):

  ```cpp
  int RunE2ESelfCheck() {
      std::atomic<int> hookFireCount{0};

      auto pOrigNtOpenProcess = /* resolve via GetProcAddress, as today */;
      mhook::Hook hook{reinterpret_cast<PVOID&>(pOrigNtOpenProcess),
                        reinterpret_cast<PVOID>(+[](/* ... */) {
                            // side-channel: record that the hook fired
                            // (captured hookFireCount incremented here)
                            return CallOriginal(/* ... */);
                        })};
      if (!hook) {
          std::cerr << "E2E FAIL: Mhook_SetHook failed for NtOpenProcess\n";
          return 1;
      }

      // Exercise the real API through the hook.
      ::NtOpenProcess(/* real arguments, as the manual demo already does */);

      if (hookFireCount.load() == 0) {
          std::cerr << "E2E FAIL: hooked NtOpenProcess did not fire\n";
          return 1;
      }

      hook.Unhook(); // or let ~Hook() run it; see story constraints on RAII timing
      hookFireCount.store(0);
      ::NtOpenProcess(/* same call again */);
      if (hookFireCount.load() != 0) {
          std::cerr << "E2E FAIL: original NtOpenProcess behavior not restored after unhook\n";
          return 1;
      }

      std::cout << "E2E PASS\n";
      return 0;
  }
  ```

- **Modify** `mhook-test-app/CMakeLists.txt`: only if a new source file is added; no new target (the self-check is a mode of the existing `mhook-test-app` executable, not a separate binary).

## Functions and Classes

- `RunE2ESelfCheck` (or equivalently named): performs the real hook/exercise/unhook/re-exercise sequence and returns a process exit code.
- `ParseCommandLine` (or inline in `main`): recognizes `--e2e` and dispatches to `RunE2ESelfCheck` instead of the manual demo path.
- A side-channel type (e.g. a file-scope `std::atomic<int>` counter, or a small struct) used by the hook callback to signal back to `RunE2ESelfCheck` that the hook fired — one-line purpose: make "did the hook actually run" observable without parsing console text.

## Constraints

- Must hook and exercise at least one real Windows API end-to-end (`NtOpenProcess` at minimum; Winsock calls may be included for parity with the manual demo, but are not required if `NtOpenProcess` alone gives a sufficient pass/fail signal).
- No mocks, fakes, or stubs anywhere in the `--e2e` path — every call goes through the real `mhook`/`disasm` libraries against the real OS API.
- Every failure path writes a specific, identifiable message to stderr before returning nonzero, so `ctest --output-on-failure` gives an actionable diagnosis.
- The `--e2e` path must not alter the default (no-argument) manual-demo path's behavior — argument parsing must be purely additive.

## Success criteria

- [ ] Running `mhook-test-app.exe --e2e` on a correctly functioning build prints a clear pass indicator and exits `0`.
- [ ] Running `mhook-test-app.exe` with no arguments still runs the unchanged manual demo mode from story 02.0.
- [ ] The self-check asserts, programmatically (not by human console inspection): (a) hook installation succeeded, (b) the hooked call was observed to fire, (c) unhook restored original behavior.
- [ ] Each assertion failure path writes a distinct, grep-able stderr message and returns a nonzero exit code.
