# Font loading and metrics

M3c adds a CPU font owner and a standalone font probe. It supplies the glyph
masks and metric/layout contracts needed by M3d. [M3d1](text-rendering.md) now
draws those masks in the GUI.

## Native identity and anchors

Read-only Ghidra checks used `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, base `0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Program Information reports analyzed state and the same imported hash. Function
bundles report saved revision `1792877132011:770c9b27:3`. The manager still has a
basename/path mismatch in its doctor check; the live MCP project and exact open
program were independently verified. No annotations or program state changed.

| Anchor | Observed contract |
| --- | --- |
| `Init_Fonts` `0x080fdd70` | Opens `fonts/dungeon.ttf`; loads IDs 5/6/7 at nominal sizes 9/11/16 and selects default ID 5. |
| `GciLoadTrueTypeFont` `0x08174640` | Converts nominal pixels to rounded integer points using 72/96, yielding 7/8/12, then requests 96 DPI. |
| `FTSize::CharSize` `0x0818c6f0` | Calls `FT_Set_Char_Size(face, 0, points << 6, xDpi, yDpi)`. |
| `FTGLBitmapFont::MakeGlyph` `0x0818bcc0` / `FTBitmapGlyph` `0x0818c980` | Loads with `0x20000` (`FT_LOAD_TARGET_MONO`) and renders with mode 2 (`FT_RENDER_MODE_MONO`), copying bitmap rows. |
| `FTGlyph` `0x0818d8a0` | Reads outline control bounds before rasterization and divides bounds/advance by 64. |
| `FTFace::KernAdvance` `0x0818d270` / `FTGlyphContainer::Advance` `0x0818bdc0` | Uses unfitted kerning, disabled when either glyph index is zero. Adds kerning to the advance, with a float result. |
| `FTFont::BBox(char const*,...)` `0x0818b4a0` / `GciTextWidth` `0x08174780` | Unsigned bytes stop at NUL; accumulates outline bounds and float advances. Width truncates the absolute X extent plus 0.5. Spaces contribute their zero-sized outline at the current pen. |
| `display` `0x080517d0` / `GciDrawText` `0x081742c0` / `FTBitmapGlyph::Render` `0x0818c8a0` | Top-left projection translated by 0.375, baseline raster position and bitmap-bearing moves. |

The KernAdvance decompiler output incorrectly shows a zero return even on the
successful FreeType branch. Disassembly at `0x0818d2f4`–`0x0818d304` loads and
scales the returned vector into x87 registers before the common return stores.
The call passes mode 1. BBox disassembly also confirms the next unsigned byte is
passed to Advance; the decompiler's incomplete signature hides that argument.

Source `engines/uplink/fonts.cpp` and `fonts.h` at
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e` match their initial inventory hashes.
The standalone implementation replaces TTFFont/BdfFont adapters with owned
FreeType data; no ScummVM framework or implementation file was copied.

## Selected dependency and ownership

[FreeType's official downloads](https://freetype.org/download) provide CMake
sources. The [2.15.0 release](https://freetype.org/index.html) was confirmed
current on 2026-11-02. [FreeType.cmake](../../cmake/FreeType.cmake) pins
`https://download.savannah.gnu.org/releases/freetype/freetype-2.15.0.tar.xz`,
SHA-256 `93cd47eb719c325107f2d3cf087d06299e944c3b48a40b55537302304dea1dd5`.
Its actual CMake options, headers and license files were inspected. Optional
external zlib/bzip2/PNG/HarfBuzz/Brotli/HVF discovery is disabled; bundled gzip
and LZW support remain. Static linkage requires no host FreeType installation.
An unavailable pinned source in an offline cache produces a configuration error.

The [FTL](https://freetype.org/license) is selected. Installation carries the
unmodified `docs/FTL.TXT` and `LICENSE.TXT` plus
[collected third-party notices](../../LICENSES/FreeType-THIRD-PARTY.txt) from this
release. The collection preserves the BDF/PCF license sections and copyright/license
headers for hash helpers, bundled zlib and adapted HarfBuzz code. Refresh it
alongside the pin when upgrading. No minimum compiler/CMake changes were needed.

[Font](../../src/ui/font.cpp) owns bytes, then a FreeType library and face, in
that lifetime order. Face destruction precedes library and byte release, even
when construction fails. FreeType's [memory-face contract](https://freetype.org/freetype2/docs/reference/ft2-face_creation.html)
requires the buffer to outlive the face. Each font has its own library/face and
one fixed point size/DPI; it is confined to one thread. No process-global font
state or borrowed resource stream is used.

The [glyph slot](https://freetype.org/freetype2/docs/reference/ft2-glyph_retrieval.html)
is overwritten on the next load. Cache entries therefore own copied top-left
0/255 masks, outline bounds, bearings and advances. Cache keys are glyph indices;
missing scalars share `.notdef` and aliases share storage. References stay valid
until font destruction. A blank glyph can have a nonempty all-zero bitmap.

## Layout and limits

`layoutLegacy()` retains the native compatibility contract, with float pen
accumulation, outline bounds and unfitted kerning. Width differs from total
advance; leading/trailing spaces and negative bearings exercise that difference.
The returned value owns code-point/position records, not pointers into FreeType.

For a requested baseline `(x,y)`, bitmap X is
`x + floor(pen + 0.375) + bitmap_left`; bitmap Y is `y + 1 - bitmap_top`.
This follows the recovered top-left projection and
[OpenGL bitmap flooring](https://xorg.freedesktop.org/archive/X11R6.8.1/doc/glBitmap.3.html).
The CPU probe uses baseline `(0,0)`; M3d1 adds SDL pixel/clipping checks.
The selected text renderer retains these baseline-relative positions; full OpenGL state/raster-position emulation is
not part of this font owner.

Input must be nonempty and at most 64 MiB. Accepted fonts have scalable
horizontal outlines and a Unicode character map. Point sizes 1–256 and DPI
1–600 are supported. Metrics are bounded to ±32767 pixels; masks to 32767 per
axis, a 64 MiB total cache and 65,536 entries. Legacy runs are capped at 65,536
bytes and checked before conversion to integer coordinates. These are selected
engine guards, not recovered native failure behavior. The limits apply to the
listed buffers/cache, not total FreeType allocations.

Scalar glyph lookup accepts valid Unicode values. Legacy layout remains a byte
path, not UTF-8 decoding, shaping, bidi, fallback or wrapping. M4 must build
catalog layout on an explicit Unicode contract. M3d will select the native font
profiles and own the font set. M3d1 borrows individual fonts in its renderer;
there is no reloadable font set yet. No gameplay rule, pack behavior ID, localized string, script API
or persisted state is introduced.

## Checks and boundaries

[font_fixture.py](../../tests/font_fixture.py) creates an original unhinted
TrueType font with rectangles, a descender, negative bearings, a Unicode alias,
missing glyphs and one kern pair. It has no external font/tool dependency.
[font_probe.py](../../tests/font_probe.py) checks known geometry, mask CRCs,
metric versus advance semantics, native point sizes, NUL/invalid input and
resource composition. The C++ [font contract check](../../tests/font_contract.cpp)
also overwrites/frees caller bytes, reuses the glyph slot and opens other fonts
while verifying retained masks/references. It exercises Unicode lookup, unsigned
legacy bytes, unfitted fractional kerning and rejection limits.

The optional [original-BBox check](../../tools/check_font_layout.py) uses the
hash-identified Linux executable and the M3b2 emulator loader. It seeds the
original cached-glyph layout with metrics supplied by the probe, provides
FreeType index/kerning results and executes the original BBox/Advance arithmetic.
The fixture layouts are local to that binary; none become engine declarations.
It verifies bounds and rounded width across the three native sizes. It does
**not** compare FreeType glyph loading, hinting, rasterization or charmap behavior
with the original library. Baseline placement is checked against fixture geometry
and the recovered projection, not an original frame replay.

Retail font hashes and execution results are in [historical slice log](../STATUS.md#historical-checks).
Tests used default FreeType properties (`FREETYPE_PROPERTIES` unset). The modern
FreeType version, other native variants, unsupported glyph coverage, shaping,
UI clipping/frames and unexecuted platforms remain separate acceptance work.
