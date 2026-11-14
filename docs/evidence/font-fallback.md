# Explicit fallback fonts

M4c3b4 adds FontCascade and paragraph/wrap overloads using ordered owned faces.
The shape probe accepts repeated `--fallback FONT_FILE` tails in those modes.
No dependency, toolchain floor, native string, gameplay rule or saved state
changed. This is a new localization mechanism; no retail input or Ghidra session
was needed. Legacy preview drawing remains active.

## Sources and selected policy

Checked the [HarfBuzz responsibility boundary](https://harfbuzz.github.io/what-harfbuzz-doesnt-do.html),
[glyph/cluster API](https://harfbuzz.github.io/harfbuzz-hb-buffer.html#hb-glyph-info-t),
[Unicode 18 grapheme rules](https://www.unicode.org/reports/tr29/tr29-49.html)
and [CSS Fonts cluster matching](https://www.w3.org/TR/2026/WD-css-fonts-4-20261022/#cluster-matching)
on 2026-11-02. The CSS document is a working draft used as a design reference;
this implementation does not claim CSS conformance. HarfBuzz shapes one font and
set of properties at a time; the engine owns fallback selection.

[FontCascade](../../src/ui/font_cascade.h) owns 1..16 caller-ordered fonts at
one requested point size/DPI. Source bytes total at most 64 MiB. Each face is
opened and its shaper initialized before construction succeeds, even when unused.
No host font, implicit path, live reload or pack manifest is consulted. This is
separate from the existing legacy role-based FontSet.

For multiple faces, the private resolver tries them in order for each complete
TextBuffer grapheme. If a grapheme spans script/level parts, the same face must
shape every part. Separate base-only and mark-only faces cannot jointly cover
it. Adjacent matching choices coalesce before shaping to retain ligatures and
kerning. A single face keeps the prior path without per-grapheme font trials.

FontCoverageError identifies the missing shaping cluster as an original UTF-8
byte range, including merged ligature components. Only this typed error permits
trying another face. Malformed input/fonts, unsupported properties, allocation
and work-limit errors propagate. If every permitted face lacks the complete
cluster, the operation fails without partial results or a replacement box.

Some substitutions reveal missing glyphs only after adjacent graphemes coalesce.
Expand that missing shaping cluster to grapheme boundaries and choose a later
common face. Choices only advance through the ordered list. If a choice changes,
recompute the paragraph or complete wrapped result, including forecast metrics
and earlier lines. Final choices remain stable across lines even if a narrow
line could use the original primary face for an isolated component. Existing
wrapping counters and the new resolution counters survive these retries.

Arabic surrounding context still spans font boundaries inside the original
resolved paragraph level run. Each fragment shapes only its selected range;
source clusters stay absolute. Reverse font fragments within RTL runs to retain
visual order. Wrap measures the selected faces' advances, not primary-font
estimates. Point-size equality does not establish equal ascent or ink bounds.

## Ownership and bounds

ShapedParagraphRun adds a numeric font slot, zero for the original single-font
API. Results own glyph IDs/positions and source ranges; they can outlive fonts
as numeric data. Loading masks requires that exact original cascade: slots are
transient list indices, not durable font identities. Borrowed Font references
and masks expire with their owner. Each face retains its cache/thread contract.
Unpainted trailing-space/control metadata can use slot zero with no glyphs.

One shape/wrap operation allows 262,144 shaping attempts and 64 MiB of active
source bytes across all attempts. These counts include coverage trials and
coalesced/final shaping, not just failed probes. Existing 1 MiB input, 65,536-byte
active ranges and glyph/wrapping limits also apply. Limits bound repeated work,
not total peak allocation. Failure leaves callers with no partial layout.

Coverage means no required shaped glyph ID zero under the existing
default-ignorable policy. It does not prove variation-selector presentation,
color emoji, every typographic convention or readable whole-language coverage.
There is no catalog/provider retry on a font error. Pack font declarations and
font distribution need a later explicit schema; no such fields are accepted now.

## Checks and remaining work

[font_fallback.cpp](../../tests/font_fallback.cpp) checks explicit order, owned
bytes, whole-grapheme coverage, differing metrics and indexed masks, retained
ligatures/kerning, Arabic context/visual spans, selected-font wrap widths,
post-substitution cluster repair, stable choices across lines, typed byte ranges,
all-face failure, reuse after rejection, malformed unused fallback, list limits,
single-face compatibility and numeric results outliving the cascade.
[fallback_probe.py](../../tests/fallback_probe.py) checks actual CLI JSON and
failure output. Four [original font profiles](../../tests/fixtures/README.md)
make coverage/metric differences reproducible without retail fonts.

[historical slice log](../STATUS.md#historical-checks) records build/sanitizer, installed probe and
source-integrity results and the platforms actually tested. Synthetic rectangles
do not prove useful typography or native-frame parity. Next is positioned Unicode
drawing, then pseudo-locales and native base-catalog/preview integration. Visual
carets/IME, hard blocks, hyphens and full language/UI coverage remain separate work.
