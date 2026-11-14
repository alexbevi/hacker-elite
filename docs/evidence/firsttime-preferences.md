# First-time preference transport

M8c1 gives application-owned first-time state checked persistence and an asset-free
installed probe. Startup routing/transition writes remain M8c2. No gameplay rule
or parallel startup choice is introduced here.

## Evidence

Fresh read-only Ghidra queries verify /Users/alex/Uplink.gpr and exact program
/Linux/uplink.bin.x86, x86:LE:32:default, gcc, base 0x08048000 and 6,710 functions.
Analysis is complete and idle. Imported and freshly hashed on-disk SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads use saved revision 1792877132011:770c9b27:3, unsaved false. Manager status,
instances, exact project/program metadata, Program Information and PID 9614 project
handles establish selection. Doctor retains the basename/program-path mismatch;
other checks pass. No native runtime execution or Ghidra mutation was performed.

| Native anchor | Observed contract |
| --- | --- |
| Options::CreateDefaultOptions, 0x080fb980 | Only when game_firsttime is absent, seed true for no existing games and false otherwise. Seed missing game_version from 1.55 times 100. |
| Run_MainMenu, 0x080fda70 | With current version 155 and flag 1, run screen 3 and schedule Script30 at 2000 ms. Otherwise use login/patch branches. It does not rescan the roster here. |
| LoginInterface::NewGameClick, 0x080ec110 | Set true before screen 3 and the initial timer. Playlist activation is outside this transport slice. |
| ScriptLibrary::Script42, 0x0805fd80 | Ensure the local HUD exists, clear first-time, then enter remote page 6. |

The [two-path source comparison](../source-revisions/2026-11-04-firsttime-preferences.json)
records clean source HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. MenuController
reads/writes only its explicit target ConfigManager domain. Absent flags use the
active roster; a listing error prevents startup selection. New User writes true
after screen installation; explicit return/resume/completion/logoff clear false.
These extra return/resume clears are source policy differences from the proven
native Script42 boundary. ConfMan's void flush is not checked disk publication.
No configuration backend is imported.

## Storage and ownership

[Preferences](../../src/config/preferences.h) freezes an explicit directory as an
absolute path. The directory must exist. There is no auto-created default, retail
options import, profile scan, Lua binding, environment override or startup consumer.
The frontend continues to open login. Application-scoped path selection and
selected startup/transition policy remain the next slice.

preferences.json is UTF-8 JSON with exactly two fields:

```json
{"format":"hacker-elite.preferences.v1","game_firsttime":true}
```

Missing file returns an unset optional, not false. Reads are limited to 4096 bytes;
the shared strict parser rejects duplicate keys, invalid UTF-8 and excess nesting.
Unknown format/fields, non-boolean flag, oversized/malformed files, nonregular paths
and hard-link aliases reject. Reads do not rewrite, and setters validate the old
file before staging. Neither operation silently replaces invalid data with defaults.

An equal existing value preserves file bytes and timestamps. A changed value is
written, flushed and closed in a uniquely owned sibling staging directory. A
bytes/mtime recheck detects observed external changes before rename publication.
Failed write/finalization preserves the selected file; RAII attempts staging cleanup.
Successful publication returns a separate cleanup warning if needed. The store is
single-writer: there is no lock/atomic compare-and-swap against racing processes,
no fsync/power-loss guarantee and no recovery of arbitrary externally damaged data.

The installed hacker-elite-preferences-probe reads DIRECTORY or writes with
--first-time DIRECTORY true|false. It reports first_time (null/boolean), changed
and cleanup after writes, or a fixed error code without echoing file contents.
This developer probe is not a game-options UI.

## Content boundary and checks

Preferences are C++ platform state, outside packs, agent saves and gameplay
fingerprints. M8c2 must use the selected content flow for recovered startup choice
and restrict any preference-changing host to this known flag. No arbitrary file
I/O belongs in Lua. This slice adds no Lua/API, base release, runtime or existing
save-format change; base 0.30.0/runtime v30 compatibility remains unchanged.

The synthetic driver uses separate processes and a disposable non-ASCII/spaced
path. It checks missing/read/write/restart, independent JSON output, idempotent
bytes/timestamps, both flag values, strict rejection without rewrite, nonregular
and hard-linked paths, untouched unrelated retail-like options and no stale staging.
POSIX additionally exercises symlinks, real partial writes, read-only no-op and
blocked staging. Partial-write checks also cover correction/retry. Windows
configures portable checks only.
Build/install and exact local results are in [historical slice log](../STATUS.md#historical-checks).
No frontend routing, OS path defaults, native options compatibility, audible or
interactive runtime parity is claimed.
