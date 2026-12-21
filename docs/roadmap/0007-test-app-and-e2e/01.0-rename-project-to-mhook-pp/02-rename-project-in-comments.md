# 02 - Rename project references in source-file comments

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Grep every `.c`/`.cpp`/`.h`/`.hpp` file for a **comment** (never a string
literal used at runtime, never an identifier) that names the project
"MhookPlus," and update just that comment text to "Mhook++" — a file
header block, a Doxygen `@file`/`@brief`/`@copyright` tag, or similar.
Then document, precisely enough for a human with repository-admin access
to execute directly, the real GitHub repository rename and local git
remote update this story's scope does not perform itself.

## Files

- **Modify** (if found) any `@file`/`@brief`/`@copyright` Doxygen comment
  across `mhook/src/*.cpp`, `mhook/include/mhook/*.h`, `disasm-pp/src/*.cpp`,
  `disasm-pp/include/disasm-pp/*.hpp`, and `mhook-test-app/src/*.cpp` that
  names the project "MhookPlus" in a comment. Based on the real, current
  `mhook/include/mhook/mhook.h` header (its copyright block credits "Marton
  Anka 2007-2008, Yurii Cherkasov 2018" with no "MhookPlus" text at all),
  this task may find zero occurrences in some or all of these files — the
  point is to check every source file systematically, not to assume a
  match exists.

## Functions and Classes

N/A - only comment text changes; no function, class, identifier, macro, or
string literal used at runtime is touched.

## Constraints

- Only comment text changes. If a string literal, macro, or identifier is
  ever found reading "MhookPlus" (for example inside a diagnostic message
  that a user or log might see), flag it for an explicit human decision
  instead of silently changing it — a user-visible/log-visible string is a
  behavior-relevant change outside this story's "comments only" scope, and
  this story's own `## Key constraints` forbids making that call alone.
- The upstream-"Mhook"-vs-this-project's-"MhookPlus" distinction from task
  01 applies identically here: never rename a comment's reference to the
  upstream original project.
- Existing copyright attributions (author names, years) inside any comment
  are preserved verbatim — only the project-name text, if present, changes.

## Tests

Document, in this task's implementation notes, the exact manual follow-up
a human with repository-admin access must perform to complete the real
rename (neither step is executed by this task):

1. On GitHub: Settings → repository name → change `MhookPlus` to
   `Mhook-pp`. GitHub automatically redirects the old URL to the new one,
   but any hardcoded old-URL references outside this repository (CI
   badges, external links, local clones) will not update themselves.
2. Locally, for every existing clone: `git remote set-url origin
   git@github.com:<owner>/Mhook-pp.git` (or the HTTPS equivalent), to stop
   relying on GitHub's redirect.

## Success criteria

- [ ] `grep -rln "MhookPlus" --include="*.c" --include="*.cpp" --include="*.h" --include="*.hpp" .`
      returns only files where every match is confirmed, by manual
      inspection, to be inside a `//` or `/* */` comment block — never
      inside a string literal or identifier.
- [ ] This task's implementation notes state the exact GitHub Settings
      steps and `git remote set-url` command from the `## Tests` section
      above, explicitly marked as a manual, human-performed follow-up this
      task documents but does not execute.
