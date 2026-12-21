# Story 01.0 - Rename project to Mhook++ and repository to Mhook-pp

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

Rename the project's own display name from "MhookPlus" to "Mhook++", and
the GitHub repository's slug from `MhookPlus` to `Mhook-pp` (hyphenated,
never a literal `+`, for exactly the reason this codebase already spells
its C++20 disassembler wrapper `disasm-pp` instead of `disasm++` — a `+`
in a repository slug, clone URL, or filesystem path is needlessly fragile
across tools). This is a **documentation-and-comments-only** rename:

- Every CMake target name (`disasm`, `disasm-pp`, `mhook`, `mhook-test-app`),
  every C/C++ identifier, namespace (`mhook::`, `disasmpp::`), macro, file
  and folder path, and `#include` line remains byte-for-byte unchanged —
  none of those are "MhookPlus"-branded text to begin with; they are
  already named `mhook`/`disasm`/etc.
- Only (a) Markdown documentation that names the *project* ("MhookPlus" →
  "Mhook++", and any literal GitHub URL reflecting the old repo slug), and
  (b) comments inside source files (copyright/file-header blocks, Doxygen
  `@file`/`@brief` text) that name the project, change at all.
- The build process is unaffected: a clean `cmake -S . -B build && cmake
  --build build` before and after this story must produce identical object
  code for every target.

"Mhook" alone — naming the *upstream* original library this project forked
(per `CLAUDE.md`: "MhookPlus is a CMake-based fork of Mhook") — is never
renamed; only "MhookPlus," this project's own name, becomes "Mhook++".

This story is sequenced **first** in milestone 0007, before the demo-app
C++20 port and the e2e harness, so every milestone from here on (0007's
own remaining stories, 0008 through 0013) is authored under the new name
from the start, rather than needing a second rename pass through
already-finished work later.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Rename project references in Markdown documentation](01-rename-project-in-markdown.md) | ⬜ Not started | 02 |
| 02 | [Rename project references in source-file comments](02-rename-project-in-comments.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- Grep for the literal text `MhookPlus`, never the substring `mhook` or
  `Mhook` alone — the overwhelming majority of `mhook`/`Mhook_SetHook`/
  `Mhook_Unhook`/`mhook::`/etc. occurrences in this codebase are the
  library's own (unchanged) name and API, not the project-display-name
  text this story targets.
- "Mhook" naming the upstream original project (not "MhookPlus") is never
  touched — this distinction is called out explicitly in both tasks below.
- No CMake target, C/C++ identifier, namespace, macro, file path, or
  `#include` line changes anywhere in this story.
- The actual GitHub repository rename (Settings → repository name) and the
  local `git remote set-url` update are real administrative actions this
  story documents precisely enough to execute, but does not perform itself
  — see task 02.

## Files or directories created or modified by this story

- Root `README.md`, `ARCHITECTURE.md`, `CLAUDE.md` (modified — project name only)
- Every `docs/**/*.md` file naming the project (modified — project name only)
- Any source/header file whose comments (not code) name the project (modified — comment text only)
