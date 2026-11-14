# Read-only onboarding records

M7c1 reads the ScummVM Uplink engine's own onboarding format. It supplies a
standalone codec and installed probe, with no writer, GUI load consumer or session
restoration. Synthetic fixtures contain no retail saves or personal credentials.

## Native and source evidence

Read-only Ghidra queries verified `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, language `x86:LE:32:default`, gcc, base `0x08048000`,
6,710 analyzed functions and imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Manager status
and instances responded. Doctor retains its basename/path mismatch; exact-path
MCP queries verified identity and control flow. No Ghidra mutation was made.

| Native anchor | Address | Observed boundary |
| --- | --- | --- |
| `LoginInterface::ProceedClick` | `0x080eaf30` | Reads Name independently of Code, bounds its copy, replaces the screen and schedules script 91 after 1 ms. |
| Script 91 | `0x0805ce10` | Calls the no-argument `App::LoadGame`. |
| `App::SetNextLoadGame` | `0x0804d750` | Owns a copied pending name and frees its previous value. |
| `App::LoadGame()` | `0x0804e450` | Uses the pending name, then frees/clears it. |
| `App::LoadGame(char *)` | `0x0804de90` | Opens/copies native save streams, calls Game loading and restores world/dynamic/connection state; failure returns to login and rebuilds Game. |

These functions do not establish the source-owned `UPLKONBD` format as a native
save. Native encryption, fallback streams and world restoration are outside this
slice. The source's `Profiles::readOnboarding/loadOnboarding` define the adopted
schema and completion checks. MenuController routes decoded stages only after
successful loading. That consumer is not migrated here. The
[source record](../source-revisions/2026-11-03-onboarding-reader.json) records
revision, hashes and reference-only backend inputs.

## Payload and transport

The uncompressed payload is exactly 116 bytes:

| Offset | Size | Meaning |
| --- | --- | --- |
| 0 | 8 | ASCII `UPLKONBD` |
| 8 | 4 | Little-endian version 1 |
| 12 | 1 | Stage 1 selected, or 2 connected |
| 13 | 1 | Gateway index 0 through 7 |
| 14 | 1 | Map flag 0 original, 1 DEFCON |
| 15 | 64 | Nonempty Name, at most 63 legacy bytes plus NUL |
| 79 | 33 | Nonempty password, at most 32 legacy bytes plus NUL |
| 112 | 4 | Little-endian CRC32 over bytes 0 through 111 |

Final string-slot bytes must be zero. Each value ends at its first NUL; unused
padding need not be zero, matching the source reader. Names reject embedded NUL
and `:/\?.,"<>|*`. Filename agreement ignores ASCII case; other bytes compare
exactly without a locale or encoding guess. The source uses byte-based tolower;
the standalone ASCII rule is deterministic across locales. Values retain legacy
bytes; gateway coordinates/names and validation UI remain later policy work.

The source default save backend wraps reads in raw/gzip/zlib detection. Its zlib
writer selects gzip; a build without zlib can write raw bytes. The standalone
reader supports those transports with existing pinned miniz 3.1.2, without
importing a backend or adding a system zlib dependency. The
[release](https://github.com/richgel999/miniz/releases/tag/3.1.2) is hash-pinned
in [Miniz.cmake](../../cmake/Miniz.cmake); its amalgamated `tinfl_decompress`
contract was checked against the fetched header.

For recognized compressed input, the encoded ceiling is 64 KiB and the fixed
output buffer is 117 bytes, one beyond the valid payload. No allocation grows
with decoded size. Gzip handling checks method/reserved flags, bounded optional
headers, optional header CRC, payload CRC and ISIZE, following
[RFC 1952](https://www.rfc-editor.org/rfc/rfc1952.html). Miniz verifies zlib's
header/Adler checksum. Exactly one complete stream must consume the input;
trailing bytes and concatenated streams reject. These resource/stream limits are
standalone choices, not general-purpose gzip support or recovered game policy.
Decoded foreign prefixes remain unsupported, including larger foreign content.

## Files, ownership and content boundary

`OnboardingProfiles` captures an absolute explicitly selected directory. Each
load resolves its canonical root afresh and requires regular file entries;
entry symlinks, directories and special files reject. An explicitly selected
root-directory link can resolve to a directory. No HOME inference, directory
creation, target-prefix removal, filename rename or file write occurs. Foreign
raw files are classified from their prefix without buffering the whole file.
All reads are bounded and exact, with checked stream close. Storage must remain
quiescent; standard path operations do not protect against concurrent replacement.

The primary `<name>.usr` is mandatory. An existing `<name>.tmp` must decode
independently, match the primary's registration and gateway exactly, and have
connected stage 2. A bad companion fails the whole read. Caller output is assigned
only after all checks; fresh attempts cannot return cached/partial state. The
portable filename guard is shared unchanged with retirement. Schema name limits
and syntax apply in addition to that filesystem boundary.

The probe's `--read ACTIVE_DIRECTORY NAME` returns either owned record metadata
or an error code/record/system category and number. It never emits password bytes
or their hex representation. Name text is null if not valid UTF-8, with original
hex bytes retained. Existing directory-listing output and statuses are unchanged.

There is no gameplay pack/provider identity in this legacy format. Probe output
explicitly reports `gameplay_identity: null`. A decode is neither playable-save
acceptance nor permission to restore base providers. The
[pack contract](../CONTENT_PACKS.md#implemented-m7c1-legacy-record-boundary)
requires an explicit legacy transition and content validation before restoration.
M7c2 owns selected load errors/routing; M8/M9 own destinations and persistence.
No Lua host call, behavior ID, catalog, runtime tag or pack version changes here.

## Checks and limits

Independent Python struct/zlib fixtures check raw/gzip/zlib, optional gzip
headers, all stage/index/map combinations, field/CRC/version/identity errors,
companion agreement, truncation, checksums, stream tails and size limits. They
exercise Unicode paths, legacy filename bytes, nonregular/unreadable entries,
usage statuses, password omission and unchanged file contents. The C++ contract
checks owned decoded values, failed-output preservation and fresh companion reads.
Platform-specific filesystem checks report skips when unavailable.

[historical slice log](../STATUS.md#historical-checks) records executed builds, regression selection,
installed/native checks and platform limits. These fixtures do not prove reading
every backend/cloud-save variant, concurrent access, retail world-save support,
GUI loading, gameplay compatibility, restart restoration or native gameplay parity.
