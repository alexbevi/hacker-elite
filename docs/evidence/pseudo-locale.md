# Pseudo-locale pipeline

Historical evidence only. The authored second catalog, fixture pack and dedicated
checks were removed on 2026-11-13. This record describes their earlier revision
and imposes no current maintenance or acceptance requirement.

M4c3c adds an original authored `en-xa` catalog and combined checks of the existing
format/reveal/layout/drawing mechanisms. No runtime C++ code, schema, dependency
pin, toolchain floor, Lua API or gameplay state changed. No Ghidra session or
retail input was needed; native string extraction remains M4d.

## Fixture and selected convention

Checked [Android's primary pseudo-locale guidance](https://developer.android.com/guide/topics/resources/pseudolocales)
on 2026-11-02 for the use of accents, expansion and bracket markers to expose
localization problems. Hacker Elite's fixture is authored in its existing pack
format. It does not implement Android's transformation algorithm or an automatic
translation step. `en-xa` remains an explicitly selected catalog locale.

The original pack has English and
pseudo catalogs under GPL-3.0-or-later. The queue entry preserves `user`/`count`
types and `one`/`other` branches while expanding accented text and including
decomposed acute sequences. Inserted argument values remain literal. The caption
entry brackets an argument containing A plus combining acute; it must reveal
as one grapheme inside its markers. A default-only entry checks English fallback
with the actual selected locale/flag. No native Uplink captions are included.

Two [font profiles](../../tests/fixtures/README.md) alias printable ASCII and
specified accents/markers to existing original rectangle glyphs. Primary advances
are 640; fallback ordinary advances are 768 at 12pt/96DPI. Their purpose is
coverage/metric geometry, not readable typography or whole-language support.
The five prior font fixtures remain unchanged. All seven regenerate byte-for-byte
with optional fontTools 4.68.0; normal builds/tests need no fontTools. Neither
test fonts nor the fixture pack are installed as game content.

## Checked contracts

pseudo_locale.cpp uses real CatalogSet selection/
formatting, TextBuffer reveal, TextParagraph wrap and TextRenderer drawing:

- Counts 0/1/2 preserve English/pseudo plural branches, arguments, namespace,
  provider and selected locale. A literal argument containing `{count}` stays
  literal. Missing pseudo entries report English owner-default text/rules.
- Expanded output has at least 50% more graphemes and wraps to five lines versus
  English's three at an 80-pixel width. Width uses the selected faces' metrics.
- Four frames for a formatted combining argument compare every RGB pixel against
  independent rectangle geometry. The base/acute appears together, never as a
  partial UTF-8 or combining sequence, including its fallback font and anchor.
- A primary-only font fails coverage; the retained pseudo catalog stays selected.
  A font error does not request a different locale or catalog provider.

pseudo_locale.py copies the pack to a Unicode/
spaces path, formats via the actual catalog probe, reveals via the actual text
probe and presents their output through the application's Unicode preview.
English, expanded text, default-locale fallback and every marked-caption reveal
prefix reach real upload/present/close events. Incomplete font coverage fails.
Installed CI uses the same script with installed probes/app/data.

[historical slice log](../STATUS.md#historical-checks) records exact local presets, software/Metal,
installed checks and source integrity. This is an LTR pseudo-locale mechanism
check. It does not establish complete language/RTL support, readable typography,
native frame/caption timing parity, catalog-driven login or production translation
coverage. M4 remains open until native base-string provenance and preview
integration land. Later catalog flows should carry their own expanded/reveal/
layout checks; this fixture cannot substitute for those use sites.
