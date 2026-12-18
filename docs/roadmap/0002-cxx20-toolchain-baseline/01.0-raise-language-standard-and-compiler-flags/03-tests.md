# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 01.0 by proving all three targets build cleanly at C++20 with `/W4 /WX` (or the clang/MinGW equivalent) from a clean build directory, with zero errors and zero warnings, and that no program behavior changed as a side effect.

## Files

No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-02.

## Functions and Classes

N/A - build/verification task only.

## Tests

1. **Clean rebuild:** Delete `build/` entirely, run `cmake -S . -B build` then `cmake --build build --config Debug`, and confirm all three targets (`disasm`, `mhook`, `mhook-test-app`) build with zero warnings and zero errors.
2. **Standard confirmation:** Inspect the generated build files (e.g. `build/**/CMakeFiles/<target>.dir/flags.make` on a Makefile/Ninja generator, or the `.vcxproj` `<LanguageStandard>` element on the Visual Studio generator) to confirm `/std:c++20` (or `-std=c++20`) is actually passed to the compiler for each C++ target.
3. **Behavior parity:** Run the built `mhook-test-app` executable and diff its console output against the milestone 0001 baseline capture; confirm it is still byte-identical, proving the standard-and-warnings raise introduced no behavior change.

## Success criteria

- [ ] A clean `cmake --build build --config Debug` from scratch succeeds for all three targets with zero warnings, zero errors, on at least MSVC x64.
- [ ] The compiler invocation for each C++ target is confirmed to include the C++20 standard flag.
- [ ] `mhook-test-app`'s console output remains byte-identical to the milestone 0001 baseline.
