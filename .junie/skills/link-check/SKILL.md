---
name: link-check
description: Validate that MhookPlus documentation links and heading anchors resolve (outbound direction) across docs/, repo-root Markdown, and .junie/, and fix dangling links and stale anchors. Use after editing, splitting, merging, or renaming any Markdown doc, and as the completion gate for docs-writer / docs-updater / diagram-creator. Optional argument - paths to check.
---

#### Link Check

Checks that every relative `[text](path)`, `[text](path#anchor)` and in-page `#anchor` points to an existing file and a real heading.

This covers the **outbound** direction: does what this file points at resolve? For the **inbound** direction, meaning who points *at* something you're renaming, use the `doc-xref` skill. After a rename, run both.

##### Tools

- **Bundled fast checker** (always available): `python3 .junie/skills/link-check/scripts/doc_link_check.py [paths...]`. With no paths it scans `docs/`, `.junie/` and the root `*.md`. It exits `1` when it finds problems.
- **Project tooling** (use it if present in `scripts/`):
  - `scripts/check_doc_links.py`: the more thorough checker. When it exists, it is the gate.
  - `scripts/linkify_doc_mentions.py`: turns bare `*.md` mentions into links before checking. **It rewrites files.**
  - `scripts/doc_registry.py`: ranks rename candidates for missing targets.

Both checkers use the same GitHub slug rules. If they disagree about an anchor, treat it as a bug, not a judgement call.

**Junie difference.** The Claude kit ran the fast checker automatically after each Markdown edit and at session end. Junie doesn't do that here, so run this skill explicitly before you hand off any docs change.

##### Steps

1. If `scripts/linkify_doc_mentions.py` exists, run it on the scoped paths. Surface any mentions it couldn't resolve.
2. Run the checker on the given paths, or on the whole corpus:
   ```bash
   python3 scripts/check_doc_links.py <paths>   # if present
   python3 .junie/skills/link-check/scripts/doc_link_check.py <paths>
   ```
3. Fix each finding at the reported line:
   - **Broken or missing anchor:** point it at the target's current slug, using the algorithm and edge cases (double hyphens, duplicate `-1` suffixes) in `references/anchor-slug-rules.md`. If the target has a hand-written `<a id="...">`, use that stable name instead.
   - **Broken link (no file):** if `scripts/doc_registry.py` exists, use it to get ranked candidates, then act by tier as described in `references/rename-candidates.md`. When the correct file already exists somewhere else, fix the *link*, not the filename.
4. If a heading or file was renamed or moved, also run the `doc-xref` skill to fix inbound references from other docs and code comments.
5. Re-run step 2 until it exits `0`.

##### Output

List the findings you fixed and confirm the clean exit. Name any link left dangling on purpose, for example one pointing at a planned doc.

##### Checklist

- [ ] The checker exits 0 on the scoped paths.
- [ ] Each dangling link is either repointed or flagged as deliberate.
- [ ] `doc-xref` was run for every renamed or moved heading or file.
- [ ] Any linkify mentions that couldn't be resolved were surfaced to the user.
