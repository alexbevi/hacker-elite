# CPU image preparation

M3b2 adds alpha overwrite and owned RGBA scaling before texture upload. The
application preview and asset probe exercise the same preparation path. This
completes image preparation, not fonts, theme, login layout or M3 as a whole.

## Native and source identity

Read-only Ghidra inspection used project `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, `x86:LE:32:default`, gcc, base `0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function bundles reported saved state, revision `1792877132011:770c9b27:3`.
No annotations, types or program state were changed.

| Anchor | Contract |
| --- | --- |
| `Image::SetAlpha(float)` `0x08174dd0` | Overwrites byte 3 of every RGBA pixel with truncated opacity times 255. RGB is unchanged. x87 control-word changes establish round-toward-zero; the multiplication remains wider than float. |
| `Image::Scale(int,int)` `0x081755c0` | Calls `gluScaleImage(GL_RGBA, oldWidth, oldHeight, GL_UNSIGNED_BYTE, source, newWidth, newHeight, GL_UNSIGNED_BYTE, destination)` and replaces owned storage/dimensions. |
| Bundled `gluScaleImage` ELF offset `0x15390` | Normalizes unsigned bytes to 16 bits, filters channels independently, then takes the high byte. Internal filter at `0x70d0` has a two-axis 2:1 integer path, periodic edge samples and area accumulation. |

The library is `lib/libGLU.so.1.3.1` in the Linux retail directory, ELF32 i386,
SHA-256 `701c05352dcd4c695c97865623415567ef92e86d90c2eeed8d12e5cf999ea956`.
This identifies the bundled reference; it does not prove dynamic-library
selection in an original OS process. Windows/macOS native implementations were
not recovered in this slice.

The source checkout was at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
`engines/uplink/image.cpp` still matches the original source inventory. Its
ManagedSurface scale uses bilinear filtering; it is not the oracle for native
area reduction or periodic borders. No ScummVM implementation code was copied.

## Public algorithm provenance

[The GLU reference](https://xorg.freedesktop.org/archive/X11R6.8.1/doc/gluScaleImage.3.html)
specifies box filtering for reduction and linear interpolation for enlargement.
The bounded RGBA adapter in [scale.cpp](../../src/resources/scale.cpp) derives
from `scale_internal` and `halveImage` in `src/libutil/mipmap.c` of
[Mesa GLU 9.0.3](https://archive.mesa3d.org/glu/glu-9.0.3.tar.xz):

- Source archive SHA-256: `bd43fe12f374b1192eb15fe20e45ff456b9bc26ab57f0eee919f96ca0f8a330f`.
- Original `mipmap.c` SHA-256: `7ac5047b2137b9ed785cfbeb1570572f94b1ab9aa29914f2a762a78372bbc90e`.
- SGI Free Software License B 2.0, copyright 1991–2000 Silicon Graphics, Inc.
  The source header is preserved and [the notice](../../LICENSES/SGI-B-2.0.txt)
  ships with both the executable bundle and probe.

Only the RGBA8 filter is adapted. Source bytes are multiplied by 257 on demand,
avoiding separate 16-bit normalization buffers. The 2:1 path adds four normalized
samples and 2, divides by 4, then takes the high byte. General filtering wraps
samples across image borders and treats alpha as another channel; it does not
weight RGB by alpha, multiply alpha again or unpremultiply associated samples.
There is no OpenGL context, GLU runtime or new build-time download dependency.

Disassembly of the bundled filter exposed numeric boundaries that plain float
expressions on modern compilers lose: the vertical ratio survives in a wider
register before a double store, and normalized-sample products remain wide
before each float accumulator store. Filter weights and area also remain wide.
The adapter makes those intermediates explicit. FP contraction is disabled for this file to avoid compiler-selected
fusion changing the selected rounding boundaries.

## Ownership, guards and deliberate differences

`Image::scaled()` validates its source and returns owned pixels. The source
survives allocation or validation failure. Assignment replaces it only after
success. Identity scaling also returns independent storage. `setAlpha()` first
validates the payload and a finite opacity in [0,1], then overwrites alpha using
the wide product/truncation. Existing alpha has no effect on the result.

Input/output dimensions must be positive and at most 32767 per axis, and each
RGBA buffer is limited to 64 MiB. These are explicit engine guards, not claims
about native invalid-input behavior. Native stores a separate alpha member
using opacity times 256; the standalone Image value does not expose that field
or import the native ABI. Native Scale's unchecked replacement after GLU failure
is replaced by exceptions and owned-result assignment.

The accumulator conversion clamps to the 16-bit range before conversion.
This bounds roundoff at extreme filter footprints rather than reproducing
out-of-range native conversions. The memory limit applies per buffer, not to
the combined lifetime of source, destination, decoded TIFF and copied texture.
Scaling is synchronous CPU work, not a per-frame resizer.

Prepare an image before constructing `ImageTexture`; texture copies remain
unchanged by later CPU mutations. The shared developer flags apply scale then
alpha regardless of their command-line order. Preview `--blend` selects the
existing source-alpha RGB path; opaque draws intentionally ignore alpha.
Future layout code supplies sizes/opacity from recovered screen policy. This
slice adds no gameplay policy, text, script API, pack provider or saved state.

## Checks and limits

[image-transforms](../../tests/image_transforms.cpp) checks native-recorded
pixels, periodic borders, area reduction, independent channels, an x87 ratio
boundary, alpha overwrite/truncation, owned results and failure preservation.
The probe tests check preparation options/CRC, fixed operation order and invalid
arguments. SDL readback checks a prepared image after CPU storage is released;
preview lifecycle tests run preparation/upload/close with generated datasets.

[check_image_transforms.py](../../tools/check_image_transforms.py) is an optional
oracle for these hash-identified Linux files. It loads bounded ELF segments into
Unicorn x86 emulation and calls only the two image operations. Its imports supply
malloc/free/memcpy, x87 floor/ceil and standard 2D pixel-store state: alignment 4,
row lengths/skips/byte order zero. RGBA8 rows are naturally four-byte aligned.
The original Image offsets in this tool are a fixture for that binary, not an
engine ABI. Unhandled imports, time/instruction bounds or nonzero GLU status fail
the check. File hashes are verified before and after; public tests contain no
retail executable or image bytes. Python/Unicorn/pyelftools are optional validation
dependencies only.

Executed configurations, native comparison counts and remaining platform limits
are recorded in [historical slice log](../STATUS.md#historical-checks). These checks do not establish
original OpenGL output, live process behavior, every scaling ratio, large-image
roundoff, other native versions, font/layout or gameplay parity.
