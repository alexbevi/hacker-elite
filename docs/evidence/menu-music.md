# M10d1 selected menu music

The selected org.hackerelite.base:menu.music provider now drives Resources and
AudioOutput through staged commands. Lua owns request/enabled state, track order,
index and default gain/repeat. C++ validates and executes complete commands. The
installed probe exercises base/custom providers; the normal frontend remains
silent pending M10d2. No effect requests or persisted audio settings are added.

## Native and source evidence

Read-only Ghidra checks on 2026-11-04 verified `/Users/alex/Uplink.gpr` through
manager status/instances, PID 9614's Uplink.rep handles and live MCP project,
metadata/options and idle analysis state. The exact program is
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, 6,710 functions.
Imported and fresh on-disk SHA-256 both equal
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Decompilation/disassembly reports revision `1792877132011:770c9b27:3` without
unsaved changes. Doctor's basename/qualified-program mismatch remains; explicit
MCP identity supplies the actual program. No annotations or native runtime state
were changed.

- Init_Music 0x080fdff0 sets player volume 20 and adds bluevalley, serenity,
  mystique, a94final, symphonic and myst2 to main, under music/ with .uni suffix.
  SgPlaylist_AddSong 0x08173100 reaches SgPlaylist::AddSong 0x08173fa0, then
  LList<char*>::PutData 0x08055eb0 calls PutDataAtEnd. Order is append order.
- SgPlaylist_Play 0x08173040, with no current playlist, records it, sets index
  to -1 and calls NextSong. A request for the same current playlist does nothing.
  SgPlaylist_NextSong 0x08172ea0 increments, wraps by list size, opens the archive
  resource and plays it. A missing playlist returns without playback.
- SgUpdate 0x08172f40 advances the current playlist only when SgModFinished
  0x08173590 reports finished. That function is false before initialization,
  true with no current module, otherwise tests Mix_PlayingMusic == 0.
  SgPlayMod 0x08173630 stops before loading and calls Mix_PlayMusic with -1.
  Normal module EOF therefore repeats the current song rather than advancing.
- musicVol 0x081734b0 uses FILD on playerVolume, divides by the float 20 at
  0x08198488, multiplies by the double at 0x081d5a40 and uses FISTP with x87
  rounding control set toward zero. Raw constants are 0000a041 and
  5555555555555540, respectively. The latter is 85.33333333333333, despite the
  decompiler's rounded 85.333336 display. At volume 20 the mixer value is 85,
  so default gain is exactly 85/128. Unused fade-volume arithmetic is not ported.
- SgPlaylist_Stop 0x08172d80 stops music and clears current/requested playlist,
  current song, request time and index. GenericOptionsInterface::ChangeOptionValue
  0x080e9ca0 stops on sound_musicenabled == 0 and requests main otherwise.
  A different-playlist request/four-second fade exists but is outside this slice.

[The source record](../source-revisions/2026-11-04-menu-music.json) checks
AudioManager and menu_music.h at clean source HEAD
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The source records pending intent and
starts on update, before first draw when integrated. It preserves intent while
disabled, resets index on disable, skips unready/active playback and advances
only when the owned looping stream is inactive. The selected default preserves
that supported source model. It does not implement native Options or native
immediate request timing. Source tests were inspected, not executed here.

Native failed loads may be retried by later idle updates. Source propagates a
Common::Error that stops its run. Standalone stops/cancels the music owner and
reports one sanitized error. It becomes inert; retry requires a fresh owner.
No native automatic retry, multi-playlist fade or generic playlist registry is
claimed. [Base provenance](../../packs/org.hackerelite.base/provenance/menu-music.json)
records the rule/host/state mapping. No ScummVM playlist manager or mixer is copied.

## Policy, mechanism and content identity

MenuMusicPolicy validates menu-music-v1, null state schema and exactly three
nil-result exports: request(), enabled(boolean), update(boolean, boolean).
It creates one transient selected VM through ContentSet::activate. The only
host grants are music_start(string, number, boolean) and music_stop(), both
returning nil. At most one command may be staged in an invocation. Module-time
calls, invalid paths/gain/types, multiple commands, bad results, budget errors or
cancellation discard the staged command and close that provider. Every successful
export must explicitly return nil; falling off the function returns no value.
There is no default fallback after custom failure.

The default Lua rule owns all six resource names and the 85/128 gain. No C++
playlist/index/enabled rule duplicates it. Repeated request or enabled sync
preserves playback; disabling stops and resets index while retaining source
intent; re-enable starts bluevalley on update. Ready=false or finished=false
emits no start. Custom providers may choose another resource/gain, one pass,
no playback or different request behavior through the same checked command API.
Those changes are extension behavior, not native parity.

MenuMusic executes a completed command after the VM returns successfully. Start
stops old music before resource lookup, validates through existing Resources and
AudioOutput and publishes selection only after success. Resource/device failures
cancel the owner and stop music without affecting effects. Cancel/destruction is
idempotent, so an already-cancelled owner cannot later stop newer playback. The
caller owns/pumps AudioOutput independently; resources/output outlive MenuMusic.

MusicRepeat::forever is an explicit mechanism request. At decoder EOF it rewinds
retained input and keeps the SDL stream/provider selection. It does not flush
between passes, choose another track or reopen resources. One-pass playback
remains the default for other C++ callers. Decoder block-tail silence and DSP
reset behavior from M10a remain; sample-accurate native loop seams are unverified.

Base 0.32.0 and runtime org.hackerelite.lua-5.5.1.v32 add this host/feature contract.
Script API 1, wire versions and transient state-schema rules are unchanged.
Older gameplay identities reject read-only; translation-only edits remain
independent of gameplay. The new resolved base SHA-256 is
`5cc061758c16c4b3301404f4d413a13bdd7d67be92a9fefc2160103a4b381fce`.
Existing examples/fixtures only advance their exact base dependency pins.
No catalogs, display strings or persistent Lua state transport are introduced.
Resource keys are not translated labels or pack-file contributions. Pack
selection remains separate from retail resource precedence.

## Checks and limits

The [driver](../../tests/menu_music.py) creates original UN05 content in synthetic
nine-archive datasets and explicit replacement packs. The
[C++ contract](../../tests/menu_music.cpp) checks native order/wrap/gain, gates,
repeated request/enable, disable/reset, cancellation, stage-then-error, wrong
results/feature/signature/schema, invalid host input and instruction budget.
Real SDL dummy playback checks fresh nonzero PCM after the finite fixture's
first pass while its resource file is unavailable, preserving the same selection.
External stop advances; disable/re-enable restarts first. Failures latch without
retry/default fallback. A cancelled old owner's destruction preserves newer music.

The installed probe runs silently through logical-device gain zero, separate
from the selected stream gain. This uses the official
[SDL device gain contract](https://wiki.libsdl.org/SDL3/SDL_SetAudioDeviceGain).
Base/custom/silent selection and finite/infinite outcomes are observed through
the same executor. Bounded fixture previews do not prove whole retail song behavior. [Progress](../../PROGRESS.md) records exact current
build/install checks and the compatibility test.

No retail assets, personal profiles or settings are used. Local tests use Intel
macOS and SDL dummy audio; configured CI is not an executed Linux/Windows result.
Physical playback/listening, native mix/loop-seam/timing parity, hotplug and
minimum compilers remain unverified. Frontend wake/lifetime wiring, effect policy,
volume/mute/settings persistence and native multi-playlist fades remain separate.
