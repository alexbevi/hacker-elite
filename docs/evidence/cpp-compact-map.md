# C++ Desktop compact map, L1d4

## Native and source contract

Read-only checks on 2026-11-07 identify `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000 and 6,710 analyzed
functions. Project/open-program metadata, Program Information and PID 9614's
Uplink.rep handles agree. Imported and disk SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Fresh reads retain saved revision 1792877132011:770c9b27:3, unsaved=false.
Manager status/instances/doctor respond; doctor retains the known basename/path
mismatch while exact-path MCP reads succeed. No repair, Ghidra mutation or native
runtime execution is performed.

| Fresh native read | Adopted compact-map contract |
| --- | --- |
| WorldMapInterface::CreateWorldMapInterface_Small 0x08085060 | Select ordinary/DEFCON bitmap, scale to small bounds, register map, connection strip and invisible top-right corner. Map/corner release uses FullScreenClick. |
| WorldMapInterface::Update 0x08084b30 / CycleStipplePattern 0x08081a00 | With the small control present, elapsed integer difference strictly greater than 100 advances one of eight phases and stores the current boundary. No catch-up loop. Large-mode/layout work remains separate. |
| WorldMapInterface::FullScreenClick 0x08087170 | Clear local screen and create expanded mode. CompactMap emits expansion intent; Desktop retains these consumers. |
| WorldMapInterface::ConnectDraw / ConnectMouseDown / ConnectMouseMove 0x08086d00 / 0x08082340 / 0x08086de0 | Disconnected small strip is invisible and inert; connected strip uses Disconnect and the break-connection tooltip with normal press/highlight. |
| WorldMapInterface::ConnectClick 0x08086ed0 | Connected click disconnects/resets connection and restores the remote location/screen. The disconnected dialler branch is large-mode-only. Current compact control emits disconnect intent; checked consumers remain separate. |

Update assembly sets x87 truncation at 0x08084b84, converts elapsed at 0x08084b8d,
compares with 100 at 0x08084b96 and branches strictly greater at 0x08084b99.
[Earlier compact-map evidence](compact-map.md) retains geometry/projection and
image/line/marker/border recovery. This slice retains those calculations and
rendering adapters. Long-double projection, local line walking and caller uint32
wrapping time are not a native OpenGL/fractional-time oracle.

[The source comparison](../source-revisions/2026-11-07-cpp-compact-map.json)
records unchanged world_map.*, button, Desktop and session inputs. Source uses
fixed 100/200-ms small/large thresholds and explicit route/mode consumers. No
source implementation is copied. Native global phase may survive logins; the
existing standalone component starts at zero. Desktop mode switches already
transfer the current phase/boundary and retain the compact owner.

## Standalone ownership

CompactMap now owns strict >100-ms, one-phase pacing in C++ while session speed
is positive. Pause retains the boundary; resume advances at most once. Typed
callbacks request Expand for map/corner or Disconnect for a connected strip.
There is no behavior lookup, VM or custom compact UI/timing hook.

Frozen map.compact.tooltip, map.disconnect.label and map.disconnect.tooltip
catalogs remain translatable. Text/images preflight before registration. The
selected bitmap, candidate/live projection, connected stipple, disconnected
localhost marker, hover border, themed strip and clipping retain their owners.
A French/pseudo catalog changes neither cadence nor input identities.

A shared modal blocks activation; a pending request cannot be overwritten.
Requests capture route/connection state and recheck agent/gateway/publication
revision at consumption. RNG changes do not retire an owner; successful session
replacement does. Cancellation removes only owned controls/feedback and discards
pending work. Existing C++ capture-exception feedback remains. No route/time/RNG/
save mutation, audio or destination publication is added to this component.

Desktop retains actual mode/destination preflight, connection/disconnection and
phase/boundary handoff. Tests remove the obsolete compact-provider counter fixtures
and retain direct visible-phase/control-identity checks. The independent expanded-
provider lifetime test remains until that controller's own migration.

desktop.compact-map, desktop-compact-map-v1 and advance/activate/expand/disconnect/
show_message retire under base 0.78.0/runtime v78. Twenty-one modules remain: four
game rules/data, fifteen pending C++ controllers/services and two mixed cases.
v77 sessions reject unchanged without conversion or save wire/schema change.
Catalog-only contributions preserve current identity. No game rule or persistent
provider state is added.

## Verification boundary

The contracts retain both bitmap variants, geometry/pixels, candidate/live state,
route/marker/border rendering, clipping, strict timing/pause/wrap, conditional strip
input, route/publication freshness, shared modal ownership and cancellation.
French/pseudo catalogs, failed caption/tooltips and retired-API rejection replace
obsolete custom compact UI cases. Map-mode and gateway-layout checks preserve
phase/boundary, hidden/resumed pacing and retained control identity.

[historical slice log](../STATUS.md#historical-checks) records builds, focused tests, install/app lifecycle
and old-session checks. Synthetic SDL events/pixels do not establish native
interactive/full-retail, diagonal GL raster/all-resolution, physical input/IME/
audio, fractional-time, whole-language or other-platform parity. Recurring custom
gameplay/save/reload acceptance remains separate and open.
