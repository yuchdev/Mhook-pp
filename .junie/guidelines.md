# MhookPlus - Junie guidelines

MhookPlus is a Windows-only (x86/x64) in-process inline-hooking library built with CMake. It intercepts calls to Win32, NT native, Winsock, or user functions by patching their machine code. `ARCHITECTURE.md` is the authoritative design doc. The public API is `mhook/mhook-lib/mhook.h` (`Mhook_SetHook` / `Mhook_Unhook`), the engine is `mhook/mhook-lib/mhook.cpp`, and `mhook/disasm-lib/` is vendored third-party code. The library and its only test (`test-application/mhook_example`) build only on Windows.

## Agents and skills

- Custom agents live in `.junie/agents/`. Run them as subagents:
  - `agent-orchestrator`: drives multi-step ticket → PR work
  - `app-architect`, `cpp-expert`, `testing-expert`, `test-documenter`, `cpp-code-documenter`
  - `feature-reviewer`, `security-auditor`, `task-verifier`, `background-reviewer`, `incident-analyst`
  - `docs-writer`, `docs-updater`, `diagram-creator`
- Skills live in `.junie/skills/`: `adr-write`, `doc-xref`, `document-tests`, `doxygen-documentation`, `link-check`, `plantuml`, `pr-review`, `secret-scan`, `verify-task`.
- Standard flow:
  1. ADR (`app-architect`, `adr-write`)
  2. implement (`cpp-expert`)
  3. tests (`testing-expert`)
  4. `verify-task`
  5. `pr-review` (`feature-reviewer` + `security-auditor`)
  6. docs (`docs-writer` / `docs-updater` + `link-check`)
  7. PR. Never push directly to `master`/`main`.

## Session start: gather context first

At the start of a non-trivial task, collect live repo context before planning:

```bash
git rev-parse --abbrev-ref HEAD
git log -5 --pretty=format:'  %h %s'
gh issue list --state open --label P0,P1 --limit 20   # only if gh is authenticated; skip silently otherwise
```

Take any open P0/P1 issues into account. Delegate work to the agent roster above.

## Shell command safety (never run these automatically)

Never run any of the following yourself. If one truly seems necessary, stop and ask the user to run it manually:

- recursive force deletes (`rm -rf`, `rm -fr`, and any flag ordering of `-r`/`-f`)
- `DROP TABLE`, `DROP DATABASE`, `TRUNCATE TABLE`
- `git push --force` / `git push -f`, `git reset --hard`
- raw disk writes (`> /dev/sdX`), `mkfs`

Any command that targets a production resource (it mentions `prod` / `production`) needs explicit user confirmation in the current conversation first. The environment variable `MHOOK_PLUS_PROD_CONFIRMED=1` also counts as confirmation. Otherwise, rephrase the command to target a non-production environment.

## Secrets

- Never write credentials into the repo. Use `${VAR}` / environment variables or a secrets manager.
- After creating or editing a config, script, or doc with examples, and before any commit, run the `secret-scan` skill:
  `python3 .junie/skills/secret-scan/scripts/secret_scan.py <changed files>`.
  Treat any finding as blocking until it is resolved.
- Never print a full secret value. Report the file, line and type only.

## Documentation integrity

- After editing any Markdown, run `python3 .junie/skills/link-check/scripts/doc_link_check.py <edited .md files>` on those files.
- Before finishing a task that changed docs, run it with no arguments to scan the whole corpus, so you catch anchors broken by renames elsewhere.
- Before renaming or moving docs, headings, or public symbols, run the `doc-xref` skill.

## GitHub audit trail

When you act on GitHub (through `gh` or GitHub MCP tools: PRs, issues, comments, merges), mention each action in your final summary. Give the tool, the repo, the PR or issue number, and a short secret-free description, so a durable record of the action exists.

## Conventions

- Follow `docs/dev/cpp_coding_standard.md` where it exists. Every changed public entity gets a Doxygen comment, following the `doxygen-documentation` skill.
- Use Conventional Commits (`feat:`, `fix:`, `refactor:`, `test:`, `docs:`, `chore:`, `perf:`). Commit only when asked.
- Report verification honestly: name the exact commands and their results. Say so when a Windows-only build or test could not run on the current host.
