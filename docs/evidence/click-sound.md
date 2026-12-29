# Shared-control clicks

The [press feedback view](../content/runtime.md#frontend-press-feedback) selects
the cue. The default produces one quarter-gain click for each accepted press.

## Native and source evidence

Read-only Ghidra queries used the [Linux x86 reference](../../UPLINK-ARCHITECTURE.md#binary-and-resource-identities)
at saved revision `1792877132011:770c9b27:3` with no unsaved changes.
The local executable matched the recorded hash.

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

press() sets pressed state then requests mouseclick, including repeated presses.
Hover, release, Tab, Return/activate and editing do not synthesize that request.
Dialler highlighting is separate. Failed cached loads are not reopened per press;
native failed loads may retry on later clicks. Native gain 32/128 is exactly 0.25.

## Standalone execution

Resource decoding and SDL playback use the shared effects pool. Each SDL
effect stream retains its sample gain. The mixer multiplies it by the effects
master, including when the master changes with active voices. Pool exhaustion
returns no handle. See [SDL stream gain](https://wiki.libsdl.org/SDL3/SDL_SetAudioStreamGain).

The frontend configures its active button manager before dispatch. Screen
replacement receives the same preloaded cue on its next event. Clearing
controls retains the manager's feedback configuration. Accepted close stops
effects after saving and blocks later press feedback.

The current [presentation view](../content/runtime.md#frontend-press-feedback)
is independent of the retired `ui.click` gameplay behavior and `ui-click-v1`
feature. The frontend tests cover rejection of the retired interface.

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

The checks use synthetic audio and SDL dummy output. They measure mixer output,
cue routing and caching. Native sample, mix and latency parity require separate
measurements.
