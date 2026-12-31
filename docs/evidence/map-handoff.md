# Desktop map mode handoff

Expanded Map overlays the current remote page. Closing it restores compact controls and
preserves the route.

## Native identity and source

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.
The native program was not run.

| Qualified Linux anchor | Address | Recovered contract |
| --- | --- | --- |
| WorldMapInterface::FullScreenClick | 0x08087170 | Run local screen none, then create mode 2. |
| LocalInterface::RunScreen | 0x08079ad0 | Retire the prior local pane, update HUD selection; screen 0 plays close.wav. Local screens 16/17 have separate collapse rules, still deferred. |
| WorldMapInterface::CreateWorldMapInterface | 0x08085290 | Replace map controls only when the requested mode differs; 1 compact, 2 expanded. |
| WorldMapInterface::RemoveWorldMapInterface | 0x08082130 | Remove mode-owned controls, temporary locations and status; preserve unrelated remote/HUD controls. |
| WorldMapInterface::CloseClick | 0x08086ba0 | Recreate compact mode, then play sounds/close.wav without editing the route. |
| RemoteInterface::RunScreen / WorldMapInterface::CloseWorldMapInterface_Large | 0x080ae120 / 0x08085360 | Remote page replacement collapses an expanded map; this helper does not play a cue. |
| WorldMapInterface::Update | 0x08084b30 | Shared phase and last-update boundary; compact >100ms, expanded >200ms, one step without catch-up. |
| SgPlaySound | 0x08173680 | Mix_VolumeChunk uses 32 of 128, giving quarter sample gain. |

Create/remove paths leave native global zoom, scroll, phase and timing boundary
intact. The preceding [viewport](expanded-viewport.md) and
[expanded-map](expanded-map.md) records establish camera and stipple details.
Source WorldMapInterface owns these values across modes. Source Desktop::setRemote
collapses before creating the replacement remote view. Links guards against large
map presence, so map expansion is not a global modal dialog.

## Standalone ownership

[Desktop](../../src/app/desktop.cpp) retains the [compact view](../content/runtime.md#compact-map)
and creates ExpandedMap on the first successful expansion. Only the visible
map updates and handles input. Both retain their controls and renderer
resources across switches. A transient MapAnimation transfers the phase
and the last accepted time boundary before each publication. Lua sets
both thresholds, 100 ms for compact and 200 ms for expanded.

Reopening restores the expanded camera and layout, refreshes structural
inputs and the localhost hover target, and clears the status caption.
Layout uses the first expansion's event time as its seed without consuming
session randomness. The layout cache lasts until Desktop teardown.

ButtonManager::Replacement prepares non-editable registrations on the owner
thread. It retains the previous ordered vector, detaches the outgoing controls,
and admits the candidate while its images, text, layout and draw are checked.
Failure restores the old vector; candidate cleanup uses control identity and
cannot remove a replacement. Commit clears pointer, hover, press and tooltip
interaction without changing the manager or its press-feedback binding.
ExpandedMap captures its registration order from the shared control owner
before suspension and restores it on reentry. Offscreen controls remain in
that order. Dynamic marker replacements stage the ownership list alongside
the manager transaction. The same owner tracks the map's error dialog by
registration identity. Map retirement closes that dialog if it is still
open and preserves a later dialog opened by another view. Shared services
outlive both maps.

On successful expansion the [base desktop route](../content/runtime.md#desktop-pane-routing)
retires the local pane and clears toolbar and notification selection. The remote page stays registered beneath the
expanded overlay. Shared input is dispatched once and Links guards remain
active. A successful remote page replacement collapses the overlay.
Failed preparation keeps the active screen, discards staged cues and
reports the navigation failure. Allocation failure is not fault-injected.

## Pinned Metal command-batch correction

The composite Cocoa/Metal check initially returned RGB 0/0/0 for textured map,
button and glyph quads, while the untextured border/route remained visible.
Dummy/software and the isolated expanded-map Metal check passed. The composite
queues preflight drawing before its normal frame clear; the isolated check starts
with a clear. No color tolerance was relaxed.

Inspection of the hash-pinned SDL 3.4.18 source identifies a cache mismatch.
In src/render/metal/SDL_render_metal.m, METAL_RunCommandQueue's CLEAR branch
starts a new encoder and resets pipeline/texture/constants state, but retains
cached texture format/scale/address fields. SetCopyState binds its fragment
sampler only when those fields change. A following texture with the same sampling
settings therefore skips binding on that new encoder. This source path explains
the observed black textures.

Desktop now calls SDL_FlushRenderer before its full-frame clear. It submits queued
preflight work and starts the next command batch with fresh cached bindings.
The exact composite pixel checks then pass on Cocoa/Metal, including repeated
mode switches. Placing the boundary at Desktop's clear also handles Frontend's
pre-publication full Desktop draw. Normal frames have no queued preflight work
there. No SDL source, dependency pin, Lua contract or image tolerance is changed.

SDL_render.h normally reserves this public API for mixing raw graphics calls
with SDL rendering. This use is a deliberate workaround for the reproduced pinned
backend behavior. Recheck the composite Metal case before removing it during a
future SDL upgrade. It does not establish equivalent native Uplink GL sampling.

## Pack and audio mapping

The [shared map module](../../packs/hacker-elite/src/ui/widgets/map_controls.lua)
selects `sounds/close.wav` at 0.25 gain in both views. Desktop stages the
outgoing view's optional cue and releases it only after successful
publication. Remote-page collapse is silent. Frontend drains commands through
EffectPlayback and the shared AudioOutput. Missing samples stay unavailable
once per key. Native expansion requests its cue before creating the large map
and can retry failed loads. Switching maps performs no save.

## Map Show Trace

The Linux x86 reference `/Linux/uplink.bin.x86` at Ghidra revision
`1792877132011:0c9fe5fc:41` renders the Player's route from gateway to
destination. `DrawWorldMapSmall` (`0x08085ae0`) and `DrawWorldMapLarge`
(`0x08086400`) start the stippled strip in white. When
`Connection::TraceInProgress` (`0x0811fa20`) and HUD upgrade bit 1 are set,
they submit the current point again in red. The index is the route size
minus one minus the cursor at Connection+0x5c. That leaves the strip white
through the current point and red on segments from that point toward the
destination. The compact map changes color after drawing that point's
square, so only later squares are red. The expanded map's location dots
are separate from the strip.

`Connection::BeginTrace` (`0x0811fe60`) starts at cursor zero, the
destination point. The strip starts to turn red when the cursor moves
toward the gateway. `Connection::Disconnect` (`0x0811fff0`) clears both the
active flag and cursor. The software market grants
[HUD_MapShowTrace as bit 1](software-market.md). These are static reads of
the game binary.

The [shared Lua rule](../content/runtime.md#map-route-styling) checks the
upgrade and chooses the color change. With an active trace, the white
prefix contains the route length minus the cursor. Compact mode hides
planned hops and uses stipple factor one. Expanded mode shows the plan
and uses factor two. Both preserve the same phase across the color change.

## Verification limits

[Lua cases](../../tests/lua/ui/widgets/map_route_test.lua) check both
views at the gateway and destination, including an unowned upgrade and a
replacement. The [trace scenario](../../tests/lua/scenarios/map_trace.lua)
buys the upgrade, compares route pixels on both maps and starts a new
trace after save and restore.


Synthetic map-handoff checks cover ordinary/DEFCON overlay pixels, retained remote
Links controls and blocked callbacks, compact/expanded phase and boundary transfer,
camera/cache reuse, paused status wakes, cleared captions and route/RNG/storage
preservation. The [Lua scenario](../../tests/lua/scenarios/expanded_map.lua)
also checks a silent expansion, replacement artwork, a custom close cue and
rejection of a connected reset. The [compact harness](../../tests/compact_map.cpp) exercises
replacement actions separately. Missing or corrupt assets must retain the
active map without publishing a cue.

Native GL/font/random parity, physical
input/listening, other OS/architectures and later local-pane collapse exceptions
remain unverified or unsupported. A successful dummy-device or render check is
not audible or gameplay parity.
