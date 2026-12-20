# Audio refill during UI stalls

## Report and reproduction, 2026-11-09

The user reported music skipping during the intro after creating an agent.
At standalone revision `0fbf22d`, AudioOutput queued about 100 ms of input and only
refilled from Frontend's UI-thread update. Drawing, screen preparation and
loading share that thread. A long frame can exhaust the queue even though the
SDL playback device continues running.

The added audio-output contract starts an original synthetic looping UN05 tone,
then deliberately omits update calls for 800 ms. After the first 300 ms, it
observes the next 500 ms of SDL postmix output. It requires at least three
buffers containing signal and no wholly silent buffers. The original code
fails with `Music underruns while the UI thread is stalled`; the corrected
implementation passes on both SDL dummy audio and macOS CoreAudio.

This establishes an actual starvation path and its correction. It does not
measure which individual intro frame caused the user's audible symptom. No
native game rule, playlist, gain, track bytes or decoder math changes. The
[native/source audio evidence](audio-output.md) remains the behavioral reference;
this fix changes the standalone scheduling mechanism and needs no new native
policy recovery or pack/API identity.

## Ownership and scheduling

AudioOutput owns one refill thread. While playback is running with at least
one bound stream, it services bounded 100-ms source queues every 10 ms. With
no streams it sleeps until music or an effect starts, or shutdown begins.
Muted streams still drain. Public commands, synchronous update and worker
refill share one mutex, including MikMod's process-wide owner and effect cursors.
SDL's audio thread still only consumes/converts/mixes streams. The worker never
accesses Lua, game state, fonts, rendering or resource lookup. Resource loading
and playback selection stay with their existing control-thread owners.

SDL documents [queue insertion](https://wiki.libsdl.org/SDL3/SDL_PutAudioStreamData)
and [input queue queries](https://wiki.libsdl.org/SDL3/SDL_GetAudioStreamQueued)
as callable from any thread. No SDL stream callback is added, avoiding callback
lock ordering with control commands. The output worker sleeps while paused;
teardown signals it and joins before releasing streams, decoder or device.

A worker exception stops refill and is retained for control-thread update/start
to rethrow. The frontend then follows its existing failure/unwind path. There is
no silent default provider or background exception termination. Synchronous
replacement failures keep their existing stop/preserve behavior.

The queue/wake intervals remain standalone scheduling choices. OS scheduling or
long operations holding the audio mutex can still delay refill; this does not
promise hard real-time output. UI rendering/loading no longer owns the refill
deadline. Native physical-buffer, resampler and audible parity remain separate.

## Verification

The existing audio contract also retains overlap/resampling/gain, paused pool,
replacement/failure, mute/drain, stale handle and repeated teardown checks.
Frontend music, selected playlist policy, preferences, intro/boot and default
startup checks cover the owners above it. Public tests use synthetic inputs;
retail archives and the original checkout remain unchanged.
