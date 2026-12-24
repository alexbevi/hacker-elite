# Gateway layout overlay

View Gateway opens a separate read-only overlay with scoped controls/images.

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

The [Hardware form](../content/runtime.md#hardware-pane) requests the
[gateway overlay](../content/runtime.md#gateway-layout). The pack chooses the
layout, occupied slots, images, tooltip arguments and close action. Both views
use the same modem cap. The [adapter](../../src/app/inspection_pane.cpp)
reads the selected definition, including a restored snapshot. The canvas
decodes only requested images and clips them at intrinsic size. Logical
resolution remains 1024×768.

Desktop ignores repeated entry without retiring a newer pane or playing a cue.
It prepares the form and controls before retiring the local pane and hiding
the map. Missing artwork or invalid text rolls back the replacement. Both
map providers survive, with updates, requests and rendering suspended.
Close restores the compact controls and leaves the expanded camera available
for later expansion. New local and remote siblings survive. The overlay sits
above those siblings and below the dialler, tooltips and dialogs.

A failed close leaves the overlay and map state intact and reports a dialog.
Teardown cancels without restoring the map or playing a close cue.

## Checks and limits

[Lua scenarios](../../tests/lua/scenarios/gateway_layout.lua) and
[engine checks](../../tests/gateway_layout.cpp) cover centering, selected
image order, occupancy/tooltips, pointer feedback, read-only state, map/local/
remote handoff, repeated entry, hidden-provider suspension, failure rollback,
translation, cancellation and replacement without the stock diagram.
These synthetic checks do not
establish native visual/audio parity, original save compatibility, purchases,
memory/task behavior or runtime success on untested platforms.
