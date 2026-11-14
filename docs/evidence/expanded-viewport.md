# Prepared expanded-map viewport

M11b1a supplies the large bitmap/camera component before location controls and
Desktop mode handoff. It changes no selected behavior or saved gameplay state.

## Identity and source

Read-only Ghidra project /Users/alex/Uplink.gpr, program /Linux/uplink.bin.x86,
x86:LE:32:default, gcc, base 0x08048000; 6,710 analyzed functions, analysis idle.
Imported program options and freshly hashed on-disk executable agree on SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances and doctor were checked; doctor retains the known basename/qualified
program mismatch. Exact MCP project/program metadata and PID 9614 project handles
identify this program. No Ghidra annotations or native execution were performed.

Source is the clean read-only ScummVM checkout at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[dated record](../source-revisions/2026-11-04-expanded-viewport.json) compares
world_map.cpp/.h with the initial working-tree inventory. Both are unchanged.
All 153 preceding captured source/reference hashes and Git HEAD/status are checked
around the slice. No source checkout state is changed.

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
A fused residual detects that rounded-up integer on either long-double width.
Synthetic projection oracles use exact rational arithmetic plus the float store;
at zoom 3.3 and initial centred scroll, x=237/267 projects to 185/348 including
origin, where a collapsed expression gives 186/349.

## Standalone mapping and limits

[WorldMapViewport](../../src/ui/world_map_viewport.h) is a copied camera value;
the future owner retains it across modes and skips pan while hidden/paused.
It owns no session, RNG, controls, provider or text. WorldMapViewportView loads
only the selected ordinary/DEFCON TIFF through Resources, forces alpha opaque and
owns pixels after resource teardown. Existing Image.scaled and ImageTexture supply
the CPU bilinear cache and SDL upload. A new cache is prepared before camera
publication; panning changes only the integer crop. Drawing checks preparation,
intersects caller/map clips and restores clip, blend and floating draw colour.
Maximum zoom must fit the existing 64MiB image budget and SDL texture admission.

CPU scaling/cropping follows the ScummVM adapter. It is not a native GL_LINEAR/
GL_REPEAT pixel oracle; other floating-point edges and renderer raster details
remain unverified. Labels, markers, routes, hover, shared controls, Desktop mode
handoff and sounds remain subsequent slices. No retail data is used by the checks.
No new Lua host/export, string ID or persistence field exists; current base
0.35.0/runtime v35 and gameplay identity are unchanged. The
[pack guide](../CONTENT_PACKS.md#m11b1a-expanded-viewport-boundary) records future
selected-action ownership; there is no second active map rule.

## Verification boundary

The authored world-map-viewport-contract checks projection rounding, zoom/clamp,
finite inputs and rejection atomicity, strict pan/timestamp/bounds/wrap behavior,
camera copying, selected-only/missing/corrupt images, opaque quadrant pixels,
resource-owner teardown, staged zoom, cache reuse under pan and clip/state
restoration. It also rejects drawing an unprepared camera while the preceding
camera remains usable. Allocation failure is handled by ownership/order but is
not fault-injected. CTest runs this driver under the existing platform CI jobs;
configuration is not a remote result. Exact local builds/renderers and check
counts are in [historical slice log](../STATUS.md#historical-checks).
