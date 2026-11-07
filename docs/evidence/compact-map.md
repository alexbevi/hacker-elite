# Prepared compact map

Historical M11a3a record. [L1d4](cpp-compact-map.md) retires this Lua API and
records current C++ ownership and checks.

M11a3a prepares an ordinary/DEFCON compact map with native geometry, connected
route presentation and selected Lua timing/action intents. The frontend still
stops before real desktop entry. Expansion and disconnection consumers are absent.

## Native identity and scope

Read-only Ghidra project /Users/alex/Uplink.gpr, program /Linux/uplink.bin.x86,
x86:LE:32:default, gcc, image base 0x08048000; 6,710 analyzed functions.
Imported and freshly hashed on-disk SHA-256:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. PID 9614 project
handles were checked. Manager doctor retains the known basename-versus-program
identity mismatch; exact GUI/project/program metadata establish the selection.
No native runtime execution or Ghidra mutation was performed.

| Native anchor | Linux address | Adopted contract |
| --- | --- | --- |
| CreateWorldMapInterface_Small | 0x08085060 | Selected small image, bounds, three controls and callbacks. |
| DrawWorldMapSmall | 0x08085ae0 | Image first, white localhost or connected strip/hops, border last. Trace/revelation/upgrades branches are observed but excluded pending model state. |
| GetScaledX / GetScaledY | 0x08082700 / 0x08082860 | Virtual 594x315 coordinates, truncating x87 conversion. |
| Update / CycleStipplePattern | 0x08084b30 / 0x08081a00 | Small mode strictly >100ms, one phase, no catch-up. |
| Static initialization / STIPPLE | 0x08081a70 / 0x0819a140 | Initial 0x1111; eight uint32 patterns 1111/1111/2222/2222/4444/4444/8888/8888. |
| FullScreenClick | 0x08087170 | Native local-screen clear and expansion; selected intent only here. |
| ConnectDraw / MouseDown / MouseMove / Click | 0x08086d00 / 0x08082340 / 0x08086de0 / 0x08086ed0 | Small disconnected strip is invisible/inert; connected caption/tooltip and native routing. Actual routing is deferred. |
| button_draw | 0x08054490 | Themed strip; caption x + width/2 - textWidth/2, baseline y + height/2 + 2. Integer halves remain separate. |

Create disassembly uses FILD at 0x080850a9, stored-double 0.29 multiplication at
0x080850ac and truncating FISTP at 0x080850c1. Height divides integer width by 188,
multiplies by 100 and converts at 0x08085111. X uses FILD/FDIV/FILD/FMULP at
0x08082776/7c/82/88, truncating FISTP at 0x08082797; Y corresponds at
0x080828d6/dc/e2/e8 and 0x080828f7. No intermediate small-branch FST occurs.
The adapter retains the existing long-double convention; alternate floating-point
implementations across every resolution remain unverified.

At 1024px: bitmap (725,3), 296x157; strip (725,161), 296x15; corner (1021,0), 3x3.
Coordinates truncate location/virtual extent * map extent. Disconnected planned
hops are hidden. Connected markers are white 3x3; markers may extend beyond the
image. Border RGB is 81/138/215 normally, 102/102/204 on hover/press, ending at
x+width-1/y+height-1. Pointer bounds retain the existing inclusive event edge.

## Standalone ownership and pack mapping

[CompactMap](../../src/ui/compact_map.h) preflights the selected bitmap, fonts,
text, selected VM and control conflicts before registration. It reuses standalone
resources/TIFF/scaling, fonts, gradients, controls and dialogs. The
[three-path source comparison](../source-revisions/2026-11-04-compact-map.json)
records read-only world_map.* and button.cpp inspection; no extra backend is copied.
Only the saved variant's bitmap is loaded, without fallback to the other variant.
Image alpha metadata is 0.85; the copied texture draws opaquely as in existing image
buttons. A standard local integer line walker carries stipple phase across segments,
excludes final endpoints and covers two minor-axis pixels. This replaces the source
Graphics::Primitives dependency; it is not a native OpenGL pixel oracle.
Caller clip and blend state are restored.

Candidate drawing uses a copied projection even if the stable owner has an older
live session. After destination preflight/publication, scalar-only start() binds
GameSession's transient publication revision. Live frames resolve route values
through that owner; no vector-element pointer survives an operation. Agent/gateway/
revision checks hide retired views. Requests capture route/connection state and
recheck it at consumption. A canceled publish preserves validity; successful
same-agent publication retires old requests even if route and connection match.

This work also fixes notification ownership: randomSeed is mutable RNG state,
serialized as random_state, and cannot identify a session. Map/notifications now
survive RNG draws and bind publication revisions after start. Revision changes only
on reset or successful publication, independently of storage generations. It is
never serialized. Existing notification exports are unchanged.

Selected desktop.compact-map Lua owns advance(elapsed)->boolean and
activate(action,connected)->nil. Scoped expand/disconnect/show_message hosts stage
one effect; nil publishes it, silence suppresses. No fallback follows custom
failure. Failure clears outstanding intents and freezes script animation, with
common action feedback. Default advance is strictly >100ms while speed is positive,
one phase per accepted call; pause retains the boundary. Initial phase/boundary are
zero per component. Native globals may retain phase across logins; future expanded
mode must explicitly define transient phase/VM handoff.

Base 0.27.0/runtime v27 add desktop-compact-map-v1 and three catalog IDs. Preceding
v26 gameplay records reject unchanged. API 1, wire formats and pins remain fixed.
See [pack contract](../CONTENT_PACKS.md#implemented-m11a3a-compact-map) and
[provenance](../../packs/org.hackerelite.base/provenance/compact-map.json).

## Checks and limits

Public checks use authored constant-color TIFFs, synthetic fonts/profiles and
custom providers. They cover both variants, exact bounds/pixels and candidate/live
projection, disconnected planned hops, horizontal/vertical stippling and phase
carry, marker/border extents, strict timing/pause/wrap, pointer bounds, conditional
strip input, tooltip/modal/shared ownership, one-shot intents, RNG and publication
freshness, cancellation and unchanged profile bytes/timestamps. Replacement checks
cover retained localized messages, suppression, redirected intents, duplicate
staging, wrong types/scope, budget exhaustion, module calls and missing features.
Related notification checks cover RNG draws and same-agent republication.

Build/install/backend/retail-resource results and exact commands are recorded in
[PROGRESS.md](../../PROGRESS.md). CI configuration is not platform execution.
Native diagonal GL rasterization, trace/revelation/upgrades, actual expansion/
disconnection, audio, desktop entry and full gameplay remain unimplemented or
unverified. Resource checks do not prove native runtime or retail-font parity.
