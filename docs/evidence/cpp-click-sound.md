# C++ shared-control clicks

L1d19 moves click configuration into [ClickSound](../../src/audio/click_sound.cpp).
The fixed sample is sounds/mouseclick.wav at exact native 32/128 gain. No
ContentSet or VM is involved. The audio-content CMake target no longer links the
content runtime. [Four source paths](../source-revisions/2026-11-09-cpp-click-sound.json)
record the read-only comparison; no new source implementation was copied.

## Native reference

Read-only recovery on 2026-11-09 verifies project /Users/alex/Uplink.gpr and exact
program /Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000, analyzed and
idle with 6,710 functions. Imported and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Function reads retain saved revision 1792877132011:770c9b27:3, unsaved false.
Manager status/instances identify Ghidra 12.2, MCP 7.0.0 and ready PID 9614.
Doctor retains its known basename/qualified-program mismatch; exact-path project,
metadata, options, analysis and decompilation reads succeed. No native execution,
Ghidra annotation or binary change occurred.

| Qualified Linux anchor | Observed contract |
| --- | --- |
| mouse 0x08051640 | Ignore input after App::Closed. Left down dispatches the hit button's MouseDown; left up unclicks before the hit button's separate MouseUp. |
| button_click 0x08053840 | Call EclClickButton, open sounds/mouseclick.wav through RsArchiveFileOpen, then SgPlaySound with the filename as cache key. |
| EclClickButton 0x08178030 | Return early if already clicked. That does not return from button_click; repeated down callbacks still request sound. |
| EclRegisterDefaultButtonCallbacks 0x081776f0 | Record separate draw/up/down/move callbacks; control-specific overrides determine which down callbacks use button_click. |
| SgPlaySound 0x08173680 | Skip before sound initialization. Cache WAV chunks by filename; skip failed WAV loading. Set chunk volume 32, play any available channel once with zero loops. The bool argument is unused here. |
| SgInitialise 0x081737a0 | Open 22050-Hz signed-16 stereo audio, allocate sixteen channels and reserve one. |

The source ButtonManager sets pressed state before requesting mouseclick, including
repeat presses. Its AudioManager preloads named effects once and skips unavailable
entries. This slice retains that adapter: failed loading needs a fresh ClickSound
owner to retry, whereas native SgPlaySound may retry on a later click. Exact float
32/128 replaces the source's approximate 64/255 mixer representation. Existing
AudioOutput owns the fifteen-voice budget, no stealing, decode/cache, SDL stream
sample/master gains and UI-independent feeder. Those mechanisms are unchanged.

## Current ownership

ClickSound prepares the fixed sample through Resources/AudioOutput once and
reports Ready or Unavailable. It performs no resource lookup during play.
Missing/corrupt data yields no voice, even if an older cache entry still exists;
repair does not revive that unavailable owner. Preparation cancellation rejects
before sample loading/replacement and preserves existing clicks, effects and music.
Output outlives this noncopyable owner. Its destruction does not stop unrelated
playback; Frontend owns dispatch/accepted-close cancellation after preparation.

ButtonManager feedback runs after identity-checked pressed state, including
repeated presses. Hover/release, activation and stale controls add no click.
clear preserves the feedback binding. Frontend binds the current manager before
event dispatch, preserving passive/overridden down callbacks across screen changes,
Desktop and modal controls. Accepted close stops effects after required saving
and blocks later feedback. One frontend diagnostic reports unavailable click data;
that optional failure does not prevent gameplay or start a per-frame retry.

Retire ui.click, ui-click-v1, scripts/click_sound.lua, configure() and the
click_sound host under base 0.93.0/runtime v93. Six providers remain: four game
rules/data and two mixed controllers. Required-feature/replacement requests reject
before startup/writes; installed content omits the script. API 1 and saved fields,
schemas and wire formats stay fixed. v92 sessions reject unchanged without a
converter; translations preserve gameplay identity. No catalog, game rule or
persistent provider state is added. [The pack guide](../CONTENT_PACKS.md#l1d19-c-click-feedback)
records this retirement. [M10d3 evidence](click-sound.md) describes the historical
selected API, superseded here.

## Checks and limits

[The contract](../../tests/click_sound.cpp) checks real dummy postmix quarter gain,
sample/master products, independent voices, invalid-gain rejection, shared pool
exhaustion and owned playback after the loose sample disappears. Real missing and
corrupt samples remain unavailable after repair while unrelated effects/music
survive. Preparation cancellation preserves existing playback; a fresh owner
retries repaired data. Control/frontend checks retain pressed-state ordering,
repeats, stale identities, clear, passive controls, New User/Return transitions
and accepted-close feedback guards.

[The driver](../../tests/click_sound.py) removes only the fixture's archived click
copy so real missing-file tests cannot fall back to it. Live app checks cover the
fixed sample, one unavailable diagnostic, continued startup and retired feature/
target rejection without profile/preferences changes. [historical slice log](../STATUS.md#historical-checks) records exact
build/install/check commands and tested backends. Synthetic PCM and Cocoa checks
do not prove physical playback/listening, native sample/mix/latency, every retail
variant or Linux/Windows parity. Tutorial execution and persistent recurring
custom gameplay remain separate work.
