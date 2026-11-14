# Measured uniform shaping runs

M4c3b1 adds Font::shapeRun, indexed glyph loading and an installed probe. This is
a new localization mechanism. No native game string, script rule or save state
changed. Existing byte layout/drawing remains active; no new Ghidra session or
retail input was needed. These results do not establish native FTGL/OpenGL parity.

## Library and build decision

Checked the [HarfBuzz 15.0.0 release](https://github.com/harfbuzz/harfbuzz/releases/tag/15.0.0),
[build guide](https://harfbuzz.github.io/building.html),
[FreeType adapter](https://harfbuzz.github.io/harfbuzz-hb-ft.html),
[cluster semantics](https://harfbuzz.github.io/working-with-harfbuzz-clusters.html),
[buffer API](https://harfbuzz.github.io/harfbuzz-hb-buffer.html) and
[explicit shaper selection](https://harfbuzz.github.io/harfbuzz-hb-shape.html)
on 2026-11-02. The API shapes one uniform font/direction/script/language run;
it does not perform paragraph bidi or script itemization.

[HarfBuzz.cmake](../../cmake/HarfBuzz.cmake) pins
`https://github.com/harfbuzz/harfbuzz/releases/download/15.0.0/harfbuzz-15.0.0.tar.xz`,
SHA-256 `968536e9abd782f07f7954044c0c4020199fcdd39b41d221ec42d2a3be4a44df`.
Upstream's main build system is Meson. The bundled CMake integration explicitly
warns that it is community-maintained and not actively supported by HarfBuzz
developers; we retain that warning and validate the selected path. It keeps our
existing CMake graph/static CRT and uses the already pinned FreeType target.
CMake policies preserve normal option values and the MSVC runtime abstraction.
No compiler, CMake, Ninja or deployment floor changed.

Build only static HarfBuzz core with FreeType and built-in Unicode 18 properties.
Disable optional GLib/Cairo/Graphite2/ICU/platform backends, utility programs and
subset/raster/vector/GPU libraries. Calls request only the `ot` shaper; a backend
failure is an error. FreeType's reverse HarfBuzz integration remains disabled,
avoiding a dependency cycle. No system HarfBuzz, platform font service or ICU
data file supplies this path.

Root COPYING and [additional notices](../../LICENSES/HarfBuzz-THIRD-PARTY.txt)
ship with console tools and inside the macOS app bundle, since Font now links
HarfBuzz. The latter preserves Unicode License V3 and Microsoft's USE override
notice. No HarfBuzz test font is copied or installed. The committed fixture is
[original generated content](../../tests/fixtures/README.md); fontTools 4.68.0
is only an optional regeneration tool, not a build/runtime dependency.

## Ownership and supported contract

[Font](../../src/ui/font.h) lazily creates an hb-ft font referencing its owned
FreeType face. It destroys the HarfBuzz font before the face/library/bytes.
Advance loading explicitly uses FT_LOAD_TARGET_MONO, consistent with existing
glyph masks. FT size/charmap remain fixed; Font stays confined to one thread.
Each call owns its temporary buffer, and results copy all glyph/position values.
Indexed glyph masks retain their existing Font lifetime/cache contract.

RunProperties requires a resolved horizontal direction, canonical four-letter
script-tag syntax and an explicit lowercase language tag with a two/three-letter
primary language. It does not validate ISO registry membership. Strong scripts
must match the declaration; common/inherited/unknown characters are allowed.
Separators/tabs and bidi controls require paragraph processing and are rejected.
Surrounding run/line context is not supplied by this first API; the paragraph
slice must extend that boundary where contextual shaping needs it.

Input is strict UTF-8 without NUL, at most 65,536 bytes. HarfBuzz's documented
replacement-codepoint setting uses an invalid-scalar sentinel; inspect decoded
input before shaping to reject malformed sequences without rejecting literal
U+FFFD. Set monotone grapheme cluster handling, copy UTF-8 byte cluster values,
and remove default ignorables through the shaper's policy. Missing required
glyph zero or an out-of-face index fails; there is no silent .notdef fallback.
Unsupported variation selectors may be ignored, so this is not a claim of emoji
presentation/color support. Output is capped at 262,144 glyphs; advances/offsets
are signed 1/64-pixel values, with 64-bit accumulated advances and y pointing up.
Shaping clusters can merge graphemes and produce several glyphs per cluster.
They must not replace the editor's grapheme indices or alone define line breaks.

## Verification and remaining work

[shaping.cpp](../../tests/shaping.cpp) checks ligature substitution, GPOS kerning,
mark attachment, Turkish language selection, Arabic joining/RTL byte order,
Greek script, small-size hinted advance consistency, indexed masks and reuse
after errors. It checks strict input/properties, mixed scripts, separators/bidi
controls, coverage errors, legacy interleaving and owned results after Font/input
destruction. [shape_probe.py](../../tests/shape_probe.py) exercises the real CLI,
including bitmap CRCs, language features and empty/space advances. The fixture's
feature source defines independent expected values; regeneration is byte-identical.

[historical slice log](../STATUS.md#historical-checks) records actual builds, sanitizers, installed runs,
notices, offline acquisition checks, source integrity and platform limits.
M4c3b2 still needs paragraph bidi/script runs and shaping context. Font selection,
line breaking/reshaping, positioned drawing, pseudo-locales, visual caret/IME and
native-frame checks remain separate work. Synthetic rectangles establish backend
mechanisms, not readable typography or support for an entire language.
