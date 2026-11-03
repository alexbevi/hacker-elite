# Catalog-driven login preview

M4d2 replaces the temporary nine-line input with explicit CatalogSet selection.
Base release `0.1.1` adds three raster-derived authorization labels to the 23
executable-backed messages. [The inventory](login-strings.json) separates their
origin; [native evidence](login-strings.md) records literal use sites and hashes.
No retail image, font or capture is tracked or installed.

## Reference and ownership

Read-only Ghidra inspection on 2026-11-02 reconfirmed project `Uplink`, exact
program `/Linux/uplink.bin.x86`, x86 little-endian 32-bit/gcc/base `08048000`,
6,710 functions and `LoginInterface::Create` at `080eb6f0`. Its decompilation still
registers the sidebar, userid/Proceed images, help hard breaks, roster heading
and `1.55` footer described in M4d1. Revision `1792877132011:770c9b27:3` remained
saved without pending changes. Manager doctor still reports its qualified-path/
basename mismatch; the responding MCP project/program identity was checked.
This slice adds presentation mechanisms, with no new inferred game policy.

The source checkout remains at the M4d1 revision recorded in
[the dated source record](../source-revisions/2026-11-02-login-strings.json).
No further source code was imported. Its HEAD, clean status and all 149 C++
source/test hashes were compared before and after the slice.

[The app owner](../../src/app/catalog_login_options.h) retains ICU data, catalog
snapshot, assets/font cascades and prepared scene. Resources may die after asset
loading. [CatalogLogin](../../src/ui/catalog_login.h) resolves ten visible IDs
before SDL starts; its renderer borrows the prepared scene/fonts and dies before
the SDL renderer. It owns texture caches separately from CPU font/glyph data.
There is no live pack/font reload. All fonts are supplied explicitly.

## Deliberate presentation choices

Base-owned ASCII `en` uses the existing reference renderer, including bitmap
English and legacy glyph placement. Its whole RGB frame is compared against the
previous renderer using native-backed captions. This establishes regression
coverage against that implementation, not native OpenGL pixel parity.

Other requested locales, custom providers and `--localized` use Unicode layout.
Use `--localized` for edited base English; the reference path assumes the base
English art/wording agree. The localized renderer keeps the logo and four icons,
omits userid/Proceed images, and draws a neutral theme-colored panel, empty fields
and button. English bitmap labels cannot remain underneath translated text.
The footer is technical reference data, independent of pack/engine release.

All allocations use a 1024x768 logical canvas:

| Caption | Region x,y,w,h | Allowed roles |
| --- | --- | --- |
| Four sidebar labels | 700,432+40n,248,32 | 12/8/7pt, right aligned |
| Roster title | 56,424,280,40 | 12/8/7pt, logical start |
| Help body | 300,220,424,180 | 7pt, logical start |
| Panel heading | 374,434,276,28 | 8/7pt, centered |
| Name / Code labels | 374,470 or 514,276,14 | 7pt, logical start |
| Proceed | 518,568,126,16 | 8/7pt, centered |
| Reference footer | 984,753,40,15 | 7pt, logical start |

CRLF/CR/LF/VT/FF/NEL/LS/PS split hard parts without losing blank/final lines.
Each part wraps through TextParagraph using the selected entry's actual locale.
Clusters/ranges are rebased to the original message bytes; separators remain
unpainted. Tabs are rejected. Fit includes advances, used-face ascent/descent/line
metrics and actual glyph ink/offsets/bearings. Roles shrink only through the
listed sizes. Failure names the caption before video initialization; there is no
silent clipping, truncation, host font discovery or translation substitution.
Limits are 128 hard parts, 4096 wrapped lines and 262144 glyphs per caption,
within existing catalog/shaping budgets. FontSet owns three independent 96-DPI
cascades, each at most 16 SFNT faces / 64 MiB of source bytes. Per-face mask caches
retain their existing bounds; this is not an aggregate CPU/GPU memory guarantee.

These are presentation choices, not recovered native layout for arbitrary
translations. Bidi text is supported inside regions; full RTL panel mirroring,
input/IME, whole-language coverage and production translations remain unverified.
The preview shows fully revealed help, no profile data/actions, timing or audio.
M5 must implement `org.hackerelite.base:login.help` through the same versioned
provider API as custom Lua. No temporary C++ help rule or Lua stub was added.

## Checks

```sh
cmake --build --preset dev
ctest --preset dev -R 'catalog-login|base-catalog|login-rendering'
```

`catalog-login-rendering` compares reference English RGB, checks preserved logo/
icons, verifies removal of English panel imagery, and checks source ranges,
coverage, fit and painted text for authored `en-xa`, custom English and explicit
localized English. The custom pack changes labels and uses CRLF, blank/trailing
lines and Unicode separators. Owner-default fallback keeps actual English locale.
`catalog-login-preview` runs the app through present/close and rejects missing
coverage, unfittable captions, too many hard lines, unsupported tabs, invalid
options and broken inputs. Normal tests use original synthetic fonts/images.
`base-catalog-contract` also compares the three raster labels with their recorded
wording, independently of the 23 executable literals and native `%s` formatting.

Dev, Release and ASan/UBSan builds and the full suite were run on Intel macOS
26.7.1 with AppleClang 21/SDK 26.5, CMake 3.28.4, Ninja 1.13.2 and Python 3.15.
The two new checks were rerun after the base-release dependency fixture and
retained-art assertions changed. See PROGRESS for final results.

Optional retail checks used the local Windows/Linux and macOS resource roots
recorded in the earlier evidence. Both passed the real window's English/pseudo
present/close checks. Explicit local font inputs were
`/System/Library/Fonts/Supplemental/Arial.ttf` and
`/System/Library/Fonts/Apple Symbols.ttf`; no host search occurs in the app.
Software captures were inspected separately from the window lifecycle checks;
Apple Symbols alone supplied the fallback for those captures. English matched
the reference renderer; pseudo frames fit their allocations, retained logo/icons
and replaced raster labels. The two resource variants produced identical RGB
pseudo frames for these inputs. Captures remain outside the checkout.

Installed app/catalog/probe checks ran outside the checkout under a path with
spaces/non-ASCII characters. Pack/provenance/license bytes and ICU data hash
matched source; dynamic dependencies were system frameworks/libraries only.
CI configures the new checks and installed preview for GCC/MSVC/AppleClang;
Linux, Windows, arm64 macOS and minimum-toolchain execution remain untested.
No dependency pin, minimum toolchain, script/manifest API or save contract changed.
