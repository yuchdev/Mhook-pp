# 02 - Cross-link from top-level docs

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add exactly one new pointer from the root `README.md`'s existing "Usage"
section to `examples/targets/c/DEMO.md`, so a reader lands on the flagship
demo before they reach the raw API-signature documentation. This task
does not re-run or re-scope milestone 0009's README rewrite — it adds one
link to whatever "Usage" section exists by the time this milestone is
implemented (milestone 0009 is sequenced earlier and will have already
rewritten that section for the new repository layout).

## Files

- **Modify** root `README.md`: at the top of the existing "Usage"
  section (added/rewritten by milestone 0009's story 03.0), add one new
  sentence and link, e.g.:
  ```markdown
  ## Usage

  New here? [See a working hook in 5 minutes](examples/targets/c/DEMO.md)
  before diving into the API below.

  <...existing Usage content continues unchanged...>
  ```

## Functions and Classes

N/A - a one-line documentation addition.

## Constraints

- Exactly one new link is added; no other wording in the "Usage" section
  (or anywhere else in `README.md`) is reworded by this task.

## Success criteria

- [ ] Root `README.md`'s "Usage" section contains a working link to
      `examples/targets/c/DEMO.md` as its first line.
- [ ] `python3 scripts/check_doc_links.py docs/` (and, if it covers
      repo-root Markdown, the same check against `README.md`) reports zero
      new broken links introduced by this change.
