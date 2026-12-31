# Prepared expanded map

See the [view contract](../content/runtime.md#expanded-map) for pack operations
and [map handoff](map-handoff.md) for Desktop publication.

## Identity and source

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.
The native program was not run.

## Recovered contract

Unless otherwise qualified, these anchors are WorldMapInterface methods in the
identified Linux retail binary.

| Anchor | Address | Adopted contract |
| --- | --- | --- |
| CreateWorldMapInterface_Large | 0x08083520 | Selected ordinary/DEFCON image, localhost before fixed controls, native geometry, close artwork and known-link controls. |
| ProgramLayoutEngine / ProgramLayoutEnginePartial | 0x08084220 / 0x08083dc0 | Localhost/route-first labels, saved visible hosts and temporary hidden/unsaved route entries; native bounded name/owner payloads. |
| DrawAllObjects / WorldMapInterfaceObject::Draw | 0x08086270 / 0x08088110 | Labels before markers, integer scroll pixels, scaled marker bases and unscaled label offsets. Referenced green overrides orange flag, then white. |
| CheckIP / LinksScreenInterface::ShowLinkClick | 0x08088270 / 0x080a05e0 | Message/mission links mark references; display and color flags correspond to the supported 0/1/2 display modes. |
| DrawWorldMapLarge / Update | 0x08086400 / 0x08084b30 | Clipped route strip, width two, stipple factor two, one phase after strictly >200ms. Pause gates map animation and pan. |
| DrawLocation | 0x08085390 | Fully contained grown hover target; IP/owner panel, native gradient and blue border. |
| ZoomButtonDraw / ZoomButtonClick | 0x08084e90 / 0x08082e80 | Native ramp/indicator, release proposes 1+3*relativeX/width. |
| ZoomInClick / ZoomOutClick | 0x08082e00 / 0x08082d80 | Float 0.1 delta passed to zoom change. |
| SaveCurrentConnection / LoadConnection | 0x08082500 / 0x08082390 | Save snapshots the route. Connected Load rejects with a caption. See [route snapshots](route-snapshot.md). |
| LocationClick / CancelClick / CloseClick | 0x08087060 / 0x08086be0 / 0x08086ba0 | Connected edit rejects; gateway Cancel resets a planned route, otherwise closes; close preserves route. |
| ConnectDraw / ConnectMouseMove / ConnectClick | 0x08086d00 / 0x08086de0 / 0x08086ed0 | Caption/tooltip follows connected state; action delegates to connection ownership. |
| EclRegisterCaptionChange / textbutton_draw | 0x08178780 / 0x080554b0 | Default status duration is strlen*50ms; clipped text-button rendering. |

At 1024x768, the map is (23,50,978,519). Controls use the coordinates already
listed in the [Uplink architecture](../../UPLINK-ARCHITECTURE.md). The localhost
hover target stays fixed during zoom/pan, as in the native separate registration.
Other controls follow the camera projection. Marker bases instead use
trunc((base-origin-trunc(extent*scroll))*zoom+origin); label offsets stay unscaled.
This preserves the distinct marker and control transforms. The [marker
geometry view](../content/runtime.md#map-locations) supplies hit bounds,
fill rectangles and the hover margin. The shared canvas draws the fills.

Disassembly of ZoomButtonClick at 0x08082ec1..0x08082edf divides integer inputs,
multiplies by three, adds one, then stores the float argument. There is no stored
float ratio. Relative x=32 in width 50 produces 2.92f. Step buttons add a stored
float delta with one final float store. The [bundled camera](../content/runtime.md#expanded-map)
uses the 594×315 world extent and 1–4 zoom range. The viewport prepares a
replacement texture before publishing the change.

Native hover width is max(IP width, owner width)+10, height 26, text baselines
+10/+20. Position begins at max(0,button.x-15), max(0,button.y+20), clamped against
the right/bottom map edges with two-pixel margin. Colors are opposing corners
8/20/0 and 8/20/124, with border 81/138/215.

### Remembered-account outlines

Read-only Ghidra recovery used the same Linux x86 program at revision
`1792877132011:0c9fe5fc:47`. `UpdateAccessLevel` (`0x08081c30`) copies
`Agent::HasAccount` (`0x08101b70`) to registered saved and temporary
route markers on creation, layout, and after 5,000 ms in active map updates
(`0x08084b30`).
The lookup checks remembered codes for the exact address and reads the
computer behind that location (`VLocation::GetComputer`, `0x0816fd00`).
`ParseAccessCode`
(`0x08100f20`) supplies the same value for Name and Password with two
quotes. With four quotes it supplies separate values. The bank query
(`0x0811d7c0`) replaces semicolons with periods in both query fields and
returns the first matching record. The lowest matching signed Security
value wins, ignoring missing or invalid values and the `-1` sentinel.

`DrawLocation` (`0x08085390`) draws a thin white outline on the left,
top and right for positive levels. Level 1 is solid. Higher levels draw
an outline one pixel farther from the marker with factor 1 and the animated
stipple table at `0x0819a140`. The [outline view](../content/runtime.md#map-locations)
defines the bundled path and animation choice. The renderer draws it before
hover text when the path fits the viewport. C++ reads the saved code and
record data without changing either. Standalone LAN-node codes stay scoped to their
LAN node and do not supply host-level outlines.

Remote-host Cancel behavior beyond the supported gateway model is not implemented.

## Standalone ownership and pack mapping

The [pack view](../../packs/hacker-elite/src/ui/widgets/expanded_map.lua)
chooses the surface, toolbar, connection labels, feedback, sounds and actions.
The [surface drawing view](../content/runtime.md#expanded-map) supplies the
camera image clip and border. The shared canvas draws the surface and toolbar
within the caller's clip. The [slider view](../content/runtime.md#expanded-map)
supplies the ramp and indicator geometry. [ExpandedMap](../../src/app/expanded_map.h) owns the specialized
map surface, camera and control callbacks. Callbacks hold weak
references and require the visible map and the same session revision.
Pending Desktop requests capture the current route and connection.
A same-agent reload retires the old map.

The adapter validates [route edits](route-edits.md) and [snapshots](route-snapshot.md)
before publication. Invalid commands retain the prepared presentation,
clear pending effects and report an error without a default fallback.

The [location module](../content/runtime.md#map-locations) selects markers,
actions, colors, account outlines, hover fields and polling cadence.
The bundled localhost marker handles hover. Remote markers submit the
location action through the checked form command path. It combines
separate mail and mission references for the native green priority. The
adapter tracks each source and reuses its presentation until location
inputs or remembered levels change.
The [bundled order views](../content/runtime.md#map-locations) select
route-first labels and register newly visible permanent saved markers in
link order before temporary markers. A copied solver preserves existing
placement when only temporary labels change. Hidden or unsaved hops have
a single temporary control each. The [location module](../content/runtime.md#map-locations)
preserves the bundled marker IDs across batches. The adapter retains a
control when its location and ID match. UI randomness stays separate from
session RNG.

English base ASCII names/owners retain the source's 63-byte payload limit. Other
text stays UTF-8, uses measured shaping/fallback and never truncates bytes.
The [label candidate view](../content/runtime.md#map-locations) uses measured
height. Its upper candidates use `-height-1` and `1-height`, preserving native
geometry at 13px. The [clearance view](../content/runtime.md#map-locations)
preserves the 7×7 marker and 21×21 halo used by the standalone solver.
A label that cannot fit is omitted; its marker remains. Labels and hover rows
use the same single-line measurement and canvas text drawing. The camera
scales each label's marker base and preserves its logical offset and glyph
size. Localized hover panels measure both rows, clamp width to the map and
clip long content. The [hover placement](../content/runtime.md#map-locations) places the panel using the measured
size and the marker's logical bounds. The [hover paint view](../content/runtime.md#map-locations)
composes the gradient, border and measured rows. The shared canvas draws them
at the selected origin inside the viewport clip.

Controls and hover templates are catalog-owned with named address/owner arguments.
Stable control IDs and protocol addresses do not depend on translated captions.
The shared canvas owns the status caption and its reveal clock. It wraps a
plain single-line catalog caption within the field using the original
English or shaped text insets. The clock multiplies the grapheme count by
the configured rate and retains the float-rate conversion. At 50 ms per
grapheme, the first appears at 51 ms. Reveal continues while paused.
The caller owns tooltip and modal animation.

ButtonManager caches its already-converted logical pointer, clearing it outside
the viewport/on window leave. The [slider rule](../content/runtime.md#expanded-map)
and [edge pan rule](../content/runtime.md#expanded-map) share that value.
Pan truncates offsets from the viewport midpoint toward zero. The pack
preserves the stored-double edge thresholds and the single step after
strictly more than 20 ms. C++ clamps the requested movement.
The [draw layer view](../content/runtime.md#expanded-map)
selects the bundled composition order. Drawing restores caller clip, blend
and floating color. The compact integer route walker
is shared with factor one for compact and factor two for expanded mode. Its CPU
raster and viewport scaling are source adaptations, not native GL pixel oracles.

## Checks and remaining work

The [Lua checks](../../tests/lua/ui/widgets/expanded_map_test.lua) cover
layout, marker priorities, outlines and action policy. The [synthetic renderer](../../tests/expanded_map.cpp)
checks backgrounds, markers, hover, clipping, cadence, pause, modal blocking,
retirement and resource lifetime. [Desktop scenarios](../../tests/lua/scenarios/expanded_map.lua)
exercise save, edit, reset and reload, including replacement hover panels,
marker paint and hit geometry at the viewport edge, and rollback. A full
256-link bank checks later composition batches.

The [account level view](../content/runtime.md#map-locations) selects among
matched numeric levels. The [shared map view](map-handoff.md#map-show-trace)
selects trace colors independently of location dots.
Exact native random, font and GL results remain unverified. Allocation
failure is not fault-injected.
