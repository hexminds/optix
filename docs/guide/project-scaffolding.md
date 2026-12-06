---
title: Project Scaffolding
description: Create a ready-to-build C or C++ project with optix init
---

# Project Scaffolding

`optix init` creates a layered C or C++ project that already uses optix,
builds with CMake, and ships a CTest smoke test. It is the fastest way to move
from an installed toolchain to a program that parses arguments.

The command lives in this repository at `tools/optix`. It is a developer tool:
it is not installed with the library, it does not change the public API, and it
uses only the Python 3 standard library.

## Requirements

- Python 3.7 or newer
- CMake 3.23 or newer
- A C99 or C++20 compiler
- Git when the generated project uses FetchContent

## Create a project

Run the command from a clone of the repository:

```sh
python tools/optix init myapp
```

The command asks for the project name, language, build system, and dependency
mode, then writes the project. Press Enter to accept a default.

To run in the current directory, omit the directory:

```sh
python tools/optix init
```

To skip every question, pass `-y`; defaults are used for any answer you did not
supply as a flag:

```sh
python tools/optix init myapp -y
```

## Options

| Option | Meaning | Default |
| --- | --- | --- |
| `DIRECTORY` | Target directory. | `.` |
| `--name NAME` | Project and executable name. | Directory name |
| `--lang {c,cpp}` | Project language. | `c` |
| `--build-system cmake` | Build system. CMake is implemented first; more will follow. | `cmake` |
| `--optix-package` | Use `find_package(optix CONFIG)` instead of FetchContent. | Off |
| `--optix-tag TAG` | Git tag fetched by FetchContent. | `v0.1.0` |
| `-y`, `--yes` | Accept defaults without prompting. | Off |
| `--force` | Write into a directory that is not empty. | Off |

The tool refuses to write into a non-empty directory unless `--force` is
given. It never deletes files, and it validates the project name before writing
anything.

## Generated layout

Both languages produce the same layered shape. The extension follows the
language: `.c`/`.h` for C and `.cpp`/`.hpp` for C++.

```
myapp/
  CMakeLists.txt
  .gitignore
  README.md
  include/myapp/app.h
  src/app.c
  src/main.c
  tests/CMakeLists.txt
  tests/test_app.c
```

`src/app.c` holds a small function that the test covers. `src/main.c` builds a
parser with `-h/--help`, `-V/--version`, `-v/--verbose`, `-n/--count`, and an
optional positional name. The C++ template uses the same options through the
`optix_c::Parser` wrapper.

## Build, run, and test

FetchContent mode needs Git and network access on the first configure:

```sh
cd myapp
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

```sh
./build/myapp --help
./build/myapp World
./build/myapp -n 3 --verbose Alice
```

On Windows the executable is `build/myapp.exe`.

## Using an installed optix

Pass `--optix-package` to generate a project that calls `find_package`:

```sh
python tools/optix init myapp --optix-package
```

Then point CMake at the optix install prefix:

```sh
cmake -B build -DCMAKE_PREFIX_PATH=/path/to/optix
```

Both modes link `optix::static` when it exists and fall back to `optix::optix`,
so a static-only or shared-only installation works.

## Exit codes

| Code | Meaning |
| --- | --- |
| `0` | The project was created. |
| `1` | Invalid name, unusable target, or write failure. |
| `2` | Command-line usage error, such as an unsupported build system or language. |
| `130` | The interactive session was interrupted. |

## Adding a build system

The command uses a renderer registry in `tools/optix`. CMake is the first entry.
Adding Meson or another system means adding one renderer that returns a
path-to-content mapping, plus tests and documentation; the existing flags and
exit codes stay unchanged.
