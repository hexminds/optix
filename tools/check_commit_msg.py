#!/usr/bin/env python3

# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

"""Unified commit message gate for the Hexminds native stack.

Enforces:
    <type>(<scope>): <ANCHOR> <subject>

Where:
    - type   : feat | fix | perf | refactor | test | docs | build | ci | chore | style | revert
    - scope  : lowercase slug (e.g. parser, options, validators, format, alloc, cli, docs, build, tests)
    - ANCHOR : traceability anchor at the start of the subject, e.g.
               TC-037, ADR-0015, INV-01, BUG-022, TRI-REPO
    - subject: non-empty concise description after the anchor

Auto-generated Merge / Revert / fixup! / squash! commits are allowed.

Usage:
    python tools/check_commit_msg.py <commit-msg-file>
    python tools/check_commit_msg.py --selftest
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

TYPES = (
    "feat",
    "fix",
    "perf",
    "refactor",
    "test",
    "docs",
    "build",
    "ci",
    "chore",
    "style",
    "revert",
)

HEADER_RE = re.compile(
    r"^(?:"
    + "|".join(TYPES)
    + r")\([a-z0-9][a-z0-9_-]*\):\s+"
    r"(?P<anchor>[A-Z][A-Z0-9_-]{1,24})\s+"
    r"(?P<subject>.+)$"
)

BYPASS_PREFIXES = ("Merge ", "Revert ", "fixup! ", "squash! ")


def validate_subject(first_line: str) -> tuple[bool, str]:
    line = first_line.strip()
    if not line:
        return False, "commit subject line is empty"
    if line.startswith(BYPASS_PREFIXES):
        return True, "auto-generated commit bypassed"
    m = HEADER_RE.match(line)
    if not m:
        return (
            False,
            "commit subject must match `<type>(<scope>): <ANCHOR> <subject>` "
            "(e.g. `docs(docs): TC-037 add Apache-2.0 and baseline tools`)",
        )
    if len(m.group("subject").strip()) < 3:
        return False, "commit subject description after anchor is too short"
    return True, "ok"


def first_non_comment_line(text: str) -> str:
    for raw in text.splitlines():
        s = raw.strip()
        if not s or s.startswith("#"):
            continue
        return s
    return ""


def selftest() -> int:
    good = [
        "feat(cli): TC-027 add optix init command",
        "docs(docs): TC-037 add Apache-2.0 and baseline tools",
        "chore(build): TC-037 align root governance files",
        "fix(parser): BUG-020 diagnose unreadable response files",
        "docs(plan): TRI-REPO align with native baseline",
        "Merge branch 'dev' into master",
        'Revert "docs(docs): TC-037 add Apache-2.0 and baseline tools"',
    ]
    bad = [
        "",
        "update docs",
        "feat: missing scope and anchor",
        "feat(cli): missing anchor lowercase subject",
        "feat(cli): add feature [TC-037]",
        "unknown(cli): TC-037 invalid type",
        "feat(cli): TC-037 a",
    ]
    failures: list[str] = []
    for msg in good:
        ok, reason = validate_subject(msg)
        if not ok:
            failures.append(f"expected PASS for {msg!r}, got FAIL: {reason}")
    for msg in bad:
        ok, _ = validate_subject(msg)
        if ok:
            failures.append(f"expected FAIL for {msg!r}, got PASS")
    if failures:
        for f in failures:
            print(f"FAIL {f}", file=sys.stderr)
        return 1
    print(f"commit-msg selftest: OK ({len(good)} valid, {len(bad)} invalid)")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Validate commit message format.")
    parser.add_argument("--selftest", action="store_true", help="Run built-in unit tests.")
    parser.add_argument("msg_file", nargs="?", help="Path to commit message file.")
    args = parser.parse_args(argv)

    if args.selftest:
        return selftest()
    if not args.msg_file:
        parser.error("msg_file is required unless --selftest is given")

    path = Path(args.msg_file)
    try:
        text = path.read_text(encoding="utf-8", errors="replace")
    except OSError as exc:
        print(f"commit-msg: failed to read {path}: {exc}", file=sys.stderr)
        return 1

    first = first_non_comment_line(text)
    ok, reason = validate_subject(first)
    if not ok:
        print(f"[commit-msg] FAIL: {reason}", file=sys.stderr)
        print(f"[commit-msg] got : {first!r}", file=sys.stderr)
        print(
            "[commit-msg] expected: <type>(<scope>): <ANCHOR> <subject>\n"
            "  types : feat | fix | perf | refactor | test | docs | build | ci | chore | style | revert\n"
            "  anchor: TC-xxx / ADR-xxxx / BUG-xxx / INV-xx / TRI-REPO",
            file=sys.stderr,
        )
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
