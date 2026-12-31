# optix-cli

`optix-cli` installs the `optix` command, a small scaffolding tool that creates
a ready-to-build C or C++ project using the
[optix](https://github.com/hexminds/optix) argument-parsing library.

> Install `optix-cli`, not `optix`. The PyPI name `optix` belongs to an
> unrelated optics library.

## Install

From a clone of the repository:

```sh
pipx install .
# or
python -m pip install --user .
```

Once published, `pip install optix-cli` provides the same command.

## Create a project

```sh
optix init myapp
```

The command asks for the project name, language, build system, and dependency
mode. The default dependency mode vendors optix under `third_party/optix`.
Pass `-y` to accept defaults without prompting:

```sh
optix init myapp --lang cpp -y
```

Generated projects contain:

```text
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

Build and test the result:

```sh
cd myapp
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Dependency modes

| Mode | Flag | Behavior |
| --- | --- | --- |
| Vendored sources | default, `--optix-vendor` | Copies optix into `third_party/optix`; configure and build need no network. |
| FetchContent | `--optix-fetchcontent` | Downloads the `v0.1.0` ref at configure time. Needs Git and network access. |
| Installed package | `--optix-package` | Calls `find_package(optix CONFIG)`; point `CMAKE_PREFIX_PATH` at an optix installation. |

Vendor mode writes `add_subdirectory(third_party/optix EXCLUDE_FROM_ALL)` and
disables optix tests, examples, benchmarks, and install rules. Use
`--optix-tag` to choose the Git ref, and `--force` with `--optix-vendor` to
replace an existing vendored copy.

## Command reference

```text
optix init [DIRECTORY] [OPTIONS]

  --name NAME              Project and executable name (default: directory name)
  --lang {c,cpp}            Project language (default: c)
  --build-system cmake      Build system (CMake is implemented first)
  --optix-vendor            Copy optix sources into third_party/optix (default)
  --optix-fetchcontent      Download optix at configure time with FetchContent
  --optix-package           Use an installed optix package with find_package
  --optix-tag TAG           Git ref for FetchContent or a vendored download
  -y, --yes                 Accept defaults without prompting
  --force                   Write into a non-empty directory
```

The command writes files only after validating the project name. It refuses a
non-empty directory unless `--force` is given.

## Requirements

- Python 3.7 or newer.
- CMake 3.23 or newer.
- Git and network access for FetchContent mode; neither is needed for the
  default vendored layout after scaffolding.

## Documentation

- [Project scaffolding guide](https://hexminds.github.io/optix/guide/project-scaffolding)
- [optix repository](https://github.com/hexminds/optix)
- [Issue tracker](https://github.com/hexminds/optix/issues)

## License

Apache-2.0. See [LICENSE](https://github.com/hexminds/optix/blob/master/LICENSE).
