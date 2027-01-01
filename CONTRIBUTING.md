# Contributing to optix

Thank you for your interest in contributing to optix! This guide will help you get started.

## Table of Contents

- [Code of Conduct](#code-of-conduct)
- [Language](#language)
- [Getting Started](#getting-started)
- [Development Setup](#development-setup)
- [Making Changes](#making-changes)
- [Code Style](#code-style)
- [Testing](#testing)
- [Submitting a Pull Request](#submitting-a-pull-request)
- [Reporting Bugs](#reporting-bugs)
- [Requesting Features](#requesting-features)

## Code of Conduct

This project follows the [Contributor Covenant Code of Conduct](CODE_OF_CONDUCT.md). By participating, you agree to abide by its terms.

## Language

Two rules, one for code, one for documentation.

**Code is English only.** This covers identifiers, comments, string literals used in diagnostics, build scripts, and test fixtures' names. The public contract — option names, help text, diagnostic text, error codes — is English, so a mixed-language codebase would leak inconsistent output to users.

**User documentation is bilingual.** English is the source of truth; Simplified Chinese is a full translation:

| Content | Language | Path |
| --- | --- | --- |
| User site pages (home, guide, API reference, examples) | English (source) | `docs/…` |
| Same pages in Simplified Chinese | `zh-Hans` | `docs/zh-Hans/…`, same path below the prefix |
| Governance and process documents (`AGENTS.md`, `docs/README.md`, `docs/process/`, `docs/plan/`, `docs/adr/`, `docs/development/`, `docs/development-status.md`, `tracking/development-log.md`, `.ai/`) | English only | as listed |
| `README.md`, `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md` | English only | repository root |

Rules for translated pages:

- Every English user page has exactly one Chinese counterpart at the same relative path under `docs/zh-Hans/`; `tests/check_docs.py` enforces the pairing.
- Translate the prose. Keep code blocks, identifiers, CLI flag names, file paths, and numbers byte-identical; translate comments inside code blocks only when they are explanatory prose.
- When an English page changes, update its Chinese counterpart in the same change. A stale translation is a defect, not a follow-up.
- The locale prefix is `zh-Hans`, never bare `zh`, so that a Traditional Chinese locale (`zh-Hant`) can be added later without renaming URLs.

Two deliberate exceptions to the code rule:

- **Unicode sample data.** Files that document or test UTF-8 handling (for example `docs/guide/unicode.md`, `docs/api/unicode.md`, and the UTF-8 test fixtures) may contain non-ASCII strings. They are *data under test*, not prose, and must not be translated.
- **Quoted external material.** A quoted upstream notice may keep its original language when a translation would change its meaning.

This rule is enforced: `python tests/check_docs.py` scans every text file and fails on CJK characters outside `docs/zh-Hans/` and the allowlisted Unicode-example files.

## Getting Started

1. **Fork** the repository on GitHub
2. **Clone** your fork locally:
   ```bash
   git clone https://github.com/YOUR_USERNAME/optix.git
   cd optix
   ```
3. **Create a branch** for your change:
   ```bash
   git checkout -b feature/my-feature
   ```

## Development Setup

### Prerequisites

- C compiler (GCC 9+ or Clang 10+)
- CMake 3.20+
- Ninja (recommended) or Make
- clang-format (for code formatting)
- clang-tidy (for static analysis)

### Build

```bash
cmake -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DOPTIX_BUILD_TESTS=ON \
  -DOPTIX_BUILD_EXAMPLES=ON \
  -DOPTIX_BUILD_BENCHMARKS=ON

cmake --build build --parallel
```

### Run Tests

```bash
ctest --test-dir build --output-on-failure
```

## Making Changes

1. **Create a topic branch** from `master`
2. **Make your changes** following the code style guide
3. **Add tests** for new functionality
4. **Update documentation** if needed
5. **Run the full test suite** to ensure nothing is broken
6. **Commit** with a clear, descriptive message

### Commit Messages

Use [Conventional Commits](https://www.conventionalcommits.org/) format:

```
type(scope): description

[optional body]

[optional footer]
```

Types:
- `feat`: New feature
- `fix`: Bug fix
- `docs`: Documentation changes
- `style`: Code style changes (formatting, no logic change)
- `refactor`: Code refactoring
- `test`: Adding or updating tests
- `chore`: Maintenance tasks

Examples:
```
feat(parser): add support for repeated options
fix(memory): prevent double-free on parser cleanup
docs(api): update argument creation examples
test(groups): add edge case tests for empty groups
```

## Code Style

- **C standard**: C99
- **Indentation**: 4 spaces (no tabs)
- **Braces**: K&R style (opening brace on same line)
- **Naming**: `snake_case` for functions and variables, `UPPER_CASE` for macros
- **Documentation**: Doxygen-style comments for all public API functions

Run the formatter before committing:

```bash
./scripts/format.sh
```

## Testing

- All new features must include tests
- Bug fixes must include a regression test
- Tests should be self-contained and not depend on external state
- Use Google Test framework for C++ tests
- Place C tests in `tests/` directory

## Submitting a Pull Request

1. **Ensure all tests pass**
2. **Update documentation** if your change affects the public API
3. **Fill out the PR template** completely
4. **Link related issues** using GitHub keywords (e.g., "Closes #42")
5. **Keep PRs focused** — one feature or fix per PR

### PR Review Process

- All PRs require at least one review
- CI must pass (build, test, static analysis)
- Maintainers may request changes before merging

## Reporting Bugs

Use the [bug report template](https://github.com/hexminds/optix/issues/new?template=bug_report.yml) when filing bugs. Include:

- Environment details (OS, compiler, version)
- Minimal reproduction case
- Expected vs actual behavior
- Any relevant error messages

## Requesting Features

Use the [feature request template](https://github.com/hexminds/optix/issues/new?template=feature_request.yml). Describe:

- The problem you're trying to solve
- Your proposed solution
- Alternatives you've considered

## Questions?

- Check the [FAQ](https://hexminds.github.io/optix/guide/faq)
- Search [existing discussions](https://github.com/hexminds/optix/discussions)
- Open a new discussion if needed

Thank you for contributing!
