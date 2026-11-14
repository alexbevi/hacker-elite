# TIFF image decoding

M3a adds a CPU image value and the asset probe's `--image` mode. Decoding has no
SDL, game, script or pack-loader dependency.

## Native and source evidence

Read-only Ghidra inspection on 2026-11-02 verified project `/Users/alex/Uplink.gpr`,
program `/Linux/uplink.bin.x86`, language `x86:LE:32:default`, compiler `gcc` and
base `0x08048000`. The imported executable SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Project metadata confirms the full program path despite the manager doctor's
basename/path mismatch. Function bundles report saved state; no program state
or annotations were changed.

| Native anchor | Observed contract |
| --- | --- |
| `Image::LoadTIF` `0x08175900` | Uses `TIFFOpen`, `TIFFRGBAImageBegin`, `TIFFRGBAImageGet`, `TIFFRGBAImageEnd` and `TIFFClose`. Stores dimensions and an owned raster. A failed open creates an error bitmap. |
| `Image::Draw` `0x08175530` | Draws RGBA bytes through `glDrawPixels` with blending disabled. Alpha/blending, clipping and scaling remain later M3 work. |

The native library is external. These calls establish the RGBA-reader boundary;
they do not recover libtiff's version or internal layout. Modern libtiff's
[RGBA reader](https://libtiff.gitlab.io/libtiff/functions/TIFFReadRGBAImage.html)
documents palette/bilevel conversion, associated alpha and raster origins.
Standalone output deliberately normalizes rows to top-left order.

Source `engines/uplink/tiff.{h,cpp}` and `image.{h,cpp}` still match the original
[manifest](../source-manifest.json) hashes. Inspected HEAD was
`d3ccef7b4ad859786083f2fdb557f8ee1bc3660e`; pending work was left alone. Its bounded
decoder provides the migrated strip, sample, predictor and associated-alpha
contracts. No source code or native layout was copied.

## Selected library and format boundary

[TIFF.cmake](../../cmake/TIFF.cmake) pins libtiff 4.7.2 by official release URL
and SHA-256. The [release page](https://libtiff.gitlab.io/libtiff/releases/v4.7.2.html)
and [CMake guidance](https://libtiff.gitlab.io/libtiff/build.html) were checked
before selection. The static C library replaces local LZW/PackBits algorithms;
the native loader already uses the same library boundary. Tools, upstream tests,
documentation, C++ wrappers and optional external codecs are disabled. No system
TIFF, JPEG, zlib or other codec fallback is selected.

[decodeTiff](../../src/resources/tiff.cpp) accepts an immutable byte span and
returns an owned [Image](../../src/resources/image.h). Output is explicit RGBA8,
top-left, with no host-endian pixel-word assumption. RGB/gray/palette images
receive alpha 255. Associated colour samples remain premultiplied; no second
alpha multiplication or unpremultiplication occurs during decoding.

Supported input is classic TIFF 6.0 in either byte order, stored in chunky,
top-left strips with normal fill order and unsigned samples:

- Black-is-zero gray at one or eight bits per sample.
- Eight-bit palette indices with a TIFF colour map. LibTIFF converts the
  16-bit map channels to eight bits using their high byte.
- Eight-bit RGB, or RGBA explicitly marked with one associated-alpha sample.
- Raw, PackBits or TIFF LZW compression. Horizontal prediction is limited to
  eight-bit LZW samples and resets at each row.

Palette images and the one-bit mask extend the source decoder's subset. The
first retail comparison exposed eleven rejected images in those formats,
including loading screens, the ordinary world-map mask and the macOS Ambrosia
image. Both conversions belong to the native libtiff boundary. Synthetic cases
and a second decoder now cover them.

BigTIFF, tiled/separate-plane images, other orientations/sample formats,
unassociated or unspecified alpha and other codecs remain unsupported. The
[TIFF 6.0 specification](https://www.itu.int/itudoc/itu-t/com16/tiff-fx/docs/tiff6.pdf)
defines the file/tag/compression contracts; this is a selected game-resource
subset, not a general TIFF editor.

## Lifetime, errors and limits

Memory callbacks restrict reads/seeks to the supplied span and reject writes
and mapping. Per-handle diagnostics avoid global libtiff error handlers and C++
exceptions across C callbacks. Unknown metadata tags are ignored explicitly;
other warnings/errors fail the decode, including attempted metadata repair.
Stop-on-error mode prevents returning a partially decoded raster. This differs
from the native error-bitmap path and unchecked decode calls.

Dimensions are bounded to 32767 per axis and 64 MiB of RGBA output. Encoded input
is also bounded to 64 MiB. LibTIFF has independent 64 MiB single/cumulative
allocation limits; the temporary raster and returned RGBA vector are separately
bounded. These are per-input/allocation policies, not a total-process budget or
native constants. Strip count/ranges and raw row sizes are checked before
reading pixels. No reusable decoder state or partial image survives an exception.

This is a C++ decoding mechanism. It introduces no default-pack behavior ID,
Lua entry, localized game string or persisted gameplay state. Developer errors
identify the resource. Rendering policy and game text remain outside this API.

## Checks

[Synthetic tests](../../tests/tiff_probe.py) check both byte orders, gray/RGB/RGBA,
palette and bilevel pixels, partial final strips, PackBits literals/repeats,
LZW dictionary/width/reset cases, predictor rows, malformed ranges, limits and
unsupported formats. Dataset mode also proves loose-image priority. Expected
pixels are generated independently of libtiff and compared by dimensions/CRC.

[check_images.py](../../tools/check_images.py) is an optional read-only corpus
check using tifffile/imagecodecs, with reference palette/bilevel conversion and
before/after archive hashes. It needs external retail files and separate Python
packages; neither is required by normal CTest or the application. Actual counts,
tool versions and platform limits are recorded in [historical slice log](../STATUS.md#historical-checks).
Pixel CRC comparisons do not establish native OpenGL, alpha blending, UI or
gameplay parity.
