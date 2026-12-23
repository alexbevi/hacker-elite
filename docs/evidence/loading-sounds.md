# Initial connection sounds

The [initial view](../../packs/hacker-elite/src/ui/screens/initial_loading.lua)
chooses cache requests, cue timing and gain. The host owns playback.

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

Standalone preloads twelve initial/digit samples before the first loading
draw. Accepted digits request their cue; acknowledgement requests ringout and
the next phase requests pickup. Native failed loads can retry; the standalone
unavailable cache does not reopen a sample on every cue.

Native Script32's world creation is not moved into this UI flow. The supported
standalone model still creates/publishes a session after gateway selection. No
world/profile changes are added by sound requests. Default cue order and eligible
phase timing are recovered contracts; exact device latency and call interleaving
within presentation publication are not claimed.

## Policy and mechanism

The [sequence API](../content/runtime.md#connection-sequences) validates WAV
keys and integer gain percentages. Each call stages up to sixteen commands.
Up to sixty-four accepted commands may remain undrained. Failure or cancellation
clears the queue. Requesting a cue performs no device I/O inside Lua.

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

The [Lua test](../../tests/lua/ui/screens/connection_test.lua) checks the
preload order, digit sounds, ringout and pickup.

## Checks and limits

The [driver](../../tests/loading_sounds.py) authors WAVs, UN05 music and frontend
artwork. Its [contract](../../tests/loading_sounds.cpp) checks cache requests,
cue order and gain, timer equality, late frames and cancellation.
Shared playback checks cover reuse without stopping a live sample, owned PCM,
exact gain products through SDL dummy postmix, pool exhaustion without stealing,
music independence and unavailable-key bounds. Dummy playback does not
establish audible output, physical latency or native mixer parity.
