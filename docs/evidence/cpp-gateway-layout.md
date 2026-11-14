# C++ Desktop gateway layout, L1d7

## Identity and native contract

Read-only checks on 2026-11-07 identify `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000 and 6,710 analyzed
functions. Project/open-program metadata, Program Information and PID 9614's
Uplink.rep handles agree. Imported and on-disk SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Analysis is idle/analyzed; reads retain saved revision 1792877132011:770c9b27:3,
unsaved=false. Manager status/instances/doctor respond; doctor retains the known
basename/qualified-path mismatch while exact-path reads succeed. No repair,
annotation or native runtime execution occurs.

| Fresh qualified read | Recovered contract |
| --- | --- |
| GatewayInterface::Create 0x080695a0 | Repeated entry returns. Initial entry retires the local pane/map, selects the gateway definition and registers background, close, title, diagram and slots. CPU/security occupancy compares installed counts; memory uses integer memory/8; modem/power are populated. Slot releases have no action. |
| GatewayInterface::Remove 0x08069240 / CloseClick 0x08069570 | Close calls Remove. A visible overlay plays close.wav, removes owned controls and creates a compact map. Independent local/remote siblings are not retired here. |
| GatewayInterface::DrawMainTitle 0x0806a0c0 | White font 7 at x, y+5+h/2 without title-control scissoring. |
| GatewayInterface::DrawGatewayBackground 0x0806a140 | Themed fill and white outline. |
| GatewayInterface::DrawGatewayPicture 0x0806a120 / DrawPopulatedItem 0x0806a190 / DrawUnPopulatedItem 0x08069180 | Intrinsic image drawing; populated slots add a white hover/press outline. Empty slots draw nothing but retain down/hover/tooltips. |
| imagebutton_draw 0x08055b00 | Clip to button bounds and draw selected image at intrinsic size. |
| Gateway::GetBandwidth 0x08113700 | Return the minimum of installed modem and selected definition bandwidth; Create uses this value in the modem tooltip. |
| HUDInterface::MoveSelecter 0x0806b990 | Toolbar selection changes without removing the overlay. |
| GetScaledXPosition 0x080520b0 / GetScaledYPosition 0x080520e0 | Multiply by stored float screen scales and convert to integer. Prior disassembly establishes truncation; numerical geometry is unchanged here. |

Native CPU/security tooltips use stored labels. The source model stores numeric
CPU speeds, formatted through gateway.layout.cpu, and verbatim security labels.
This slice retains that adapter without recovering a new native item catalog.
[Earlier evidence](gateway-layout.md) retains exact dimensions, separate-half
centering, definition image order and scaling/raster limits.

[The source record](../source-revisions/2026-11-07-cpp-gateway-layout.json) identifies
eight unchanged layout, Desktop, button, interface, definition and map inputs at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. All 153 captured hashes match and the
checkout stays clean. No source implementation is imported; existing notices stay.

## Standalone ownership

GatewayLayout owns fixed title/tooltip selection, occupancy and Close intent in
C++. It snapshots the gateway on entry. CPU/security slots below installed counts
are populated; memory occupies memory/8 slots; modem and power are populated.
The displayed modem cap is read-only. No purchase, hardware mutation or simulation
rule is added. Gateway/world rules remain separate.

All nine base-qualified gateway.layout.* catalog IDs remain translatable. Frozen
formatting, glyph validation and required images prepare before registration.
Only the selected diagram and occupied icon types load, preserving the existing
lazy resource adapter. Intrinsic drawing, clipping, stored-float geometry, hover/
press feedback and inert slot releases retain their mechanisms. The Desktop
remains logically 1024x768; this is not a general responsive layout.

Close checks bound session publication, registration ownership, shared modals and
pending intent. One accepted request leaves controls registered until Desktop
consumes it. Ownership failure reports once without retry; cancellation removes
only owned controls/dialogs and clears requests. Weak callbacks cannot act after
retirement. No layout Lua behavior, snapshot-read host or presentation host remains.

Desktop retains actual entry/close publication, local/map retirement, retained
compact/expanded owners, phase/camera handoff and the close cue. Hidden compact
updates/requests/drawing suspend. Repeated View Gateway preserves a newer local
pane; Close preserves local/remote/dialler siblings. Overlay ordering and teardown
retain their existing owners. Close does not itself save or mutate session state.

desktop.gateway-layout, gateway_layout.lua, desktop-gateway-layout-v1 and
start/activate/present/count/value/cpu/security/place/request_close retire under
base 0.81.0/runtime v81. desktop-layout-v1 remains the separate navigation API.
Eighteen modules remain: four game rules/data, twelve pending C++ controllers/
services and two mixed cases. v80 sessions reject unchanged without conversion or
save wire/schema changes. Catalog-only changes preserve current gameplay identity.

## Verification boundary

Existing checks retain geometry/centering, selected diagram, slot pixels and
numeric/empty tooltips, hover/press, read-only state, map/local/remote handoff,
repeated entry, hidden/resumed map timing, pending diallers, intrinsic drawing,
required-image failure and cancellation. Frozen combining-text/numeric and pseudo
catalogs, failed title/tooltip preparation, registration loss, modal blocking,
one-shot Close and retired-API rejection replace obsolete custom layout cases.
Custom navigation open/close/remote cases remain on their separate API.

[historical slice log](../STATUS.md#historical-checks) records exact builds, focused contracts, install/app
checks and retained old-session rejection. Authored events/pixels do not establish
native interactive/full-retail, full GL/font/all-resolution, physical input/IME,
audible, whole-language or other-platform parity. Allocation failure is not
fault-injected. Recurring custom gameplay/save/reload acceptance remains open.
