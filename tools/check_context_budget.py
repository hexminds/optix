#!/usr/bin/env python3

# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

"""Size gates for session-startup context.

Only the Python 3 standard library is used (INV-05). Caps keep the startup
snapshot small: status is the only document read in full, so it must stay
current and compact; handoffs and cards are capped per file so one long
record cannot raise the cost of every later session.

Usage:
    python tools/check_context_budget.py             # check the repository
    python tools/check_context_budget.py --boot      # estimate startup tokens
    python tools/check_context_budget.py --selftest  # self-tests in temp dirs
"""

from __future__ import annotations

import argparse
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
KB = 1024

# (glob, per-file cap in bytes, label, effective-from date or None)
RULES = (
    ("docs/development-status.md", 20 * KB, "current-state snapshot", None),
    ("docs/README.md", 32 * KB, "document map", None),
    ("AGENTS.md", 16 * KB, "collaboration contract", None),
    (".ai/sessions/SESSION-*.md", 8 * KB, "session handoff", "2026-12-04"),
    ("tracking/task-cards/TC-*.md", 24 * KB, "task card", "2026-12-04"),
)

SESSION_DATE_RE = re.compile(r"SESSION-(\d{4})(\d{2})(\d{2})-")
CARD_DATE_RE = re.compile(r"^created:\s*(\d{4})-(\d{2})-(\d{2})\s*$", re.MULTILINE)


def file_date(path: Path, glob: str) -> str | None:
    if glob.endswith("SESSION-*.md"):
        match = SESSION_DATE_RE.search(path.name)
        return f"{match.group(1)}-{match.group(2)}-{match.group(3)}" if match else None
    if glob.endswith("TC-*.md"):
        match = CARD_DATE_RE.search(path.read_text(encoding="utf-8", errors="replace")[:600])
        return f"{match.group(1)}-{match.group(2)}-{match.group(3)}" if match else None
    return None


EXCLUDED_PARTS = frozenset(
    {"node_modules", ".git", "build", "dist", "vendor", ".vitepress"}
)


def is_first_party(path: Path, root: Path) -> bool:
    return not any(part in EXCLUDED_PARTS for part in path.relative_to(root).parts)


def measure(glob: str, root: Path) -> list[Path]:
    if "/" in glob:
        head, tail = glob.rsplit("/", 1)
        base = root / head
        if not base.is_dir():
            return []
        return sorted(
            p for p in base.rglob(tail)
            if p.is_file() and is_first_party(p, root)
        )
    base = root / glob
    return [base] if base.is_file() else []


def check_root(root: Path, rules=RULES) -> tuple[list[str], list[str]]:
    errors: list[str] = []
    notes: list[str] = []
    for glob, cap, label, since in rules:
        files = measure(glob, root)
        if not files:
            continue
        sizes = sorted(((p.stat().st_size, p) for p in files), reverse=True)
        notes.append(
            f"{label}: {len(files)} file(s), largest {sizes[0][0] / KB:.1f} KB / cap {cap / KB:.0f} KB"
        )
        for size, path in sizes:
            if size <= cap:
                continue
            if since is not None:
                date = file_date(path, glob)
                if date is not None and date < since:
                    continue
            rel = path.relative_to(root).as_posix()
            errors.append(f"{rel}: {size / KB:.1f} KB exceeds {cap / KB:.0f} KB ({label})")
    return errors, notes


def boot_files(root: Path) -> list[tuple[str, Path]]:
    items: list[tuple[str, Path]] = []
    agents = root / "AGENTS.md"
    if agents.is_file():
        items.append(("AGENTS.md (injected every turn)", agents))
    status = root / "docs" / "development-status.md"
    if status.is_file():
        items.append(("development-status.md (read in full)", status))
    sessions = root / ".ai" / "sessions"
    if sessions.is_dir():
        names = sorted(
            (p for p in sessions.rglob("SESSION-*.md") if p.parent == sessions),
            key=lambda p: p.name,
            reverse=True,
        )
        if names:
            items.append((f"{names[0].name} (newest handoff)", names[0]))
    return items


def estimate_tokens(path: Path) -> int:
    text = path.read_text(encoding="utf-8", errors="replace")
    cjk = sum(1 for ch in text if "\u4e00" <= ch <= "\u9fff")
    return int(cjk * 0.65 + (len(text) - cjk) / 3.8)


def check_boot(root: Path, max_tokens: int) -> tuple[list[str], list[str]]:
    errors: list[str] = []
    notes: list[str] = []
    total = 0
    for label, path in boot_files(root):
        tokens = estimate_tokens(path)
        total += tokens
        notes.append(f"{label}: {path.stat().st_size / KB:.1f} KB ~ {tokens:,} tokens")
    notes.append(f"startup total ~ {total:,} tokens / cap {max_tokens:,}")
    if total > max_tokens:
        errors.append(
            f"startup total ~ {total:,} tokens exceeds {max_tokens:,}: "
            "move history into development-log before compressing the handoff"
        )
    return errors, notes


def selftest() -> int:
    failures: list[str] = []
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "docs").mkdir()
        (root / ".ai" / "sessions").mkdir(parents=True)
        target = root / "docs" / "development-status.md"
        target.write_text("ok", encoding="utf-8")
        errors, notes = check_root(root, (("docs/development-status.md", 100, "sample", None),))
        if errors or not notes:
            failures.append("small file should pass with a note")
        target.write_text("x" * 200, encoding="utf-8")
        errors, _ = check_root(root, (("docs/development-status.md", 100, "sample", None),))
        if not errors:
            failures.append("oversized file should be reported")
        archived = (
            root / ".ai" / "sessions" / "archive" / "2026-11" / "SESSION-20261101-01.md"
        )
        archived.parent.mkdir(parents=True)
        archived.write_text("y" * 200, encoding="utf-8")
        errors, _ = check_root(
            root, ((".ai/sessions/SESSION-*.md", 100, "handoff", "2026-12-04"),)
        )
        if errors:
            failures.append("pre-effective-date old handoff should be skipped")
        new_one = root / ".ai" / "sessions" / "SESSION-20261204-01.md"
        new_one.write_text("z" * 200, encoding="utf-8")
        errors, _ = check_root(
            root, ((".ai/sessions/SESSION-*.md", 100, "handoff", "2026-12-04"),)
        )
        if not errors:
            failures.append("new oversized handoff should be reported")
        target.write_text("ok", encoding="utf-8")
        dependency = root / "docs" / "node_modules" / "dep" / "README.md"
        dependency.parent.mkdir(parents=True)
        dependency.write_text("d" * 200, encoding="utf-8")
        errors, _ = check_root(root, (("docs/README.md", 100, "sample", None),))
        if errors:
            failures.append("dependency README should be excluded from the document map")
    for item in failures:
        print(f"selftest: {item}")
    if not failures:
        print("selftest: ok (small / oversized / archived / new)")
    return 0 if not failures else 1


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Check startup context size limits")
    parser.add_argument("--selftest", action="store_true", help="run self-tests")
    parser.add_argument("--boot", action="store_true", help="estimate startup token total")
    parser.add_argument("--max-tokens", type=int, default=20000, help="boot threshold")
    args = parser.parse_args(argv)

    if args.selftest:
        return selftest()
    if args.boot:
        errors, notes = check_boot(ROOT, args.max_tokens)
        for note in notes:
            print(f"· {note}")
        if errors:
            print("")
            for err in errors:
                print(f"✗ {err}")
            return 1
        print("context-boot: ok")
        return 0

    errors, notes = check_root(ROOT)
    for note in notes:
        print(f"· {note}")
    if errors:
        print("")
        for err in errors:
            print(f"✗ {err}")
        return 1
    print("context-budget: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
