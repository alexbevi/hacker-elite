# Paragraph runs and contextual shaping

M4c3b2 adds [TextParagraph](../../src/ui/text_paragraph.h) and Font::shapeRange.
The shape probe gains `--paragraph`; legacy byte drawing remains active. This is
a new localization mechanism with original fixtures. No retail assets or Ghidra
session were needed, and no native text, policy or input behavior was changed.

## Sources and decisions

Checked the [ICU bidi guide](https://unicode-org.github.io/icu/userguide/transforms/bidi.html),
[ICU 79 bidi API](https://unicode-org.github.io/icu-docs/apidoc/released/icu4c/ubidi_8h.html),
[Script_Extensions API](https://unicode-org.github.io/icu-docs/apidoc/released/icu4c/uscript_8h.html),
[Unicode 18 script guidance](https://www.unicode.org/reports/tr24/tr24-41.html),
[bidi paired-bracket definitions](https://www.unicode.org/reports/tr9/tr9-52.html#BD16)
and [HarfBuzz contextual buffer API](https://harfbuzz.github.io/harfbuzz-hb-buffer.html#hb-buffer-add-utf8)
on 2026-11-02. ICU handles paragraph bidi; HarfBuzz shapes each resolved run.
Pass complete text with item offset/length, as HarfBuzz recommends for cross-run
joining. Neither byte reversal nor independently analyzing each run preserves
those contracts. No dependency pin, minimum toolchain or license changed.

One explicit base policy chooses forced LTR/RTL or first-strong outside isolates with a stated
LTR/RTL fallback. ICU resolves embedding levels, including isolate/embedding/
override controls. All public ranges remain UTF-8 bytes. A local UTF-16 vector
and scalar-to-byte map live through bidi analysis, then are destroyed. Results
copy level/script/range values and retain the engine's shared IcuData owner.
Copies own their text/results; they do not retain ICU iterators or bidi pointers.

Script itemization is an engine policy built on Unicode properties, not a
language detector or an ICU public ScriptRun API. The pinned ICU extra ScriptRun
sample was inspected as a reference; none of its code or fixed punctuation table
was imported. Our rules are:

- Use Script_Extensions sets, ignoring Common/Inherited/Unknown as constraints.
  Intersect compatible sets in each script span. An unresolved set chooses the
  first ICU script code deterministically; fully neutral spans use Zyyy.
- A combining sequence follows its base script through TextBuffer's extended
  grapheme boundaries. An incompatible mark does not split from that base.
  A common base can acquire a specific script from its marks.
- Leading common characters acquire compatible following script context; later
  common characters follow the active span. A Bidi_Paired_Bracket stack gives a
  matching closer its opener's finalized script. Enclosing context overrides
  bracket extension sets; pairs stay within their directional isolate.
  U+232A/U+3009 compare as canonical equivalents; an unmatched closer
  leaves existing openers intact. Per-key opener indices avoid repeated scans
  of nested brackets. Quotations have language-specific roles and are not inferred
  as opening/closing pairs.
- Intersect script spans with resolved bidi levels. Store logical byte ranges
  plus a separate left-to-right visual index order for the unwrapped paragraph.
  These run boundaries are not editor caret stops or final line breaks.

ShapingText validates/copies full UTF-8 context once, at most 1 MiB without NUL.
Each range must have scalar-aligned boundaries and at most 65,536 bytes. The
resolved range path trusts the caller's script/direction, allowing base-assigned
marks and resolved controls; standalone shapeRun keeps its stricter mixed-script/
control preconditions. HarfBuzz removes default ignorables from visible output,
applies mirroring and returns absolute paragraph byte clusters. TextParagraph::shape
uses one explicit Font/language, returns owned results in visual run order and
rejects missing required glyphs. The complete shaped result is capped at 262,144
glyphs. Errors return no partial paragraph. No system-font or catalog fallback
is attempted by the mechanism.

## Verification and remaining work

[paragraph.cpp](../../tests/paragraph.cpp) checks Arabic joining across separately
shaped ranges, absolute clusters, mixed script/direction, supplementary scalar
offsets, base-owned marks, Script_Extensions, enclosing bracket scripts, RTL glyph
mirroring, unmatched/canonical/isolated brackets, neutral/empty policies,
rejected input/ranges, missing coverage and runtime ownership/reinitialization.
[paragraph_probe.py](../../tests/paragraph_probe.py)
checks the actual installed CLI's visual order, isolates, byte clusters, defaults,
ligatures and failure output. The [original font](../../tests/fixtures/README.md)
adds two rectangle parentheses; no external font was copied.

The pinned ICU source includes Unicode 18 `source/test/testdata/BidiCharacterTest.txt`,
SHA-256 `43d471a2632385d49bf73fe724ac9506e153a74c005aa5ee1f18c1feb012a0ab`.
All 91,669 supported records match paragraph base level and visual scalar order,
ignoring the records' X9-removed characters as specified. One record containing
a tab is rejected under the engine block policy. Tests do not compare
exact embedding levels because ICU documents optimizations for unidirectional
text that preserve order with different levels. They do not exercise the separate
`BidiTest.txt` class-based suite or prove shaping/layout conformance. The vectors
remain in the fetched dependency and are not installed as game data.

[historical slice log](../STATUS.md#historical-checks) records actual build, sanitizer, installed and
platform checks. Next is measured wrapping with paragraph-derived line bidi,
whitespace resets and line reshaping. Existing unwrapped order cannot stand in
for per-line order. Explicit fallback fonts, positioned drawing, pseudo-locales,
visual carets/IME and native-frame comparison remain separate work. Rectangle
fixtures do not establish readable typography or support for a whole language.
