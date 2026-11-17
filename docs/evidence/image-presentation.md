# Image presentation

M3b1 adds an SDL texture owner and a resource preview in the real application.
M3b2 adds CPU alpha/scaling preparation, described in
[image-transforms.md](image-transforms.md). Fonts and theme/login presentation
remain later M3 slices.

## Native and source boundary

Read-only Ghidra checks used `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
`x86:LE:32:default`, `gcc`, base `0x08048000`, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
This is the same verified program as [M3a](tiff-images.md). Function bundles
reported saved state; no annotations or program state were changed.

| Native anchor | Observed contract |
| --- | --- |
| `Image::Draw` `0x08175530` | Disables blending and draws stored RGBA bytes. Source alpha does not attenuate RGB. |
| `Image::DrawBlend` `0x08175480` | Uses `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)` before `glDrawPixels`, including for associated TIFF samples. |
| `Image::SetAlpha` `0x08174dd0` | Overwrites pixel alpha. Disassembly explicitly sets x87 round-toward-zero before conversion of alpha times 255; it does not scale existing pixel alpha. Implemented in M3b2. |
| `Image::Scale` `0x081755c0` | Delegates RGBA unsigned-byte resizing to `gluScaleImage` and replaces the owned buffer/dimensions. M3b2 adapts the public SGI RGBA filter without a GLU runtime dependency. |

## SDL owner and application path

[ImageTexture](../../src/ui/image_texture.h) copies CPU RGBA data once into an
owned static `SDL_PIXELFORMAT_RGBA32` texture. The renderer is borrowed and must
outlive the texture; operations stay on SDL's main thread. The application
destroys textures before its renderer/window and calls `SDL_Quit` last. Every
SDL operation is checked; unsupported blending or upload failure reports an
error rather than accepting the backend's nearest fallback.

Opaque draws use `SDL_BLENDMODE_NONE`. Blended draws use `SDL_BLENDMODE_BLEND`,
whose RGB factors match native source-alpha blending. Associated samples are
not unpremultiplied or assigned SDL's premultiplied blend mode. SDL's destination
alpha equation differs from `glBlendFunc`; window compositing does not consume
that alpha as game data. This API/checkpoint specifies RGB presentation, not
equivalence of offscreen destination-alpha state.

Draws use unscaled integer logical positions and preserve the caller's active
SDL clip rectangle. Negative positions are partially clipped, as in the source
surface implementation. Native invalid raster-position behavior and complete
OpenGL state emulation are outside this adapter's contract. Nearest sampling
avoids filtering the unscaled logical image.

The application uses this texture owner in its live frontend. Asset inspection
uses the separate image probe; its CLI syntax is in
[asset_probe.cpp](../../tools/asset_probe.cpp).

SDL's main bootstrap supplies UTF-8 command-line arguments on Windows, verified
in the pinned `SDL_main_impl.h` and `WIN_CheckDefaultArgcArgv` implementation.
The application converts the directory from UTF-8 into a native filesystem path.
The separate console probe retains its native wide entry point.

The UI build target depends on resources and SDL. Resources and the console
probe do not depend on UI/SDL. The application now links miniz/libtiff, so a
standalone macOS bundle also includes their notices. This is C++ rendering and
lifetime machinery, with no Lua behavior, pack provider, game string or saved
state. Resource identity remains separate from localization.

## Checks and limits

[image-rendering](../../tests/image_rendering.cpp) reads rendered pixels through
SDL and checks orientation, opaque/transparent/blended RGB, mixed draw modes,
active clips, negative positions, invalid payloads and release of the CPU buffer
before drawing. Blended RGB permits one byte of rounding difference. Default
CTest uses an in-memory software renderer; `--native` repeats the same checks
through a window and the selected platform renderer.

Window presentation and queued-close lifetime are checked through the live
application and asset-free smoke window. Backend and installation results from
older preview checks remain in Git; they do not establish current native parity.
