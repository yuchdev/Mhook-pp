# 01 - Rename project references in Markdown documentation

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Update every Markdown file in the repository that names the project as
"MhookPlus" to "Mhook++", and every literal reference to the GitHub repo's
old slug/URL (`github.com/<owner>/MhookPlus`) to the new `Mhook-pp` slug —
while leaving every CMake target name, file/folder path, C/C++ identifier,
and namespace untouched, since none of those are "MhookPlus"-branded text
in the first place.

## Files

- **Modify** `README.md`: title line `# MhookPlus — Windows API hooking
  library` → `# Mhook++ — Windows API hooking library`; its intro sentence
  `MhookPlus is a fixed and updated version of the [Mhook](...) library.`
  → `Mhook++ is a fixed and updated version of the [Mhook](...) library.`
  (note: the link text "Mhook" there names the *upstream* project and is
  left alone); any clone/build instructions that spell out a repository
  URL get the new `Mhook-pp` slug.
- **Modify** `ARCHITECTURE.md`: title `# MhookPlus Architecture` →
  `# Mhook++ Architecture`.
- **Modify** `CLAUDE.md`: `MhookPlus is a CMake-based fork of Mhook, a
  Windows x86/x64 API hooking library...` → `Mhook++ is a CMake-based fork
  of Mhook, a Windows x86/x64 API hooking library...` (again, "Mhook" the
  upstream project name is untouched; only "MhookPlus" changes).
- **Modify** every `docs/roadmap/**/*.md`, `docs/dev/*.md`, and (once they
  exist per milestone 0009) `docs/architecture/*.md` file that names the
  project "MhookPlus" in prose — a repository-wide, literal-text
  find-and-replace of the exact string `MhookPlus` → `Mhook++`, confirmed
  file-by-file rather than blindly scripted, since a handful of these
  files narrate project *history* (e.g. a status.md's dated note describing
  a decision made "as part of the full MhookPlus C++20 rewrite roadmap")
  — decide during implementation whether historical narration should keep
  the name that was accurate *at the time* or adopt the new name
  retroactively, and apply that decision consistently across every such
  note rather than per-file ad hoc.

## Functions and Classes

N/A - text-only documentation changes; no function, class, or type is
introduced or modified.

## Constraints

- Grep for the literal text `MhookPlus` specifically (not `mhook`/`Mhook`
  as a substring) to avoid false positives against legitimate lowercase
  `mhook`/`Mhook_SetHook`/`mhook::`/etc. occurrences, which must never
  change.
- "Mhook" naming the upstream original library (never "MhookPlus") stays
  exactly as written everywhere it appears.
- This task updates documentation text only; it does not perform the real
  GitHub repository rename or update the local git remote — that is task
  02's documented (not executed) follow-up.

## Success criteria

- [ ] `grep -rln "MhookPlus" --include="*.md" .` returns only files where
      every remaining match is a deliberately-preserved historical
      reference, each one explicitly justified in this task's own
      implementation notes — zero unexplained leftovers.
- [ ] `grep -n "Mhook++" README.md ARCHITECTURE.md CLAUDE.md` shows the new
      name present in all three.
- [ ] `git diff --stat` for this task touches only `.md` files — zero
      `.c`/`.cpp`/`.h`/`.hpp`/`CMakeLists.txt` files appear in the diff.
