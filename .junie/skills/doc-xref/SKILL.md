---
name: doc-xref
description: Find and update every inbound reference to a doc path, heading/anchor, or code symbol across MhookPlus docs AND source/test comments and Doxygen, so a rename, move, split, or reworded section propagates everywhere. Use before renaming, moving, splitting, or rewording docs, headings, or public symbols. Argument - the target (path, heading text/anchor, or symbol).
---

#### Doc Cross-Reference (inbound)

Finds and updates everything that points **at** the target: a doc path, a heading or anchor, or a public symbol such as `Mhook_SetHook`.

This is the inbound direction. It is the only check that still works once the target has been renamed or deleted, because by then `link-check` has nothing to check. Unlike `link-check`, it also searches C/C++ sources and tests, since a doc or symbol is just as likely to be referenced from a comment as from Markdown.

For a full worked sweep, see `examples/rename-propagation.md`.

##### Steps

1. **Optional prerequisite.** If `scripts/linkify_doc_mentions.py` exists, run it on the *narrowest* roots that could plausibly reference the target, for example `docs`. It rewrites files, and a find-references pass shouldn't reformat unrelated docs.
2. **Find inbound references** in both trees, for the old name *and* the old anchor:
   ```bash
   git grep -nF "<target>"
   ```
   - Docs: `](<path-or-anchor>)` links, bare path mentions, and prose mentions of the heading or title in `docs/**`, root `*.md`, and `.junie/**`.
   - Code: comment and Doxygen pointers in `mhook/**`, `test-application/**` and any `tests/**` (for example `See docs/adr/0003-...md#...`), plus the symbol name itself when the target is a symbol.
3. **Rename or move:** update every hit to the new path or anchor. Use `git mv` for whole files so history follows.
4. **Reworded section:** fix any mention whose surrounding text now misstates the section, such as index descriptions, "see X" summaries, and titles.
5. Update the `docs/README.md` index line if a file was added, renamed or removed.
6. Verify with the `link-check` skill.

##### Output

List each reference you updated (`file:line`, old → new) and confirm that `link-check` passes. Flag any reference you couldn't safely update automatically.

##### Checklist

- [ ] Every `git grep` hit is updated, with a `file:line` list.
- [ ] Source and test comments were searched, not only Markdown.
- [ ] Unsafe or ambiguous references are flagged for human review.
- [ ] The `docs/README.md` index was updated on rename or move.
- [ ] `link-check` exits 0.
