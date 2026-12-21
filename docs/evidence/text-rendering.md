# SDL bitmap text drawing

M3d1 draws M3c glyph masks through SDL and adds a developer text preview. Theme
loading and login composition remain M3d2. No game flow or catalog is implemented.

## Native and source boundary

Read-only checks used `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
`x86:LE:32:default`, gcc, base `0x08048000`, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Program Information reports analyzed state; function bundles retain saved
revision `1792877132011:770c9b27:3`. The manager's basename/path doctor mismatch
persists; the live project's exact open program was checked independently.
No Ghidra state was changed.

| Native anchor | Contract used here |
| --- | --- |
| `GciDrawText` `0x081742c0` | Places the raster baseline, then calls the selected font's renderer. |
| `display` `0x080517d0` | Top-left projection with a 0.375 X/Y translation. |
| `FTGLBitmapFont::Render(char const*)` `0x0818bb10` | Saves pixel-store/enable state, disables `GL_BLEND`, renders and restores state. |
| `FTBitmapGlyph::Render` `0x0818c8a0` | Moves by the preceding advance and bitmap bearing, draws one-bit pixels, then removes the bearing shift. |

[The bitmap reference](https://xorg.freedesktop.org/archive/X11R6.8.1/doc/glBitmap.3.html)
specifies flooring the raster position, writing the current color for set bits,
and leaving zero bits unchanged. Together with the native projection, this
produces M3c's bitmap offsets: X `floor(pen + 0.375) + left`, Y `1 - top`
relative to the requested integer baseline.

Source `engines/uplink/fonts.cpp` at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`
uses the same baseline offsets and shared surface clipping. It still matches
the initial inventory; no source implementation file was copied. The standalone
renderer retains source-style partial clipping. Native invalid initial raster
positions can suppress an entire string; this adapter clips individual glyphs
instead. Full OpenGL state and destination-alpha equivalence are not promised.

## SDL mechanism and ownership

[TextRenderer](../../src/ui/text_renderer.h) borrows one Font and SDL renderer;
both must outlive it, and operations stay on SDL's main thread. It caches one
[ImageTexture](../../src/ui/image_texture.h) per glyph index. Upload expands the
owned monochrome mask into white RGBA with alpha 0/255. A texture copies its
pixels, so subsequent FreeType slot use cannot change a prior glyph.

The selected text color is RGB, with no opacity field. Source-alpha drawing of
a binary mask reproduces opaque ink and untouched holes in RGB. It does not
attenuate ink by a native current-color alpha: FTGL disabled blending there.
SDL's destination-alpha behavior remains the limitation documented for
[image presentation](image-presentation.md).

ImageTexture owns its SDL texture and tracks blend mode, tint and opacity.
It updates each setting only when it changes. Draws default to white tint and
full opacity, including after a tinted or faded draw. SDL's [color modulation contract](https://wiki.libsdl.org/SDL3/SDL_SetTextureColorMod)
applies to the copied source RGB. Using white glyph samples yields the requested
RGB directly; the mask remains binary. Every SDL operation that can fail is
checked. Unsupported modulation reports an error rather than a silent fallback.

The renderer reads the active [viewport](https://wiki.libsdl.org/SDL3/SDL_GetRenderViewport)
and viewport-relative [clip](https://wiki.libsdl.org/SDL3/SDL_SetRenderClipRect).
It culls with 64-bit coordinates before converting visible positions for SDL,
then lets SDL handle partial clips. This avoids overflowing baseline additions
or converting remote glyph positions into SDL floats. It does not change the
caller's viewport, clip, scale, draw color or draw blend mode.

Glyph expansion uses the existing image dimension/64 MiB RGBA-buffer guard.
The CPU Font mask cache remains bounded separately. Upload expands each mask
pixel to four RGBA bytes; GPU allocation/padding depends on the backend. There
is no atlas, eviction or
per-frame texture rebuilding. Add those only if measured callers need them.
The generic font/layout mechanism is unchanged; Unicode layout, shaping and
fallback remain M4 work. No gameplay rule, script entry, pack provider, localized
string or saved state is added.

## Application path and packaging

The live frontend uses the legacy renderer for reference English geometry.
The separate font probe accepts explicit font sizes and hexadecimal legacy bytes;
there is no standalone text-preview application mode.

Glyph textures are destroyed before the SDL renderer/window and SDL shutdown;
the CPU Font outlives its TextRenderer. The GUI now links FreeType and ships the
FTL, release license index and third-party notices inside its standalone macOS
bundle as well as the installed probe's shared license directory.

## Checks and remaining work

[text_rendering.cpp](../../tests/text_rendering.cpp) checks rendered RGB against
independent rectangle geometry in the generated TrueType fixture. An asymmetric
hole checks both bitmap row and bit order. Other cases cover negative bearings,
descenders, unfitted kerning, NUL termination, repeated cached-glyph colors,
transparent holes, clip edges, moved viewports, empty clips, extreme baselines,
caller draw/clip state and 2x renderer scaling. A separate 1024x768 software
canvas checks the text region at the actual preview baseline. RGB comparisons
are exact; these are not tests of destination alpha.

The default renderer is in-memory software. `--native` repeats the 64x64 cases
through a window renderer and reports its name; the additional 1024x768 canvas
still uses software. Readback temporarily restores the full viewport and then
restores the caller's viewport, because SDL limits ReadPixels to that viewport.

Window/present/close lifetime is checked through application startup. The font
probe retains malformed-font and byte-input checks independently of the renderer.

Original FreeType hinting/rasterization, original OpenGL frames, locale shaping,
font-set reload, theme and login composition remain unverified or unimplemented.
M3d1 does not complete M3d or M3.
