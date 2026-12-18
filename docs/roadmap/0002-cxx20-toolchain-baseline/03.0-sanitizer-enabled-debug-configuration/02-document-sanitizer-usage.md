# 02 - Document sanitizer usage

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write `docs/dev/sanitizers.md` explaining what `MHOOK_ENABLE_ASAN` does, how to configure and build with it, what its runtime output looks like and how to interpret a finding, and an honest note that MSVC does not provide a separate UndefinedBehaviorSanitizer (so this project's sanitizer coverage is ASan-only, not the ASan+UBSan pairing common on clang/GCC toolchains).

## Files

- **Create** `docs/dev/sanitizers.md`:
  ```markdown
  # Sanitizers

  MhookPlus is a Windows/MSVC-only project (see `CLAUDE.md`). MSVC provides
  AddressSanitizer (ASan) support via `/fsanitize=address`; it does not ship a
  separate UndefinedBehaviorSanitizer, so this project's sanitizer coverage is
  ASan only.

  ## Enabling ASan

  \`\`\`
  cmake -S . -B build-asan -DMHOOK_ENABLE_ASAN=ON
  cmake --build build-asan --config Debug
  \`\`\`

  This applies `/fsanitize=address` to the Debug configuration of all three
  targets (`disasm`, `mhook`, `mhook-test-app`). The option defaults to `OFF`
  and has no effect on Release builds or on non-MSVC generators.

  ## Interpreting findings

  Run the built `mhook-test-app` executable from `build-asan`. A memory-safety
  violation (heap buffer overflow, use-after-free, stack buffer overflow) is
  reported to stderr with a stack trace and a classification
  (`heap-buffer-overflow`, etc.) before the process aborts. A clean run
  produces the same console output as the non-ASan build.

  ASan is especially relevant to `mhook.cpp`'s thread-suspension and
  trampoline-allocation code (see `ARCHITECTURE.md`), which milestone 0003's
  `IWin32Api` mocking seam and milestone 0005's rewrite will exercise under
  mock-driven unit tests; running those tests under an ASan-enabled Debug
  build is the intended way to catch a memory-safety regression early.
  ```

## Functions and Classes

N/A - documentation only; no source code is created or modified.

## Constraints

- Must not overstate sanitizer coverage — explicitly state that UBSan is not available under MSVC, rather than implying full ASan+UBSan parity with a clang/GCC toolchain, since this is a factual claim about the project's actual Windows-only toolchain per `CLAUDE.md`.
- Must reference the exact option name `MHOOK_ENABLE_ASAN` and the exact flag `/fsanitize=address`, matching task 01's implementation precisely, so the doc cannot drift from the config it describes.
- Keep the doc scoped to usage instructions and interpretation guidance — it is not the place to list every known finding; any ASan finding surfaced incidentally during this story's own verification is recorded in this milestone's `status.md` notes, not inline in this usage doc.

## Tests

Follow the doc's own instructions verbatim (the exact `cmake`/`cmake --build` commands shown) on a Windows/MSVC host and confirm they work exactly as written, with no missing step.

## Success criteria

- [ ] `docs/dev/sanitizers.md` exists and its command examples are copy-paste runnable.
- [ ] The doc explicitly states MSVC's lack of a separate UBSan, rather than silently omitting or overclaiming it.
- [ ] The doc's described option name and flag match task 01's actual `CMakeLists.txt` wiring exactly.
