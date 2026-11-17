# Positioned Unicode drawing

TextRenderer::drawShaped uses the existing ICU/HarfBuzz/FreeType/SDL pins.
This is C++ text rendering, with no pack schema, Lua API, native game rule or
saved-state change. The standalone Unicode application preview is retired;
text probes and renderer contracts retain the mechanism checks.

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

The shape/wrap probes validate explicit font, ICU, direction, language and text
inputs without opening the application. Renderer RGB/geometry checks do not
establish destination-alpha or native-frame parity. Readable typography, full
language/variation/emoji support and physical IME remain separate acceptance.
