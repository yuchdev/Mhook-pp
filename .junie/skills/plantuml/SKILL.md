---
name: plantuml
description: Create PlantUML diagrams for what Mermaid cannot do well (Salt wireframes, use case, timing, ArchiMate, nwdiag, WBS, JSON/YAML, Gantt, mindmap) and convert .puml files or PlantUML fences in Markdown to PNG/SVG, with syntax validation and a resilient retry/troubleshooting workflow. Use for wireframes, PlantUML image export, extracting puml from Markdown, or preparing Confluence/Notion uploads. Class, ER, state, sequence, and C4 default to fenced Mermaid instead.
---

#### PlantUML Generation and Conversion

**Default to Mermaid.** GitHub renders fenced `mermaid` blocks (flowchart, sequence, class, ER, state, C4), so use those for MhookPlus docs. This skill is opt-in, for these cases:
- Salt wireframes, use case, timing, ArchiMate, nwdiag, WBS, JSON/YAML trees, Gantt, mindmap
- the user names PlantUML or already has `.puml` sources
- rendering `.puml` files or PlantUML fences in Markdown to PNG/SVG
- Confluence or Notion image export
- syntax validation

GitHub does **not** render PlantUML source. Always render an image, commit it under `docs/diagrams/`, and link to it. Never leave a raw fence as the only view. For Confluence or Notion, render first and then upload; see `references/wiki-ticket-integration.md`.

All paths below are relative to `.junie/skills/plantuml/`.

##### Prerequisites

```bash
python3 .junie/skills/plantuml/scripts/check_setup.py
```

You need:
- Java 8 or later
- `plantuml.jar`, placed at `~/plantuml.jar` or `~/.local/bin/plantuml.jar`, or pointed to by `PLANTUML_JAR` (download from https://plantuml.com/download)
- optionally, Graphviz for complex layouts

##### Choosing the diagram type

| Intent | Type | Reference |
|---|---|---|
| UI mock / screen sketch | Salt | `references/wireframes_salt.md` |
| Actors and goals | Use case | `references/use_case_diagrams.md` |
| Clock / waveform / timing (e.g. thread-suspension window) | Timing | `references/timing_diagrams.md` |
| Enterprise layers | ArchiMate | `references/archimate_diagrams.md` |
| Network | nwdiag | `references/network_diagrams.md` |
| Work breakdown | WBS | `references/wbs_diagrams.md` |
| Timeline | Gantt | `references/gantt_diagrams.md` |
| Idea map | MindMap | `references/mindmap_diagrams.md` |
| Sequence / class / activity / state / ER / component / deployment / object (only if PlantUML is requested) | as named | `references/<type>_diagrams.md` |
| All types | hub | `references/toc.md` |

Syntax basics are in `references/common_format.md`, styling (`<style>`, `!theme`) in `references/styling_guide.md`, and symbols in `references/unicode_symbols.md`. CLI options are in `references/plantuml_reference.md`.

##### Resilient workflow (recommended)

1. **Identify the type** and read `references/<type>_diagrams.md`. Use `toc.md` if you're unsure.
2. **Create the file** as `docs/diagrams/<topic>.puml`. For several diagrams from one doc, use `<doc>_<num>_<type>_<title>.puml`.
3. **Convert it**, retrying up to 3 times on failure. For each failure, classify the error with `references/troubleshooting/toc.md`, read the matching `references/troubleshooting/<category>_guide.md`, and check `references/common_syntax_errors.md`.
4. **Validate and integrate.** Confirm the image exists, link it with `![alt](diagrams/<topic>.svg)`, and keep the `.puml` beside the image.

Full details: `references/workflows/resilient-execution-guide.md`. For batch runs: `scripts/resilient_processor.py`.

##### Conversion commands

```bash
# Standalone .puml (PNG default; prefer SVG for docs)
python3 .junie/skills/plantuml/scripts/convert_puml.py docs/diagrams/x.puml --format svg [--output-dir DIR]

# Markdown with ```puml fences and/or linked ![](x.puml) files
python3 .junie/skills/plantuml/scripts/process_markdown_puml.py doc.md [--format svg] [--validate]
#   -> doc_with_images.md + images/
python3 .junie/skills/plantuml/scripts/extract_and_convert_puml.py doc.md

# Direct
java -jar ~/plantuml.jar --svg --output-dir out/ diagram.puml
java -jar ~/plantuml.jar --check-syntax diagram.puml
```

##### Best practices

- Keep one idea per diagram and short labels that match code names (`Mhook_SetHook`, `mhook::detail::Trampoline`).
- Use comments starting with `'`. Build up complexity step by step and test as you go.
- Use SVG for docs, since it scales and diffs well. Use PNG only for uploads.

##### Troubleshooting quick table

| Issue | Fix |
|---|---|
| plantuml.jar not found | download it and set `PLANTUML_JAR` |
| Graphviz not found | install from https://graphviz.org/download/ |
| Syntax error | check that `@startuml`/`@enduml` match; see `references/common_format.md` and the troubleshooting guides |
| Java not found | install JRE/JDK 8+ and check with `java -version` |

Note: the original kit's `examples/<framework>/` code-to-diagram templates (Spring Boot, FastAPI, and so on) were not part of the source, and they don't apply to this C++ library, so they weren't ported.
