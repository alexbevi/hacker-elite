# C++ Desktop expanded map, L1d5

## Identity and evidence

Read-only checks on 2026-11-07 identify `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000 and 6,710 analyzed
functions. Project/open-program metadata, Program Information and PID 9614's
Uplink.rep handles agree. Imported and on-disk SHA-256 match:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads retain saved revision 1792877132011:770c9b27:3, unsaved=false. Manager
status/instances/doctor respond; doctor retains the known basename/path mismatch,
while exact-path MCP reads succeed. No repair, annotation or native run occurs.

Unless qualified, functions below are WorldMapInterface methods in this binary.

| Fresh native read | Recovered contract |
| --- | --- |
| ProgramLayoutEngine 0x08084220 / ProgramLayoutEnginePartial 0x08083dc0 | Lay out localhost/route first, then saved visible hosts; routed hidden/unsaved hosts receive temporary controls. |
| WorldMapInterfaceObject::Draw 0x08088110 / CheckIP 0x08088270 | Referenced green takes priority over display-2 orange and ordinary white. References include mission/message links and native flags. |
| Update 0x08084b30 | Large mode advances one stipple phase only when integer elapsed exceeds 200 ms. No catch-up loop. |
| ZoomButtonClick 0x08082e80 / ZoomInClick 0x08082e00 / ZoomOutClick 0x08082d80 | Slider maps x to 1 + 3*x/width; buttons adjust float zoom by 0.1 within existing bounds. |
| LocationClick 0x08087060 / Connection::AddOrRemoveVLocation 0x08120a90 | Connected input reveals the disconnect-first caption. Otherwise toggle the clicked hop and play sounds/addlink.wav. Removal searches after localhost and preserves other order. |
| Connection::AddVLocation 0x08120950 | Deduplicate and append a copied address. |
| SaveCurrentConnection 0x08082500 / SaveConnectionClick 0x08082630 | Clear the map-owned saved list, copy every hop in order including localhost, then reveal Connection saved. No connected guard, cue or disk write here. |
| LoadConnection 0x08082390 / LoadConnectionClick 0x08082490 | Connected input reveals the rejection caption. Otherwise Reset, then append saved entries through AddVLocation. No success caption or cue. |
| CancelClick 0x08086be0 | Connected or remote/localhost context closes; a disconnected planned route resets. The current supported gateway adapter remains unchanged. |
| CloseClick 0x08086ba0 | Return to compact mode and play sounds/close.wav. Desktop's separate mode consumer retains this cue. |
| EclRegisterCaptionChange 0x08178780 | Status duration is native byte strlen * 50 ms. Standalone localized reveal retains whole-grapheme timing. |

[Earlier expanded-map](expanded-map.md), [snapshot](route-snapshot.md) and
[route-edit](route-edits.md) records retain geometry, zoom rounding, gain, caption
and rendering evidence. L1d4's Update assembly read established x87 truncation and
the strict integer large-mode comparison. This slice does not re-establish every
projection, UI RNG, raster or fractional-time calculation. Native flag/access/
task/trace/revelation state remains limited by the supported session model.

[The source record](../source-revisions/2026-11-07-cpp-expanded-map.json) identifies
unchanged map/layout, button, Desktop and session inputs at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. All 153 captured source hashes match and
the source stays clean. No implementation is imported; existing GPL notices stay.

## Standalone mapping

ExpandedMap owns the fixed decisions in C++. Localhost/routed/saved displayed
nodes are visible. Referenced nodes are green, then display-2 orange, then white.
Strict >200-ms pacing advances at most one phase; pause retains the boundary.
Zoom keeps the existing float slider/step calculations. Drawing, projection,
label solver, hover text, clipping and selected bitmap retain their mechanisms.

Location toggles a captured non-localhost hop and stages quarter-gain addlink.
Load uses the captured saved route or localhost when empty. Cancel resets a planned
route or emits Close at localhost/while connected. Connected location/Load reveals
map.expanded.cannot-modify. Save copies the complete captured route and reveals
map.expanded.connection-saved, including while connected. Frozen base-qualified
catalogs supply all labels/tooltips/status text at 50 ms per grapheme. Catalog
contributions preserve current gameplay identity; no mod can replace these UI
choices through the retired behavior.

Candidate state validation, text/label/control preparation and bounded cue
publication precede mutation. Failure preserves the old route/snapshot/view,
discards pending cues and reports once without retry. Shared modals block input;
pending requests, publication revision, route/connection freshness and weak
callbacks retain ownership checks. Cancellation removes only owned controls and
feedback. Connect/Disconnect/Close remain typed intents; Desktop retains actual
connection/mode publication, close audio and shared camera/phase handoff.

SavedRoute persistence remains the existing source-derived SessionState adapter.
Native snapshot storage belongs to the map object; this slice does not establish
native save-file equivalence or change snapshot lifetime. Save itself writes no
files. No game rule, RNG draw, save schema or persisted provider state is added.

desktop.expanded-map, its Lua module, desktop-expanded-map-v1,
desktop-route-snapshot-v1, desktop-route-edit-v1 and present/advance/activate/
request/set_zoom/status/save_route/route_contains/change_route/play_sound retire
under base 0.79.0/runtime v79. Twenty modules remain: four game rules/data, fourteen
pending C++ controllers/services and two mixed cases. v78 sessions reject unchanged
without conversion; catalog-only changes retain current identity.

## Verification boundary

Default contracts retain both bitmaps, marker/route pixels, geometry/clipping,
zoom/hover, strict timing/pause/wrap, snapshots while connected, route toggle/order,
silent Load/reset, cue gain, temporary controls, stale requests and cancellation.
French/pseudo captions and failed label/tooltip/status/route preparation replace
obsolete custom UI cases. Cue overflow verifies no partial edit and discarded
pending cues. Map handoff retains phase/camera/control identity and failed expanded
preparation now uses a real catalog error. The remaining disconnect-provider checks
keep their separate extension surface; expanded-provider-local tests retire.

[historical slice log](../STATUS.md#historical-checks) records exact build, focused contracts, old-session,
install and app/backend checks. Synthetic SDL events/pixels do not prove native
interactive/full-retail, all-resolution OpenGL, physical input/IME, audible,
whole-language, fractional-time or other-platform parity. Recurring custom gameplay
and save/reload acceptance remains separate and open. Allocation failure is not
fault-injected.
