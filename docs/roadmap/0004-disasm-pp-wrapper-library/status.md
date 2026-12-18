Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Scaffold the disasm-pp target | ⬜ Not started | ⬜ |
| 02.0 | Implement the C++20 wrapper surface | ⬜ Not started | ⬜ |
| 03.0 | disasm-pp test target and decode-battery tests | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-18, milestone replaced:** This milestone replaces the original "disasm library rewrite" scope (a deep C++20 rewrite of `disasm`'s own logic files) per an explicit user architectural decision: wrap, don't rewrite. `disasm` is permanently frozen beyond milestone 0001's relocation — no internal rewrite, no new tests inside `disasm/` itself. Instead, a new root-level `disasm-pp` target wraps `disasm`'s existing, already-`extern "C"`-safe C API in a `std::span`/`std::expected`-based C++20 surface. No implementation has started under either the old or the new scope.

## Task details

### Story 01.0 - Scaffold the disasm-pp target (⬜ Not started)

**Delivered:** Not yet — see [README.md](01.0-scaffold-disasm-pp-target/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 02.0 - Implement the C++20 wrapper surface (⬜ Not started)

**Delivered:** Not yet — see [README.md](02.0-implement-cxx20-wrapper-surface/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 03.0 - disasm-pp test target and decode-battery tests (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-disasm-pp-test-target-and-decode-battery/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

## Milestone 4 - closing summary

Not yet reached. This milestone has not been started.
