---
name: adr-write
description: Scaffold a new Architecture Decision Record in docs/adr/NNNN-<kebab-title>.md from the project's canonical template, seeding Context from recent git history and open GitHub issues, and register it in docs/README.md. Use when a design decision must be recorded before implementation (typically by app-architect). Argument - the decision title.
---

#### ADR Write

Scaffolds an ADR for a decision title. This skill only creates and seeds the record. The decision content belongs to `app-architect`.

##### Steps

1. **Number it.** List `docs/adr/`, take the highest `NNNN-` prefix and add one, zero-padded to 4 digits. Start at `0001` if there are none. The file is `docs/adr/NNNN-<kebab-title>.md`.
2. **Seed the Context.** Run `git log --oneline -10`. If `gh` is authenticated, also run `gh issue list --state open --limit 10`. Summarise what is prompting the decision. For hooking-engine decisions, also cite the relevant `ARCHITECTURE.md` section.
3. **Fill the template.** Read the canonical `docs/adr/template.md` and copy its structure verbatim, with no invented headings. Its sections are Context, Decision, Alternatives Considered (a table), Consequences (Positive/Negative), Validation / Rollout, and Links.
   - Fill in `NNNN`, the title, today's date, and the seeded Context.
   - Set **Status: Proposed**.
   - `references/template-guide.md` explains what each section must contain and where the seeded context goes.
   - If accepted ADRs already exist, read the newest one as an example of house style.
   - If `docs/adr/template.md` doesn't exist yet, follow the section list above and the guide, and tell the user the template is missing.
4. Add an index line to `docs/README.md`.
5. Run the `link-check` skill on the new file.

##### Output

Print the path of the new ADR and a one-line summary. State that it is left as `Proposed` pending architect or human sign-off.

##### Checklist

- [ ] The path is correct and the sequence number is zero-padded.
- [ ] The structure matches `docs/adr/template.md` exactly.
- [ ] Status is `Proposed`, not Accepted.
- [ ] The Alternatives table has the chosen option and at least one rejected option, with a reason.
- [ ] Links points to the driving story, task or issue.
- [ ] `docs/README.md` has the index line.
- [ ] `link-check` passes.
