---
name: verify-task
description: Spec-compliance check for a finished MhookPlus task - resolves the task spec under docs/roadmap/, gathers the implementation diff, runs the task-verifier subagent, and returns its PASS / PARTIAL / FAIL compliance matrix plus the next step. Use after implementation, before test-gap analysis and the pr-review skill. Argument - spec path (with .md) or path relative to docs/roadmap/ without extension.
---

#### Verify Task

##### Steps

1. **Resolve the spec path** from the argument.
   - If it ends in `.md`, treat it as relative to the repo root.
   - Otherwise expand it to `docs/roadmap/<arg>.md`.
   - If the file is missing, stop with: "Spec not found: <path>. Pass the path relative to docs/roadmap/ without .md, e.g. `{NNNN}-{milestone-slug}/{TT.t}-{story-slug}/{NN}-{task}`."
2. **Gather the diff scope.** Run `git diff --name-only HEAD`. If the tree is clean, use `git diff --name-only HEAD~1`, which covers the latest commit.
3. **Run the `task-verifier` subagent** (`.junie/agents/task-verifier.md`). Give it the resolved spec path, the list of changed files, and the matching `git diff HEAD` (or `HEAD~1`) output. Ask for the full compliance matrix and a verdict.
4. **Return its report verbatim.**
   - PASS: confirm that testing and review can go ahead.
   - PARTIAL: list the deviations and recommend fixing them before merge, without blocking.
   - FAIL: list the blocking gaps and send the work back to `cpp-expert`.

##### Output

The verbatim compliance matrix, followed by one line:

```
→ Next step: [proceed to test-gap analysis / pr-review | fix gaps then re-run verify-task | proceed with caution]
```

##### Checklist

- [ ] The spec was found and read.
- [ ] The diff scope was captured.
- [ ] `task-verifier` returned a verdict.
- [ ] FAIL leads to the gaps list and a return to `cpp-expert`. PARTIAL leads to the deviations list and "fix before merge". PASS leads to "proceed".
