#!/usr/bin/env python
# SPDX-License-Identifier: Apache-2.0
# Copyright (c) 2026 Hexminds Technology Co., Ltd.
"""Document version commit lock: reject a body change whose version was not bumped.

Usage:

    python tools/doc_version.py --check
    python tools/doc_version.py --bump docs/process/tdd-policy.md
    python tools/doc_version.py --selftest
    python tools/doc_version.py --root <repo-root>

Rules (see docs/process/document-versioning.md):

  - Compare against HEAD; documents absent from HEAD (new files) are skipped.
  - Body (frontmatter excluded) changed while version is unchanged -> error.
  - Only frontmatter changed with a bumped version -> pass.
  - The ADR template is exempt; VitePress user docs are not governed.
  - Outside a Git repository: print "skipped" and exit 0.

Exit code: 0 = pass or skipped; 1 = a body change was not version-bumped.
"""

from __future__ import annotations

import argparse
import datetime
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

EXEMPT_NAMES = {"0000-template.md"}
VERSION_RE = re.compile(r"^version:\s*(\d+)\.(\d+)\s*$", re.MULTILINE)
DATE_LINE_RE = re.compile(r"^last_reviewed:\s*.*$", re.MULTILINE)


def controlled_files(root: Path) -> list[Path]:
    files = [root / "AGENTS.md"]
    docs = root / "docs"
    if docs.is_dir():
        for name in ("README.md", "development-status.md", "development-log.md"):
            path = docs / name
            if path.is_file():
                files.append(path)
        for folder in ("process", "plan", "adr"):
            base = docs / folder
            if base.is_dir():
                files.extend(
                    p for p in sorted(base.rglob("*.md"))
                    if p.is_file() and p.name not in EXEMPT_NAMES
                )
    return [p for p in files if p.is_file()]


def split_frontmatter(text: str) -> tuple[str, str]:
    lines = text.split("\n")
    if not lines or lines[0].strip() != "---":
        return "", text
    for idx in range(1, len(lines)):
        if lines[idx].strip() == "---":
            return "\n".join(lines[1:idx]), "\n".join(lines[idx + 1:])
    return "", text


def read_version(text: str) -> tuple[int, int] | None:
    match = VERSION_RE.search(split_frontmatter(text)[0])
    if not match:
        return None
    return int(match.group(1)), int(match.group(2))


def git(root: Path, *args: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        ["git", "-C", str(root), *args],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )


def is_git_repo(root: Path) -> bool:
    try:
        result = git(root, "rev-parse", "--is-inside-work-tree")
    except (OSError, subprocess.SubprocessError):
        return False
    return result.returncode == 0 and result.stdout.strip() == "true"


def head_text(root: Path, rel: str) -> str | None:
    result = git(root, "show", f"HEAD:{rel}")
    if result.returncode != 0:
        return None
    return result.stdout


def check(root: Path) -> tuple[bool, list[str], dict[str, int]]:
    if not is_git_repo(root):
        return True, [], {"skipped": 1, "checked": 0, "stale": 0}
    errors: list[str] = []
    checked = 0
    stale = 0
    for path in controlled_files(root):
        rel = path.relative_to(root).as_posix()
        old = head_text(root, rel)
        if old is None:
            continue
        new = path.read_text(encoding="utf-8")
        if old == new:
            continue
        checked += 1
        old_version = read_version(old)
        new_version = read_version(new)
        if old_version is None or new_version is None:
            continue
        if split_frontmatter(old)[1] == split_frontmatter(new)[1]:
            continue
        if new_version == old_version:
            stale += 1
            errors.append(
                f"{rel}: body changed but version is still "
                f"{old_version[0]}.{old_version[1]} "
                f"(expected {old_version[0]}.{old_version[1] + 1})"
            )
    return not errors, errors, {"skipped": 0, "checked": checked, "stale": stale}


def bump(root: Path, targets: list[str]) -> int:
    today = datetime.date.today().isoformat()
    rc = 0
    for raw in targets:
        path = (root / raw).resolve() if not Path(raw).is_absolute() else Path(raw)
        if not path.is_file():
            print(f"doc_version: file not found: {raw}")
            rc = 1
            continue
        text = path.read_text(encoding="utf-8")
        version = read_version(text)
        head, body = split_frontmatter(text)
        if version is None or not head:
            print(f"doc_version: {raw} has no version/frontmatter, skipped")
            rc = 1
            continue
        new_version = f"{version[0]}.{version[1] + 1}"
        new_head = VERSION_RE.sub(f"version: {new_version}", head, count=1)
        if DATE_LINE_RE.search(new_head):
            new_head = DATE_LINE_RE.sub(f"last_reviewed: {today}", new_head, count=1)
        with path.open("w", encoding="utf-8", newline="\n") as handle:
            handle.write("---\n" + new_head + "\n---\n" + body)
        print(f"doc_version: {raw} {version[0]}.{version[1]} -> {new_version}")
    return rc


def _selftest() -> int:
    failures: list[str] = []
    doc = (
        "---\ntitle: sample\ndoc_id: DOC-SAMPLE\nversion: 0.1\nstatus: Accepted\n"
        "owner: tester\nlast_reviewed: 2026-01-01\nsource_of_truth: true\n---\n\n"
        "# sample\n\nbody\n"
    )
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "docs" / "process").mkdir(parents=True)
        (root / "AGENTS.md").write_text(
            "---\ntitle: agents\nversion: 0.1\n---\n\nrules\n", encoding="utf-8"
        )
        target = root / "docs" / "process" / "sample.md"
        target.write_text(doc, encoding="utf-8")
        git(root, "init", "-q")
        # A globally configured signing key can make fixture commits fail in
        # non-interactive runs; signing is irrelevant to the version lock.
        git(root, "-c", "user.email=t@example.com", "-c", "user.name=t", "add", "-A")
        git(root, "-c", "user.email=t@example.com", "-c", "user.name=t",
            "-c", "commit.gpgsign=false", "commit", "-qm", "init")
        ok, errors, _ = check(root)
        if not ok:
            failures.append(f"baseline should pass: {errors}")
        target.write_text(doc.replace("body\n", "body changed\n"), encoding="utf-8")
        ok, errors, stats = check(root)
        if ok:
            failures.append("undetected body change without bump")
        elif not any("expected 0.2" in e for e in errors):
            failures.append(f"error text missing expected version: {errors}")
        if stats["stale"] != 1:
            failures.append(f"stale count should be 1, got {stats['stale']}")
        if bump(root, ["docs/process/sample.md"]) != 0:
            failures.append("bump failed")
        ok, errors, _ = check(root)
        if not ok:
            failures.append(f"still failing after bump: {errors}")
        if read_version(target.read_text(encoding="utf-8")) != (0, 2):
            failures.append("bump did not produce 0.2")
    for item in failures:
        print(f"selftest: {item}")
    if not failures:
        print("selftest: ok (baseline / stale / bump)")
    return 0 if not failures else 1


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Document version commit lock")
    parser.add_argument("--root", type=Path, default=ROOT, help="repository root")
    parser.add_argument("--check", action="store_true", help="check version bumps (default)")
    parser.add_argument("--bump", nargs="+", metavar="FILE", help="bump version by 0.1")
    parser.add_argument("--selftest", action="store_true", help="run self-tests")
    args = parser.parse_args(argv)

    if args.selftest:
        return _selftest()
    if args.bump:
        return bump(args.root.resolve(), args.bump)

    ok, errors, stats = check(args.root.resolve())
    print(
        "doc_version: {checked} changed docs, {stale} stale, {skipped} skipped".format(**stats)
    )
    for err in errors:
        print(f"✗ {err}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
