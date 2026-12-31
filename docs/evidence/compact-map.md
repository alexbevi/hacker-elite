# Prepared compact map

This record covers ordinary and DEFCON map geometry, route drawing and control timing.
See [map handoff](map-handoff.md) for switching views during play.

## Native identity and scope

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.
The native program was not run.

| Native anchor | Linux address | Adopted contract |
| --- | --- | --- |
| CreateWorldMapInterface_Small | 0x08085060 | Selected small image, bounds, three controls and callbacks. |
| DrawWorldMapSmall | 0x08085ae0 | Image first, white localhost or connected strip/hops, border last. See [Map Show Trace](map-handoff.md#map-show-trace) for the supported trace overlay. |
| GetScaledX / GetScaledY | 0x08082700 / 0x08082860 | Virtual 594x315 coordinates, truncating x87 conversion. |
| Update / CycleStipplePattern | 0x08084b30 / 0x08081a00 | Small mode strictly >100ms, one phase, no catch-up. |
| Static initialization / STIPPLE | 0x08081a70 / 0x0819a140 | Initial 0x1111; eight uint32 patterns 1111/1111/2222/2222/4444/4444/8888/8888. |
| FullScreenClick | 0x08087170 | Native local-screen clear and expansion; selected intent only here. |
| ConnectDraw / MouseDown / MouseMove / Click | 0x08086d00 / 0x08082340 / 0x08086de0 / 0x08086ed0 | Small disconnected strip is invisible/inert; connected caption/tooltip and native routing. |
| button_draw | 0x08054490 | Themed strip; caption x + width/2 - textWidth/2, baseline y + height/2 + 2. Integer halves remain separate. |

Create disassembly uses FILD at 0x080850a9, stored-double 0.29 multiplication at
0x080850ac and truncating FISTP at 0x080850c1. Height divides integer width by 188,
multiplies by 100 and converts at 0x08085111. X uses FILD/FDIV/FILD/FMULP at
0x08082776/7c/82/88, truncating FISTP at 0x08082797; Y corresponds at
0x080828d6/dc/e2/e8 and 0x080828f7. No intermediate small-branch FST occurs.
The default pack uses integer ratios 29/100 and 100/188 for the rectangle.
The bundled Lua projection selects the 594×315 world extent. The renderer
retains long-double projection for host coordinates. The 1024 and 640 pixel
cases do not establish rounding at every resolution.

At 1024px: bitmap (725,3), 296x157; strip (725,161), 296x15; corner (1021,0), 3x3.
Coordinates truncate location/virtual extent * map extent. Disconnected planned
hops are hidden. Connected markers are white 3x3; markers may extend beyond the
image. Border RGB is 81/138/215 normally, 102/102/204 on hover/press, ending at
x+width-1/y+height-1. Pointer bounds retain the existing inclusive event edge.

## Standalone ownership and pack mapping

The [pack view](../content/runtime.md#compact-map) selects the saved
variant's TIFF, registers hit areas and chooses border colors, marker size,
timing and actions. The [route rule](../content/runtime.md#map-route-styling)
decides which hops and trace colors to show. [CompactMap](../../src/app/compact_map.cpp) checks
the image, text, geometry and control ownership during composition. A failed
view drops its registrations without selecting a fallback. The bundled surface
recipe draws the bitmap opaquely, then the route, markers and border.
Its integer line
walker carries stipple phase across segments, excludes final endpoints and
covers two minor-axis pixels. The shared canvas draws the connection strip
and clips its caption to the button. Reference English uses separate integer
halves for the button and text widths. Drawing restores caller clip and blend
state.

Candidate drawing uses a copied projection even if the stable owner has an older
live session. After destination preflight/publication, scalar-only start() binds
GameSession's transient publication revision. Live frames resolve route values
through that owner; no vector-element pointer survives an operation. Agent/gateway/
revision checks hide retired views. Requests capture route/connection state and
recheck it at consumption. A canceled publish preserves validity; successful
same-agent publication retires old requests even if route and connection match.

The default phase advances one step after strictly more than 100 ms of
elapsed time on a running update. Pause retains the boundary. The
[map handoff](map-handoff.md) transfers both phase and boundary. A failed
action clears pending work, reports the error and stops phase updates.
Changing the RNG state does not retire the map or
[notification requests](hud-notifications.md#lifetime-correction).

## Checks and limits

[Lua cases](../../tests/lua/ui/widgets/compact_map_test.lua) check variant
selection, bounds and actions. [Scenarios](../../tests/lua/scenarios/compact_map.lua)
exercise timing, pause, disconnected input, stale routes and a replacement.
The [SDL harness](../../tests/compact_map.cpp) checks projection, border and
marker pixels, clock wrap, modal ownership, rejected offline disconnects,
cancellation, publication lifetime and unchanged storage. It compares the
strip's normal, highlighted and pressed pixels with the reference centering
formula and checks localized paint and clipping. The
[handoff replay](../../tests/lua/scenarios/expanded_map.lua) checks replacement
layer order and rollback after a repeated route layer.
The observed Revelation branch and upgrade overlays beyond Map Show Trace
remain outside this adapter. Synthetic data does not establish retail GL,
input or font parity.

## Additional native disassembly

Update sets x87 truncation at 0x08084b84, converts elapsed at 0x08084b8d,
compares with 100 at 0x08084b96 and branches strictly greater at 0x08084b99.
Standalone projection, line walking and uint32 wrapping time do not establish
native OpenGL or fractional-time pixel parity.
