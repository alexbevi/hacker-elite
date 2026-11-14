# Measured paragraph wrapping

M4c3b3 adds TextParagraph::lineBreaks/wrap and the shape probe's `--wrap` mode.
It reuses the pinned ICU 79.1, HarfBuzz 15.0.0 and FreeType 2.15.0 builds. No retail
data or Ghidra session was needed for this new localization mechanism. Existing
byte drawing remains active; no native string, rule, timing or save state changed.

## Sources and selected behavior

Checked the [ICU boundary guide](https://unicode-org.github.io/icu/userguide/boundaryanalysis/),
[ICU line-bidi API](https://unicode-org.github.io/icu-docs/apidoc/released/icu4c/ubidi_8h.html),
[Unicode 18 line-breaking rules](https://www.unicode.org/reports/tr14/tr14-57.html),
[bidi shaping/line rules](https://www.unicode.org/reports/tr9/tr9-52.html#Shaping),
[HarfBuzz break-safety flags](https://harfbuzz.github.io/harfbuzz-hb-buffer.html#hb-glyph-flags-t)
and [CSS emergency wrapping guidance](https://www.w3.org/TR/css-text-3/#overflow-wrap-property)
on 2026-11-02. These are references for individual contracts, not a claim of full
Unicode layout or CSS conformance.

ICU supplies locale-specific opportunities. The private locale validator is
shared with Message; its prior accepted-language/error contract is preserved.
Unknown languages are rejected against the pinned data. If BreakIterator reports
using the process default, retry with explicit root rules. No host font/locale is
selected. Intersect opportunities with TextBuffer grapheme boundaries. Disable
discretionary SHY breaks because this slice inserts no hyphen; end-of-block remains
a valid end. This is not automatic hyphenation or hard-block splitting.

Shaped paragraph glyph advances forecast a line end. Prefer the last permitted
opportunity at that forecast, or use whole-grapheme emergency breaks. Each
candidate is shaped again. Back off if reshaping makes it too wide; refine an
emergency end when a partial ligature fits more source than its forecast. This
greedy policy does not search globally for an optimal or balanced layout. Forecast
prefixes clamp negative grapheme totals to zero; final signed line advance must
be nonnegative. Final widths come from the returned shaped glyphs, not estimates
or byte/character counts. An over-wide atomic content grapheme is retained and
flagged instead of clipped or split.

Source ranges partition the original block without normalization. TextLine owns
first/last/contentLast offsets, measured advance, overflow and visual run/glyph
values. Trailing graphemes made only of U+0020 or bidi controls remain in the line's
source/run metadata but have no painted glyphs/width. Leading spaces stay in the
measurement. Advance width does not include overhanging ink; later drawing must
handle bearings and clipping. Empty input produces one empty line.

## Bidi, context and lifetime

Wrap reconstructs one complete paragraph with its previously resolved base,
then uses ubidi_setLine for each candidate. ICU resets trailing whitespace levels
and resolves visual order for that line. A line beginning with Latin text inside
an RTL paragraph keeps the parent's embedding, rather than becoming a new LTR
paragraph. Script spans remain paragraph-derived. Local line objects die before
the parent bidi object, its UTF-16 buffer and the retained IcuData owner.

Font gains a ByteRange context-bound overload. Paragraph and wrapped shaping
clip surrounding context to contiguous ICU-resolved paragraph level runs. It
still spans adjacent script runs within those bounds. This also corrects prior
paragraph shaping that could join across distinct resolved embedding levels.
Results own pixel advances/offsets and byte clusters in the original UTF-8. ICU's documented
unidirectional level optimizations still apply; no exact-level claim is added.

Each selected line range is reshaped instead of slicing glyph arrays. This
removes ligatures/kerning that cross its edge. Arabic emergency soft wraps retain
joining context, matching the selected CSS-style policy for cursive word breaks.
HarfBuzz's unsafe-to-break flag means reshaping is needed, not that a grapheme
can never be broken there. Results contain no borrowed font masks or ICU views.

Input remains at most 1 MiB of strict UTF-8 without NUL, tabs or hard separators.
Forecast runs and source lines are capped at 65,536 bytes and split at graphemes;
a larger atomic grapheme fails. Forecast/output glyph totals are each capped at
262,144. Limit candidates to 65,536 line measurements and 64 MiB of processed
text, counting forecast chunks and each candidate's source bytes. Errors return
no partial result. These bounds cap repeated reshaping work.
An extremely narrow width or pathological font/text can reach a limit.

## Checks and remaining work

[wrapping.cpp](../../tests/wrapping.cpp) checks source partitions and grapheme
boundaries, actual advances, word/hanging-space breaks, ligature refinement,
kerning backoff, combining sequences, Arabic joining, trailing-whitespace bidi
resets, inherited RTL embedding, explicit level-context boundaries, CJK byte
opportunities, NBSP/SHY policy, empty/blank input, range/locale/coverage errors,
rollback, copied runtime ownership and a 70,000-byte word. [wrap_probe.py](../../tests/wrap_probe.py)
checks the actual CLI's lines, glyphs, bidi levels, overflow and failure output.
The [original font](../../tests/fixtures/README.md) adds NBSP/two Han aliases;
it does not supply readable CJK typography or prove a language's coverage.

[historical slice log](../STATUS.md#historical-checks) records local builds, sanitizers, installed runs,
source integrity and platform limits. No full LineBreakTest or CSS suite is claimed.
Existing grapheme/bidi vectors remain regression checks for their stated scope.
Next is explicit fallback-font selection, then positioned drawing/pseudo-locales
and native base-catalog/preview integration. Hard-block composition, discretionary
hyphens, alignment, visual carets/IME and native-frame comparison still need
separate implementation and evidence.
