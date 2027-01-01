#!/usr/bin/env python

# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

"""End-to-end checks for the `optix init` scaffolding tool.

Usage:

    python tests/check_optix_init.py

Only the Python 3 standard library is used (INV-05). The tool is invoked as a
subprocess so these checks exercise the real command-line surface rather than
private functions.

Exit code: 0 = all cases pass; 1 = one or more failures were printed.
"""

from __future__ import annotations

import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOL = ROOT / "tools" / "optix"

C_FILES = (
    "CMakeLists.txt",
    ".gitignore",
    "README.md",
    "include/capp/app.h",
    "src/app.c",
    "src/main.c",
    "tests/CMakeLists.txt",
    "tests/test_app.c",
)

CPP_FILES = (
    "CMakeLists.txt",
    ".gitignore",
    "README.md",
    "include/hello/app.hpp",
    "src/app.cpp",
    "src/main.cpp",
    "tests/CMakeLists.txt",
    "tests/test_app.cpp",
)


def run(args: list[str], cwd: Path | None = None) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        [sys.executable, str(TOOL), *args],
        cwd=str(cwd or ROOT),
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        timeout=60,
    )


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def expect(condition: bool, message: str, failures: list[str]) -> None:
    if not condition:
        failures.append(message)


def expect_files(root: Path, names: tuple[str, ...], failures: list[str]) -> None:
    for name in names:
        path = root / name
        expect(path.is_file(), f"missing file: {path}", failures)


def case_c_project(failures: list[str], tmp: Path) -> None:
    target = tmp / "capp"
    proc = run([
        "init", str(target), "--name", "capp", "--lang", "c",
        "--optix-fetchcontent", "--yes",
    ])
    expect(proc.returncode == 0, f"C project failed: {proc.stderr.strip()}", failures)
    expect_files(target, C_FILES, failures)
    if not (target / "CMakeLists.txt").is_file():
        return
    cmake = read(target / "CMakeLists.txt")
    expect("project(capp VERSION 0.1.0 LANGUAGES C)" in cmake,
           "C CMakeLists is missing the project declaration", failures)
    expect("FetchContent_Declare(optix" in cmake,
           "C CMakeLists is missing FetchContent", failures)
    expect("GIT_TAG v0.1.0" in cmake, "C CMakeLists has the wrong default tag", failures)
    expect("add_library(capp_core STATIC src/app.c)" in cmake,
           "C CMakeLists is missing the core library", failures)
    expect("add_executable(capp src/main.c)" in cmake,
           "C CMakeLists is missing the executable", failures)
    expect("include(CTest)" in cmake, "C CMakeLists does not enable CTest", failures)
    main_c = read(target / "src/main.c")
    expect("#include <capp/app.h>" in main_c, "C main does not include the app header", failures)
    expect('optix_new("capp"' in main_c, "C main does not build the parser", failures)
    expect("optix_parse(" in main_c, "C main does not parse arguments", failures)
    expect("app_format_greeting" in read(target / "include/capp/app.h"),
           "C app header is missing its function", failures)
    expect("add_test(NAME test_app COMMAND test_app)" in read(target / "tests/CMakeLists.txt"),
           "C test registration is missing", failures)
    expect("cmake -B build" in read(target / "README.md"),
           "C README is missing build instructions", failures)
    expect("build/" in read(target / ".gitignore"),
           "C .gitignore is missing the build directory", failures)
    expect("Created" in proc.stdout and "capp" in proc.stdout,
           "C success output is missing the project summary", failures)


def case_cpp_project(failures: list[str], tmp: Path) -> None:
    target = tmp / "hello"
    proc = run([
        "init", str(target), "--name", "hello", "--lang", "cpp",
        "--optix-fetchcontent", "--yes",
    ])
    expect(proc.returncode == 0, f"C++ project failed: {proc.stderr.strip()}", failures)
    expect_files(target, CPP_FILES, failures)
    if not (target / "CMakeLists.txt").is_file():
        return
    cmake = read(target / "CMakeLists.txt")
    expect("LANGUAGES C CXX" in cmake,
           "C++ CMakeLists does not request both C and CXX", failures)
    expect("CMAKE_CXX_STANDARD 20" in cmake,
           "C++ CMakeLists does not require C++20", failures)
    expect("add_executable(hello src/main.cpp)" in cmake,
           "C++ CMakeLists is missing the executable", failures)
    main_cpp = read(target / "src/main.cpp")
    expect("#include <optix/optix.h>" in main_cpp,
           "C++ main does not include optix.h", failures)
    expect("#include <hello/app.hpp>" in main_cpp,
           "C++ main does not include the app header", failures)


def case_package_mode(failures: list[str], tmp: Path) -> None:
    target = tmp / "packaged"
    proc = run(["init", str(target), "--name", "packaged", "--optix-package", "--yes"])
    expect(proc.returncode == 0, f"package project failed: {proc.stderr.strip()}", failures)
    cmake_path = target / "CMakeLists.txt"
    if not cmake_path.is_file():
        failures.append("package project did not write CMakeLists.txt")
        return
    cmake = read(cmake_path)
    expect("find_package(optix 0.1 CONFIG REQUIRED)" in cmake,
           "package mode does not call find_package", failures)
    expect("FetchContent_Declare" not in cmake,
           "package mode still emits FetchContent", failures)


def case_vendor_mode(failures: list[str], tmp: Path) -> None:
    target = tmp / "vendored"
    proc = run(["init", str(target), "--name", "vendored", "--yes"])
    expect(proc.returncode == 0, f"vendor project failed: {proc.stderr.strip()}", failures)
    cmake_path = target / "CMakeLists.txt"
    if not cmake_path.is_file():
        failures.append("vendor project did not write CMakeLists.txt")
        return
    cmake = read(cmake_path)
    expect("add_subdirectory(third_party/optix EXCLUDE_FROM_ALL)" in cmake,
           "vendor mode does not add the source tree", failures)
    expect("FetchContent_Declare" not in cmake,
           "vendor mode still emits FetchContent", failures)
    expect((target / "third_party/optix/CMakeLists.txt").is_file(),
           "vendored optix CMakeLists is missing", failures)
    expect((target / "third_party/optix/include/optix/optix.h").is_file(),
           "vendored optix headers are missing", failures)
    expect((target / "third_party/optix/src/optix_parser.c").is_file(),
           "vendored optix sources are missing", failures)
    expect("third_party/optix" in read(target / "README.md"),
           "vendor README does not mention the source tree", failures)


def case_custom_tag(failures: list[str], tmp: Path) -> None:
    target = tmp / "tagged"
    proc = run([
        "init", str(target), "--name", "tagged",
        "--optix-fetchcontent", "--optix-tag", "v9.9.9", "--yes",
    ])
    expect(proc.returncode == 0, f"tagged project failed: {proc.stderr.strip()}", failures)
    cmake_path = target / "CMakeLists.txt"
    if cmake_path.is_file():
        expect("GIT_TAG v9.9.9" in read(cmake_path),
               "custom optix tag was not used", failures)
    else:
        failures.append("tagged project did not write CMakeLists.txt")


def case_non_empty_refusal(failures: list[str], tmp: Path) -> None:
    target = tmp / "occupied"
    target.mkdir()
    keeper = target / "keep.txt"
    keeper.write_text("keep\n", encoding="utf-8")
    proc = run(["init", str(target), "--yes"])
    expect(proc.returncode != 0, "non-empty target should be refused", failures)
    expect("not empty" in proc.stderr, "refusal does not explain the directory state", failures)
    expect("--force" in proc.stderr, "refusal does not mention --force", failures)
    expect(keeper.read_text(encoding="utf-8") == "keep\n",
           "refusal changed an existing file", failures)
    expect(not (target / "CMakeLists.txt").exists(),
           "refusal wrote partial output", failures)


def case_force(failures: list[str], tmp: Path) -> None:
    target = tmp / "forced"
    target.mkdir()
    keeper = target / "keep.txt"
    keeper.write_text("keep\n", encoding="utf-8")
    proc = run(["init", str(target), "--name", "forced", "--force", "--yes"])
    expect(proc.returncode == 0, f"--force failed: {proc.stderr.strip()}", failures)
    expect(keeper.is_file(), "--force removed an existing file", failures)
    expect((target / "CMakeLists.txt").is_file(), "--force did not write the project", failures)


def case_unsupported_build_system(failures: list[str], tmp: Path) -> None:
    proc = run(["init", str(tmp / "meson-app"), "--build-system", "meson", "--yes"])
    expect(proc.returncode != 0, "unsupported build system should fail", failures)
    expect("cmake" in proc.stderr, "unsupported build system does not name cmake", failures)


def case_invalid_name(failures: list[str], tmp: Path) -> None:
    proc = run(["init", str(tmp / "bad-name"), "--name", "bad name", "--yes"])
    expect(proc.returncode != 0, "invalid project name should fail", failures)
    expect("invalid project name" in proc.stderr,
           "invalid name failure does not use the documented phrase", failures)


def case_help(failures: list[str], tmp: Path) -> None:
    del tmp
    proc = run(["init", "--help"])
    expect(proc.returncode == 0, "init --help should succeed", failures)
    expect("usage: optix init" in proc.stdout,
           "init --help does not print its usage line", failures)
    expect("--optix-fetchcontent" in proc.stdout,
           "init --help does not expose the FetchContent opt-in", failures)


def case_top_level_version(failures: list[str], tmp: Path) -> None:
    del tmp
    proc = run(["--version"])
    expect(proc.returncode == 0, "optix --version should succeed", failures)
    expect(proc.stdout.startswith("optix "),
           "optix --version does not print the tool name", failures)


def case_launchers(failures: list[str], tmp: Path) -> None:
    del tmp
    cmd = ROOT / "tools" / "optix.cmd"
    expect(cmd.is_file(), "missing Windows launcher: tools/optix.cmd", failures)
    if cmd.is_file():
        expect("%~dp0optix" in read(cmd),
               "Windows launcher does not resolve its own directory", failures)

    module = ROOT / "tools" / "optix_cli.py"
    expect(module.is_file(), "missing importable module: tools/optix_cli.py", failures)
    if module.is_file():
        expect("def main(" in read(module),
               "importable module does not expose main()", failures)

    pyproject = ROOT / "pyproject.toml"
    expect(pyproject.is_file(), "missing installable project: pyproject.toml", failures)
    if pyproject.is_file():
        text = read(pyproject)
        expect('optix = "optix_cli:main"' in text,
               "pyproject.toml does not declare the optix entry point", failures)
        expect('package-dir = {"" = "tools"}' in text,
               "pyproject.toml does not map the module directory", failures)


def case_non_tty_defaults(failures: list[str], tmp: Path) -> None:
    target = tmp / "noninteractive"
    proc = run(["init", str(target)])
    expect(proc.returncode == 0, f"non-TTY defaults failed: {proc.stderr.strip()}", failures)
    cmake_path = target / "CMakeLists.txt"
    if cmake_path.is_file():
        cmake = read(cmake_path)
        expect("project(noninteractive VERSION" in cmake,
               "non-TTY run did not derive the project name from the directory", failures)
        expect("add_subdirectory(third_party/optix EXCLUDE_FROM_ALL)" in cmake,
               "non-TTY default is not vendored", failures)
        expect((target / "third_party/optix/src/optix_parser.c").is_file(),
               "non-TTY default did not vendor the sources", failures)
    else:
        failures.append("non-TTY run did not write CMakeLists.txt")


CASES = (
    ("c project", case_c_project),
    ("c++ project", case_cpp_project),
    ("package mode", case_package_mode),
    ("default vendor", case_vendor_mode),
    ("custom tag", case_custom_tag),
    ("non-empty refusal", case_non_empty_refusal),
    ("force overwrite", case_force),
    ("unsupported build system", case_unsupported_build_system),
    ("invalid name", case_invalid_name),
    ("help", case_help),
    ("top-level version", case_top_level_version),
    ("launchers", case_launchers),
    ("non-TTY defaults", case_non_tty_defaults),
)


def main() -> int:
    failures: list[str] = []
    with tempfile.TemporaryDirectory() as tmp_name:
        tmp = Path(tmp_name)
        for label, case in CASES:
            before = len(failures)
            try:
                case(failures, tmp)
            except Exception as exc:  # noqa: BLE001 - report, do not abort the suite
                failures.append(f"{label}: raised {type(exc).__name__}: {exc}")
            status = "ok" if len(failures) == before else "FAIL"
            print(f"{label}: {status}")

    if failures:
        print("")
        for item in failures:
            print(f"  - {item}")
        print(f"\noptix-init: {len(failures)} failure(s)")
        return 1
    print(f"\noptix-init: {len(CASES)} cases passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
