# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

"""Validate Apache-2.0 LICENSE, ASF NOTICE, and two-line SPDX source headers.

Usage:
    python tools/check_copyright.py
    python tools/check_copyright.py --selftest
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

SOURCE_EXTS = {".c", ".h", ".cpp", ".hpp", ".py"}
BUILD_NAMES = {"CMakeLists.txt"}
EXCLUDED_PREFIXES = (
    "tests/vendor/",
    "build/",
    "build-",
    "out/",
    "node_modules/",
    "docs/.vitepress/",
)

SPDX_LINE = "SPDX-License-Identifier: Apache-2.0"
COPYRIGHT_RE = re.compile(
    r"^(?://|#)\s*Copyright \(c\) \d{4}(?:-\d{4})? Hexminds Technology Co\., Ltd\.$"
)
SPDX_RE = re.compile(r"^(?://|#)\s*SPDX-License-Identifier:\s*Apache-2\.0$")
LICENSE_REQUIRED = (
    "Apache License",
    "Version 2.0, January 2004",
    "http://www.apache.org/licenses/",
    "END OF TERMS AND CONDITIONS",
)
NOTICE_REQUIRED = (
    "Optix",
    "Copyright 2026 Hexminds Technology Co., Ltd.",
)


def is_excluded(rel: str) -> bool:
    norm = rel.replace("\\", "/")
    return any(norm.startswith(prefix) for prefix in EXCLUDED_PREFIXES)


def is_checked_file(rel: str) -> bool:
    if is_excluded(rel):
        return False
    p = Path(rel)
    return p.suffix in SOURCE_EXTS or p.name in BUILD_NAMES


def iter_files(root: Path) -> list[Path]:
    proc = subprocess.run(
        ["git", "-C", str(root), "ls-files", "--cached", "--others", "--exclude-standard"],
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
    )
    if proc.returncode == 0:
        files: list[Path] = []
        for raw in proc.stdout.splitlines():
            rel = raw.strip()
            if not rel or not is_checked_file(rel):
                continue
            full = root / rel
            if full.is_file():
                files.append(full)
        return sorted(files)

    result: list[Path] = []
    for path in root.rglob("*"):
        if not path.is_file():
            continue
        rel = path.relative_to(root).as_posix()
        if is_checked_file(rel):
            result.append(path)
    return sorted(result)


def check_header(path: Path) -> str | None:
    try:
        text = path.read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError) as exc:
        return f"cannot read UTF-8: {exc}"
    lines = text.splitlines()
    idx = 0
    if idx < len(lines) and lines[idx].startswith("#!"):
        if idx + 1 >= len(lines) or lines[idx + 1].strip() != "":
            return "missing blank line after shebang before copyright header"
        idx += 2
    if idx < len(lines) and lines[idx].startswith("# -*-"):
        idx += 1
    if idx + 1 >= len(lines):
        return "missing two-line copyright/SPDX header"
    line1 = lines[idx].strip()
    line2 = lines[idx + 1].strip()
    if not COPYRIGHT_RE.match(line1):
        return f"expected `Copyright (c) YYYY Hexminds Technology Co., Ltd.` on header line {idx + 1}, got {line1!r}"
    if not SPDX_RE.match(line2):
        return f"expected `{SPDX_LINE}` on header line {idx + 2}, got {line2!r}"
    if idx + 2 >= len(lines) or lines[idx + 2].strip() != "":
        return "missing blank line after SPDX copyright header"
    return None


def check_repo(root: Path) -> list[str]:
    errors: list[str] = []

    lic = root / "LICENSE"
    if not lic.is_file():
        errors.append("LICENSE: missing")
    else:
        lic_text = lic.read_text(encoding="utf-8", errors="replace")
        for needle in LICENSE_REQUIRED:
            if needle not in lic_text:
                errors.append(f"LICENSE: missing required Apache-2.0 text: {needle!r}")

    notice = root / "NOTICE"
    if not notice.is_file():
        errors.append("NOTICE: missing")
    else:
        notice_text = notice.read_text(encoding="utf-8", errors="replace")
        for needle in NOTICE_REQUIRED:
            if needle not in notice_text:
                errors.append(f"NOTICE: missing required text: {needle!r}")

    for path in iter_files(root):
        rel = path.relative_to(root).as_posix()
        err = check_header(path)
        if err:
            errors.append(f"{rel}: {err}")

    return errors


def selftest() -> int:
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        (root / "LICENSE").write_text("\n".join(LICENSE_REQUIRED) + "\n", encoding="utf-8")
        (root / "NOTICE").write_text("\n".join(NOTICE_REQUIRED) + "\n", encoding="utf-8")
        (root / "good.c").write_text(
            "// Copyright (c) 2026 Hexminds Technology Co., Ltd.\n"
            "// SPDX-License-Identifier: Apache-2.0\n\n"
            "int main(void) { return 0; }\n",
            encoding="utf-8",
        )
        (root / "good.py").write_text(
            "#!/usr/bin/env python3\n\n"
            "# Copyright (c) 2026 Hexminds Technology Co., Ltd.\n"
            "# SPDX-License-Identifier: Apache-2.0\n\n"
            "print('ok')\n",
            encoding="utf-8",
        )
        if check_repo(root):
            print("FAIL: expected valid temp repo to pass", file=sys.stderr)
            return 1
        (root / "bad.h").write_text("#pragma once\n", encoding="utf-8")
        errs = check_repo(root)
        if not any("bad.h" in e for e in errs):
            print("FAIL: expected missing header in bad.h to be reported", file=sys.stderr)
            return 1
        negative_cases = [
            (
                "no_shebang_blank.py",
                "#!/usr/bin/env python3\n"
                "# Copyright (c) 2026 Hexminds Technology Co., Ltd.\n"
                "# SPDX-License-Identifier: Apache-2.0\n\n"
                "print('ok')\n",
                "missing blank line after shebang",
            ),
            (
                "no_header_blank.c",
                "// Copyright (c) 2026 Hexminds Technology Co., Ltd.\n"
                "// SPDX-License-Identifier: Apache-2.0\n"
                "int main(void) { return 0; }\n",
                "missing blank line after SPDX copyright header",
            ),
            (
                "reversed_order.c",
                "// SPDX-License-Identifier: Apache-2.0\n"
                "// Copyright (c) 2026 Hexminds Technology Co., Ltd.\n\n"
                "int main(void) { return 0; }\n",
                "expected `Copyright (c) YYYY Hexminds Technology Co., Ltd.`",
            ),
        ]
        for name, content, needle in negative_cases:
            (root / name).write_text(content, encoding="utf-8")
            errs = check_repo(root)
            if not any(name in e and needle in e for e in errs):
                print(f"FAIL: expected {needle!r} in {name}", file=sys.stderr)
                return 1
            (root / name).unlink()
    print("check_copyright selftest: OK")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Validate Apache-2.0 LICENSE, NOTICE, and SPDX headers.")
    parser.add_argument("--root", type=Path, default=ROOT, help="Repository root.")
    parser.add_argument("--selftest", action="store_true", help="Run built-in self-test.")
    args = parser.parse_args(argv)

    if args.selftest:
        return selftest()

    errors = check_repo(args.root.resolve())
    if errors:
        for err in errors:
            print(f"ERROR {err}", file=sys.stderr)
        print(f"check_copyright: {len(errors)} error(s)", file=sys.stderr)
        return 1
    print("check_copyright: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
