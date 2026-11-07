# Gateway layout overlay

Historical API. [L1d7](cpp-gateway-layout.md) records current C++ ownership,
retirement and checks.

M12a2 connects View Gateway to a separate read-only overlay. The
[source comparison](../source-revisions/2026-11-06-gateway-layout.json) records
consulted geometry, image, control and Desktop ownership inputs.

## Native reference

Read-only recovery on 2026-11-06 used `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, 6710 functions.
Metadata, function reads and scaling disassembly used saved revision
1792877132011:770c9b27:3, unsaved false. Disk SHA-256 is
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances and PID 9614's open Uplink.rep files identify the project.
Doctor reports its existing basename/qualified-path mismatch; exact-path MCP
queries work. No annotations or native execution were performed.

| Qualified anchor | Recovered contract |
| --- | --- |
| GatewayInterface::Create 0x080695a0 | Returns immediately if visible. Otherwise runs local screen none, removes the world map, reads the selected definition and creates background, close, title, diagram and component controls. |
| GatewayInterface::Remove 0x08069240 | If visible, plays close.wav, removes its controls and creates a compact map. It does not retire an independent local or remote page. |
| GatewayInterface::CloseClick 0x08069570 | Calls Remove. |
| GatewayInterface::DrawMainTitle 0x0806a0c0 | White font 7 at x, y+5+h/2, without a title-control scissor. |
| GatewayInterface::DrawGatewayBackground 0x0806a140 | Themed background and white outline. |
| GatewayInterface::DrawGatewayPicture 0x0806a120 | Uses imagebutton_draw. |
| GatewayInterface::DrawPopulatedItem 0x0806a190 | Draws its image and a white hover/press outline. |
| GatewayInterface::DrawUnPopulatedItem 0x08069180 | Draws nothing. Empty controls retain hover/down feedback and tooltips. |
| imagebutton_draw 0x08055b00 | Clips to button bounds and draws the selected image at intrinsic size. It does not resample to the control rectangle. |
| GetScaledX 0x080520b0 / GetScaledY 0x080520e0 | Multiply integer input by stored float screen scale, then convert toward zero using the x87 control word. |
| HUDInterface::MoveSelecter 0x0806b990 | Changes toolbar selection without removing the gateway overlay. |
| Gateway::GiveStartingHardware 0x08114c00 | Initial CPU label is CPU ( 60 Ghz ), with modem 1 and memory 24. |

At 1024x768 the background is 20,50,960,560; close is 965,52,13,13 and
title input is 25,55,100,30 with English baseline 75. The diagram uses definition
width/height and centers each axis using separate integer halves, for example
20 - width/2 + 960/2. Definition order selects gatewayN.tif, independent of name.
CPU/security controls are 32x32, memory 10x25, modem 50x20 and power 40x30.
Definition-relative positions remain unscaled. Each CPU/security slot below the
installed count is occupied. Memory occupies memory/8 slots with integer division.
Modem and power are always occupied. Slot releases have no action.

CPU/security tooltips use installed labels; memory says Memory (8 Gqs), modem
formats min(installed modem, definition bandwidth), and empty slots name their
component. The migrated model stores numeric CPU speeds, so its CPU template
preserves the source adapter CPU ( %u Ghz ). Security labels remain verbatim.
Native item catalog reconstruction is separate.

## Standalone mapping

[GatewayLayout](../../src/ui/gateway_layout.h) activates selected
`org.hackerelite.base:desktop.gateway-layout`. Lua chooses occupancy, tooltip IDs
and arguments, the modem cap and close intent. C++ provides checked snapshot
reads, definition geometry, textures, formatting and scoped controls. Nine
catalog IDs and the exact public API are recorded in the
[pack guide](../CONTENT_PACKS.md#implemented-m12a2-gateway-layout) and
[provenance](../../packs/org.hackerelite.base/provenance/gateway-layout.json).

Default selected navigation checks layout_open before opening, so repeated View
Gateway neither retires a newer local pane nor plays another cue. Entry prepares
all targets/images and a reversible registration replacement before retiring the
local pane and active map controls. Both map owners survive but hidden compact
updates, requests and rendering suspend. Close restores compact controls and
resumes their retained provider; the previous expanded camera remains retained
for a later explicit expansion. New local/remote siblings survive close.
The overlay is raised above such siblings and below the dialler, tooltips and
dialogs so visual and input order agree. Teardown cancels without restoring a
map or publishing a user-close cue.

Unlike the ScummVM eager GatewayImages cache, the owner prepares only the selected
diagram, occupied component types and three close images. Missing unused diagrams
do not fail entry. Missing or malformed required images fail before publication.
Opaque intrinsic drawing, clipping and alpha-byte preparation follow the source
button/image path. No resource pixels are tracked. The fixed Desktop remains
1024x768 logically; the geometry helper preserves stored-float scaling/truncation
without claiming a general responsive layout.

Provider start failure leaves the old view and reports through navigation.
Close failure cancels once, keeps the overlay/map state, discards staged intent
and reports an owned dialog. A replacement may suppress close or change occupancy;
there is no default fallback. Base 0.49.0/runtime v49 version the new hosts without
new saved fields or wire schemas. Translation-only changes preserve gameplay
identity. Historical layout-unavailable strings remain unused catalog entries.

## Checks and limits

[Synthetic contracts](../../tests/gateway_layout.cpp) check centering, selected
image order, occupancy/tooltips, pointer feedback, read-only state, map/local/
remote handoff, repeated entry, hidden-provider suspension, failure rollback,
replacement providers, translation and cancellation. Hardware and frontend tests
now traverse the real layout handoff. [PROGRESS.md](../../PROGRESS.md) records
builds, sanitizer checks and installed-content validation. These checks do not
establish native visual/audio parity, original save compatibility, purchases,
memory/task behavior or runtime success on untested platforms.
