# M10d5 saved audio settings

Application preferences now store independent music/effects volumes, global mute
and music enable. Frontend applies them before its first music request, including
an explicit login startup override. The installed preferences probe can inspect
or change them without retail assets. Login provides an [Options screen](#options-screen).

## Evidence and defaults

Read-only checks on 2026-11-04 verified live /Users/alex/Uplink.gpr and exact
/Linux/uplink.bin.x86, x86:LE:32:default, gcc, base 0x08048000, 6,710 functions,
analyzed and idle. Imported and fresh disk SHA-256 both equal
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances/doctor were checked. Doctor still reports the known
basename/qualified-program mismatch; explicit MCP project, metadata, options and
analysis verify the responding program. Reads use saved revision
1792877132011:770c9b27:3, unsaved false. No native execution or annotations changed.

- Options::CreateDefaultOptions 0x080fb980 creates missing sound_musicenabled as
  1, visible and editable. Its recovered sound option is the music enable toggle.
- GenericOptionsInterface::ChangeOptionValue 0x080e9ca0 writes that option, calls
  SgPlaylist_Stop when zero and requests main otherwise. [Music evidence](menu-music.md)
  records the stop/index reset and native 85/128 track gain.
- SgPlaySound 0x08173680 retains the native quarter chunk gain and one-shot
  playback. This is a sample gain, independent of the new user master volume.

Global mute preserves the active music channel. Disabling music stops it and
resets its index; music/effects volume remain separate settings. These standalone
preference mechanisms do not implement the native Options screen.

The inspected UplinkEngine file differs from its captured baseline for checked
exit/controller updates; its audio synchronization code is unchanged. Inherited
engine/base/mixer paths were outside that inventory, so their dated comparison
uses the recorded baseline commit.

These source master controls are distinct from native per-track/per-effect gains.
Standalone now uses the source 192/256 master defaults, replacing the temporary
unity frontend masters from M10c/d. The AudioOutput mechanism still defaults to
unity for direct callers. Native options-file import remains unsupported.

## Storage and application

Preferences retains bounded strict UTF-8 JSON, alias/type checks, staged write,
freshness recheck and same-filesystem publication. See the
[first-time transport](firsttime-preferences.md) for its single-writer and durability
limits. A v1 record reads unchanged with default audio values. First-time-only
writes retain v1. An explicit audio write upgrades a valid v1 record to v2;
subsequent field-specific writes preserve the other fields. Unknown or malformed
records never default or get overwritten.

```json
{
  "format": "hacker-elite.preferences.v2",
  "game_firsttime": null,
  "audio": {
    "music_volume": 192,
    "effects_volume": 192,
    "muted": false,
    "music_enabled": true
  }
}
```

V2 has exactly these three top-level and four audio fields. Volumes are integers
0..256 and controls are booleans. Null first-time means unset, so writing audio
before a first launch does not invent a startup decision or scan profiles. V1
still requires a boolean first-time flag. Unchanged explicit values do not write.
Reads and writes stay independent of session, gameplay/content and retail data.

Frontend reads one preference snapshot before startup selection. Invalid initial
settings retain login, suppress sound/music service and offer explicit read retry.
Repair alone does not retry. A login override still loads audio settings but does
not run the startup choice or write first-time state. The shared authored failure
caption now says application settings rather than startup settings.

Frontend::setAudioPreferences persists before applying. Preference failure leaves
current playback/settings intact; an explicit repeated call can retry. Invalid
volumes reject before publication, and accepted close rejects further changes.
A device/provider failure after successful preference publication remains a
checked runtime error; settings and audio hardware are not one transaction.
Preference files are read at startup and at checked write boundaries.

Effects use sampleGain * effectsVolume/256. Music uses trackGain * musicVolume/256.
Global mute makes both masters zero while voices and music continue advancing.
Zero volume also leaves playback running silently. Music disable also makes its
master zero and sends enabled(false) to the selected Lua provider. Default Lua
stops and resets; re-enabling starts bluevalley after its retained request. A
custom rule may retain its channel, but cannot escape the zero master. Lua still
owns track order, key, gain and repeat through the existing menu-music-v1 API.
AudioOutput retains track gain separately, so future track starts cannot replace
the user master. Native/custom gain semantics remain distinct from user settings.

Base 0.35.0/runtime v35, script API 1, session/checkpoint wire versions and
resolved gameplay SHA-256 remain unchanged:
`24989e0d09df63923616db60dec6d76fde8375b991eba1a280e1296b75412a34`.
Only engine-owned preference storage and a catalog caption evolve. No Lua host,
provider state, gameplay rule or new string ID is added.

## Options screen

The Login Options action opens one page with choices for window size and font
size and separate toggles for button animation, music and sound. Apply saves
the whole selection through the existing preference transaction. The footer
uses the same compact gradient buttons as the mission and mail panes. Cancel
and Escape discard the staged settings. A failed write keeps the editor open
and restores any window size changed by that attempt.

Resolution presets resize the window on Apply, including when a manual resize
changed the window since the preset was last applied. The renderer keeps its
1024×768 logical canvas and letterboxes it. Font presets use the standard point
sizes or shift each font role by one point. Apply prepares a new font set and
Login screen with the current name and code before saving. The new screen and
fonts become active after the save, and subsequent screens use the same set.
Button animation controls HUD toolbar and notification movement and public-server
menu button movement. Sound disable silences the effects master independently of
music and global mute.

V3 retains the v2 audio block and adds an `options` object with `window_width`,
`window_height`, `font_size`, `button_animation` and `sound_enabled`. Font values
0, 1 and 2 select Small, Standard and Large. V1 and v2 supply the defaults
1024×768, Standard, and both toggles enabled. Unrelated preference writes
preserve saved options.

## Checks and limits

[The driver](../../tests/audio_preferences.py) uses fresh probe processes for
v1/v2 reads, unset first-time, independent writes, no-op bytes/timestamps, strict
field/type/range rejection and partial-write failure/retry. Its
[frontend contract](../../tests/audio_preferences.cpp) observes real SDL dummy
postmix samples for exact sample/track/master products. It checks mute/unmute
with active voices and a removed music file, default disable/reset and custom
provider behavior, rejected writes, invalid startup/read retry and nullable
first-time bootstrap. [Audio output checks](../../tests/audio_output.cpp) also
cover invalid track-gain replacement. Existing startup/save consumers remain
part of regression checks. [historical slice log](../STATUS.md#historical-checks) records exact executed
build/install/compatibility checks and tested platforms.

Runtime fixtures are authored WAVs, UN05, catalogs and artwork with disposable
settings/profiles. These checks do not establish physical/listening or native
sample/mix/latency parity. Minimum compilers and other OS execution remain open.
