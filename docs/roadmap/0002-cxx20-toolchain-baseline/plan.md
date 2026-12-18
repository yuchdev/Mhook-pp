# Milestone 0002 - C++20 Toolchain and Quality-Gate Baseline

This milestone turns on the build-quality gates — warning levels, static analysis, and sanitizers — across all three root-level targets established by milestone 0001 (`disasm`, `mhook`, `mhook-test-app`), and raises the language standard to C++20 for the two C++ targets, `mhook` and `mhook-test-app`, before any logic rewrite begins. `disasm` is permanently excluded from the C++20 standard requirement: it is a pure-C vendored library and stays that way forever, so it never needs `target_compile_features(... cxx_std_20)` — any C++20 idioms around disassembly live entirely in the new `disasm-pp` target instead (milestone 0004). This milestone does not change a single line of program logic: it only changes compiler flags, CMake standard settings, and the `.clang-format`/`.clang-tidy` configuration that already exists at repo root.

Sequencing this before milestones 0004-0007 (the disasm-pp wrapper library, mhook core engine rewrite, public API, and test-app rewrite) means those milestones can write idiomatic C++20 from their very first commit instead of retrofitting standard-version and warning-level changes into an already-in-flight rewrite. It also means milestone 0008's CI pipeline inherits a baseline that already builds warning-free, rather than having to special-case a transition period.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-raise-language-standard-and-compiler-flags/README.md) | Raise language standard and compiler flags | Toolchain | `mhook` and `mhook-test-app` build at C++20 (`disasm` permanently excluded); all 3 targets build with `/W4 /WX` (or `-Wall -Wextra -Werror`) |
| [02.0](./02.0-static-analysis-and-formatting-gate-alignment/README.md) | Static analysis and formatting gate alignment | Toolchain | `.clang-format`/`.clang-tidy` updated for C++20; check scripts added |
| [03.0](./03.0-sanitizer-enabled-debug-configuration/README.md) | Sanitizer-enabled debug configuration | Toolchain | Opt-in ASan/UBSan Debug config documented |

## Rationale

Without this milestone, every later rewrite story would have to decide its own language standard and warning posture ad hoc, producing an inconsistent codebase across the disasm-pp wrapper library (0004), the mhook core engine rewrite (0005), the public API (0006), and the test app (0007). Raising the bar once, here, against the already-restructured-but-not-yet-rewritten tree from milestone 0001 means any violation surfaced by `/W4 /WX` or `clang-tidy`'s C++20-aware checks is attributable to this milestone's own fixups, not tangled into a simultaneous logic change. Standing up the sanitizer-enabled Debug configuration now also gives milestone 0005's mock tests (built on milestone 0003's Win32 mocking seam) a way to catch memory-safety regressions in the hooking engine as soon as it starts changing.

## Key constraints

- Depends on [docs/roadmap/0001-repository-restructuring/plan.md](/docs/roadmap/0001-repository-restructuring/plan.md): this milestone's CMake edits target the root-level `disasm/`, `mhook/`, `mhook-test-app/` layout that milestone produces, so milestone 0001 must have reached its exit condition first.
- No function, type, or algorithm change anywhere in `disasm/`, `mhook/`, or `mhook-test-app/` — this milestone only touches `CMakeLists.txt` files, `.clang-format`, `.clang-tidy`, and (only if `/W4 /WX` or `-Wall -Wextra -Werror` surfaces a genuine warning) the minimal fix needed to silence a compiler warning without changing behavior.
- `disasm`'s `.c` files are not force-compiled as C++20 by this milestone, and never will be — per the milestone's own scope, `target_compile_features(... cxx_std_20)` is applied only to `mhook` and `mhook-test-app`, the two C++ targets; `disasm` is a pure-C vendored library permanently excluded from the C++20 feature requirement, since all C++20 disassembly idioms live in the separate `disasm-pp` target instead (milestone 0004).
- This is a Windows-only project (per `CLAUDE.md`) — `/W4 /WX` (MSVC) is the primary target; `-Wall -Wextra -Werror` is documented as the equivalent for a MinGW/clang cross-compile path but is not assumed to be exercised in CI yet (CI itself is milestone 0008).
- The sanitizer configuration added in story 03.0 is opt-in (a CMake option, not the default), since ASan/UBSan builds are slower and not every contributor's workflow needs them on every build.

## Non-goals

- No C++20 language features (concepts, ranges, coroutines, modules) are adopted in any source file by this milestone — that begins in milestone 0004 onward, inside the new `disasm-pp` target and (from milestone 0005) `mhook`'s rewritten logic. This milestone only makes those features legal to use by raising the standard flag.
- No `.c` -> `.cpp` renames anywhere — `disasm`'s sources stay `.c` permanently; no later milestone converts them.
- No CI pipeline wiring (milestone 0008) — the scripts and configs added here are meant to be run locally or wired into CI later, but no `.github/workflows/` file is created or modified.
- No new test framework (milestone 0003 and this milestone are independent in content, though sequenced after this one since GTest/GMock headers assume a modern C++ standard).
- No change to any file under `disasm/` — not just `disasm_x86_tables.h`'s vendored table data, but the entire `disasm` library (every file under `disasm/src/` and `disasm/include/disasm/`) — even if `clang-format`'s C++20-aware settings or `clang-tidy`'s checks would otherwise flag or reformat it. The whole library is vendored/frozen and excluded from both the formatting and static-analysis gates (see story 02.0).

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Raise language standard<br/>and compiler flags"] --> B["Story 02.0<br/>Static analysis and<br/>formatting gate alignment"]
  B --> C["Story 03.0<br/>Sanitizer-enabled<br/>Debug configuration"]
  C --> M["Milestone exit:<br/>mhook and mhook-test-app build at C++20 (disasm stays C, permanently excluded),<br/>all 3 targets build at zero warnings under /W4 /WX,<br/>ASan-enabled Debug config available and documented"]
```
