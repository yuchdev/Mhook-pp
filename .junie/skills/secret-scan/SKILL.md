---
name: secret-scan
description: Scan MhookPlus files for hardcoded secrets (cloud/API keys, GitHub/Slack tokens, private keys, DB URLs with passwords, generic password=/token= assignments) with the bundled pattern scanner. Use before committing, on any new/changed file or config, and whenever an agent writes content that could contain credentials. Optional argument - paths to scan (defaults to changed + untracked files).
---

#### Secret Scan

Finds committed credentials using one shared detection engine, `scripts/secret_scan.py` in this skill.

**Junie difference.** The Claude kit ran this engine as a blocking hook before every file write. That automatic gate is not configured for Junie in this repo, so run this scan yourself:
- after writing or editing any file that could hold credentials (config, scripts, docs with examples)
- before any commit

##### Steps

1. **Pick targets.** Use the paths the user gave. Otherwise use the changed and untracked files:
   ```bash
   { git diff --name-only; git diff --cached --name-only; git ls-files --others --exclude-standard; } | sort -u
   ```
2. **Run the shared scanner.** Don't improvise your own regexes.
   ```bash
   python3 .junie/skills/secret-scan/scripts/secret_scan.py <file> [<file> ...]
   ```
   Pending content that isn't on disk yet, such as a diff, can be piped in: `git diff HEAD | python3 .junie/skills/secret-scan/scripts/secret_scan.py --stdin`.
3. Report each hit as `file:line: <type>: <short excerpt>`. Never print more of the secret than the scanner's excerpt.

##### What it detects

- AWS keys
- Anthropic, OpenAI and Google API keys
- GitHub and Slack tokens
- PEM private-key blocks
- Postgres URLs with embedded passwords
- generic `password|secret|token|api_key = "..."` assignments

It ignores obvious placeholders (`example`, `${VAR}`, `your-…`, `changeme`, `dummy`, `test`, …). It also ignores generic assignments whose value is just a 32- or 64-bit hex address such as `0x00007fff5fbff8c0`; those are common in this hooking library and are never credentials.

The full pattern table, allowlist, skipped suffixes and remediation for each type are in `references/pattern-catalog.md`.

##### Output

```
## Secret Scan - <N files>
- <file:line>: <type>
**Result: CLEAN | N FINDING(S)**
```

For each real finding, tell the user to:
1. remove the secret
2. rotate it if it ever reached a remote
3. replace it with an environment variable / `${VAR}` reference or a secrets manager
4. if it was already committed, rewrite history (`git filter-repo`)

##### Checklist

- [ ] Targets resolved: from the arguments, or changed + untracked files.
- [ ] The bundled scanner was run, not an ad-hoc regex.
- [ ] Findings are reported as `file:line: type: excerpt`, with no full secret values.
- [ ] Placeholder lines are treated as clean.
- [ ] Remediation (remove, rotate, `${VAR}`, history rewrite) is advised for each real hit.
- [ ] The result line is `CLEAN` or `N FINDING(S)`.
