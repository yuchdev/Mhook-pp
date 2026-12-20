# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out the flagship-demo story with the one test that actually matters
for a documentation/packaging deliverable: a genuine fresh-eyes walkthrough
— someone who has not worked on this project follows only `DEMO.md`, with
no other guidance, and succeeds.

## Files

No new files — this task is a verification pass over the artifacts
story 04.0's tasks 01-02 already created.

## Functions and Classes

N/A.

## Tests

1. Hand `examples/targets/c/DEMO.md` to someone (or, lacking an available
   second person, re-read it after enough time has passed to approximate
   a fresh read) with no other context, on a clean clone, and time how
   long it takes them to see the three dialogs and understand what just
   happened.
2. Confirm the root `README.md` cross-link from task 02 is the first thing
   a reader of the "Usage" section encounters.

## Success criteria

- [ ] A fresh-eyes walkthrough of `DEMO.md` alone, on a clean clone,
      completes in under 5 minutes and ends with the reader able to state
      in their own words what `mhook` just did.
- [ ] Milestone `0010-cross-language-worked-examples/status.md`'s
      `## Current status` table row for Story 04.0 is updated to
      `✅ Complete`, and the milestone's `## Milestone 10 - closing
      summary` section is filled in, once all four stories pass their own
      gates.
