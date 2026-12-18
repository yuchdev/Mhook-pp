#!/usr/bin/env python3
"""MhookPlus secret scanner (Junie port of the Claude-kit ``secret_scan`` hook).

Usage::

    python3 .junie/skills/secret-scan/scripts/secret_scan.py <file> [<file> ...]
    git diff HEAD | python3 .junie/skills/secret-scan/scripts/secret_scan.py --stdin

Scans files on disk (or text piped on stdin) for high-signal credential shapes.
Exit code 0 = clean, 1 = at least one finding. Only a short excerpt of each
offending line is printed - never more of the secret than that.

The Claude kit also ran this engine as a blocking pre-write hook. This project
does not wire that up for Junie, so run this script explicitly - see the
``secret-scan`` skill and ``.junie/guidelines.md``.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

# Repo root is four levels up from .junie/skills/secret-scan/scripts/.
REPO_ROOT = Path(__file__).resolve().parents[4]

PATTERNS: dict[str, re.Pattern[str]] = {
    "AWS access key id": re.compile(r"\bAKIA[0-9A-Z]{16}\b"),
    "AWS secret access key": re.compile(r"(?i)aws_secret_access_key\s*[=:]\s*['\"]?[A-Za-z0-9/+=]{40}"),
    "Anthropic API key": re.compile(r"\bsk-ant-[A-Za-z0-9_\-]{20,}"),
    "OpenAI API key": re.compile(r"\bsk-(?:proj-)?[A-Za-z0-9]{20,}"),
    "Google API key": re.compile(r"\bAIza[0-9A-Za-z_\-]{35}\b"),
    "GitHub token": re.compile(r"\bgh[pousr]_[A-Za-z0-9]{36,}\b"),
    "Slack token": re.compile(r"\bxox[baprs]-[A-Za-z0-9-]{10,}"),
    "Private key block": re.compile(r"-----BEGIN (?:RSA |EC |OPENSSH |PGP )?PRIVATE KEY-----"),
    "Generic assigned secret": re.compile(
        r"(?i)(password|passwd|secret|token|api[_-]?key)\s*[=:]\s*['\"](?P<value>[^'\"\s]{8,})['\"]"
    ),
    "Postgres URL with password": re.compile(r"postg(?:res|resql)://[^:\s]+:[^@\s]+@"),
}

# Only the keyword-driven pattern can be tripped by a pointer value such as
# `token = "0x00007fff5fbff8c0"`, common in a hooking library. A 64-bit address
# is at most 16 hex digits, while hex-encoded keys worth catching are 32+.
ADDRESS_EXEMPT_TYPES = frozenset({"Generic assigned secret"})
_MEM_ADDRESS_RE = re.compile(r"0[xX][0-9a-fA-F]{1,16}[uUlL]{0,3}")

ALLOWLIST = (
    "example", "placeholder", "your-", "your_", "changeme", "dummy",
    "xxxx", "${", "<your", "redacted", "fake", "test",
)

SKIP_SUFFIXES = {".lock", ".png", ".jpg", ".jpeg", ".gif", ".pdf", ".dmp", ".db"}


def _is_placeholder(line: str) -> bool:
    low = line.lower()
    return any(token in low for token in ALLOWLIST)


def _is_memory_address(value: str) -> bool:
    return bool(_MEM_ADDRESS_RE.fullmatch(value.replace("_", "")))


def scan_text(text: str) -> list[tuple[str, int, str]]:
    """Return ``(finding_type, line_number, short_excerpt)`` tuples."""
    hits: list[tuple[str, int, str]] = []
    for lineno, line in enumerate(text.splitlines(), start=1):
        if _is_placeholder(line):
            continue
        for name, pattern in PATTERNS.items():
            match = pattern.search(line)
            if match is None:
                continue
            if name in ADDRESS_EXEMPT_TYPES:
                value = match.groupdict().get("value")
                if value and _is_memory_address(value):
                    continue
            hits.append((name, lineno, line.strip()[:120]))
    return hits


def main(argv: list[str]) -> int:
    if not argv:
        print(__doc__)
        return 2
    total = 0
    if argv == ["--stdin"]:
        for name, lineno, excerpt in scan_text(sys.stdin.read()):
            total += 1
            print(f"<stdin>:{lineno}: {name}: {excerpt}")
    else:
        for raw in argv:
            p = Path(raw)
            if not p.is_absolute():
                p = Path.cwd() / p
            if not p.is_file() or p.suffix.lower() in SKIP_SUFFIXES:
                continue
            try:
                text = p.read_text(encoding="utf-8", errors="ignore")
            except OSError as exc:
                sys.stderr.write(f"secret-scan: cannot read {p}: {exc}; skipped.\n")
                continue
            try:
                rel = p.resolve().relative_to(REPO_ROOT)
            except ValueError:
                rel = p
            for name, lineno, excerpt in scan_text(text):
                total += 1
                print(f"{rel}:{lineno}: {name}: {excerpt}")
    if total:
        print(f"\nsecret-scan: {total} potential secret(s) found.")
        return 1
    print("secret-scan: clean.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
