# M10d4a initial connection sounds

Historical implementation record: L1c8 [moves cue policy into C++](cpp-initial-loading.md)
and retires these Initial presentation hosts. Earlier versioned results remain below.

The selected initial-loading rule now stages preloads and one-shot sound requests.
Default Lua selects the server-arrival, accepted-digit, ringout and pickup cues
with native quarter gain. Frontend consumes accepted commands through the same
AudioOutput cache and fifteen voices used by clicks. Gateway/boot effects and
saved audio settings remain later slices.

## Native and source evidence

Read-only checks on 2026-11-04 verified /Users/alex/Uplink.gpr and live program
/Linux/uplink.bin.x86, x86:LE:32:default, gcc, base 0x08048000, 6,710 functions,
analyzed and idle. PID 9614 holds Uplink.rep files. Imported and fresh disk SHA-256
both equal `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances/doctor were checked. Doctor retains its basename/qualified
path mismatch; explicit live MCP project, metadata, options and analysis establish
the responding program. Function reads report saved revision
1792877132011:770c9b27:3 without unsaved changes. No annotations or executable
runtime state were changed.

- ScriptLibrary::Script31 0x080609d0 requests sounds/newmail.wav after registering
  server/lock arrival movement, before its next 800-ms timer. A later invocation
  creates the dialler for 234.773.0.666.
- PhoneDialler::DialNumber 0x0807d460 resets last-update and index to zero.
  UpdateSpecial 0x0807cfa0 gates UpdateDisplay on truncated elapsed time >109.
  Disassembly sets x87 rounding toward zero before FISTP, then compares against
  0x6d and skips on JLE. The existing integer-clock cadence mapping is retained.
- UpdateDisplay 0x0807cc60 skips bytes outside 1..9, highlights the accepted key,
  sets the prefix caption and requests sounds/N.wav. Repeated digits request again;
  separators and zero produce no digit sound. Completion uses an additional
  eligible pass and runs Script92 for this next-scene mode.
- Script92 0x0805cc80 registers the diagonal link and acknowledgement caption,
  requests ringout.wav and installs the 900-ms continuation. Script32 0x0805fce0
  calls Game::NewGame, requests phonepickup.wav, then removes the menu controls.
- SgPlaySound 0x08173680 caches by filename, skips failed loads, sets chunk volume
  32/128 and requests zero loops. Its bool argument is unused, so ringout's false
  argument does not make it loop or change its gain.

[The source record](../source-revisions/2026-11-04-loading-sounds.json) checks
FirstTimeLoadingInterface, PhoneDialler and AudioManager at clean source HEAD
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Source server arrival plays newmail;
dialler updates play accepted digits only; acknowledgement plays ringout; the
following phase plays pickup before requesting the public server. Source preloads
its full effect set at app startup. Standalone preloads the twelve initial/digit
samples on accepted initial entry, before the normal first loading draw. Native
failed loads may be retried; the source preload model and standalone unavailable
cache do not retry each cue.

Native Script32's world creation is not moved into this UI flow. The supported
standalone model still creates/publishes a session after gateway selection. No
world/profile changes are added by sound requests. Default cue order and eligible
phase timing are recovered contracts; exact device latency and call interleaving
within presentation publication are not claimed.

## Policy and mechanism

The existing org.hackerelite.base:onboarding.initial-loading provider declares
initial-loading-sounds-v1, which requires initial-loading-v1. It retains transient
start/advance() -> nil exports. This context adds cache_sound(string) -> nil and
play_sound(string, number) -> nil; gateway contexts do not receive those grants.
Lua owns resource keys, gain and when each cue is requested. C++ owns validation,
queue publication, resource loading and voice/device lifetime.

Commands accept canonical relative resource keys up to 1,024 bytes. Gain is a
finite Lua float 0..1. Each invocation can stage at most sixteen sound commands;
at most sixty-four accepted commands may remain undrained. Only a successful
nil-result export and presentation publication append the staged commands.
Invalid inputs/results, feature denial, budget errors, queue overflow and
cancellation publish no new audio. Failure/cancel clears undrained requests.
No audio resource/device work runs within a Lua host call or on SDL's callback.

Frontend drains initial-entry preloads and each update's accepted requests before
consuming the public-server handoff. A queued request discarded by Return is not
replayed on login. Already playing one-shots belong to the shared output and can
finish across screen destruction. Accepted close stops all effects after saving.
Missing/corrupt samples skip without stopping animation; a summary reports new
unavailable keys in that batch. Runtime device failures remain checked errors.

EffectPlayback reuses existing samples without replacement, preserving active
click/other voices. It bounds distinct preparation keys to the existing 256-entry
cache limit, attempts each once and distinguishes Ready, Playing, Unavailable and
NoVoice. Unavailable attempts remain disabled for that owner even if a file later
appears. New owners can retry. First-use custom play may prepare lazily; default
Lua stages all twelve preloads. A full shared pool skips without stealing; music
and per-sample/master gains remain independent. Resources precedence stays
separate from pack selection, with no pack-relative audio contribution format.

Base 0.34.0/runtime org.hackerelite.lua-5.5.1.v34 add these grants. API 1, save wire
versions and catalog compatibility remain fixed. Resolved base gameplay SHA-256
is `04969d175a565a93e3358c92a934b69624575a8c71018c5b0cbf097efc4d6c7e`.
Older gameplay identities reject read-only. No display strings, persisted command
queue or provider-state transport are added. [Base provenance](../../packs/org.hackerelite.base/provenance/loading-sounds.json)
records the mapping.

## Checks and limits

The [driver](../../tests/loading_sounds.py) authors WAVs, UN05 music, frontend
artwork and replacement packs. Its [contract](../../tests/loading_sounds.cpp)
traces native/default preload and cue order, strict timer equality, digit filtering,
late-frame behavior, transactional failure, bounded queues and cancellation.
Shared playback checks cover reuse without stopping a live sample, owned PCM,
exact gain products through SDL dummy postmix, pool exhaustion without stealing,
music independence and unavailable-key bounds/retry suppression.

Frontend checks consume preloads, execute one cue per accepted phase/digit,
preserve pickup across About handoff and discard a queued cue on Return. The
installed app checks automatic first-time startup, custom/silent/unavailable
providers and sanitized failures. The shared login fixture now supplies these
authored sounds; cloned default-number fixtures explicitly declare the new feature.
[Progress](../../PROGRESS.md) records exact builds, installation and old-save checks.

Runtime checks use synthetic resources and disposable storage. Physical playback,
listening, native sample/mix/latency parity, long scheduling stalls and other
platforms remain unverified. No native executable was run. Gateway/boot effects,
other UI sound consumers and persisted volume/mute settings remain M10 work.
