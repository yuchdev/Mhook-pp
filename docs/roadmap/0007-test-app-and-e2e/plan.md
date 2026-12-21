# Milestone 0007 - mhook-test-app Modernization and End-to-End Test

`mhook-test-app` is MhookPlus's only runnable demonstration of the library: it hooks `NtOpenProcess` and several Winsock calls (e.g. `getaddrinfo`) and prints what happened to the console for a human to read by eye. Milestones 0001-0006 have already restructured the repository, adopted C++20 and a GoogleTest-based test framework, and rewritten `disasm` and `mhook` — including the finalized `include/mhook/mhook.h` C ABI and the new `include/mhook/mhook.hpp` C++20 RAII wrapper — but the demo app itself, and the wrapper's real-world ergonomics, have not yet been exercised against the rewritten library. This milestone ports the demo app to the new root-level layout and C++20 idiom, dogfooding `mhook.hpp`, and — per the project's explicit requirement that the whole roadmap contain exactly one end-to-end test — adds a second, scriptable mode to that same binary that performs real hooking against real Windows APIs and asserts its own pass/fail, registered as the project's single `mhook_e2e` CTest entry.

This milestone is sequenced after milestone 0006 because it needs the finalized public API surface (both `mhook.h` and `mhook.hpp`) to exist before the demo app and its e2e mode can be written against it. The CI pipeline itself already exists by this point, from milestone 0005 story 06.0 — its unfiltered `ctest` invocation will pick up `mhook_e2e` automatically the moment this milestone registers it, on every push, with zero new CI work required. This milestone's first story renames the project itself — "MhookPlus" becomes "Mhook++", and the repository slug becomes `Mhook-pp` — in documentation and source comments only (zero code/build impact), so every remaining story here and every milestone after it (0008-0013) is authored under the new name from the start.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-rename-project-to-mhook-pp/README.md) | Rename project to Mhook++ and repository to Mhook-pp | Docs | "MhookPlus" → "Mhook++" across Markdown and source comments only; zero code/build change |
| [02.0](./02.0-port-demo-app-cxx20/README.md) | Port the demo app to C++20 under the new layout | Modernization | `mhook-test-app/src/*.cpp` rewritten in C++20, consuming `include/mhook/mhook.hpp` |
| [03.0](./03.0-scriptable-e2e-harness/README.md) | Scriptable end-to-end harness mode | Testing | `--e2e` mode on the same binary, plus the project's one `mhook_e2e` CTest entry |

## Rationale

There is currently zero automated testing and zero CI anywhere in MhookPlus; the existing demo app is validated only by a human reading console output. Milestones 0003-0006 close part of that gap with unit, mock, and integration tests, but those all exercise library internals or the public API directly, in-process — none of them launch the actual compiled binary a user would run, against real, unmocked Windows APIs, as a black box. That gap can only be closed by a true end-to-end test, and the user has explicitly capped the roadmap at exactly one such test, placed here rather than duplicated per-library, because `mhook-test-app` is already the natural vehicle: it is the one artifact in the repository that performs real cross-cutting hooking (`NtOpenProcess` plus Winsock) for a real-world-shaped demonstration. Reusing it for the e2e mode avoids building a second, parallel "real API" harness that would only duplicate what the demo app already does.

## Key constraints

- Exactly one e2e test exists in the entire roadmap: `mhook_e2e`, defined in story 03.0. No other milestone (0001-0006, 0008, 0009) may add a second — this is a hard requirement from the user, not a default.
- Story 01.0 (the rename) touches Markdown documentation and source comments only — zero CMake target, identifier, namespace, macro, file path, or `#include` change, and zero effect on the build.
- Story 02.0 is a pure modernization: console output for the default (non-`--e2e`) invocation must remain observably identical to the pre-rewrite baseline captured in milestone 0001's story 03.0 — no new hooks, no new demo behavior, no reordering of printed lines.
- The e2e mode added in story 03.0 must run the real, compiled `mhook-test-app` binary as a separate process launched by CTest (`add_test(NAME mhook_e2e COMMAND mhook-test-app --e2e)`), not call library internals in-process — that is what distinguishes it from the integration tests already covered in milestone 0006.
- The e2e mode must use real Windows APIs (`NtOpenProcess`, Winsock) with no mocks or fakes, consistent with milestones 0003-0006 already covering the mocked/unit path.
- `mhook-test-app` continues to link `ws2_32` and depend on `mhook` (and transitively `disasm`), unchanged from the layout fixed in milestone 0001.

## Non-goals

- No changes to `mhook/` or `disasm/` library source — this milestone only touches `mhook-test-app/`.
- No additional e2e tests beyond the single `mhook_e2e` entry — further scenarios belong inside that one test's assertions, not as new CTest entries.
- No new CI wiring — `mhook_e2e` is only registered with CTest here; the GitHub Actions workflow already exists from milestone 0005 story 06.0, and its unfiltered `ctest` invocation picks up this new test automatically, with no change to the workflow itself required.
- No new public API surface in `mhook.h` / `mhook.hpp` — this milestone consumes the API finalized in milestone 0006 and must not request changes to it.

## Dependency graph

```mermaid
flowchart TD
  R["Story 01.0<br/>Rename to Mhook++ / Mhook-pp"] --> A["Story 02.0<br/>Port demo app to C++20"]
  A --> B["Story 03.0<br/>Scriptable e2e harness mode"]
  B --> M["Milestone exit:<br/>ctest includes exactly one e2e test (mhook_e2e)<br/>that launches the real mhook-test-app binary,<br/>hooks real Windows APIs with no mocks,<br/>and passes/fails on programmatic assertions"]
```
