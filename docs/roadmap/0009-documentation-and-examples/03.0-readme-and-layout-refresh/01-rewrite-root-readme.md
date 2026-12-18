# 01 - Rewrite the root README

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite the "Repository layout" section of the root `README.md` to describe the post-rewrite structure: root-level `disasm/`, `disasm-pp/`, `mhook/`, `mhook-test-app/` targets (`disasm`/`mhook`/`mhook-test-app` each with `src/` + `include/{name}/`, established in milestone 0001; `disasm-pp` added by milestone 0004 as a new C++20 wrapper target), plus the new `examples/{c,cpp,rust}/` directories (story 02.0 of this milestone) and `docs/architecture/` (story 01.0 of this milestone). Remove every reference to the pre-rewrite `mhook/mhook-lib`, `mhook/disasm-lib`, and `test-application/` paths.

## Files

- **Modify** `README.md`: illustrative diff shape for the "Repository layout" section (spec sketch, not final prose):

  ```markdown
  <!-- Before (pre-rewrite, to be removed): -->
  ## Repository layout
  - `mhook/mhook-lib/` - the mhook library (mhook.cpp, mhook.h)
  - `mhook/disasm-lib/` - the vendored disassembler
  - `test-application/` - the mhook_example demo app

  <!-- After (post-rewrite): -->
  ## Repository layout
  - `disasm/` - the x86/x64 instruction decoder, built as the `disasm` static
    library target. `src/` + `include/disasm/` (C ABI `disasm.h` only — this
    library is vendored and unmodified beyond its milestone-0001 relocation;
    it is never ported to C++). See
    [docs/architecture/disasm.md](docs/architecture/disasm.md).
  - `disasm-pp/` - a thin C++20 wrapper over `disasm`'s C ABI, built as the
    `disasm-pp` static library target. `src/` + `include/disasm-pp/`
    (`disasmpp::Decode`, a `std::span`/`std::expected`-based decode surface).
    See [docs/architecture/disasm-pp.md](docs/architecture/disasm-pp.md).
  - `mhook/` - the hooking library, built as the `mhook` static library target.
    `src/` + `include/mhook/` (C ABI `mhook.h` and C++20 RAII wrapper
    `mhook.hpp`). See [docs/architecture/mhook.md](docs/architecture/mhook.md).
  - `mhook-test-app/` - the demo/end-to-end-test executable, built as the
    `mhook-test-app` target. Default invocation runs the manual demo; `--e2e`
    runs the project's one automated end-to-end test, registered with CTest
    as `mhook_e2e`. See
    [docs/architecture/mhook-test-app.md](docs/architecture/mhook-test-app.md).
  - `examples/` - minimal C, C++, and Rust usage examples against the public
    API. See `examples/c/README.md`, `examples/cpp/README.md`,
    `examples/rust/hook_example/README.md`.
  - `docs/architecture/` - per-library design documentation.
  - `docs/roadmap/` - the milestone/story/task planning hierarchy for this
    rewrite (see `docs/roadmap/README.md`).
  ```

## Functions and Classes

N/A - this task is documentation authorship; it introduces no new function, class, or type.

## Constraints

- Must not reference `mhook/mhook-lib`, `mhook/disasm-lib`, or `test-application/` anywhere in the rewritten section or elsewhere in `README.md` that this task touches.
- Links to the new architecture docs use plain relative paths from the repo root (since `README.md` itself lives at the repo root, `docs/architecture/mhook.md` is already a correct relative link from it — no leading slash is needed from a file already at the root, but use the leading-slash absolute form if consistency with `docs/roadmap/README.md`'s convention is preferred; pick one and apply it consistently within this file).
- Any other part of `README.md` that references the old layout (e.g. a "Building" section's example paths) must also be checked and updated in this task, not left for task 02 or 03 to catch.

## Success criteria

- [ ] `README.md`'s "Repository layout" section accurately lists `disasm/`, `disasm-pp/`, `mhook/`, `mhook-test-app/`, `examples/`, and `docs/architecture/` with correct one-line descriptions, and does not claim `disasm/` has a C++20 header.
- [ ] `grep -n 'mhook-lib\|disasm-lib\|test-application' README.md` returns zero matches.
- [ ] Every link added in this task resolves (verified in task 03's link-check pass).
