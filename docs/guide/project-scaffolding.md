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

## Run without `python`

From a clone, use the repository launcher:

```sh
# Windows
tools\optix.cmd init myapp

# Unix: make it executable once, then run it
chmod +x tools/optix
tools/optix init myapp
```

Adding the `tools` directory to your `PATH` lets you type `optix init` from any
directory without installing anything.

The distribution is named `optix-cli`; installing it provides the `optix`
command. From the repository root, run:

```sh
pipx install .
# or
python -m pip install --user .
```

After that, `optix init myapp` works from any directory. Reinstall after
pulling changes with `pipx install --force .` or
`python -m pip install --user --force-reinstall .`.

The original `python tools/optix init myapp` form keeps working.

## Create a project

Run the command from a clone of the repository:

```sh
python tools/optix init myapp
```

or, after enabling one of the launchers above:

```sh
optix init myapp
```

The command asks for the project name, language, build system, and dependency
mode, then writes the project. Press Enter to accept a default. The dependency
default is vendored sources; pass `--optix-fetchcontent` or `--optix-package`
to change it.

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
| `--optix-vendor` | Copy optix sources into `third_party/optix` for an offline build. | On |
| `--optix-fetchcontent` | Download optix at configure time with FetchContent. | Off |
| `--optix-package` | Use an installed optix package with `find_package`. | Off |
| `--optix-tag TAG` | Git ref fetched by FetchContent or a vendored download. | `v0.1.0` |
| `-y`, `--yes` | Accept defaults without prompting. | Off |
| `--force` | Write into a directory that is not empty. | Off |

The tool refuses to write into a non-empty directory unless `--force` is
given. With `--force`, a previous vendored `third_party/optix` is replaced; no
other existing files are deleted. The project name is validated before anything
is written.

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
  third_party/optix/    # only with --optix-vendor
```

`src/app.c` holds a small function that the test covers. `src/main.c` builds a
parser with `-h/--help`, `-V/--version`, `-v/--verbose`, `-n/--count`, and an
optional positional name. The C++ template uses the same options through the
`optix_c::Parser` wrapper.

## Build, run, and test

The default vendored mode needs neither Git nor network access. FetchContent
mode needs both on the first configure:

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

All modes link `optix::static` when it exists and fall back to `optix::optix`,
so a static-only or shared-only installation works.

## Vendored sources (default)

Vendored sources are the default, so `optix init myapp` already copies optix
into `third_party/optix`. Pass `--optix-vendor` to select the mode explicitly:

```sh
python tools/optix init myapp --optix-vendor
```

When the command runs from an optix checkout, it copies that checkout. When it
runs from an installed command, it downloads the `--optix-tag` archive from
GitHub. The generated project calls `add_subdirectory(third_party/optix
EXCLUDE_FROM_ALL)` and disables optix tests, examples, benchmarks, and install
rules. Configure and build need no network, and nothing is written to
`build/_deps`.

The trade-off is repository size: the vendored tree is committed with the
project. Update it by regenerating with `--force` or by replacing
`third_party/optix` with a newer checkout.

To download at configure time instead, pass `--optix-fetchcontent`:

```sh
python tools/optix init myapp --optix-fetchcontent
```

That layout downloads into `build/_deps` and needs Git and network access on
the first configure.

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
