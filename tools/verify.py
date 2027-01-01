#!/usr/bin/env python3

# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

"""Unified tiered verification orchestrator for Optix (Python 3 stdlib only).

Usage:
    python tools/verify.py --docs-only    # governance, copyright, index, budget gates
    python tools/verify.py --gates-only   # alias for --docs-only
    python tools/verify.py                # governance gates + optix init test
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS_DIR = ROOT / "tools"
TESTS_DIR = ROOT / "tests"

DOC_GATES: list[tuple[str, list[str]]] = [
    ("check_docs --selftest", [sys.executable, str(TOOLS_DIR / "check_docs.py"), "--selftest"]),
    ("check_docs", [sys.executable, str(TOOLS_DIR / "check_docs.py")]),
    ("doc_version --selftest", [sys.executable, str(TOOLS_DIR / "doc_version.py"), "--selftest"]),
    ("doc_version --check", [sys.executable, str(TOOLS_DIR / "doc_version.py"), "--check"]),
    ("check_copyright --selftest", [sys.executable, str(TOOLS_DIR / "check_copyright.py"), "--selftest"]),
    ("check_copyright", [sys.executable, str(TOOLS_DIR / "check_copyright.py")]),
    ("check_commit_msg --selftest", [sys.executable, str(TOOLS_DIR / "check_commit_msg.py"), "--selftest"]),
    ("gen_ai_index --check", [sys.executable, str(TOOLS_DIR / "gen_ai_index.py"), "--check"]),
    ("context_budget --selftest", [sys.executable, str(TOOLS_DIR / "check_context_budget.py"), "--selftest"]),
    ("context_budget", [sys.executable, str(TOOLS_DIR / "check_context_budget.py")]),
    ("context_budget --boot", [sys.executable, str(TOOLS_DIR / "check_context_budget.py"), "--boot"]),
]


def clean_env() -> dict[str, str]:
    env = dict(os.environ)
    for key in ("PYTHONPATH", "https_proxy", "http_proxy", "HTTPS_PROXY", "HTTP_PROXY"):
        env.pop(key, None)
    return env


def run_step(label: str, cmd: list[str], env: dict[str, str]) -> bool:
    proc = subprocess.run(
        cmd,
        cwd=str(ROOT),
        env=env,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
    )
    if proc.returncode != 0:
        print(f"FAIL {label} (exit {proc.returncode})", file=sys.stderr)
        if proc.stdout.strip():
            print(proc.stdout.rstrip(), file=sys.stderr)
        if proc.stderr.strip():
            print(proc.stderr.rstrip(), file=sys.stderr)
        return False
    print(f"PASS {label}")
    return True


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Run Optix verification gates.")
    parser.add_argument("--docs-only", action="store_true", help="Run governance/docs gates only.")
    parser.add_argument("--gates-only", action="store_true", help="Alias for --docs-only.")
    args = parser.parse_args(argv)

    env = clean_env()
    steps = list(DOC_GATES)
    if not (args.docs_only or args.gates_only):
        steps.append(("check_optix_init", [sys.executable, str(TESTS_DIR / "check_optix_init.py")]))

    failed = 0
    for label, cmd in steps:
        if not run_step(label, cmd, env):
            failed += 1

    if failed:
        print(f"\nverify: {failed}/{len(steps)} gate(s) failed", file=sys.stderr)
        return 1
    print(f"\nverify: OK ({len(steps)}/{len(steps)} passed)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
