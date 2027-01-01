#!/usr/bin/env python3

# Copyright (c) 2026 Hexminds Technology Co., Ltd.
# SPDX-License-Identifier: Apache-2.0

"""optix developer tools.

The first command is ``optix init``, which creates a layered C or C++ project
that uses optix. Every answer can be supplied as a flag; without a terminal,
the command takes its defaults. Only the Python 3 standard library is used
(INV-05).

Usage:
    python tools/optix init [DIRECTORY] [options]
    python tools/optix init --help
    python tools/optix --version
"""

from __future__ import annotations

import argparse
import io
import re
import shutil
import sys
import tarfile
import tempfile
from dataclasses import dataclass
from pathlib import Path
from urllib import error as urllib_error
from urllib import parse as urllib_parse
from urllib import request as urllib_request

TOOL_VERSION = "0.1.0"
DEFAULT_OPTIX_TAG = "v0.1.0"
SUPPORTED_BUILD_SYSTEMS = ("cmake",)
SUPPORTED_LANGUAGES = ("c", "cpp")
DEPENDENCY_MODES = ("vendor", "fetchcontent", "package")
VENDOR_ALLOWLIST = ("CMakeLists.txt", "LICENSE", "cmake", "include", "src")
VENDOR_ARCHIVE_URL = "https://github.com/hexminds/optix/archive/refs/tags/{ref}.tar.gz"

NAME_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_.+-]*$")


@dataclass(frozen=True)
class ProjectSpec:
    """Resolved answers for one generated project."""

    name: str
    lang: str
    build_system: str
    package: bool
    optix_tag: str
    vendor: bool = True
    fetchcontent: bool = False

    @property
    def ext(self) -> str:
        return "c" if self.lang == "c" else "cpp"

    @property
    def header_ext(self) -> str:
        return "h" if self.lang == "c" else "hpp"

    @property
    def guard(self) -> str:
        return re.sub(r"[^A-Za-z0-9]", "_", self.name).upper()


def default_project_name(directory: Path) -> str:
    """Derive a valid project name from the target directory name."""
    raw = directory.resolve().name or "app"
    cleaned = re.sub(r"[^A-Za-z0-9_.+-]", "_", raw)
    if not cleaned or not (cleaned[0].isalpha() or cleaned[0] == "_"):
        cleaned = "app_" + cleaned
    return cleaned


def validate_name(name: str) -> None:
    if not NAME_RE.match(name):
        raise ValueError(
            "invalid project name: start with a letter or '_' and use only "
            "letters, digits, '_', '.', '+', or '-'"
        )


def ask(prompt: str, default: str) -> str:
    try:
        answer = input(f"{prompt} [{default}]: ").strip()
    except EOFError:
        return default
    return answer or default


def ask_choice(prompt: str, default: str, choices: tuple[str, ...]) -> str:
    while True:
        value = ask(prompt, default).lower()
        if value in choices:
            return value
        print(f"  expected one of: {', '.join(choices)}")


def render_fetchcontent(tag: str) -> str:
    return f"""include(FetchContent)

set(OPTIX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(OPTIX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(OPTIX_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(optix
  GIT_REPOSITORY https://github.com/hexminds/optix.git
  GIT_TAG {tag})
FetchContent_MakeAvailable(optix)
"""


PACKAGE_BLOCK = """find_package(optix 0.1 CONFIG REQUIRED)
"""

VENDOR_BLOCK = """set(OPTIX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(OPTIX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(OPTIX_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(OPTIX_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/optix EXCLUDE_FROM_ALL)
"""


def render_cmake_project(spec: ProjectSpec) -> dict[str, str]:
    ext = spec.ext
    header_ext = spec.header_ext
    guard = spec.guard
    # optix itself compiles C sources, so a C++ project must enable both
    # languages even though its own sources are C++.
    language = "C" if spec.lang == "c" else "C CXX"
    language_block = (
        """set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
"""
        if spec.lang == "c"
        else """set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
"""
    )
    if spec.vendor:
        optix_block = VENDOR_BLOCK
    elif spec.package:
        optix_block = PACKAGE_BLOCK
    else:
        optix_block = render_fetchcontent(spec.optix_tag)

    cmake = f"""cmake_minimum_required(VERSION 3.23)

project({spec.name} VERSION 0.1.0 LANGUAGES {language})

{language_block}
{optix_block}
if(TARGET optix::static)
  set(OPTIX_LIBRARY optix::static)
elseif(TARGET optix::optix)
  set(OPTIX_LIBRARY optix::optix)
else()
  message(FATAL_ERROR "optix was found, but neither optix::static nor optix::optix exists")
endif()

add_library({spec.name}_core STATIC src/app.{ext})
target_include_directories({spec.name}_core PUBLIC "${{CMAKE_CURRENT_SOURCE_DIR}}/include")
target_link_libraries({spec.name}_core PUBLIC ${{OPTIX_LIBRARY}})

add_executable({spec.name} src/main.{ext})
target_link_libraries({spec.name} PRIVATE {spec.name}_core)

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
"""

    main_source = (
        C_MAIN.replace("@NAME@", spec.name)
        if spec.lang == "c"
        else CPP_MAIN.replace("@NAME@", spec.name)
    )
    app_source = (
        C_APP.replace("@NAME@", spec.name)
        if spec.lang == "c"
        else CPP_APP.replace("@NAME@", spec.name)
    )
    header_source = (
        C_HEADER.replace("@NAME@", spec.name).replace("@GUARD@", guard)
        if spec.lang == "c"
        else CPP_HEADER.replace("@NAME@", spec.name).replace("@GUARD@", guard)
    )
    test_source = (
        C_TEST.replace("@NAME@", spec.name)
        if spec.lang == "c"
        else CPP_TEST.replace("@NAME@", spec.name)
    )
    readme = render_readme(spec)
    tree_entries = [
        f"include/{spec.name}/app.{header_ext}",
        f"src/app.{ext}",
        f"src/main.{ext}",
        f"tests/test_app.{ext}",
    ]
    if spec.vendor:
        tree_entries.insert(0, "third_party/optix/")
    tree = "\n".join(tree_entries)

    return {
        "CMakeLists.txt": cmake,
        ".gitignore": GITIGNORE,
        "README.md": readme.replace("@TREE@", tree),
        f"include/{spec.name}/app.{header_ext}": header_source,
        f"src/app.{ext}": app_source,
        f"src/main.{ext}": main_source,
        "tests/CMakeLists.txt": TESTS_CMAKE.replace("@NAME@", spec.name).replace(
            "@EXT@", ext
        ),
        f"tests/test_app.{ext}": test_source,
    }


def render_readme(spec: ProjectSpec) -> str:
    if spec.vendor:
        dependency = """The optix sources are vendored under `third_party/optix`, so
configuring and building this project need no network access.
"""
    elif spec.package:
        dependency = """This project expects an installed optix package. Point CMake at the
install prefix when configuring:

```sh
cmake -B build -DCMAKE_PREFIX_PATH=/path/to/optix
```
"""
    else:
        dependency = f"""This build fetches the optix ref `{spec.optix_tag}`
from GitHub. CMake 3.23 or newer and Git are required.
"""
    lang_label = "C" if spec.lang == "c" else "C++"
    return README.replace("@NAME@", spec.name).replace("@LANG@", lang_label).replace(
        "@DEPENDENCY@", dependency
    )


BUILD_SYSTEMS = {"cmake": render_cmake_project}


def render_project(spec: ProjectSpec) -> dict[str, str]:
    renderer = BUILD_SYSTEMS.get(spec.build_system)
    if renderer is None:
        raise ValueError(f"unsupported build system: {spec.build_system}")
    return renderer(spec)


def write_files(target: Path, files: dict[str, str]) -> None:
    for relative, content in sorted(files.items()):
        path = target / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8", newline="\n")


def local_optix_root() -> Path | None:
    """Return the checkout that contains this module, if it is the repository."""
    root = Path(__file__).resolve().parent.parent
    if (root / "CMakeLists.txt").is_file() and (root / "src" / "optix_parser.c").is_file():
        return root
    return None


def copy_local_sources(source: Path, staging: Path) -> None:
    staging.mkdir(parents=True, exist_ok=True)
    for name in VENDOR_ALLOWLIST:
        entry = source / name
        if not entry.exists():
            continue
        if entry.is_dir():
            shutil.copytree(entry, staging / name)
        else:
            shutil.copy2(entry, staging / name)


def download_sources(ref: str, staging: Path) -> None:
    url = VENDOR_ARCHIVE_URL.format(ref=urllib_parse.quote(ref, safe=""))
    staging.mkdir(parents=True, exist_ok=True)
    with urllib_request.urlopen(url, timeout=60) as response:
        payload = response.read()
    with tarfile.open(fileobj=io.BytesIO(payload), mode="r:gz") as archive:
        for member in archive.getmembers():
            parts = Path(member.name).parts
            if len(parts) < 2:
                continue
            relative = Path(*parts[1:])
            if relative.parts[0] not in VENDOR_ALLOWLIST:
                continue
            if relative.is_absolute() or ".." in relative.parts:
                raise tarfile.TarError(f"unsafe archive member: {member.name}")
            destination = staging / relative
            if member.isdir():
                destination.mkdir(parents=True, exist_ok=True)
            elif member.isfile():
                destination.parent.mkdir(parents=True, exist_ok=True)
                handle = archive.extractfile(member)
                if handle is not None:
                    destination.write_bytes(handle.read())


def vendor_sources(spec: ProjectSpec, target: Path) -> None:
    destination = target / "third_party" / "optix"
    with tempfile.TemporaryDirectory() as tmp_name:
        staging = Path(tmp_name) / "optix"
        local = local_optix_root()
        if local is not None:
            copy_local_sources(local, staging)
        else:
            download_sources(spec.optix_tag, staging)
        if not (staging / "CMakeLists.txt").is_file() or not (
            staging / "src" / "optix_parser.c"
        ).is_file():
            raise OSError("the optix sources are incomplete")
        if destination.exists():
            shutil.rmtree(destination)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copytree(staging, destination)


def cmd_init(args: argparse.Namespace) -> int:
    target = Path(args.directory).expanduser().resolve()
    name = args.name or default_project_name(target)
    lang = args.lang or "c"
    build_system = args.build_system or "cmake"
    package = args.optix_package
    fetchcontent = args.optix_fetchcontent
    vendor = not (package or fetchcontent)
    optix_tag = args.optix_tag or DEFAULT_OPTIX_TAG

    interactive = not args.yes and sys.stdin.isatty()
    if interactive:
        try:
            print(f"Creating a project in {target}")
            name = ask("Project name", name)
            lang = ask_choice("Language (c/cpp)", lang, SUPPORTED_LANGUAGES)
            build_system = ask_choice(
                "Build system (cmake)", build_system, SUPPORTED_BUILD_SYSTEMS
            )
            default_mode = "package" if package else ("fetchcontent" if fetchcontent else "vendor")
            mode = ask_choice(
                "optix dependency (vendor/fetchcontent/package)",
                default_mode,
                DEPENDENCY_MODES,
            )
            package = mode == "package"
            fetchcontent = mode == "fetchcontent"
            vendor = mode == "vendor"
            if not package:
                optix_tag = ask("optix git ref", optix_tag)
        except KeyboardInterrupt:
            print("\nCancelled.")
            return 130

    try:
        validate_name(name)
    except ValueError as exc:
        print(f"optix init: {exc}", file=sys.stderr)
        return 1

    if target.exists() and not target.is_dir():
        print(f"optix init: {target} exists and is not a directory", file=sys.stderr)
        return 1
    if target.is_dir() and list(target.iterdir()) and not args.force:
        print(
            f"optix init: {target} is not empty; use --force to write into it",
            file=sys.stderr,
        )
        return 1

    spec = ProjectSpec(
        name=name,
        lang=lang,
        build_system=build_system,
        package=package,
        optix_tag=optix_tag,
        vendor=vendor,
        fetchcontent=fetchcontent,
    )
    try:
        files = render_project(spec)
        if spec.vendor:
            vendor_sources(spec, target)
        write_files(target, files)
    except (OSError, shutil.Error, tarfile.TarError, urllib_error.URLError) as exc:
        print(f"optix init: cannot create the project in {target}: {exc}", file=sys.stderr)
        return 1

    lang_label = "C" if lang == "c" else "C++"
    if vendor:
        mode_label = "vendored sources"
    elif package:
        mode_label = "find_package"
    else:
        mode_label = "FetchContent"
    print(f'Created {lang_label} project "{name}" with {build_system} ({mode_label}) in {target}')
    print("")
    print("Next steps:")
    print(f"  cd {target}")
    print("  cmake -B build")
    print("  cmake --build build")
    print("  ctest --test-dir build --output-on-failure")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="optix",
        description="optix developer tools",
    )
    parser.add_argument(
        "--version",
        action="version",
        version=f"optix {TOOL_VERSION}",
    )
    subcommands = parser.add_subparsers(dest="command", required=True)

    init = subcommands.add_parser(
        "init",
        help="create a C or C++ project that uses optix",
        description="Create a layered C or C++ project that uses optix.",
    )
    init.add_argument(
        "directory",
        nargs="?",
        default=".",
        help="target directory (default: the current directory)",
    )
    init.add_argument("--name", help="project name (default: the directory name)")
    init.add_argument(
        "--lang",
        choices=SUPPORTED_LANGUAGES,
        help="project language (default: c)",
    )
    init.add_argument(
        "--build-system",
        choices=SUPPORTED_BUILD_SYSTEMS,
        help="build system (default: cmake)",
    )
    dependency = init.add_mutually_exclusive_group()
    dependency.add_argument(
        "--optix-vendor",
        action="store_true",
        help="copy optix sources into third_party/optix for an offline build (default)",
    )
    dependency.add_argument(
        "--optix-fetchcontent",
        action="store_true",
        help="download optix at configure time with FetchContent",
    )
    dependency.add_argument(
        "--optix-package",
        action="store_true",
        help="use an installed optix package with find_package",
    )
    init.add_argument(
        "--optix-tag",
        help=(
            "Git ref used by FetchContent or a vendored download "
            f"(default: {DEFAULT_OPTIX_TAG})"
        ),
    )
    init.add_argument(
        "-y",
        "--yes",
        action="store_true",
        help="accept every default without prompting",
    )
    init.add_argument(
        "--force",
        action="store_true",
        help="write into a directory that is not empty",
    )
    init.set_defaults(handler=cmd_init)
    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    return args.handler(args)


GITIGNORE = """# Build trees
build/
out/
cmake-build-*/

# IDE files
.vscode/
.idea/

# Compiled artifacts
*.o
*.obj
*.a
*.lib
*.so
*.so.*
*.dylib
*.dll
*.exe
*.pdb

# CMake
CMakeCache.txt
CMakeFiles/
"""

README = """# @NAME@

A @LANG@ command-line application built with
[optix](https://github.com/hexminds/optix).

## Layout

```
@TREE@
```

## Build

@DEPENDENCY@
```sh
cmake -B build
cmake --build build
```

## Run

```sh
./build/@NAME@ --help
./build/@NAME@ World
./build/@NAME@ -n 3 --verbose Alice
```

On Windows the executable is `build/@NAME@.exe`.

## Test

```sh
ctest --test-dir build --output-on-failure
```
"""

TESTS_CMAKE = """add_executable(test_app test_app.@EXT@)
target_link_libraries(test_app PRIVATE @NAME@_core)
add_test(NAME test_app COMMAND test_app)
"""

C_HEADER = """#ifndef @GUARD@_APP_H
#define @GUARD@_APP_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Format one greeting line into buffer.
 *
 * @param buffer Destination buffer; must not be NULL.
 * @param size   Capacity of buffer in bytes.
 * @param name   Name to greet; NULL or empty means "World".
 * @return Number of bytes written, or -1 when the buffer is too small.
 */
int app_format_greeting(char *buffer, size_t size, const char *name);

#ifdef __cplusplus
}
#endif

#endif /* @GUARD@_APP_H */
"""

C_APP = """#include <@NAME@/app.h>

#include <stdio.h>

int app_format_greeting(char *buffer, size_t size, const char *name) {
    int written;

    if (!buffer || size == 0)
        return -1;
    if (!name || name[0] == '\\0')
        name = "World";

    written = snprintf(buffer, size, "Hello, %s!\\n", name);
    if (written < 0 || (size_t)written >= size)
        return -1;
    return written;
}
"""

C_MAIN = """#include <@NAME@/app.h>

#include <optix/optix.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, const char **argv) {
    struct optix *parser =
        optix_new("@NAME@", "A @NAME@ command-line application");
    struct optix_option *help;
    struct optix_option *version;
    struct optix_option *verbose;
    struct optix_option *count;
    struct optix_result *result;
    const char *name;
    int times;
    int show_index;
    int i;
    char line[256];

    if (!parser) {
        fputs("error: failed to create the parser\\n", stderr);
        return EXIT_FAILURE;
    }

    help = optix_add_option(parser, 'h', "help", OPTIX_NARGS_0,
                            OPTIX_TYPE_NONE, "Show this help message", "help");
    optix_option_set_action(help, OPTIX_STORE_TRUE);

    version = optix_add_option(parser, 'V', "version", OPTIX_NARGS_0,
                               OPTIX_TYPE_NONE, "Show the optix version",
                               "version");
    optix_option_set_action(version, OPTIX_STORE_TRUE);

    verbose = optix_add_option(parser, 'v', "verbose", OPTIX_NARGS_0,
                               OPTIX_TYPE_NONE, "Include the greeting index",
                               "verbose");
    optix_option_set_action(verbose, OPTIX_STORE_TRUE);

    count = optix_add_option(parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
                             "Number of greetings", "count");
    optix_option_set_default(count, "1");

    optix_add_positional(parser, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                         "Name to greet", "name");

    result = optix_parse(parser, argc, argv);
    if (!result) {
        fputs("error: failed to parse arguments\\n", stderr);
        optix_free(parser);
        return EXIT_FAILURE;
    }

    if (optix_result_error_code(result) != OPTIX_OK) {
        fprintf(stderr, "error: %s\\n", optix_result_error(result));
        optix_result_free(result);
        optix_free(parser);
        return EXIT_FAILURE;
    }

    if (optix_was_given(result, "help")) {
        optix_print_help(parser);
        optix_result_free(result);
        optix_free(parser);
        return EXIT_SUCCESS;
    }

    if (optix_was_given(result, "version")) {
        optix_print_version(parser);
        optix_result_free(result);
        optix_free(parser);
        return EXIT_SUCCESS;
    }

    name = optix_get_string(result, "name");
    times = optix_get_int(result, "count");
    show_index = optix_get_bool(result, "verbose");
    if (times < 1)
        times = 1;

    for (i = 0; i < times; i++) {
        if (app_format_greeting(line, sizeof line, name) < 0) {
            fputs("error: greeting buffer is too small\\n", stderr);
            break;
        }
        if (show_index)
            printf("[%d] %s", i + 1, line);
        else
            fputs(line, stdout);
    }

    optix_result_free(result);
    optix_free(parser);
    return EXIT_SUCCESS;
}
"""

C_TEST = """#include <@NAME@/app.h>

#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \\
    do {                                                                       \\
        if (!(condition)) {                                                    \\
            fprintf(stderr, "FAIL %s:%d: %s\\n", __FILE__, __LINE__,           \\
                    #condition);                                               \\
            return 1;                                                          \\
        }                                                                      \\
    } while (0)

static int test_formats_name(void) {
    char buffer[64];

    CHECK(app_format_greeting(buffer, sizeof buffer, "Alice") > 0);
    CHECK(strcmp(buffer, "Hello, Alice!\\n") == 0);
    return 0;
}

static int test_defaults_to_world(void) {
    char buffer[64];

    CHECK(app_format_greeting(buffer, sizeof buffer, NULL) > 0);
    CHECK(strcmp(buffer, "Hello, World!\\n") == 0);
    return 0;
}

static int test_rejects_short_buffer(void) {
    char buffer[4];

    CHECK(app_format_greeting(buffer, sizeof buffer, "Alice") < 0);
    return 0;
}

int main(void) {
    CHECK(test_formats_name() == 0);
    CHECK(test_defaults_to_world() == 0);
    CHECK(test_rejects_short_buffer() == 0);
    printf("test_app: ok\\n");
    return 0;
}
"""

CPP_HEADER = """#ifndef @GUARD@_APP_HPP
#define @GUARD@_APP_HPP

#include <cstddef>

/**
 * Format one greeting line into buffer.
 *
 * @param buffer Destination buffer; must not be NULL.
 * @param size   Capacity of buffer in bytes.
 * @param name   Name to greet; NULL or empty means "World".
 * @return Number of bytes written, or -1 when the buffer is too small.
 */
int app_format_greeting(char *buffer, std::size_t size, const char *name);

#endif /* @GUARD@_APP_HPP */
"""

CPP_APP = """#include <@NAME@/app.hpp>

#include <cstdio>

int app_format_greeting(char *buffer, std::size_t size, const char *name) {
    int written;

    if (!buffer || size == 0)
        return -1;
    if (!name || name[0] == '\\0')
        name = "World";

    written = std::snprintf(buffer, size, "Hello, %s!\\n", name);
    if (written < 0 || static_cast<std::size_t>(written) >= size)
        return -1;
    return written;
}
"""

CPP_MAIN = """#include <@NAME@/app.hpp>

#include <optix/optix.h>

#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, const char **argv) {
    struct optix *parser =
        optix_new("@NAME@", "A @NAME@ command-line application");
    if (!parser) {
        std::cerr << "error: failed to allocate parser\\n";
        return EXIT_FAILURE;
    }

    struct optix_option *opt_help = optix_add_option(
        parser, 'h', "help", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Show this help message", "help");
    optix_option_set_action(opt_help, OPTIX_STORE_TRUE);

    struct optix_option *opt_version = optix_add_option(
        parser, 'V', "version", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Show the optix version", "version");
    optix_option_set_action(opt_version, OPTIX_STORE_TRUE);

    struct optix_option *opt_verbose = optix_add_option(
        parser, 'v', "verbose", OPTIX_NARGS_0, OPTIX_TYPE_NONE,
        "Include the greeting index", "verbose");
    optix_option_set_action(opt_verbose, OPTIX_STORE_TRUE);

    struct optix_option *opt_count = optix_add_option(
        parser, 'n', "count", OPTIX_NARGS_1, OPTIX_TYPE_INT,
        "Number of greetings", "count");
    optix_option_set_default(opt_count, "1");

    optix_add_positional(parser, OPTIX_NARGS_QUESTION, OPTIX_TYPE_STRING,
                         "Name to greet", "name");

    struct optix_result *result = optix_parse(parser, argc, argv);
    if (!result) {
        optix_free(parser);
        return EXIT_FAILURE;
    }
    if (optix_result_error_code(result) != OPTIX_OK) {
        std::cerr << "error: " << optix_result_error(result) << '\\n';
        optix_result_free(result);
        optix_free(parser);
        return EXIT_FAILURE;
    }

    if (optix_was_given(result, "help")) {
        optix_print_help(parser);
        optix_result_free(result);
        optix_free(parser);
        return EXIT_SUCCESS;
    }
    if (optix_was_given(result, "version")) {
        optix_print_version(parser);
        optix_result_free(result);
        optix_free(parser);
        return EXIT_SUCCESS;
    }

    const char *raw_name = optix_get_string(result, "name");
    std::string name = raw_name ? raw_name : "World";
    int times = optix_get_int(result, "count");
    bool show_index = optix_get_bool(result, "verbose");
    optix_result_free(result);
    optix_free(parser);
    char line[256];

    if (times < 1)
        times = 1;

    for (int i = 0; i < times; ++i) {
        if (app_format_greeting(line, sizeof line, name.c_str()) < 0) {
            std::cerr << "error: greeting buffer is too small\\n";
            break;
        }
        if (show_index)
            std::cout << '[' << (i + 1) << "] " << line;
        else
            std::cout << line;
    }

    return EXIT_SUCCESS;
}
"""

CPP_TEST = """#include <@NAME@/app.hpp>

#include <cstdio>
#include <cstring>

#define CHECK(condition)                                                       \\
    do {                                                                       \\
        if (!(condition)) {                                                    \\
            std::fprintf(stderr, "FAIL %s:%d: %s\\n", __FILE__, __LINE__,       \\
                         #condition);                                          \\
            return 1;                                                          \\
        }                                                                      \\
    } while (0)

static int test_formats_name(void) {
    char buffer[64];

    CHECK(app_format_greeting(buffer, sizeof buffer, "Alice") > 0);
    CHECK(std::strcmp(buffer, "Hello, Alice!\\n") == 0);
    return 0;
}

static int test_defaults_to_world(void) {
    char buffer[64];

    CHECK(app_format_greeting(buffer, sizeof buffer, nullptr) > 0);
    CHECK(std::strcmp(buffer, "Hello, World!\\n") == 0);
    return 0;
}

static int test_rejects_short_buffer(void) {
    char buffer[4];

    CHECK(app_format_greeting(buffer, sizeof buffer, "Alice") < 0);
    return 0;
}

int main() {
    CHECK(test_formats_name() == 0);
    CHECK(test_defaults_to_world() == 0);
    CHECK(test_rejects_short_buffer() == 0);
    std::printf("test_app: ok\\n");
    return 0;
}
"""


if __name__ == "__main__":
    sys.exit(main())
