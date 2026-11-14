# Unicode grapheme edits and reveal

M4c3a adds a C++ text buffer and installed probe for UTF-8 editing/reveal. This
is a new localization mechanism with original fixtures, not a port of native
input dispatch or caption timing. No retail input, recovered string, game policy,
script entry or saved state changed. Ghidra/native checks belong to the later
control integration; grapheme rules come from Unicode and the selected library.

## Specification and adapter

Checked [Unicode 18 UAX #29](https://www.unicode.org/reports/tr29/tr29-49.html),
[ICU boundary analysis](https://unicode-org.github.io/icu/userguide/boundaryanalysis/)
and the pinned ICU 79.1 `unicode/brkiter.h`, `utext.h` and `utf8.h` on 2026-11-02.
Use the root character BreakIterator for default extended grapheme boundaries.
The stable `setText(UText*, status)` API returns native UText indices, so UTF-8
input yields byte offsets. No UTF-16 index conversion or home-grown grapheme
algorithm is needed. UText silently replaces malformed UTF-8; the adapter first
validates scalars with ICU's strict `U8_NEXT` and rejects invalid sequences/NUL.

[TextBuffer](../../src/i18n/text_buffer.h) owns text, boundary offsets and a logical
caret. It retains a shared [IcuData](../../src/i18n/icu_data.h) value. Data ownership
was extracted from the message module into its own source/header for this second
caller; acquisition, integrity checks, lifetime and cleanup remain the M4c1
contract. No dependency/toolchain floor changed. Each segmentation call owns
its temporary UText/iterator; both die before the source string can change.
No borrowed ICU view is retained in a buffer or copied to another one.

All public caret/range/reveal values are grapheme indices. Replacement is a
half-open range. It constructs and segments a full candidate before swapping
state, including when insertion aliases the old text. Failure preserves text,
offsets and caret. Contextual rules can join clusters beyond the edited range.
The new caret is the first boundary at or after the inserted bytes; after a
deletion removes an intervening boundary, it moves after the joined cluster.
This forward bias is an explicit new editing contract, not recovered native
policy. Previous/next movement is logical and saturates; backspace/delete remove
whole neighboring clusters. Reveal clamps overshoot, returns owned UTF-8 and
does not move the caret.

Text is limited to 1 MiB, matching maximum formatted output. NUL is unsupported
as in catalogs/formatter inputs. No normalization occurs, so decomposed accents
remain byte-distinct from precomposed text. Copies own independent text/offsets/
caret and share only the immutable runtime. Mutations need external serialization.
The probe uses explicit data/text/insert files and at most sixteen reveal queries;
JSON output reports final state and reveal results. It initializes no SDL.

## Verification boundary

The pinned source archive includes
`source/test/testdata/GraphemeBreakTest.txt`, Unicode 18.0.0, SHA-256
`b0cf047ee94485bbdc846de2b902f5f8a815f6b674f9d04223cddadd91c9df31`.
[text_buffer.cpp](../../tests/text_buffer.cpp) reads its boundary markers and
independently encodes its scalar values to UTF-8. **775 non-NUL vectors match**;
the remaining **78 NUL vectors are rejected by the engine input policy**. This
does not claim unrestricted UAX #29 conformance for text containing NUL.
The fixture's Unicode notice is preserved in the fetched source; existing
installed ICU notices cover the library/data. Tests/vectors are not installed.

Original edit checks cover combining accents, skin-tone/ZWJ emoji, regional
indicator joins, prepend characters, CRLF, aliasing, copied state, invalid UTF-8/
NUL/ranges, size limits, rollback and segmentation after the original data owner
is destroyed. Runtime cleanup/reinitialization is checked too.
[text_probe.py](../../tests/text_probe.py) exercises the installed CLI with those
public operations plus Hangul Jamo, Indic conjuncts, keycaps/variation selectors,
whole-cluster reveals, malformed/truncated/overlong/surrogate UTF-8 and bad inputs.

[historical slice log](../STATUS.md#historical-checks) records actual builds, sanitizers, installed runs,
source integrity and configured-versus-tested platforms. These checks establish
logical boundaries and ownership. They do not establish measured glyph layout,
shaping, bidi visual movement, font coverage, wrapping, IME, native input/timing,
credential/profile/file encodings or rendered parity. M4c3b and M6 retain those
boundaries; the existing preview still uses the separate legacy-byte path.
