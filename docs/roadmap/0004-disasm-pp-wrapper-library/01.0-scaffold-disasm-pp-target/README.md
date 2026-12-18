# Story 01.0 - Scaffold the disasm-pp target

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** [docs/roadmap/0001-repository-restructuring/plan.md](/docs/roadmap/0001-repository-restructuring/plan.md) (needs `disasm/` already relocated to `disasm/{src,include/disasm}` with a buildable `disasm` CMake target to link against)

## Scope

This story stands up `disasm-pp/src/` and `disasm-pp/include/disasm-pp/` — mirroring the `src/` + `include/{name}/` shape `disasm/` and `mhook/` already use — adds `disasm-pp/CMakeLists.txt` defining a standalone `disasm-pp` static library target that links `disasm` `PUBLIC` and declares `cxx_std_20` directly (independent of whatever standard `disasm` itself builds under), and registers `add_subdirectory(disasm-pp)` in the root `CMakeLists.txt`. No wrapper logic is written in this story — tasks 01-02 of story 02.0 are where `disasmpp::Decode` is actually implemented; this story only needs the target to exist, build (with an empty or placeholder source set), and link against `disasm` cleanly, so story 02.0 has a target to add real files to.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Create disasm-pp directory skeleton](01-create-disasm-pp-directory-skeleton.md) | ⬜ Not started | 02 |
| 02 | [Wire disasm-pp CMakeLists and root registration](02-wire-disasm-pp-cmakelists-and-root-registration.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- The target and directory name is `disasm-pp` (hyphenated) — not `disasm++` (awkward in paths and some build tooling) and not `disasm_pp` for the directory. This matches the project's convention of hyphenated library/directory/CMake-target names (e.g. `mhook-test-app`); only the GoogleTest *binary* target introduced in story 03.0 uses the underscore `_tests` suffix already established by milestone 0003 (`disasm_pp_tests`, matching `mhook_tests`).
- `disasm-pp/CMakeLists.txt` declares `target_compile_features(disasm-pp PUBLIC cxx_std_20)` itself — it does not rely on, and must not add, `cxx_std_20` to `disasm/CMakeLists.txt`. Per milestone 0002's corrected scope, `disasm` is permanently a pure-C target with no C++ standard requirement; `disasm-pp` is where C++20 is declared for disassembly-adjacent code.
- `add_subdirectory(disasm-pp)` is positioned in the root `CMakeLists.txt` after `add_subdirectory(disasm)` and before `add_subdirectory(mhook)` — `disasm-pp` depends on `disasm` already being defined, and milestone 0005 will make `mhook` depend on `disasm-pp`, so this ordering keeps the file's top-to-bottom reading order matching the dependency order (though `add_subdirectory` order does not itself enforce CMake's build order; `target_link_libraries` does that).
- This story introduces no wrapper source file with real content — if a placeholder `.cpp`/`.hpp` pair is needed to make the target buildable before story 02.0 lands real logic, it must be trivially empty (e.g. a single comment), not a stub that anticipates story 02.0's API.

## Files or directories created or modified by this story

- `disasm-pp/CMakeLists.txt` (new)
- `disasm-pp/src/` (new, empty or placeholder-only)
- `disasm-pp/include/disasm-pp/` (new, empty or placeholder-only)
- `/CMakeLists.txt` (root, modified — adds `add_subdirectory(disasm-pp)` after `disasm`, before `mhook`)
