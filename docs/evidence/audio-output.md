# M10c SDL device and mixing ownership

AudioOutput composes the existing effect cache/cursors and UN05 decoder with
one owned logical playback device. SDL resamples and mixes bound streams. The
installed audio probe can preview both inputs for at most three seconds. The
application frontend remains silent until selected audio policy and event-loop
integration land. Native infinite playback and playlists are not implemented here.

## Native and source evidence

Read-only Ghidra checks on 2026-11-04 verified `/Users/alex/Uplink.gpr` through
manager status/instances, PID 9614's Uplink.rep handles and live MCP identity.
The exact open program is `/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base
0x08048000, 6,710 functions, analyzed and idle. Program Information and fresh
on-disk executable SHA-256 both equal
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function reads report saved revision `1792877132011:770c9b27:3`, no unsaved
changes. Manager doctor still reports the basename/qualified-program mismatch;
explicit MCP project/metadata/options/analysis reads prove the actual program.
No Ghidra mutation or native runtime execution occurred.

Fresh decompilation establishes these native boundaries:

- SgInitialise 0x081737a0 initializes audio, opens 22,050-Hz signed-16 stereo
  with a 512-frame request, then allocates sixteen channels and reserves one.
  Failure to initialize/open returns before the initialized state is set.
- SgShutdown 0x08173770, when initialized, stops music, halts all effects and
  closes audio. This is an ownership/order reference, not an SDL3 API contract.
- SgPlayMod 0x08173630 stops the previous module before loading, applies musicVol
  only on success and requests infinite playback. SgStopMod 0x081735c0 halts,
  frees and clears the module. A failed replacement leaves old music stopped.

[The four-path source comparison](../source-revisions/2026-11-04-audio-output.json)
checks audio.cpp/.h and the source sounds/music tests at unchanged clean HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. Source tests cover overlap, active
volume/mute, selective sample replacement, voice exhaustion and teardown while
unowned music continues. They were inspected, not executed here. Standalone
owns its device and uses SDL3 streams, retaining the recovered failure/ownership
contracts without importing a ScummVM mixer, stream adapter or callback framework.
[M10b evidence](wav-effects.md) supplies the effect gain and request anchors;
those game-policy defaults remain deferred.

## SDL ownership and scheduling

The pinned SDL 3.4.18 [OpenAudioDevice contract](https://wiki.libsdl.org/SDL3/SDL_OpenAudioDevice)
creates a logical device. [Bound streams](https://wiki.libsdl.org/SDL3/SDL_BindAudioStreams)
are mixed and their output formats follow that device. Requested format/rate is
a preference, not a hardware guarantee. AudioOutput requests native-reference
22,050-Hz s16 stereo by default, but does not force native physical buffer timing.
Explicit rate/device options support platform setup and checked failure testing.
The supported music decode/requested device rate is 8,000..65,535 Hz. Effect
input retains the WaveSample rate range, including 96,000 Hz.

AudioOutput retains its own SDL audio subsystem reference and starts paused.
It reserves the process-wide MikMod owner for its lifetime, so a second
AudioOutput rejects without disrupting the first.
It owns a separate stream for each of the same fifteen effect slots and one
music stream. Control-thread update decodes/refills at most 32 blocks of up to
512 source frames per stream per call. Each input queue targets 100 ms at that
source's rate. Data is copied into SDL-owned queues before binding on initial
play. [Queued bytes](https://wiki.libsdl.org/SDL3/SDL_GetAudioStreamQueued) refer
to source input; no guessed conversion ratio is used to decide output completion.
The queue target is a standalone latency/memory choice, not a recovered native
buffer duration or total heap bound. Callers must update frequently; long stalls
can underrun and produce silence. Event-loop scheduling remains integration work.

No game state, script, resource lookup or decoder runs on the SDL audio thread.
SDL owns streamed conversion, resampling and mixing. Effect samples preserve
original format/rate at input; music decodes s16 stereo at the selected source
rate. [Gain](https://wiki.libsdl.org/SDL3/SDL_SetAudioStreamGain) is a validated,
finite 0..1 mechanism input, independent for effects/music and applied to active
as well as new streams. Zero mutes while cursors still advance. Initial unity
gain is a mechanism default; native quarter sample gain and player-volume mapping
must come from selected policy, not a duplicate C++ rule.

EffectEnd::retainUntilDrained extends the M10b cursor API for device consumers.
After decoded EOF, the effect keeps its logical slot and shared PCM. The stream
is [flushed](https://wiki.libsdl.org/SDL3/SDL_FlushAudioStream) once; only zero
queued input plus zero available output releases it. This prevents premature
slot reuse while resampled output is pending. Default device-free reads retain
their existing immediate-release behavior. Music uses the same drained-output
completion boundary and currently plays one pass. Controls/query completion
require update; no completion callback enters engine state.

Valid cache replacement cancels only the replaced key's streams. Invalid sample
preparation retains old streams; invalid music replacement first stops old music.
Creation/bind/queue/flush failures throw and stop the affected playback without a
fallback to old/default audio. Allocation/device failures are not injected at
every call site; tested failures are invalid device/backend and corrupt replacement.
Already-submitted device buffers cannot be recalled by stopping an input stream.

[Stream destruction](https://wiki.libsdl.org/SDL3/SDL_DestroyAudioStream) drops
pending data and unbinds. Teardown pauses, synchronously detaches any observer,
stops music/effect streams, closes only the owned logical device and releases
only its subsystem reference. Borrowed deviceId supports platform/postmix
observation; callers must never close it or access VM/game state from a callback.
Observer storage must outlive AudioOutput. The production owner installs no
callback. Tests use SDL's [postmix observer](https://wiki.libsdl.org/SDL3/SDL_SetAudioPostmixCallback),
which runs on SDL's thread and has a documented replacement barrier.

## Verification boundary

The [synthetic driver](../../tests/audio_output.py) uses authored WAV/UN05 fixture
builders. The [C++ contract](../../tests/audio_output.cpp) opens a real SDL dummy
logical device and observes float postmix samples. It checks two overlapping
resampled effects, live gain/mute, channel order, music/effect coexistence,
independent stop, failed/selective replacement, drained one-shot completion,
paused full-pool retention, stale handles and invalid gain/device/backend errors.
It checks callback counts stop after destruction while another logical device
and external subsystem reference remain valid, then repeated create/play/destroy.
No real sound or user assets are required. SDL retains normal vendor build flags;
project wrappers and MikMod are instrumented by the sanitizer preset.

The installed probe runs outside the checkout with --silent and dummy audio;
JSON reports driver and whether each input finished before the three-second cap.
A long track can validly report music_finished=false when the preview expires.
This is a bounded preview, not a promise to play every file to completion.
CLI backend failure returns an error; the engine does not substitute dummy audio.

[historical slice log](../STATUS.md#historical-checks) records exact build/install/check results. Only Intel
macOS with SDL dummy audio is tested locally. Configured Linux/Windows/macOS CI
is not a recorded remote run. No physical device, listening, native resampler,
clipping/mix parity, hotplug, callback timing, underrun recovery or full M10
acceptance is claimed. No retail inputs were used in this slice. No new dependency,
Lua host API, behavior, catalog, save schema or gameplay identity changes. Next
is selected audio request/playlist/gain policy and live frontend integration;
audible/native and other-platform acceptance remain separate.
