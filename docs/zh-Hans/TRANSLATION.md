# Chinese translation tracker

English is the source of truth for the user site. This directory mirrors it one-to-one under `docs/zh-Hans/`, and this file records what is done so that a partially translated tree is never mistaken for a complete one.

- Locale: `zh-Hans` (Simplified Chinese). The prefix is explicit so `zh-Hant` can be added later without renaming URLs.
- Parity target: 78 pages — 1 home, 38 guide pages, 25 API pages, 14 example pages.
- Rule: when an English page changes, its Chinese counterpart changes in the same commit. A missing or stale counterpart is a defect.

## Status

| Section | English pages | Chinese pages | Status |
| --- | --- | --- | --- |
| Home (`docs/index.md`) | 1 | 1 | Complete |
| Guide (`docs/guide/`) | 38 | 38 | Complete |
| API reference (`docs/api/`) | 25 | 25 | Complete |
| Examples (`docs/examples/`) | 14 | 14 | Complete |
| **Total** | **78** | **78** | **100%** |

## Conventions used by the translation

- Keep code blocks byte-identical, comments included: code is English-only per `CONTRIBUTING.md` → "Language", and a translated comment inside an example would contradict the sample it illustrates.
- Translate frontmatter `title` and `description`; keep `layout`, `ogImage`, and other structural keys unchanged.
- Rewrite internal links to the `/zh-Hans/…` equivalent; leave external URLs untouched.
- Prefer established Chinese terminology: 解析器 (parser), 位置参数 (positional), 选项 (option), 标志 (flag), 子命令 (subcommand), 校验器 (validator), 分配器 (allocator).
- Keep API symbol names in Latin script; do not transliterate them.

## Completion criteria

All three criteria are met. The VitePress build ran on 2026-12-07 and produced 157 HTML pages with zero dead links; `<html lang>` and the `hreflang` alternates (`en`, `zh-Hans`, `x-default`) were verified in the built output. The locale switcher links were checked in the built markup rather than by clicking through the rendered site.

1. Every row above reads Complete.
2. `python tests/check_docs.py` includes the English-to-Chinese parity check and passes.
3. The VitePress build succeeds and the language switcher resolves every page to its counterpart.
