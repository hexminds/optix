#!/usr/bin/env python

# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

"""Validate the governance document framework (frontmatter / IDs / ADRs / links / index).

Usage:

    python tools/check_docs.py
    python tools/check_docs.py --root <repo-root>    # used by self-tests
    python tools/check_docs.py --selftest            # inject one error of each class

Checks:

  1. Every governed Markdown file has frontmatter with all required fields.
     Governed files are AGENTS.md plus docs/README.md, development-status.md,
     development-log.md, docs/process/**, docs/plan/**, docs/adr/**, and
     docs/development/**. VitePress user docs under docs/guide, docs/api,
     docs/examples and docs/index.md are NOT governed and are never checked here.
  2. doc_id (adr_id for ADRs) is globally unique.
  3. ADR file names match adr_id; numbering is continuous from 0001; the
     ADR index covers every ADR.
  4. Relative Markdown links point to existing files.
  5. docs/README.md lists every governed document.
  6. Referenced IDs exist: ADR-NNNN, INV-NN, BUG-NNN, SESSION-YYYYMMDD-NN,
     RISK-NN, TC-NNN.
  7. Every text file in the repository is written in English. CJK characters
     are allowed only in the files listed in ALLOWED_NON_ASCII and under
     docs/zh-*, where they are the localized user documentation (see
     CONTRIBUTING.md -> "Language").
  8. The localized user site mirrors the English one: every published English
     page under docs/ has a docs/zh-Hans/ counterpart at the same relative path,
     and every zh-Hans page has an English original.
  9. Every ADR declaring `tech_selection:` in frontmatter (the template field)
     has a section in docs/development/tech-selection.md with all four elements
     and at least two complete fenced code blocks, unless it declares
     `tech_selection: N/A: <reason>`. Historical ADRs without the field are
     grandfathered.

Exit code: 0 = all checks pass; 1 = problems found (printed line by line).
"""

from __future__ import annotations

import argparse
import os
import re
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

REQUIRED_FIELDS = (
    "title",
    "version",
    "status",
    "owner",
    "last_reviewed",
    "source_of_truth",
)
DOC_STATUS = {"Draft", "Accepted", "Deprecated"}
ADR_STATUS = {"Proposed", "Accepted", "Superseded", "Deprecated", "Rejected"}
VERSION_RE = re.compile(r"^\d+\.\d+$")
DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
ADR_FILE_RE = re.compile(r"^(\d{4})-(.+)\.md$")
ADR_ID_RE = re.compile(r"^ADR-(\d{4})$")
LINK_RE = re.compile(r"\]\(([^)\s]+)\)")

REF_PATTERNS = {
    "ADR": re.compile(r"\bADR-(\d{4})\b"),
    "INV": re.compile(r"\bINV-(\d{2})\b"),
    "BUG": re.compile(r"\bBUG-(\d{3})\b"),
    "SESSION": re.compile(r"\bSESSION-(\d{8}-\d{2})\b"),
    "RISK": re.compile(r"\bRISK-(\d{2})\b"),
    "TC": re.compile(r"\bTC-(\d{3})\b"),
}
BUG_HEADING_RE = re.compile(r"^##\s+(BUG-\d{3})\b", re.MULTILINE)
RISK_ROW_RE = re.compile(r"^\|\s*(RISK-\d{2})\s*\|", re.MULTILINE)
INV_ROW_RE = re.compile(r"\bINV-\d{2}\b")
TECH_SELECTION_REL = "docs/development/tech-selection.md"
REQUIRED_SELECTION_ELEMENTS = (
    "Background and problem",
    "Alternatives compared",
    "Decision and trade-offs",
    "Complete positive and negative examples",
)

# English-only rule (CONTRIBUTING.md -> "Language"). CJK ranges cover the CJK
# Unified Ideographs and Extension A, CJK punctuation, and full-width forms.
# Code and English documentation must stay ASCII-clean; the Chinese user-site
# translation under docs/zh-Hans/ and the Unicode examples are the only exceptions.
CJK_RE = re.compile(r"[\u3400-\u4dbf\u4e00-\u9fff\u3000-\u303f\uff00-\uffef]")
ALLOWED_NON_ASCII = {
    "README.zh-Hans.md",
    "docs/guide/unicode.md",
    "docs/api/unicode.md",
}
ALLOWED_NON_ASCII_PREFIXES = (
    ".ai/inbox/",  # gitignored cross-repo handoff dropbox, not repository prose
    "docs/.vitepress/locales/zh-",
    "docs/zh-Hans/",
    "docs/zh-Hant/",
)
SKIP_DIRS = {
    ".git",
    ".workbuddy",
    ".local",
    ".temp",
    "build",
    "builddir",
    "node_modules",
    "__pycache__",
    "dist",
    "cache",
    "out",
}


def text_files(root: Path) -> list[Path]:
    """Yield every UTF-8 text file in the repository, skipping build and local state."""
    found: list[Path] = []
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [d for d in dirnames if d not in SKIP_DIRS]
        for name in filenames:
            path = Path(dirpath) / name
            try:
                if path.stat().st_size > 4 * 1024 * 1024:
                    continue
                with path.open("rb") as handle:
                    if b"\x00" in handle.read(2048):
                        continue
                path.read_text(encoding="utf-8")
            except (OSError, UnicodeDecodeError):
                continue
            found.append(path)
    return found


def check_language(root: Path) -> tuple[int, list[str]]:
    """Fail on CJK text outside the documented Unicode-sample allowlist."""
    errors: list[str] = []
    checked = 0
    for path in text_files(root):
        rel = path.relative_to(root).as_posix()
        if rel in ALLOWED_NON_ASCII or rel.startswith(ALLOWED_NON_ASCII_PREFIXES):
            continue
        checked += 1
        try:
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
        matches = CJK_RE.findall(text)
        if matches:
            first = text[: CJK_RE.search(text).start()].count("\n") + 1
            errors.append(
                f"{rel}:{first}: non-English text ({len(matches)} CJK characters); "
                "English only per CONTRIBUTING.md -> Language"
            )
    return checked, errors


# The user site is bilingual: English at docs/, Simplified Chinese mirrored one
# page at a time under docs/zh-Hans/. The parity gate could not run while the
# translation was partial, so it was deferred until every page existed; see
# docs/zh-Hans/TRANSLATION.md.
LOCALE_DIR = "zh-Hans"
NON_USER_DOC_DIRS = {"process", "plan", "adr", "development"}
NON_USER_DOC_FILES = {"README.md", "development-status.md", "development-log.md"}
LOCALE_ONLY_FILES = {"TRANSLATION.md"}


def skipped_path(rel: Path) -> bool:
    """True when any part of the path is a build, dependency, or VCS directory."""
    return any(part in SKIP_DIRS for part in rel.parts)


def user_pages(docs: Path) -> list[Path]:
    """Return published English user pages, relative to docs/."""
    pages: list[Path] = []
    for path in sorted(docs.rglob("*.md")):
        rel = path.relative_to(docs)
        if rel.parts[0] in NON_USER_DOC_DIRS:
            continue
        # Skip the localized trees themselves, VitePress internals, and any
        # installed dependency tree (docs/node_modules ships .md files too).
        if rel.parts[0].startswith(".") or rel.parts[0].startswith("zh-"):
            continue
        if skipped_path(rel):
            continue
        if len(rel.parts) == 1 and rel.name in NON_USER_DOC_FILES:
            continue
        pages.append(rel)
    return pages


def check_locale_parity(root: Path) -> tuple[int, list[str]]:
    """Require a one-to-one pairing between English and zh-Hans user pages."""
    docs = root / "docs"
    if not docs.is_dir():
        return 0, []
    english = user_pages(docs)
    if not english:
        return 0, []
    localized = docs / LOCALE_DIR
    if not localized.is_dir():
        return 0, [
            f"docs/{LOCALE_DIR}: missing localized tree; "
            f"{len(english)} English page(s) have no counterpart"
        ]
    expected = set(english)
    present = {
        path.relative_to(localized)
        for path in sorted(localized.rglob("*.md"))
        if path.name not in LOCALE_ONLY_FILES
        and not skipped_path(path.relative_to(localized))
    }
    errors: list[str] = []
    for rel in sorted(expected - present):
        errors.append(
            f"docs/{LOCALE_DIR}/{rel.as_posix()}: missing translation "
            f"of docs/{rel.as_posix()}"
        )
    for rel in sorted(present - expected):
        errors.append(
            f"docs/{LOCALE_DIR}/{rel.as_posix()}: no English counterpart "
            f"at docs/{rel.as_posix()}"
        )
    return len(expected), errors


def governed_files(root: Path) -> list[Path]:
    """Return the explicit governed document set, never the VitePress user docs."""
    files = [root / "AGENTS.md"]
    docs = root / "docs"
    if docs.is_dir():
        for name in ("README.md", "development-status.md"):
            path = docs / name
            if path.is_file():
                files.append(path)
        for folder in ("process", "plan", "adr", "development"):
            base = docs / folder
            if base.is_dir():
                files.extend(sorted(p for p in base.rglob("*.md") if p.is_file()))
    return [p for p in files if p.is_file()]


def parse_frontmatter(path: Path) -> tuple[dict[str, str] | None, list[str]]:
    try:
        text = path.read_text(encoding="utf-8")
    except OSError as exc:
        return None, [f"{path}: cannot read ({exc})"]
    lines = text.split("\n")
    if not lines or lines[0].strip() != "---":
        return None, [f"{path}: missing frontmatter (first line is not ---)"]
    fields: dict[str, str] = {}
    for idx in range(1, len(lines)):
        line = lines[idx]
        if line.strip() == "---":
            return fields, []
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        if ":" not in line:
            return None, [f"{path}:{idx + 1}: unparsable frontmatter line: {line!r}"]
        key, _, value = line.partition(":")
        fields[key.strip()] = value.strip()
    return None, [f"{path}: frontmatter not closed (missing ---)"]


def check_fields(
    path: Path, fields: dict[str, str], is_adr: bool, skip_values: bool = False
) -> list[str]:
    errors: list[str] = []
    id_key = "adr_id" if is_adr else "doc_id"
    if id_key not in fields:
        errors.append(f"{path.name}: missing {id_key}")
    for key in REQUIRED_FIELDS:
        if key not in fields:
            errors.append(f"{path.name}: missing field {key}")
    if "title" in fields and not fields["title"]:
        errors.append(f"{path.name}: title is empty")
    if skip_values:
        return errors
    if "version" in fields and not VERSION_RE.match(fields["version"]):
        errors.append(f"{path.name}: version must be x.y, got {fields['version']!r}")
    allowed = ADR_STATUS if is_adr else DOC_STATUS
    if "status" in fields and fields["status"] not in allowed:
        errors.append(f"{path.name}: status={fields['status']!r} not in {sorted(allowed)}")
    if "owner" in fields and not fields["owner"]:
        errors.append(f"{path.name}: owner is empty")
    if "last_reviewed" in fields and not DATE_RE.match(fields["last_reviewed"]):
        errors.append(
            f"{path.name}: last_reviewed must be YYYY-MM-DD, got {fields['last_reviewed']!r}"
        )
    if "source_of_truth" in fields and fields["source_of_truth"] not in {"true", "false"}:
        errors.append(
            f"{path.name}: source_of_truth must be true/false, got {fields['source_of_truth']!r}"
        )
    return errors


def archived_session(root: Path, cleaned: str) -> bool:
    name = Path(cleaned).name
    if not name.startswith("SESSION-"):
        return False
    archive = root / ".ai" / "sessions" / "archive"
    return archive.is_dir() and any(archive.rglob(name))


def check_links(path: Path, root: Path) -> tuple[int, list[str]]:
    errors: list[str] = []
    checked = 0
    text = path.read_text(encoding="utf-8")
    for target in LINK_RE.findall(text):
        if target.startswith(("http://", "https://", "mailto:", "#")):
            continue
        if "{" in target or "<" in target:
            continue
        cleaned = target.split("#", 1)[0]
        if not cleaned.endswith(".md"):
            continue
        checked += 1
        resolved = (path.parent / cleaned).resolve()
        if not resolved.exists() and not archived_session(root, cleaned):
            errors.append(f"{path.relative_to(root)}: broken link: {target}")
    return checked, errors


def check_adr(root: Path, docs: dict[Path, dict[str, str]]) -> tuple[int, list[str]]:
    errors: list[str] = []
    adr_dir = root / "docs" / "adr"
    if not adr_dir.is_dir():
        return 0, ["docs/adr/ does not exist"]
    numbers: list[int] = []
    for path in sorted(adr_dir.glob("*.md")):
        if path.name == "README.md":
            continue
        match = ADR_FILE_RE.match(path.name)
        if not match:
            errors.append(f"docs/adr/{path.name}: name must be NNNN-slug.md")
            continue
        num = int(match.group(1))
        if num == 0:
            continue
        numbers.append(num)
        fields = docs.get(path)
        if fields is None:
            continue
        adr_id = fields.get("adr_id", "")
        id_match = ADR_ID_RE.match(adr_id)
        if not id_match:
            errors.append(f"docs/adr/{path.name}: adr_id must be ADR-NNNN, got {adr_id!r}")
        elif int(id_match.group(1)) != num:
            errors.append(
                f"docs/adr/{path.name}: adr_id {adr_id} disagrees with file number {num:04d}"
            )
    if numbers:
        missing = [n for n in range(1, max(numbers) + 1) if n not in numbers]
        if missing:
            errors.append("docs/adr/: numbering is not continuous; missing " + ", ".join(
                f"ADR-{n:04d}" for n in missing
            ))
        duplicated = sorted({n for n in numbers if numbers.count(n) > 1})
        if duplicated:
            errors.append("docs/adr/: duplicate numbers " + ", ".join(
                f"ADR-{n:04d}" for n in duplicated
            ))
    index = adr_dir / "README.md"
    text = index.read_text(encoding="utf-8") if index.is_file() else ""
    if not text:
        errors.append("docs/adr/README.md does not exist or is empty")
    for num in sorted(set(numbers)):
        if f"ADR-{num:04d}" not in text:
            errors.append(f"docs/adr/README.md: index missing ADR-{num:04d}")
    return len(numbers), errors


def defined_ids(root: Path) -> dict[str, set[str]]:
    defined: dict[str, set[str]] = {kind: set() for kind in REF_PATTERNS}

    adr_dir = root / "docs" / "adr"
    if adr_dir.is_dir():
        for path in adr_dir.glob("*.md"):
            match = ADR_FILE_RE.match(path.name)
            if match and int(match.group(1)) != 0:
                defined["ADR"].add(f"ADR-{int(match.group(1)):04d}")

    agents = root / "AGENTS.md"
    if agents.is_file():
        defined["INV"] = set(INV_ROW_RE.findall(agents.read_text(encoding="utf-8")))

    bug_file = root / "tracking" / "bug-log.md"
    if bug_file.is_file():
        defined["BUG"] = set(BUG_HEADING_RE.findall(bug_file.read_text(encoding="utf-8")))

    sessions = root / ".ai" / "sessions"
    if sessions.is_dir():
        for path in sessions.rglob("SESSION-*.md"):
            defined["SESSION"].add(path.stem)

    risks = root / "docs" / "plan" / "risks.md"
    if risks.is_file():
        defined["RISK"] = set(RISK_ROW_RE.findall(risks.read_text(encoding="utf-8")))

    cards = root / "tracking" / "task-cards"
    if cards.is_dir():
        for path in cards.rglob("TC-*.md"):
            match = re.match(r"(TC-\d{3})", path.name)
            if match:
                defined["TC"].add(match.group(1))
    return defined


def check_id_refs(
    path: Path, root: Path, defined: dict[str, set[str]]
) -> tuple[int, list[str]]:
    errors: list[str] = []
    text = path.read_text(encoding="utf-8")
    checked = 0
    for kind, pattern in REF_PATTERNS.items():
        seen: set[str] = set()
        for raw in pattern.findall(text):
            token = f"{kind}-{raw}"
            checked += 1
            if token in seen:
                continue
            seen.add(token)
            if token not in defined[kind]:
                errors.append(f"{path.relative_to(root)}: undefined {token}")
    return checked, errors


def check_tech_selection_sync(
    root: Path, docs: dict[Path, dict[str, str]]
) -> tuple[int, list[str]]:
    """Require ADRs with a `tech_selection:` field to have a complete selection record."""
    errors: list[str] = []
    selection = root / TECH_SELECTION_REL
    if not selection.is_file():
        return 0, [f"{TECH_SELECTION_REL}: missing required technology selection document"]
    text = selection.read_text(encoding="utf-8")
    sections = []
    for part in re.split(r"(?m)^##\s+", text)[1:]:
        heading, _, body = part.partition("\n")
        sections.append((heading.strip(), body))
    checked = 0
    for path, fields in docs.items():
        if path.parent.name != "adr" or not ADR_FILE_RE.match(path.name):
            continue
        if fields.get("status") != "Accepted":
            continue
        if "tech_selection" not in fields:
            continue  # historical ADRs predating the field are grandfathered
        adr_id = fields.get("adr_id", "")
        tech = fields["tech_selection"].strip()
        if tech.lower().startswith("n/a"):
            if len(tech) <= 3 or not tech[3:].lstrip(" :/-"):
                errors.append(
                    f"{path.relative_to(root).as_posix()}: tech_selection N/A requires a reason"
                )
            continue
        checked += 1
        if adr_id not in text:
            errors.append(
                f"{TECH_SELECTION_REL}: missing reference to {adr_id} (required by {path.name})"
            )
            continue
        section = next(
            (body for heading, body in sections if adr_id in heading or adr_id in body),
            None,
        )
        if section is None:
            continue
        for element in REQUIRED_SELECTION_ELEMENTS:
            if element.lower() not in section.lower():
                errors.append(
                    f"{TECH_SELECTION_REL}: {adr_id} section missing element {element!r}"
                )
        fences = sum(1 for line in section.splitlines() if line.strip().startswith("```"))
        if fences < 4:
            errors.append(
                f"{TECH_SELECTION_REL}: {adr_id} section has fewer than 2 complete "
                f"fenced code blocks ({fences // 2})"
            )
    return checked, errors


def check_index(root: Path) -> tuple[int, list[str]]:
    errors: list[str] = []
    index = root / "docs" / "README.md"
    if not index.is_file():
        return 0, ["docs/README.md does not exist"]
    text = index.read_text(encoding="utf-8")
    checked = 0
    for path in governed_files(root):
        if path == index or path == root / "AGENTS.md":
            continue
        checked += 1
        if path.name not in text:
            errors.append(f"docs/README.md: governed document not listed: {path.name}")
    return checked, errors


def run(root: Path) -> tuple[bool, list[str], dict[str, int]]:
    files = governed_files(root)
    errors: list[str] = []
    docs: dict[Path, dict[str, str]] = {}
    ids: dict[str, Path] = {}

    for path in files:
        is_adr = path.parent.name == "adr" and ADR_FILE_RE.match(path.name) is not None
        fields, field_errors = parse_frontmatter(path)
        if field_errors:
            errors.extend(field_errors)
            continue
        assert fields is not None
        docs[path] = fields
        errors.extend(check_fields(path, fields, is_adr, skip_values=path.name == "0000-template.md"))
        id_key = "adr_id" if is_adr else "doc_id"
        value = fields.get(id_key, "")
        if value and not re.match(r"^[A-Z][A-Z0-9-]*$", value):
            errors.append(f"{path.name}: {id_key}={value!r} must be uppercase letters/digits/hyphens")
        if value and value != "ADR-XXXX":
            if value in ids and ids[value] != path:
                errors.append(f"duplicate {id_key}: {value} in {ids[value].name} and {path.name}")
            else:
                ids[value] = path

    link_count = 0
    for path in files:
        checked, link_errors = check_links(path, root)
        link_count += checked
        errors.extend(link_errors)

    defined = defined_ids(root)
    ref_count = 0
    for path in files:
        checked, ref_errors = check_id_refs(path, root, defined)
        ref_count += checked
        errors.extend(ref_errors)

    adr_count, adr_errors = check_adr(root, docs)
    errors.extend(adr_errors)
    indexed, index_errors = check_index(root)
    errors.extend(index_errors)
    lang_checked, lang_errors = check_language(root)
    errors.extend(lang_errors)
    paired, parity_errors = check_locale_parity(root)
    errors.extend(parity_errors)
    tech_checked, tech_errors = check_tech_selection_sync(root, docs)
    errors.extend(tech_errors)

    stats = {
        "docs": len(files),
        "ids": len(ids),
        "links": link_count,
        "refs": ref_count,
        "adrs": adr_count,
        "indexed": indexed,
        "text": lang_checked,
        "paired": paired,
        "tech": tech_checked,
    }
    return (not errors), errors, stats


def _fm(title: str, doc_id: str | None, adr_id: str | None = None) -> str:
    lines = ["---", f"title: {title}"]
    if adr_id is not None:
        lines.append(f"adr_id: {adr_id}")
    if doc_id is not None:
        lines.append(f"doc_id: {doc_id}")
    lines += [
        "version: 0.1",
        "status: Accepted",
        "owner: tester",
        "last_reviewed: 2026-01-01",
        "source_of_truth: true",
        "---",
        "",
        f"# {title}",
        "",
    ]
    return "\n".join(lines)


def _build_fixture(root: Path) -> None:
    (root / "docs" / "adr").mkdir(parents=True)
    (root / "docs" / "process").mkdir(parents=True)
    (root / "docs" / "plan").mkdir(parents=True)
    (root / "docs" / "development").mkdir(parents=True)
    (root / ".ai" / "sessions").mkdir(parents=True)
    (root / "tracking" / "task-cards").mkdir(parents=True)
    (root / ".ai" / "inbox").mkdir(parents=True)
    (root / ".ai" / "inbox" / "sample.md").write_text(
        "# Cross-repo handoff: \u4ea4\u63a5\u5355\n", encoding="utf-8"
    )
    (root / "AGENTS.md").write_text(
        _fm("agents", "AGENTS") + "| INV-01 | sample invariant |\n", encoding="utf-8"
    )
    (root / "docs" / "README.md").write_text(
        _fm("index", "INDEX")
        + "see a.md, development-status.md, development-log.md, "
        "x.md, risks.md, README.md, tech-selection.md, "
        "0000-template.md, 0001-one.md\n",
        encoding="utf-8",
    )
    (root / "docs" / "process" / "a.md").write_text(
        _fm("a", "DOC-A") + "see ADR-0001, BUG-001, INV-01, RISK-01, TC-001, "
        "SESSION-20260101-01.\n",
        encoding="utf-8",
    )
    for name, doc_id in (
        ("development-status.md", "STATUS"),
        ("development-log.md", "LOG"),
    ):
        (root / "docs" / name).write_text(_fm(name, doc_id), encoding="utf-8")
    (root / "docs" / "process" / "x.md").write_text(_fm("x", "PROC-X"), encoding="utf-8")
    (root / "docs" / "plan" / "risks.md").write_text(
        _fm("risks", "PLAN-RISKS") + "| RISK-01 | sample risk |\n", encoding="utf-8"
    )
    (root / "tracking" / "bug-log.md").write_text("# Bug Log\n\n## BUG-001 sample\n", encoding="utf-8")
    (root / ".ai" / "sessions" / "SESSION-20260101-01.md").write_text(
        "# sample handoff\n", encoding="utf-8"
    )
    (root / "tracking" / "task-cards" / "TC-001-sample.md").write_text(
        "# sample card\n", encoding="utf-8"
    )
    (root / "docs" / "adr" / "README.md").write_text(
        _fm("adr index", "ADR-INDEX") + "| ADR-0001 | x |\n", encoding="utf-8"
    )
    (root / "docs" / "adr" / "0000-template.md").write_text(
        _fm("template", None, "ADR-XXXX"), encoding="utf-8"
    )
    (root / "docs" / "adr" / "0001-one.md").write_text(
        _fm("one", None, "ADR-0001")
        .replace("source_of_truth: true\n---", "source_of_truth: true\ntech_selection: docs/development/tech-selection.md §1\n---"),
        encoding="utf-8",
    )
    (root / "docs" / "development" / "tech-selection.md").write_text(
        _fm("technology selection", "TECH-SELECTION")
        + "## Sample selection (ADR-0001)\n\n"
        "**Background and problem.** Need a deterministic choice.\n\n"
        "**Alternatives compared.** A versus B.\n\n"
        "**Decision and trade-offs.** Choose A.\n\n"
        "**Complete positive and negative examples.**\n\n"
        "```python\nprint('accepted')\n```\n\n"
        "```python\nprint('rejected')\n```\n",
        encoding="utf-8",
    )


def _selftest() -> int:
    failures: list[str] = []
    cases = [
        ("missing doc_id", "docs/process/a.md", "missing doc_id",
         lambda t: t.replace("doc_id: DOC-A\n", "")),
        ("adr_id mismatch", "docs/adr/0001-one.md", "disagrees",
         lambda t: t.replace("adr_id: ADR-0001", "adr_id: ADR-0009")),
        ("broken link", "docs/process/a.md", "broken link",
         lambda t: t + "[bad](./missing.md)\n"),
        ("undefined ADR", "docs/process/a.md", "undefined ADR-0007",
         lambda t: t + "see ADR-0007.\n"),
        ("undefined BUG", "docs/process/a.md", "undefined BUG-009",
         lambda t: t + "see BUG-009.\n"),
        ("undefined INV", "docs/process/a.md", "undefined INV-99",
         lambda t: t + "see INV-99.\n"),
        ("undefined RISK", "docs/process/a.md", "undefined RISK-09",
         lambda t: t + "see RISK-09.\n"),
        ("undefined TC", "docs/process/a.md", "undefined TC-009",
         lambda t: t + "see TC-009.\n"),
        ("index missing entry", "docs/README.md", "not listed",
         lambda t: t.replace("x.md, ", "")),
        ("bad version", "docs/process/a.md", "version must be x.y",
         lambda t: t.replace("version: 0.1", "version: one")),
        ("non-English text", "docs/process/a.md", "non-English text",
         lambda t: t + "This line contains CJK prose: \u4f60\u597d\u3002\n"),
        ("missing tech-selection reference", "docs/development/tech-selection.md",
         "missing reference to ADR-0001",
         lambda t: t.replace("(ADR-0001)", "(sample)")),
        ("missing selection element", "docs/development/tech-selection.md",
         "missing element 'Alternatives compared'",
         lambda t: t.replace("**Alternatives compared.** A versus B.\n\n", "")),
        ("fewer than two code blocks", "docs/development/tech-selection.md",
         "fewer than 2 complete fenced code blocks",
         lambda t: t.replace("```python\nprint('rejected')\n```\n", "")),
    ]
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        _build_fixture(root)
        ok, errors, _ = run(root)
        if not ok:
            failures.append(f"baseline should pass: {errors}")
    for label, target, needle, mutate in cases:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _build_fixture(root)
            path = root / target
            path.write_text(mutate(path.read_text(encoding="utf-8")), encoding="utf-8")
            ok, errors, _ = run(root)
            if ok:
                failures.append(f"selftest did not detect: {label}")
            elif not any(needle in e for e in errors):
                failures.append(f"selftest error text missing {needle!r}: {errors}")
    # The parity gate only runs when the fixture has user pages, so it gets its
    # own case: one English page plus a zh-Hans twin, then the twin is removed.
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        _build_fixture(root)
        for folder, name in (
            ("guide", "a.md"),
            ("zh-Hans/guide", "a.md"),
        ):
            target = root / "docs" / folder
            target.mkdir(parents=True, exist_ok=True)
            (target / name).write_text(_fm("a", None), encoding="utf-8")
        ok, errors, _ = run(root)
        if not ok:
            failures.append(f"paired fixture should pass: {errors}")
        (root / "docs" / "zh-Hans" / "guide" / "a.md").unlink()
        ok, errors, _ = run(root)
        if ok:
            failures.append("selftest did not detect: missing translation")
        elif not any("missing translation" in e for e in errors):
            failures.append(f"selftest error text missing 'missing translation': {errors}")

    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        _build_fixture(root)
        adr = root / "docs" / "adr" / "0001-one.md"
        adr.write_text(
            adr.read_text(encoding="utf-8").replace(
                "tech_selection: docs/development/tech-selection.md §1",
                "tech_selection: N/A: platform scope only",
            ),
            encoding="utf-8",
        )
        ok, errors, _ = run(root)
        if not ok:
            failures.append(f"N/A exemption should pass: {errors}")

    for item in failures:
        print(f"selftest: {item}")
    if not failures:
        print(f"selftest: ok ({len(cases) + 1} injected error classes)")
    return 0 if not failures else 1


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Validate governance documents")
    parser.add_argument("--root", type=Path, default=ROOT, help="repository root")
    parser.add_argument("--selftest", action="store_true", help="run injected-error self-tests")
    args = parser.parse_args(argv)

    if args.selftest:
        return _selftest()

    ok, errors, stats = run(args.root.resolve())
    print(
        "check_docs: {docs} docs, {ids} ids, {links} links, {refs} refs, "
        "{adrs} ADRs, {indexed} indexed, {text} text files, "
        "{paired} localized pages, {tech} synced ADRs".format(**stats)
    )
    if errors:
        for err in errors:
            print(f"✗ {err}")
        return 1
    print("check_docs: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
