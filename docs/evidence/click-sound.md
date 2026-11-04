# M10d3 selected shared-control clicks

Default valid control presses now play sounds/mouseclick.wav once at exact
native quarter gain. The selected ui.click configuration chooses sound and gain;
C++ preloads once and uses the existing fifteen effect voices. Music remains
independent. No onboarding sound sequence or saved audio settings are added.

## Native and source evidence

Read-only checks on 2026-11-04 verified project /Users/alex/Uplink.gpr, live program
/Linux/uplink.bin.x86, x86:LE:32:default, gcc, base 0x08048000, 6,710 functions,
analyzed and idle. PID 9614 holds Uplink.rep files. Imported and fresh disk SHA-256
both equal `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances/doctor were checked. Doctor retains the known qualified
path/basename mismatch; live MCP project, metadata, options and analysis establish
the exact program. Decompiled functions report saved revision
1792877132011:770c9b27:3 without unsaved changes. No annotations were changed.

- mouse 0x08051640 dispatches the hit control's MouseDown on left down. Left up
  unclicks before the hit control's MouseUp. These are separate callbacks.
- button_click 0x08053840 calls EclClickButton, opens sounds/mouseclick.wav through
  RsArchiveFileOpen and calls SgPlaySound with that filename as cache key.
- EclClickButton 0x08178030 returns early if already clicked. button_click still
  continues to SgPlaySound, so repeated down callbacks request another sound.
- EclRegisterDefaultButtonCallbacks 0x081776f0 records draw/up/down/move separately.
  Existing control-specific overrides determine which down paths call button_click.
  This slice preserves the migrated overrides and supplies feedback at press().
- SgPlaySound 0x08173680 returns if uninitialized. It caches a decoded chunk by
  filename, skips failed WAV loads, calls Mix_VolumeChunk with 32 and plays one
  channel with zero loops. The bool argument does not affect this implementation.
- SgInitialise 0x081737a0 allocates sixteen channels and reserves one. Clicks use
  the same fifteen available effect voices as other sounds, without stealing.

[The source record](../source-revisions/2026-11-04-click-sound.json) checks audio
and ButtonManager at clean HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. press()
sets pressed state then requests mouseclick, even for repeated presses. Hover,
release, Tab, Return/activate and editing do not synthesize that request. Dialler
highlight is separate. The source preloads its named effects, skips unavailable
entries and does not reopen them per press. This slice follows that preload model;
native failed loads may be retried on later clicks. Native 32/128 gain is exactly
0.25; the source's 64/255 mixer representation is an approximation that is not
needed by SDL3's float stream gain. No ScummVM audio manager or mixer is copied.

## Selected configuration and execution

org.hackerelite.base:ui.click requires ui-click-v1 and behaviors-v1. Its only
export is configure() -> nil, with null state_schema. One selected VM activates
through ContentSet::activate, stages zero or one click_sound(string, number)
command and is released after configuration. Zero commands mean intentional
silence. Lua chooses the resource and sample gain; C++ owns press routing, sample
loading, voice bounds and SDL execution. There is no per-press Lua hook or
persistent provider-state contract.

The host accepts a canonical relative resource key up to 1,024 bytes and finite
Lua float gain 0..1. Audio key validation is shared with menu music. Module-time
calls, duplicate commands, invalid key/gain/kind, wrong results, budget failures
and cancellation reject before resource lookup. The successful export must
explicitly return nil. Errors are sanitized and never select a default fallback.

ClickSound preloads the completed selection through Resources/AudioOutput. It
reports Silent, Ready or Unavailable. A missing/corrupt sample stays unavailable,
returns no voice and produces one frontend diagnostic; a new owner is required
to retry. This applies equally to default and custom content. Script/contract
failure rejects initialization, rather than treating an invalid provider as silent.

AudioOutput::playEffect now accepts an independent sample gain, defaulting to one
for existing C++ callers. Each SDL effect stream retains that value. The effective
gain is sample gain multiplied by the effects master, including when the master
changes with several active voices. A click does not change another voice's gain
or the music gain. Pool exhaustion returns no handle; it creates no second pool.
The [SDL stream-gain contract](https://wiki.libsdl.org/SDL3/SDL_SetAudioStreamGain)
applies gain when SDL consumes the stream, including queued input.

ButtonManager's borrowed press feedback runs after identity-checked pressed state.
Repeated press requests feedback; highlight, activate and passive/cleared down
callbacks do not. clear() preserves the feedback configuration. Frontend binds
its active manager before dispatch, including Desktop and modal controls. Screen
replacement therefore receives the same owner on its next event without putting
audio into every screen constructor. Frontend outlives all borrowed callbacks.
Accepted close stops effects after saving and blocks later click feedback.

Base 0.33.0/runtime org.hackerelite.lua-5.5.1.v33 add this host contract. API 1 and
wire formats stay fixed; preceding gameplay identities reject read-only.
Resolved base gameplay SHA-256 is
`d3c421e0134a18d09b23db49f3c0b691391145ccabf9681a24df4d98a625dd22`.
Translation-only changes remain independent. There are no new display strings,
retail-resource contribution fields or save-state schemas. Resource precedence
is separate from pack selection. [Base provenance](../../packs/org.hackerelite.base/provenance/click-sound.json)
records the rule/host/native mapping.

## Checks and limits

The [driver](../../tests/click_sound.py) authors constant PCM WAVs, UN05 music,
frontend artwork and custom packs. The [contract](../../tests/click_sound.cpp)
checks exact quarter output and sample/master gain products through SDL dummy
postmix, independent active voices, shared exhaustion, cached playback after file
removal and invalid configuration preserving active samples. It separately
checks custom/silent/unavailable selection, cancellation and script/host failures.
Control checks cover repeated presses, callback order, stale identity, clear,
passive controls, New User/Return routing and accepted-close cancellation. The
real app checks selected startup, one unavailable diagnostic and sanitized errors.

[Progress](../../PROGRESS.md) records current build/install results and prior-save
rejection. CI configuration is distinct from executed platform checks. No retail
assets, personal data, physical playback/listening or native executable runs are
used. Native sample/mix/latency parity, other platforms, onboarding effects and
persisted effect/music settings remain separate acceptance work.
