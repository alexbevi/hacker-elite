# Prepared expanded-map viewport

This record covers the M11b1a bitmap and camera component. See the
[expanded map](expanded-map.md) for location controls and mode handoff.

## Identity and source

Read-only Ghidra project /Users/alex/Uplink.gpr, program /Linux/uplink.bin.x86,
x86:LE:32:default, gcc, base 0x08048000; 6,710 analyzed functions, analysis idle.
Imported program options and freshly hashed on-disk executable agree on SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances and doctor were checked; doctor retains the known basename/qualified
program mismatch. Exact MCP project/program metadata and PID 9614 project handles
identify this program. No Ghidra annotations or native execution were performed.

## Recovered contract

All anchors below belong to WorldMapInterface in the Linux retail program.

| Anchor | Address | Adopted result |
| --- | --- | --- |
| GetLargeMapX1 / Y1 / Width / Height / Rect | 0x08081a30 / 0x08081a40 / 0x080826c0 / 0x08082800 / 0x08082960 | Origin 23,50; width screenWidth-46; height trunc(width/595*316). At 1024: 978x519. |
| SetZoom | 0x080829b0 | Float zoom clamps 1..4; add half the reciprocal-visible-fraction change to both scrolls, then clamp to 0..1-1/zoom. |
| ScrollX / ScrollY | 0x08083220 / 0x08082f20 | Add the float delta and apply those scroll bounds. |
| GetScaledX / GetScaledY, large branch | 0x08082700 / 0x08082860 | Virtual coordinates 0..593/0..314, divided by 594/315; float intermediate before wider scroll subtraction, then truncation. Origin is added separately. |
| Update, pan branch | 0x08084b30 | Strict >20ms gate, inclusive right/bottom pointer bounds, one displacement step and no elapsed multiplier/catch-up. |
| DrawWorldMapLarge | 0x08086400 | GL_RGB ignores source alpha; scroll/zoom texture coordinates, then blue border 81/138/215 before clipped foreground. |

Disassembly distinguishes truncation from Ghidra's ROUND spelling. Height uses
FILD/FDIV/FMUL with truncating FISTP and no float store first. GetScaledX stores
its product to float at 0x080827c4, reloads at 0x080827ec and subtracts the wider
scroll product before truncating. Zoom/scroll store float offsets; their upper
bound comparison reloads that stored value. The implementation preserves those
stages rather than collapsing the projection into one expression.

Update compares elapsed with 0x14 at 0x08084c02 and returns on JLE. Pointer centre
displacements truncate after subtracting half the map extent, including the odd
519-pixel height. Edge products use stored double 0.42/0.4 at 0x0819a0c8/0x0819a0d0
and truncate with FISTP. Excess positive/negative displacement is divided by float
3500, then stored as the float ScrollX/Y argument. The timestamp refreshes only
inside bounds after an eligible update, even at the centre or clamped zoom one.
Outside pointers leave it unchanged. The component follows the source uint32 SDL
clock subtraction; native long-uptime clock wrap is not established.

The stored 0.42 is slightly below its decimal value: at width 1000, the native
wider product truncates to 419. Rounding the product to double first gives 420.
The bundled Lua rule preserves this boundary with integer arithmetic.
Synthetic projection oracles use exact rational arithmetic plus the float store;
at zoom 3.3 and initial centred scroll, x=237/267 projects to 185/348 including
origin, where a collapsed expression gives 186/349.

## Standalone mapping and limits

[WorldMapViewport](../../src/ui/world_map_viewport.h) is a copied camera value;
[ExpandedMap](../../src/app/expanded_map.cpp) retains it across modes and
skips pan while hidden or paused. The [view](../content/runtime.md#expanded-map)
chooses the bounds and ordinary or DEFCON image. [ScaledImage](../../src/ui/scaled_image.h)
owns decoded pixels and uses Image.scaled and ImageTexture for the CPU
bilinear cache and SDL upload. A new cache is prepared before camera
publication. Panning changes only the integer crop. The pack supplies the
surface clip and border to the [shared canvas](../../src/app/view_canvas.cpp),
which intersects the clip and restores caller render state.
Maximum zoom must fit the existing 64MiB image budget and SDL texture admission.

CPU scaling/cropping is a standalone adaptation. It is not a native GL_LINEAR/
GL_REPEAT pixel oracle; other floating-point edges and renderer raster details
remain unverified. See [map handoff](map-handoff.md) for the Desktop checks.

## Verification boundary

The authored world-map-viewport-contract checks projection rounding, zoom/clamp,
finite inputs and rejection atomicity, strict pan/timestamp/bounds/wrap behavior,
camera copying, selected-only/missing/corrupt images, opaque quadrant pixels,
resource-owner teardown, staged zoom, cache reuse under pan and clip/state
restoration. It also rejects drawing an unprepared camera while the preceding
camera remains usable. A rejected oversize rescale leaves the previous
texture available. SDL allocation failure is not fault-injected. The driver
is also registered in the platform CI jobs.
