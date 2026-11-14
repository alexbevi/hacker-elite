# Notification arrival sounds

Historical M10d6 record. [L1d3](cpp-hud-notifications.md) retires this Lua API
and records the current C++ control/sound owner and checks.


M10d6 closes the source-supported HUD cue gap found by the migration audit.
Default desktop.notifications requests one newmail.wav cue per newly registered
mail or mission control. This changes audio requests, not message/mission state.

## Native reference

Read-only recovery on 2026-11-06 verified `/Users/alex/Uplink.gpr` through manager
status/instances, PID 9614's Uplink.rep handles and MCP project/program metadata.
Exact program `/Linux/uplink.bin.x86` is x86:LE:32:default/gcc at 0x08048000,
6710 functions, 33 memory blocks, analyzed=true. Imported metadata and disk input
agree on SHA-256 ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Reads retain revision 1792877132011:770c9b27:3, unsaved false. Doctor retains its
known basename/qualified-path mismatch; exact-path MCP reads succeed. No native
execution or annotations were performed.

| Anchor | Observed contract |
| --- | --- |
| HUDInterface::Update 0x0806a710, mail loop | EclGetButton checks each hud_message slot. Only a missing control registers images/callbacks and 1000ms movement, then opens sounds/newmail.wav and calls SgPlaySound with that cache key and false. Mail order precedes missions. |
| Same Update, mission loop | A missing hud_mission slot registers its images/callbacks and 1000ms movement, then requests the same cue. Retained controls may reflow over 300ms; that branch has no sound call. |
| SgPlaySound 0x08173680 | Return when uninitialized. Look up the filename cache key; decode and cache a successful miss. Failed loads return without caching. Set chunk volume to 32, request an automatic channel once with zero loops, and ignore the result. The bool argument does not affect this implementation. |

[Shared sound evidence](click-sound.md) establishes native 32/128 sample gain,
fifteen available effect voices and no stealing. The default requests exact 0.25,
using the same independent master-gain mechanism as other migrated cues.
[Notification evidence](hud-notifications.md) records geometry, identity, initial
preparation and the source positive-speed refresh gate. Existing UI movement
continues while paused. Source HUD::create refreshes initially; later refresh
runs only while unpaused. This slice preserves that source-model timing adapter.

## Source and pack mapping

[The comparison](../source-revisions/2026-11-06-notification-sounds.json) records
source HUD/audio, Desktop and focused inputs at clean revision
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. HUD refresh requests sounds only for new
registrations. The source audio cache loads ahead of playback and skips uncached
keys. Standalone EffectPlayback instead prepares lazily and remembers unavailable
keys once, as already implemented for scene cues. Native failed loads can retry
on a later request. That error-path difference remains explicit.

Selected desktop.notifications now exports arrive(kind,index,id) -> nil. C++
invokes it only when preparing a missing control. Lua chooses a cue or silence;
there is no C++ default cue. Duration and activation exports keep their existing
contracts. play_sound is allowed only during arrive, once per call, with a
canonical audio key and finite Number gain in 0..1. No catalog strings are added;
resource keys and IDs are not translated captions.

All new rows, durations, tooltips and arrival calls preflight before publication.
Script/result/validation/queue failures discard that refresh's requests, retain
accepted rows and report existing failure feedback without default fallback.
Accepted controls and cue commands publish together. The notification queue is
bounded to 512 pending commands, matching the two 256-entry lists and one cue per
new control. The shared scene queue's separate 16/64 limits stay unchanged.
Owners drain between refreshes; holding a full queue while requesting another
arrival fails before the new control publishes.

Prepared requests remain silent until start binds a published GameSession.
Desktop collects them before software/map/dialler commands; Frontend services
initial and restored Desktop requests after successful publication and before
the next draw. Boot-save failure keeps prepared commands for the explicit retry;
retry does not rerun arrival. A restored Desktop creates new controls and therefore
requests their cues again. Normal refresh, compaction/rebinding, mission reflow
and selection do not replay them. Cancel, token cancellation, provider failure or
owner retirement discard undrained requests. No clock, RNG, save or world mutation
is introduced.

EffectPlayback executes through the existing shared cache/voice pool. Missing
keys are skipped after one reported failure; voice exhaustion drops a request
without retry or stealing. Mute/master gains and cursor progression stay in the
shared audio mechanism. Custom packs may change the path/gain or suppress a cue
through the same API; those differences are extension behavior.

Base 0.58.0/runtime v58 version the new host/export and
desktop-notifications-sounds-v1 capability. All three exports are transient.
The base now requires 65 features. The loader removes the old independent
64-entry count cap; its finite known-feature whitelist and duplicate rejection
bound valid requirements, while the 1 MiB manifest and 32-byte feature-name
limits remain. This fixes loading the valid base rather than weakening unknown
feature rejection. Dependencies, toolchains, Lua numeric patches and saved
fields/schema/wire versions stay fixed. v57 records require prior content/runtime;
translation-only changes retain gameplay identity.

## Checks and limits

[The authored contract](../../tests/notification_sounds.cpp) checks initial/paused/
later arrivals, silence on refresh/reflow/compaction, missing-control recreation,
512-row bursts and pending overflow, custom/silent providers, staged failures,
phase/type/path/gain limits, cancellation and unchanged storage. Desktop commands
reach the shared executor; dummy-device postmix observes the sum of two quarter-
gain cues from authored constant PCM. The real Frontend path checks failed boot
completion, explicit retry, immediate service, no duplicate refresh and new-control
cues after restoration. The existing gateway-sound regression now expects those
two Desktop cues. [historical slice log](../STATUS.md#historical-checks) records exact builds/tests/install
results and compatibility checks. Physical/audible output, native runtime/raster
parity, allocation fault injection and other-platform execution remain separate.
