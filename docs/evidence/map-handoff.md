# Desktop map mode handoff

M11b1c connects the prepared maps to Desktop. Expansion overlays the current
remote page; return restores compact controls without changing the route.
Selected navigation owns the mode request and cue. Route editing, snapshots and
connection consumers remain subsequent work.

## Native identity and source

Fresh read-only Ghidra project Uplink, /Users/alex/Uplink.gpr, exact program
/Linux/uplink.bin.x86; x86:LE:32:default/gcc, base 0x08048000, 6,710 analyzed
functions and idle analysis. Imported options identify SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
The disk input is checked against that hash. Reads use saved revision
1792877132011:770c9b27:3, unsaved false. Manager status/instances/doctor were
checked. Doctor retains the known qualified-name mismatch; exact MCP project
and program metadata identify the open program. No native execution or annotation
was performed.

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

Desktop retains one CompactMap and lazily creates one ExpandedMap on first
successful expansion. Each keeps its selected VM and renderer resources until
Desktop teardown. Only the visible owner updates or handles actions. Hidden hosts
also reject because their primary registration is absent. Returning does not
reactivate or recreate a provider, reset its locals or invoke a hidden advance.
The selected navigation VM remains the same throughout.

A transient MapAnimation value transfers phase and its accepted boundary before
each publication. The two default cadence rules remain in their selected map
providers. The expanded camera and layout remain owned by ExpandedMap. Reopening
refreshes structural inputs and the localhost hover target from the retained
camera; it clears the removed status caption. Layout uses the first expansion's
UI event time as its independent seed and does not touch session randomness.
Unlike native, this lifetime ends with the Desktop rather than retaining globals
across agents. Retained layout/cache choices are source-adapter UI decisions,
not exact native random placement.

ButtonManager::Replacement prepares non-editable registrations on the owner
thread. It retains the previous ordered vector, detaches the outgoing controls,
and admits the candidate while its images, text, layout and draw are checked.
Failure restores the old vector; candidate cleanup uses control identity and
cannot remove a replacement. Commit clears pointer, hover, press and tooltip
interaction without changing the manager or its press-feedback binding.
ExpandedMap captures its actual registration order before suspension and restores
that order, including localhost priority, on reentry. Dynamic temporary controls
remain owned by that map. Shared services outlive both owners; maps are destroyed
before their manager/dialogs.

Expansion clears toolbar/notification local selection after preparation. Existing
local readers/panes are not implemented yet. The remote page and controls stay
registered and render underneath the expanded overlay. Shared input is dispatched
once; Links' large-map guards remain active. A successful remote page replacement
collapses the overlay. Failed script/page preparation retains the old map and
remote view. This is not a new modal screen or a second active default rule.

Script/asset/preflight failure follows the existing Desktop navigation failure
contract: retain the active screen, discard mode/cues, cancel the selected
navigation owner, report once and show existing action-failed feedback. It does
not automatically retry or instantiate a default provider. Restoring assets does
not revive that failed navigation VM; a new Desktop is required. Allocation
failure is not fault-injected and whole-UI out-of-memory rollback is not claimed.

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

Target org.hackerelite.base:desktop.navigation retains start/request exports and
transient state_schema null. The opt-in desktop-map-v1 feature adds set_map and
play_sound during live request calls. The [pack guide](../script-boundary.md#accepted-ownership)
defines exact arguments, ordering, bounds and events.

Default map expand/close requests stage the matching mode and close.wav at 0.25.
A bounded SoundCommandQueue reserves before mode publication and exposes commands
only after a successful nil result and prepared handoff. Frontend drains accepted
Desktop commands through its existing EffectPlayback and shared AudioOutput.
Missing samples remain unavailable once per key; device/mixer behavior is reused.
This differs from native failed-load retries and native expansion's cue before
large-mode creation. Failed standalone preparation plays no cue.
Remote-page collapse is silent unless a custom provider explicitly stages sound
with its own map request. Custom rules can suppress transitions or choose another
canonical retail resource/gain. They cannot alter user master controls. No new
sample or display text is shipped. Native resource keys remain untranslated.

Save/load/reset/edit/connect/disconnect requests still reach selected navigation's
explicit unavailable message without mutating state. Their consumers and success
captions/cues must land with route/dialling work. Logoff and checked shutdown keep
the existing session/storage boundary; mode switches perform no saves.

Base 0.37.0/runtime org.hackerelite.lua-5.5.1.v37 record the added host contract.
API 1, Lua/numeric patches, toolchain/dependency pins and save wire formats stay
fixed. Camera, phase, cached layouts and VM locals remain transient. Earlier
identities reject read-only; no session fields/provider state or conversion is added.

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

## Verification limits

Synthetic map-handoff checks cover ordinary/DEFCON overlay pixels, retained remote
Links controls and blocked callbacks, compact/expanded phase and boundary transfer,
camera/cache reuse, paused status wakes, cleared captions and route/RNG/storage
preservation. Custom providers check suppression, redirection/cues, remote collapse,
failed-page retention, both retained VM lifetimes and no hidden advances. Script
scope/type/budget errors and missing/corrupt assets retain the active map without
cues. The existing Desktop frontend check verifies real event routing and loading
of the published authored close sample by the shared playback owner.

Native GL/font/random parity, physical
input/listening, other OS/architectures and later local-pane collapse exceptions
remain unverified or unsupported. A successful dummy-device or render check is
not audible or gameplay parity.
