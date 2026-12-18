---
name: document-tests
description: Document every GoogleTest TEST/TEST_F/TEST_P/TYPED_TEST/TYPED_TEST_P case under a path - classify each as Unit, Mock, Integration, or E2E and insert the standardized Scenario/Boundaries/On-failure Doxygen comment via scripts/document_tests.py, then resolve ambiguous cases (via the test-documenter subagent). Use to bring an undocumented or partially documented MhookPlus test suite up to standard. Argument - path (default whole repo).
---

#### Document Tests

Gives every GoogleTest case under the target path a classification and a Scenario / Boundaries / On-failure Doxygen comment.

`scripts/document_tests.py` does the work. It is a **regex and brace-counting** codemod, not an AST tool. It reads structural signals: the test directory, filename suffixes, and GoogleMock or subprocess markers in the body. It doesn't understand what a test means, so it will sometimes misparse unusual formatting. That's why the next step exists.

To resolve ambiguous items, use `references/classification-guide.md`. It has:
- the semantic definitions of each tag
- rules of thumb for resolving ambiguous cases
- the exact comment format the codemod emits

`example/DocumentedTestExample.cpp` shows a fully documented file.

If `scripts/document_tests.py` isn't in the repo, say so. Then document each test by hand using the format in the classification guide, or hand the job to `test-documenter`.

##### Steps

1. **Preview.** Run `python3 scripts/document_tests.py <path> --check`. Read the totals, the per-class counts, and the `Skipped (custom doc comment present)` and `Ambiguous classification` lists.
2. **Decide how to apply.**
   - If nothing is Skipped and nothing is Ambiguous, the change is mechanical. Run `python3 scripts/document_tests.py <path>`.
   - Otherwise, spawn the `test-documenter` subagent (`.junie/agents/test-documenter.md`) with the path and the preview output. It applies the script and resolves each ambiguous item by reading the test body. It leaves Skipped items untouched unless the user explicitly asked to standardize that file (`--force`).
3. **Verify.** Build the touched test targets with `cmake --build build --target <test-target>`, or a full build. A broken insertion shows up as a compile error. MhookPlus tests build only on Windows. On another host, report that verification wasn't possible.
4. Report the summary.

##### Output

```
## Test Documentation - <path>
Scanned: N files, M test cases
[Unit] a  [Mock] b  [Integration] c  [E2E] d
Documented: X new/updated
Skipped (custom doc comments, left as-is): <list | none>
Ambiguous - resolved: <file::test -> classification>
Verification: <build command> -> <pass/fail/not possible on this host>
```

If the build fails, stop and hand the failure to `cpp-expert`. Don't re-run the codemod over a broken file.

##### Checklist

- [ ] The `--check` preview ran before applying anything.
- [ ] Skipped items were left alone unless `--force` was explicitly requested.
- [ ] Every Ambiguous item was resolved by reading the test body.
- [ ] The test targets build, or you said why they couldn't be built.
- [ ] The diff contains only Doxygen comments.
- [ ] The report includes the counts, the skipped list, and the resolutions.
