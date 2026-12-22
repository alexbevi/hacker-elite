# Prepared expanded map

Historical API. L1d5 records current C++ ownership,
retirement and checks.

M11b1b2 composes the existing viewport and label solver with location markers,
hover panels, shared controls and selected intent policy. It can be exercised
without retail assets. Desktop expansion/return and request consumers remain
subsequent work.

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
| SaveCurrentConnection / LoadConnection | 0x08082500 / 0x08082390 | Save snapshot; connected Load rejects with a caption. Actual snapshot operations are deferred here. |
| LocationClick / CancelClick / CloseClick | 0x08087060 / 0x08086be0 / 0x08086ba0 | Connected edit rejects; gateway Cancel resets a planned route, otherwise closes; close preserves route. |
| ConnectDraw / ConnectMouseMove / ConnectClick | 0x08086d00 / 0x08086de0 / 0x08086ed0 | Caption/tooltip follows connected state; action delegates to connection ownership. |
| EclRegisterCaptionChange / textbutton_draw | 0x08178780 / 0x080554b0 | Default status duration is strlen*50ms; clipped text-button rendering. |

At 1024x768, the map is (23,50,978,519). Controls use the coordinates already
listed in the [Uplink architecture](../../UPLINK-ARCHITECTURE.md). The localhost
hover target stays fixed during zoom/pan, as in the native separate registration.
Other controls follow the camera projection. Marker bases instead use
trunc((base-origin-trunc(extent*scroll))*zoom+origin); label offsets stay unscaled.
This deliberately preserves the distinct marker and control transforms.

Disassembly of ZoomButtonClick at 0x08082ec1..0x08082edf divides integer inputs,
multiplies by three, adds one, then stores the float argument. There is no stored
float ratio. Relative x=32 in width 50 produces 2.92f. Step buttons add a stored
float delta with one final float store. The existing camera clamps 1..4 and
prepares a replacement texture before publishing the change.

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
stipple table at `0x0819a140`. The expanded map draws the outline inside its existing
viewport, before hover text. C++ reads the saved code and record data
without changing either. Standalone LAN-node codes stay scoped to their
LAN node and do not supply host-level outlines.

Native close/add-link sounds and successful snapshot captions belong at the
future consumers. This component emits requests without claiming those effects
succeeded. Connected Load/edit uses the recovered disconnect-first status now.
Remote-host Cancel behavior beyond the supported gateway model is not implemented.

## Standalone ownership and pack mapping

[ExpandedMap](../../src/ui/expanded_map.h) owns renderer-bound textures, text,
layout, camera, controls and one transient selected behavior instance. Shared
renderer, fonts, content, manager, dialogs and GameSession outlive it. Resource
bytes are consumed at preparation; images survive removal of that resource owner.
Construction prepares a drawable candidate. start binds the current publication
revision; callbacks cannot act before publication or after retirement/cancellation.
Callbacks retain weak owners and teardown removes only this owner's controls.

Base target `org.hackerelite.base:desktop.expanded-map`, feature
`desktop-expanded-map-v1`, supplies exactly present/advance/activate through
ContentSet::activate. The [pack guide](../script-boundary.md#accepted-ownership)
records the public signatures and staged hosts. Lua chooses visibility/color,
phase cadence and requests. C++ validates ownership, input freshness, zoom and
connection constraints. Provider errors discard effects, cancel once, retain the
prepared presentation and use existing failure feedback without default fallback.

Pending requests capture route/connected state. Load also captures savedRoute;
Edit captures the clicked host inputs. Delivery rechecks these and the session
publication revision. No request mutates session state or storage. A same-agent
reload retires the old map even if its agent and gateway still match.

Presentation is an input query cached until structural input changes. Source
route-first order supplies labels; selected saved-link controls use model order.
A copied solver preserves known placement when only temporary labels change.
Hidden/unsaved route hops use one temporary control representation, following the
source safety correction rather than native rebuild-dependent duplicate controls.
Independent UI randomness remains separate from session RNG.

English base ASCII names/owners retain the source's 63-byte payload limit. Other
text stays UTF-8, uses measured shaping/fallback and never truncates bytes.
WorldMapLayout now accepts measured height; the width-only API still means 13px.
Upper candidates use -height-1 and 1-height, preserving native geometry at 13px.
A label that cannot fit is omitted; its marker remains. Localized hover panels
measure both rows, clamp width to the map and clip long content.

Controls and hover templates are catalog-owned with named address/owner arguments.
Stable control IDs and protocol addresses do not depend on translated captions.
Status accepts a plain single-line catalog caption and wraps inside its fixed
field. CaptionReveal uses graphemes*rate as duration and retains its float-rate
conversion. At 50ms/unit, the first character is still empty at 50ms and appears
at 51ms; no timing mechanism was changed for this slice. Reveal continues while
paused; pan, annealing and stipple updates pause. Shared tooltip/modal animation
remains the caller's responsibility.

ButtonManager caches its already-converted logical pointer, clearing it outside
the viewport/on window leave. Slider and edge pan share that value. Drawing
restores caller clip, blend and floating color. The compact integer route walker
is shared with factor one for compact and factor two for expanded mode. Its CPU
raster and viewport scaling are source adaptations, not native GL pixel oracles.

Base 0.36.0/runtime org.hackerelite.lua-5.5.1.v36 record the new host contract.
API 1, Lua 5.5.1, numeric patches and checkpoint/session wire formats stay fixed.
No persisted provider state or gameplay fields are added. Previous identities
reject read-only; translation-only selections remain outside gameplay identity.

## Checks and remaining work

The synthetic contract checks selected backgrounds, geometry, marker priority,
hover, clipping/state restoration, factor-two strict cadence/pause/no-catch-up,
request freshness, modal blocking, retirement, cancellation and owned resources.
Custom packs cover suppression, redirection, presentation replacement, accented
reveal and failed/invalid providers without effects or fallback. Layout checks
independently cover measured height.

Desktop still reports expansion unavailable. M11b1c must prepare a control
registration transition, retain camera/phase across modes, and explicitly retain
or suspend selected VMs without overlapping active rules. Current compact and
expanded owners share IDs and cannot coexist in one manager. Route mutation,
snapshot success, dialling, map audio, task/trace/revelation/access overlays and
exact native random/font/GL results remain unimplemented or unverified. Allocation
failure is not fault-injected; full out-of-memory UI rollback is not claimed.
