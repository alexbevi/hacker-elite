# C++ menu music

L1d18 moves the fixed main-music owner into [MenuMusic](../../src/audio/menu_music.cpp).
It has no ContentSet or VM dependency. The selected command-policy class and
music-start/stop host interface retire. Resources/AudioOutput keep loading,
decoding, retained input, repeat/refill, effect voices and master gains.
[Three source paths](../source-revisions/2026-11-09-cpp-menu-music.json) record the
read-only comparison; no new ScummVM implementation was copied.

## Native reference

Read-only recovery on 2026-11-09 verifies `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000, analyzed state.
Imported and disk SHA-256 agree on
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Reads retain saved revision 1792877132011:770c9b27:3, unsaved false. Manager
status/instances identify Ghidra 12.2, MCP 7.0.0 and ready PID 9614. Doctor keeps
its known basename/qualified-program mismatch; exact-path reads work. No native
execution, Ghidra annotation or binary change occurred.

| Qualified Linux anchor | Recovered contract |
| --- | --- |
| Init_Music 0x080fdff0 | Set player volume 20, create main, add bluevalley/serenity/mystique/a94final/symphonic/myst2 in that order. Both debug branches use the same sequence. |
| SgPlaylist_AddSong 0x08173100 / SgPlaylist::AddSong 0x08173fa0 / LList<char*>::PutData 0x08055eb0 | Copy the path into the list; PutData delegates to PutDataAtEnd. Init call order is playback order. |
| SgPlaylist_Play 0x08173040 | With no current playlist, set it, initialize index -1 and select next. A request for the current playlist does nothing. A different playlist has separate fade behavior. |
| SgPlaylist_NextSong 0x08172ea0 | Increment, wrap by list size, open the resource and play; store its path as current song. |
| SgUpdate 0x08172f40 / SgModFinished 0x08173590 | Advance the current playlist only when the initialized mixer reports no playing module. Uninitialized state reports unfinished. |
| SgPlayMod 0x08173630 | Stop old music before loading. Set mixer volume and call Mix_PlayMusic with -1, so normal EOF loops the current module. |
| musicVol 0x081734b0 | Load integer player volume, divide by 20.0f, multiply by the stored double and truncate with x87 FISTP under control 0x0c00. At volume 20, mixer value is 85 of 128. |
| SgPlaylist_Stop 0x08172d80 / GenericOptionsInterface::ChangeOptionValue 0x080e9ca0 | Stop and clear playlist/song/request/index state. Music option off stops; on requests main. |

The raw gain constants at 0x08198488 and 0x081d5a40 read as 0000a041 and
5555555555555540: 20.0f and double 85.33333333333333. Fresh volume disassembly
confirms truncation, not the decompiler's rounded decimal approximation. The
standalone keeps exact float gain 85/128. Different-playlist/four-second fade
and native retry after failed loading remain outside the supported main-only
owner. [Earlier evidence](menu-music.md) records the original adaptation; its
selected-provider/command API is historical.

## Standalone owner and retained adapters

MenuMusic keeps one pending request, enabled flag and next-track index. Repeated
requests or enabled synchronization retain playback. Disable stops, clears the
selection and resets the index while retaining intent. Re-enable starts the first
track on the next eligible update. The already-constructed AudioOutput supplies
readiness; no separate caller-supplied ready/finished booleans or Lua policy remain.
Only an inactive music stream advances the playlist. Ordinary EOF rewinds retained
bytes in the existing stream without reloading/reselection.

Selection publishes only after resource lookup and playback start succeed.
Missing/corrupt resources close the owner, stop music and clear selection; repair
alone cannot retry. Effects remain active. Cancellation is observed once; clearing
the token cannot revive the owner. Already-cancelled preparation leaves existing
playback untouched, and destruction after cancellation cannot stop newer music.
Resources/output outlive their control-thread owner. Explicit retry needs a fresh
owner. This retains the supported source's deferred request, disabled intent and
inert-error adapters; native immediate requests/automatic load retry are not claimed.

Frontend still prepares music before first draw and retains its device/owner
across loading, onboarding, boot, Desktop and logoff. Preferences synchronize
fixed enabled state and independent master gains. Accepted close cancels after
required saving. The existing feeder remains independent of UI progress; decoder
block-tail/DSP reset, stream budgets and resampling are unchanged. This slice
adds no gameplay rule, persisted provider state or catalog text.

Retire menu.music, scripts/menu_music.lua, menu-music-v1, three exports and two
hosts under base 0.92.0/runtime v92. Seven providers remain: four game rules/data,
one pending C++ click service and two mixed cases. API 1 and saved fields/schema/
wire formats stay fixed; v91 identities reject unchanged without conversion.
Catalog-only translations remain compatible. [The pack guide](../CONTENT_PACKS.md#l1d18-c-menu-music)
records the retired contract. Installed content omits the script.

The installed music probe now takes only resource variant/directory. It uses the
same C++ owner and reports selection/finished state; provider/gameplay-digest fields
retire. Device gain zero keeps this validation probe silent without changing the
observable native track gain. ICU/content packs are no longer probe inputs.

## Checks and limits

[Core music checks](../../tests/menu_music.cpp) use real Resources/AudioOutput for
order/wrap, deferred/disabled/repeated request, exact gain/repeat, retained-byte
looping while the source file is unavailable, explicit finish, disable/reset,
missing/corrupt failures, no retry after repair and scoped cancellation. A separate
live effect survives music failure/cancellation. [Frontend/app checks](../../tests/frontend_music.py)
cover first draw, idle repeat, screen/close lifetime, real startup/later resource
failure, audio teardown and retired feature/target rejection without writes.
The fixture's music archive is intentionally empty for genuine missing-song checks;
loose-file removal alone would correctly fall back to its archived copy.
[Preference checks](../../tests/audio_preferences.cpp) retain native/master gain
products, mute/disable, independent effect state, saved controls and strict retry.
Retired custom gain/suppression/VM error cases are removed.

[historical slice log](../STATUS.md#historical-checks) records exact checks and observed backends. Dummy PCM and bounded
fixtures do not prove physical playback/listening, native song/loop-seam/mix timing,
hotplug, every retail variant or other-platform parity. No general playlist/fade
registry, arbitrary music pack API or persistent gameplay state is introduced.
