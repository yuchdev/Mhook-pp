# Mhook++ Copilot Instructions

Use `CLAUDE.md` as the shared technical guide for this repository. It defines the
Windows-only build, architecture, testing layout, safety invariants, and licensing
requirements that also apply to Copilot.

## Native agentic pipeline

- Discover project agents from `.github/agents/` and skills from
  `.github/skills/`.
- Use `agent-orchestrator` only for genuinely multi-stage work spanning design,
  implementation, tests, review, and documentation.
- Route C++ source, header, CMake, and test implementation to `cpp-expert`.
- Route test design and coverage work to `testing-expert`.
- Run `task-verifier` after implementing a roadmap task and `feature-reviewer`
  before merge.
- Use `security-auditor` only for changes involving code patching, executable
  memory, instruction decoding, thread suspension, secrets, external systems, or
  untrusted input.
- Keep agent results concise: changed files, important decisions, validation,
  and unresolved risks. Do not echo complete diffs or test logs.

## Execution rules

- Work with Windows paths and PowerShell-compatible commands.
- Read the governing roadmap task or ADR before changing behavior.
- Keep product changes surgical and add focused unit, mock, integration, or E2E
  coverage at the correct level under `tests/`.
- Build tests by default. Plain CTest runs unit and mock suites; integration and
  E2E execution require their documented environment flags.
- Do not commit, push, open a pull request, or modify unrelated worktree changes
  unless the user explicitly requests it.
- Prefer explicit skills such as `/secret-scan`, `/link-check`, `/verify-task`,
  and `/pr-review` at their documented gates.

## Hooks

Repository `PreToolUse` hooks are intentionally empty. Safety checks that would
otherwise run before every tool call are explicit skills or validation gates, so
Copilot remains predictable and does not execute hidden pre-tool commands.
