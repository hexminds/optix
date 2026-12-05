---
title: Documentation Site Theme
doc_id: SITE-THEME
version: 0.2
status: Accepted
owner: maintainers
last_reviewed: 2026-12-04
source_of_truth: true
---

# Documentation Site Theme

## 1. Scope

This page defines the color tokens for the VitePress documentation site. It covers
the palette only: typography, spacing, and layout stay with VitePress and with
[`custom.css`](../.vitepress/theme/custom.css). The tokens are intended for
`docs/.vitepress/theme/custom.css` and for the `theme-color` meta tag in
`docs/.vitepress/config.ts`.

The palette is applied in `docs/.vitepress/theme/custom.css`: the `--optix-*`
tokens plus the `--vp-c-*` mapping cover the light root and the `.dark` override.
The `theme-color` meta tags in `config.ts` follow the same backgrounds. Later
changes must keep this page and the stylesheet in step.

## 2. Reference palette

Reference inspected on 2026-12-04:
`https://qchf1cfof5m6.site.creght.cn/`. The values come from the theme layer of its
compiled Tailwind v4 stylesheet (`.dark` there is an unrelated widget default, not a
site dark mode).

| Reference token | Hex | Observed role |
| --- | --- | --- |
| `--color-paper` | `#f6f3ec` | Page background |
| `--color-paper-2` | `#ede8dc` | Secondary surface, alternating bands |
| `--color-ink` | `#1c1f1b` | Headings and body text |
| `--color-muted` | `#5d6158` | Secondary text |
| `--color-line` | `#d8d1c1` | Borders, dividers, rules |
| `--color-moss` | `#2f4a3a` | Primary accent: links, filled buttons, section labels |
| `--color-moss-dark` | `#22372b` | Filled-button hover / pressed state |
| `--color-moss-soft` | `#dfe5d9` | Tinted accent fill |
| `--color-ochre` | `#9a6b1f` | Secondary accent: small labels and highlights |
| Input surface | `#fbfaf6` | Text-field background (literal in the reference stylesheet) |

The useful property is the low-chroma, warm paper background combined with a dark
moss-green primary and a muted ochre secondary. Only that palette is adopted; the
reference site's editorial layout and serif display typography are not part of this
contract.

## 3. Light palette (authoritative)

`--optix-*` names are the canonical tokens. Hex values are the reference values
unless a row is marked *derived*; derived values exist to meet contrast or to fill a
semantic role the reference does not have.

| Token | Hex | Role | Contrast on `#f6f3ec` |
| --- | --- | --- | --- |
| `--optix-paper` | `#f6f3ec` | Page background | 1.00 |
| `--optix-surface` | `#ede8dc` | Sidebar, blocks, secondary surface | 1.10 |
| `--optix-elevated` | `#fbfaf6` | Nav bar, inputs, elevated cards | 1.06 |
| `--optix-ink` | `#1c1f1b` | Primary text | 15.03 |
| `--optix-muted` | `#5d6158` | Secondary text | 5.71 |
| `--optix-faint` | `#6b6f63` | Tertiary text (*derived*) | 4.65 |
| `--optix-line` | `#d8d1c1` | Borders and dividers | 1.37 (non-text) |
| `--optix-moss` | `#2f4a3a` | Brand: links, primary buttons, active nav | 8.77 |
| `--optix-moss-hover` | `#3f644e` | Brand hover (*derived*) | 6.03 |
| `--optix-moss-dark` | `#22372b` | Brand pressed / solid button | 11.49 |
| `--optix-moss-soft` | `#dfe5d9` | Brand tint fill | n/a |
| `--optix-ochre` | `#9a6b1f` | Secondary accent, decorative marks | 4.21 |
| `--optix-ochre-ink` | `#8a5e17` | Secondary accent as text (*derived*) | 5.13 |
| `--optix-danger` | `#9e3b2f` | Errors and destructive actions (*derived*) | 6.07 |

Rules:

- Body text uses `--optix-ink`; secondary text uses `--optix-muted`. `--optix-faint`
  is limited to placeholders, captions, and disabled text.
- `--optix-ochre` is a decorative value. Any ochre text below 18.66px bold or 24px
  regular must use `--optix-ochre-ink` to keep WCAG AA contrast.
- Filled brand buttons use `--optix-moss` / `--optix-moss-dark` with paper or white
  text (8.77:1 or better).

## 4. Dark palette (derived by comparison)

The reference site has no dark mode, so the dark set keeps the same moss and ochre
hues and inverts the paper/ink relationship instead of using pure black or gray.
Accent lightness is raised until it reads on the dark background; the solid brand
fill is darkened so paper text still clears AA.

| Token | Hex | Role | Contrast on `#141713` |
| --- | --- | --- | --- |
| `--optix-paper` | `#141713` | Page background | 1.00 |
| `--optix-surface` | `#1b1f1a` | Sidebar, blocks, secondary surface | 1.08 |
| `--optix-elevated` | `#20251e` | Nav bar, inputs, elevated cards | 1.16 |
| `--optix-ink` | `#ece9df` | Primary text | 14.88 |
| `--optix-muted` | `#a4a89b` | Secondary text | 7.45 |
| `--optix-faint` | `#7e8278` | Tertiary text | 4.61 |
| `--optix-line` | `#333a31` | Borders and dividers | 1.54 (non-text) |
| `--optix-moss` | `#9cc4a7` | Brand text, links, active nav | 9.35 |
| `--optix-moss-hover` | `#b7d3bf` | Brand hover | 11.26 |
| `--optix-moss-dark` | `#3f6b52` | Solid brand fill; paper text on it is 5.51:1 | 2.96 (fill only) |
| `--optix-moss-soft` | `#26332a` | Brand tint fill | n/a |
| `--optix-ochre` | `#d6a95f` | Secondary accent | 8.35 |
| `--optix-ochre-ink` | `#d6a95f` | Secondary accent as text | 8.35 |
| `--optix-danger` | `#e08a72` | Errors and destructive actions | 6.93 |

The dark `--optix-moss-dark` is a fill, never a text color on the page background;
its own contrast is therefore not an AA failure, but text placed on it must be
`--optix-paper` or white.

## 5. VitePress variable mapping

| VitePress variable | Light | Dark |
| --- | --- | --- |
| `--vp-c-bg` | `#f6f3ec` | `#141713` |
| `--vp-c-bg-alt` | `#ede8dc` | `#1b1f1a` |
| `--vp-c-bg-elv` | `#fbfaf6` | `#20251e` |
| `--vp-c-bg-soft` | `#ede8dc` | `#1b1f1a` |
| `--vp-c-text-1` | `#1c1f1b` | `#ece9df` |
| `--vp-c-text-2` | `#5d6158` | `#a4a89b` |
| `--vp-c-text-3` | `#6b6f63` | `#7e8278` |
| `--vp-c-divider` | `#d8d1c1` | `#333a31` |
| `--vp-c-border` | `#d8d1c1` | `#333a31` |
| `--vp-c-gutter` | `#d8d1c1` | `#333a31` |
| `--vp-c-brand-1` | `#2f4a3a` | `#9cc4a7` |
| `--vp-c-brand-2` | `#3f644e` | `#b7d3bf` |
| `--vp-c-brand-3` | `#2f4a3a` | `#3f6b52` |
| `--vp-c-brand-soft` | `rgba(47, 74, 58, 0.12)` | `rgba(156, 196, 167, 0.16)` |
| `--vp-c-warning-1` | `#8a5e17` | `#d6a95f` |
| `--vp-c-warning-soft` | `rgba(154, 107, 31, 0.12)` | `rgba(214, 169, 95, 0.16)` |
| `--vp-c-danger-1` | `#9e3b2f` | `#e08a72` |
| `--vp-c-danger-soft` | `rgba(158, 59, 47, 0.12)` | `rgba(224, 138, 114, 0.16)` |
| `--vp-c-caution-1/2/3` | `#9e3b2f` | `#e08a72` |
| `--vp-c-caution-soft` | `rgba(158, 59, 47, 0.12)` | `rgba(224, 138, 114, 0.16)` |
| `--vp-c-default-1` | `#ddd6c6` | `#3a4036` |
| `--vp-c-default-2` | `#e5dfd2` | `#31372e` |
| `--vp-c-default-3` | `#ece7da` | `#272d25` |
| `--vp-c-default-soft` | `rgba(93, 97, 88, 0.12)` | `rgba(164, 168, 155, 0.16)` |

`--vp-c-default-1/2/3` are warm neutral tints derived from the paper and line
values; they keep alt buttons, inline code, and hover washes from reverting to the
VitePress cool gray.

`config.ts` declares two `theme-color` meta tags: `#f6f3ec` for
`(prefers-color-scheme: light)` and `#141713` for
`(prefers-color-scheme: dark)`. The manual appearance toggle changes the `dark`
class, so a browser that caches the meta color may keep the OS preference until
the next load; that is a `theme-color` limitation, not a palette issue.

Tip blocks reuse the brand pair (`--vp-c-tip-1` = brand-1, tip soft = brand-soft).
Success has no separate hue: it uses the moss pair, because green is already the
primary accent.

## 6. Rules

- Use the tokens outside the token blocks in `custom.css`; the token blocks are the
  only place where raw hex values belong.
- Moss is for interaction and emphasis only; ochre is secondary and never body text.
- The dark palette is derived from the light one. Do not generate it by inverting
  lightness or by desaturating to neutral gray.
- Contrast is part of the contract: body text at least 7:1, secondary at least
  4.5:1, non-text borders exempt, and text on filled buttons at least 4.5:1.
- Changing a value requires updating this page and re-running the contrast check.
- Generated VitePress output under `docs/.vitepress/dist/` is never edited directly.

## 7. Verification

Contrast ratios were computed with the WCAG 2.x relative-luminance formula on
2026-12-04 for the values above. The reference values were read from the deployed
stylesheet, not from memory.

Applied on 2026-12-04 and verified with:

- `npm run build` in `docs/`: VitePress 1.6.4, 147 Markdown files, build complete
  in 12.24 s.
- Rendered page at `http://localhost:4173/optix/`: body background
  `rgb(246, 243, 236)` and text `rgb(28, 31, 27)` in light mode; after the
  appearance toggle, background `rgb(20, 23, 19)` and text `rgb(236, 233, 223)`.
- Built HTML carries both `theme-color` media variants.

CTest was not run: the theme change touches documentation-site assets only.
