#!/usr/bin/env python3
"""Fast Markdown link/anchor checker (Junie port of the Claude-kit ``doc_link_check`` hook).

Usage::

    python3 .junie/skills/link-check/scripts/doc_link_check.py [<file.md> ...]

With no paths, scans every ``*.md`` under ``docs/`` and ``.junie/`` plus the
repo-root Markdown files. Checks that relative links resolve to an existing
file and that ``#anchor`` fragments match a GitHub-style heading slug (or an
explicit ``<a id/name>``) in the target. External links are skipped.

Exit code 0 = clean, 1 = problems found.

The Claude kit ran this automatically after every Markdown edit and at session
end. This project doesn't do that for Junie, so run it explicitly - see the
``link-check`` skill.
"""

from __future__ import annotations

import re
import sys
from collections.abc import Iterator
from pathlib import Path

# Repo root is four levels up from .junie/skills/link-check/scripts/.
REPO_ROOT = Path(__file__).resolve().parents[4]

_LINK_RE = re.compile(r"\[([^\]]*)\]\(([^)]+)\)")
_HEADING_RE = re.compile(r"^(#{1,6})\s+(.*)$")
_HTML_ANCHOR_RE = re.compile(r'<a\s+[^>]*?(?:id|name)=["\']([^"\']+)["\']', re.I)


def slugify(text: str) -> str:
    """GitHub heading slug: lowercase, drop non-word/space/hyphen chars, each
    whitespace char becomes a hyphen (no run-collapsing, no trimming)."""
    text = text.strip().lower()
    text = re.sub(r"[^\w\s-]", "", text)
    return re.sub(r"\s", "-", text)


def heading_slugs(md_path: Path) -> set[str]:
    slugs: set[str] = set()
    try:
        lines = md_path.read_text(encoding="utf-8").splitlines()
    except OSError as exc:
        sys.stderr.write(f"doc_link_check: cannot read {md_path}: {exc}\n")
        return slugs
    seen: dict[str, int] = {}
    in_code = False
    for line in lines:
        if line.strip().startswith("```"):
            in_code = not in_code
            continue
        if in_code:
            continue
        slugs.update(_HTML_ANCHOR_RE.findall(line))
        m = _HEADING_RE.match(line)
        if not m:
            continue
        text = re.sub(r"[`*_]", "", m.group(2))
        text = re.sub(r"\[([^\]]*)\]\([^)]*\)", r"\1", text)
        base = slugify(text)
        n = seen.get(base, 0)
        seen[base] = n + 1
        slugs.add(base if n == 0 else f"{base}-{n}")
    return slugs


def find_broken_links(md_path: Path) -> list[str]:
    problems: list[str] = []
    try:
        lines = md_path.read_text(encoding="utf-8").splitlines()
    except OSError as exc:
        sys.stderr.write(f"doc_link_check: cannot read {md_path}: {exc}\n")
        return problems
    in_code = False
    for lineno, line in enumerate(lines, start=1):
        if line.strip().startswith("```"):
            in_code = not in_code
            continue
        if in_code:
            continue
        # Ignore link-shaped text inside inline code spans (e.g. `[text](path)` examples).
        for m in _LINK_RE.finditer(re.sub(r"`[^`]*`", "", line)):
            raw = m.group(2).strip()
            if not raw:
                continue
            target = raw.split()[0]
            if target.startswith(("http://", "https://", "mailto:")):
                continue
            path_part, _, anchor = target.partition("#")
            if path_part and not re.search(r"\w", path_part):
                continue
            if path_part and any(c in path_part for c in "*?{"):
                continue  # glob / template path, not a real link
            if path_part:
                base = REPO_ROOT if path_part.startswith("/") else md_path.parent
                target_path = (base / path_part.lstrip("/")).resolve()
                if not target_path.exists():
                    problems.append(f"{md_path}:{lineno}: broken link -> {target} (file not found)")
                    continue
            else:
                target_path = md_path
            if anchor and target_path.suffix.lower() == ".md" and anchor not in heading_slugs(target_path):
                problems.append(
                    f"{md_path}:{lineno}: broken anchor -> {target} "
                    f"(no heading slug '{anchor}' in {target_path.name})"
                )
    return problems


def iter_markdown_files(paths: list[str]) -> Iterator[Path]:
    if paths:
        for raw in paths:
            p = Path(raw)
            if not p.is_absolute():
                p = Path.cwd() / p
            if p.is_dir():
                yield from sorted(p.rglob("*.md"))
            elif p.is_file():
                yield p
        return
    yield from sorted(REPO_ROOT.glob("*.md"))
    for root_name in ("docs", ".junie"):
        root = REPO_ROOT / root_name
        if root.is_dir():
            yield from sorted(root.rglob("*.md"))


def main(argv: list[str]) -> int:
    problems: list[str] = []
    for md in iter_markdown_files(argv):
        problems.extend(find_broken_links(md))
    for p in problems:
        print(p)
    if problems:
        print(f"\ndoc_link_check: {len(problems)} problem(s) found.")
        return 1
    print("doc_link_check: clean.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
