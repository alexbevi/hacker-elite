# Positioned Unicode drawing

M4c3b5 adds TextRenderer::drawShaped and the application's asset-free
`--unicode-preview` mode. This uses existing ICU/HarfBuzz/FreeType/SDL pins and
adds no pack schema, Lua API, native rule or saved-state change. No retail input
or Ghidra session was needed for this new localization mechanism. Legacy byte
drawing and the static login preview remain unchanged.

## Position and ownership contract

Checked [HarfBuzz glyph positions](https://harfbuzz.github.io/harfbuzz-hb-buffer.html#hb-glyph-position-t),
[FreeType metric conventions](https://freetype.org/freetype2/docs/glyphs/glyphs-3.html)
and the pinned [SDL renderer API](https://github.com/libsdl-org/SDL/blob/release-3.4.18/include/SDL3/SDL_render.h)
on 2026-11-02, including local pinned headers. HarfBuzz offsets affect this glyph's
origin; advances affect the subsequent pen. The engine chooses integer placement
for the existing monochrome bitmaps; this is not a universal shaping or native
OpenGL raster rule.

TextRenderer borrows one Font or an exact FontCascade. Faces and the SDL renderer
outlive its per-face glyph-ID texture caches. Layout values own their numbers;
their font slots/IDs must be interpreted with that same retained list. Two faces
can have the same glyph ID with different masks. Textures copy mask bytes and
are destroyed before the SDL renderer. All use stays on SDL's main thread.

The caller supplies visual-order paragraph/line runs and the line's left integer
baseline. Accumulate signed advances in 26.6 pixels across run boundaries. For
each glyph, add offsets to that pen, convert upward Y to downward SDL Y, floor
the final origin and apply the indexed bitmap bearing. Keep fractions until
placement. Do not reverse RTL glyphs again, interpret clusters as characters,
or use byte lengths/run advance summaries to place ink. Hanging-space/control
metadata with no glyphs paints nothing. Legacy drawing retains its native
one-pixel Y offset and projection-based X rounding independently.

One draw permits 262,144 glyphs. Validate slots/count and load all indexed masks
before painting; invalid indices cannot leave earlier glyphs painted. The count
bound keeps signed 32-bit advances/offsets safe in the 64-bit pen. SDL/upload/
allocation failures can still leave a partly drawn frame and propagate normally.
Culling uses wide coordinates before SDL float conversion, preserving partial
viewport/clip intersections and extreme-baseline safety. Binary alpha retains
untouched holes and writes the requested RGB. Caller draw, clip, viewport and
scale state remain intact. CPU caches keep their per-face limits; there is no
texture atlas, eviction policy or aggregate GPU allocation guarantee.

## Application boundary

UnicodePreview reads explicit font/data/text paths and wraps before SDL starts.
It retains fonts and numeric lines through texture teardown; the ICU runtime can
be released once layout completes. The existing window/present/close loop draws
white text on a 1024x768 letterboxed canvas. A region starting at (20,20) clips to
the requested width and 728 pixels of height. Baseline steps use the greater of
all face heights or greatest ascent plus greatest descent, rounded upward. This
accounts for fallback metrics, not arbitrary ink outside declared metrics. The
preview is left-aligned and shows the first visible lines without scrolling.

Inputs/coverage/work bounds match the wrap probe; no host font/locale or retail
resource is selected. No-argument startup still needs no files. Image-only flags
are rejected. The app now links static ICU; its notices install inside the macOS
bundle as well as the shared license directory. Trusted ICU data remains an
explicit shared installation file, not pack-owned data. The new mode does not
look up catalogs or ship test fonts as game assets.

## Checks and remaining work

[unicode_rendering.cpp](../../tests/unicode_rendering.cpp) compares every RGB
pixel with independent original rectangle/hole geometry. It checks mixed fonts
sharing glyph IDs, fallback advances, combining anchors, ligatures, kerning,
Arabic visual/context forms across font changes, wrapped baselines and unpainted
spaces. Explicit signed fractional placements test floor rules, Y direction and
advance accumulation. Other checks cover clipping/viewports, 2x scale, cached
colors, empty draws/clips, extreme baselines, invalid-slot/index/count rejection
before painting, reuse and both font-owner constructors. The renderer/texture
and face lifetimes are exercised through repeated construction and teardown.

[unicode_preview.py](../../tests/unicode_preview.py) exercises actual upload,
present and queued-close events without retail assets, including marks, Arabic,
wrapping, blank input and malformed text/font/layout errors. [historical slice log](../STATUS.md#historical-checks)
records software/Metal, installed and sanitizer results and platform limits.
These are RGB/geometry checks, not destination-alpha or native-frame comparisons.
Readable typography, full language/variation/emoji support, visual carets/IME,
alignment, hard blocks and hyphens remain separate work. Next are pseudo-locale
checks, then M4d's native string inventory and catalog preview integration.
