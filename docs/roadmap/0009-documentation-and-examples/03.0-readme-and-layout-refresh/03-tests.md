# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 03.0 — and this milestone's final story — with a documentation read-through confirming no remaining reference anywhere in `README.md`, `CLAUDE.md`, or `ARCHITECTURE.md` to the old `mhook-lib`/`disasm-lib`/`test-application` paths or the old target name `mhook_example`, and a link-check pass over every link these three files now contain, including into the new `docs/architecture/` documents and `examples/` READMEs.

## Files

- No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-02.

## Functions and Classes

N/A - this is a documentation verification task; it introduces no new function, class, or type.

## Tests

1. **Stale-reference sweep:** Run `grep -rn 'mhook-lib\|disasm-lib\|test-application\|mhook_example' README.md CLAUDE.md ARCHITECTURE.md` from the repo root. Expect zero matches.
2. **Link-check pass:** Run `python scripts/check_doc_links.py docs/ README.md CLAUDE.md ARCHITECTURE.md` (or invoke the `/link-check` skill) and confirm every link in all three files resolves, including links into `docs/architecture/*.md` (story 01.0) and `examples/*/README.md` (story 02.0).
3. **Cross-file consistency read-through:** Read `README.md`'s "Repository layout," `CLAUDE.md`'s "Overview"/"Build," and `ARCHITECTURE.md`'s redirect/retirement content together and confirm they describe the same post-rewrite layout consistently (e.g. the same four root-level target names, the same `mhook_e2e` test name) with no contradictions between the three files.

## Success criteria

- [ ] The stale-reference sweep (step 1) returns zero matches across all three files.
- [ ] The link-check pass (step 2) reports zero broken links or unresolved anchors.
- [ ] The cross-file consistency read-through (step 3) finds no contradiction between `README.md`, `CLAUDE.md`, and `ARCHITECTURE.md` regarding the post-rewrite layout or target names.
- [ ] This checklist being fully satisfied is this milestone's exit condition: every one of `disasm`, `disasm-pp`, `mhook`, `mhook-test-app` has a dedicated architecture doc (story 01.0); working, build-verified C and C++ examples exist with Rust documented (story 02.0); and the top-level docs contain zero stale references to the pre-rewrite layout (this story).
