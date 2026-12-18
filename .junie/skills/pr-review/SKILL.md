---
name: pr-review
description: Unified pre-merge review of a MhookPlus change - runs the feature-reviewer and security-auditor subagents in parallel on the same diff and synthesizes one review with a single merge verdict (APPROVE / REQUEST_CHANGES / BLOCK). Use before merging any PR or finishing a feature branch. Argument - PR number, branch, or nothing for the working-tree diff; optional --comment to post the result on the PR.
---

#### PR Review (parallel feature + security)

##### Steps

1. **Resolve the diff.**
   - For a PR number, use `gh pr diff <n>`, or GitHub MCP tools if they are configured.
   - For a branch, use `git diff main...<branch>` (or `master...` if that is the default branch).
   - With no argument, use `git diff` of the working tree.

   Capture both the list of changed files and the diff itself.
2. **Fan out in parallel.** Spawn two subagents in the same step, and pass each of them the diff scope and the file list:
   - `feature-reviewer` (`.junie/agents/feature-reviewer.md`) checks correctness, hooking-engine invariants, conventions and tests.
   - `security-auditor` (`.junie/agents/security-auditor.md`) threat-models every auth, secret, integration or untrusted-input surface in the diff, including untrusted memory and machine code.
3. **Wait for both**, then combine their results into one review.

##### Unified output

```
## MhookPlus PR Review - <PR/branch>
**Merge verdict: APPROVE | REQUEST_CHANGES | BLOCK (security)**

### Feature review (feature-reviewer)
<verdict + blocking issues>

### Security review (security-auditor)
<verdict + findings; CRITICAL ⇒ BLOCK>

### Combined blocking items
1. [file:line] ...

### Non-blocking suggestions
- ...
```

##### Verdict rules

- Any CRITICAL security finding makes the overall verdict **BLOCK**, whatever the feature verdict says.
- Any feature blocking issue makes it at least **REQUEST_CHANGES**.
- If either subagent fails or returns nothing, the verdict is **REQUEST_CHANGES**, and the report names the agent that failed. Never output APPROVE from an incomplete run.
- With `--comment` and a known PR number, post the combined review as a PR comment (`gh pr comment <n> --body-file -`, or the GitHub MCP).

##### Checklist

- [ ] Both subagents returned a verdict.
- [ ] Any CRITICAL finding results in BLOCK.
- [ ] Blocking items are de-duplicated across the two reviews.
- [ ] The comment was posted if it was requested.
