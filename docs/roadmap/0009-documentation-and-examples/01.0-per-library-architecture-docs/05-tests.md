# 05 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 01.0 by running a link-check pass over the four new architecture documents and performing a technical-accuracy read-through that cross-checks each document's claims against the actual post-rewrite source it describes. This is the story's verification gate — it adds no new documentation content, only confirms tasks 01-04 together produced accurate, internally-consistent documents.

## Files

- No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-04.

## Functions and Classes

N/A - this is a documentation verification task; it introduces no new function, class, or type.

## Tests

1. **Link-check pass:** Run `python scripts/check_doc_links.py docs/` (or invoke the `/link-check` skill) against `docs/architecture/disasm.md`, `docs/architecture/disasm-pp.md`, `docs/architecture/mhook.md`, and `docs/architecture/mhook-test-app.md`. Confirm every internal link and heading anchor in all four documents resolves, including the cross-reference from `mhook-test-app.md` to milestone 0007's story 02.0 README and the cross-references between `disasm.md` and `disasm-pp.md`.
2. **Technical accuracy read-through, disasm:** Read `docs/architecture/disasm.md` side by side with the real `disasm/src/`/`disasm/include/disasm/` tree. Confirm every named file matches the actual, unmodified-beyond-milestone-0001 source, and that the document does not claim any internal rewrite.
3. **Technical accuracy read-through, disasm-pp:** Read `docs/architecture/disasm-pp.md` side by side with the real `disasm-pp/src/`/`disasm-pp/include/disasm-pp/` tree. Confirm the wrapper-design description (what it translates, the RAII init/close guard, the `std::expected`-based error model) accurately describes the real implementation.
4. **Technical accuracy read-through, mhook:** Read `docs/architecture/mhook.md` side by side with the real `mhook/src/`/`mhook/include/mhook/` tree. Confirm the RAII critical-section wrapper, span-based byte buffers, and Win32 API seam sections each accurately describe real types/functions in the rewritten source, that the `mhook.h`/`mhook.hpp` API descriptions match the finalized signatures from milestone 0006, and that any disassembly-related description correctly names `disasm-pp` (not a "disasm C++ header").
5. **Technical accuracy read-through, mhook-test-app:** Read `docs/architecture/mhook-test-app.md` side by side with the real `mhook-test-app/src/` tree. Confirm the manual-demo and `--e2e` mode descriptions match the actual rewritten source from milestone 0007, and that the "only e2e test" claim matches the actual CTest registration (exactly one `add_test` entry for `mhook_e2e`).

## Success criteria

- [ ] `scripts/check_doc_links.py docs/` (or the `/link-check` skill) reports zero broken links or unresolved anchors across all four new documents.
- [ ] Each of the four technical-accuracy read-throughs (steps 2-5) finds zero factual discrepancies between the document and the real source tree it describes; any discrepancy found is corrected in the relevant task-01/02/03/04 document before this task is marked complete.
- [ ] The "mhook_e2e is the project's only end-to-end test" claim in `mhook-test-app.md` is confirmed against a real `grep -r 'add_test' mhook-test-app/` showing exactly one entry.
