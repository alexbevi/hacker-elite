# Standalone session records

M9b1 encodes and restores supported SessionState values through HESESS01. It is
an in-memory transport plus a read-only inspection path. Two-slot file publication,
crash/retry handling and live session ownership remain M9b2 and later slices.

## Evidence and source boundary

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles and exact
MCP metadata/options/functions verified `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base 0x08048000, analyzed state
and 6710 functions. Imported and freshly hashed on-disk SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains
the known basename/path mismatch; exact program queries work. No native execution
or Ghidra mutation was performed.

Fresh decompilation establishes these boundaries:

- App::SaveGame at 0x0804d880 writes the game's virtual Save operation to a temporary
  stream, closes it, applies RsEncryptFile and copies it to the user profile.
  Open/copy failures return without reporting success. This is native world
  persistence, not the source engine's session format.
- App::LoadGame(char*) at 0x0804de90 opens the profile or encrypted companion,
  calls Game::LoadGame and handles failure independently. On success its ordinary
  path loads dynamics and disconnects/resets the player's connection before routing.
  The zero-argument overload at 0x0804e450 consumes and clears nextLoadGame once.
- Game::LoadGame at 0x0805b270 checks SAV56..SAV62 and the virtual load result,
  reporting incompatible/corrupt saves. It reseeds native libc RNG from time;
  standalone restoration deliberately retains its owned portable RNG instead.

The [five-path source record](../source-revisions/2026-11-03-session-record.json)
compares inspected bytes with the original inventory at clean source HEAD
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Source session_save.cpp serializes the
supported fields with Common::Serializer, checks identity/integrity and selects
between generation-bearing slots. GameSession::open restores before considering
creation and publishes live state only after a successful read or first save.
These inform standalone field/integrity contracts. Common transports, source
UPLKSESS, Redshirt/native world import and the source file publisher are excluded.

## Record and ownership

[session_record.h](../../src/game/session_record.h) returns owned bytes or a complete
SessionState by value. Neither operation mutates inputs, writes files or activates
Lua. Failed decoding cannot replace the caller's state. The read-only installed
probe loads an expected connected checkpoint and prints redacted inspection JSON.
It does not choose a slot or reset saved connection fields.

The record is eight ASCII bytes HESESS01, a strict UTF-8 JSON object and little-endian
CRC32 over header plus JSON. Version 1 allows at most 4 MiB total. JSON depth is at
most 32, keys must be unique, and every object has an exact field set. Unknown
versions/fields, foreign formats, malformed UTF-8, NULs and out-of-range numbers
are rejected. No compression or automatic migration is attempted. CRC detects
accidental damage; it is not an authenticity check.

The root has version, encoding, profile and state. Profile is the existing HEONBD01
version-1 JSON body, validated with that codec and its 256-KiB bound. It retains
registration, gateway/stage, canonical resolved gameplay record/SHA-256, provider
schema metadata and diagnostic releases. No second profile validator is introduced.
State carries every supported SessionState field, including nonzero generation,
RNG/date, boot/connection, hardware/software, account, hosts/references, messages,
missions and draft. Collection bounds and integrity checks remain in force.

Text references retain behavior, key and arguments. Each argument has an explicit
string/integer/number type plus value, preserving an integral-valued double as a
number. There are at most 64 named arguments per reference, with 255-byte argument
names and 32768-byte strings. Formatter bounds/signatures still apply. Software
versions use JSON numbers representing the exact binary32 value; decoding rejects
rounding to a different value. Integers are checked before conversion. Saved zero
RNG is invalid, rather than being normalized by the new-seed constructor.

The expected checkpoint and nested saved profile must identify the same exact
name/password, gateway index/map and connected stage. Both require a compatible
frozen selection. Canonical gameplay identity/SHA-256 and schema metadata must
match; diagnostic release or catalog-only edits do not invalidate identity.
Missing/changed gameplay never selects a default rule. Catalog keys, authority and
argument signatures must still resolve under the current catalogs; an invalid
translation cannot authorize corrupt text state.

All selected providers currently use transient VM locals. A nonempty required
state-schema map is rejected as unsupported-provider-state because no provider
state export/import API exists. Schema metadata alone must not imply saved Lua
state. Future persistent mission APIs need their own validated transport/version.
No script-runtime/base-pack bump is needed for this C++ transport: base 0.20.0,
runtime v20, API 1, Lua/numeric patches and dependency/toolchain pins stay fixed.
The session wire version must change when its field/type meaning changes.

Record bytes contain credentials, as the existing standalone profile does.
The inspection JSON omits those values. Production private file permissions and
publication belong to M9b2; the only encoder output written here is a disposable
test fixture, never a personal profile or installed application save.

## Checks and next boundary

C++ checks round-trip a populated model with multiple messages, typed arguments,
binary32 software, signed account/payment values, routes, inventory and a Unicode
draft. They verify failed decoding preserves an earlier state and reject invalid
records or unsupported provider state. Python independently builds the frame and
profile/state payload, checks restored values and malformed input, catalog/release
compatibility and changed/missing gameplay. Replacements whose startup modules all
throw still restore successfully, proving no initialization/date/delivery execution.

See [historical slice log](../STATUS.md#historical-checks) for exact build/install results and platform
limits. Next add two-slot generation selection/publication with failure/retry,
then prepare live session/boot restoration. No new player-facing text, mission
execution, provider-state API, advancing clock or boot screen is delivered here.
