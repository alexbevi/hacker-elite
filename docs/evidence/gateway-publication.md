# Checked gateway publication

M8b5b publishes a standalone onboarding checkpoint before committing the selected
gateway. A failed write leaves the accepted registration and map retryable. A
successful write locks further marker activations, independently of consumed
requests. Return clears live ownership and keeps the checkpoint. Explanation,
connection, native world state and playable restoration remain unfinished.

[M8b6](gateway-explanation.md) subsequently replaces saved-choice feedback with
the selected explanation destination; the record/publication contract remains.

## Native and source boundary

Read-only manager status/instances, exact-path metadata/options/decompilation and
PID 9614's open Uplink.rep files verify `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default, gcc, base `0x08048000`, analyzed state
and 6710 functions. Imported SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains
the basename/path mismatch; exact-path queries succeed. No Ghidra mutation occurs.

`NearestGatewayScreenInterface::ClickLocation` at `0x080a61c0` resolves the
selected map's location table, writes the player's local host physical location
with VLocation::SetPLocation, then runs the configured next screen. This function
does not write an onboarding file. The [map evidence](gateway-map.md) records the
coordinate/variant contract; this slice does not introduce new native policy.

The source engine's NearestGatewayInterface::selectLocation instead validates
the slot/one-choice guard, calls Profiles::createOnboarding and commits MainMenu's
choice only on success. MainMenu::selectGateway retains that choice separately
from its consumed request. The source writer validates data, rechecks reservations,
encodes its own UPLKONBD record and checks write/finalize errors before forwarding.
Its controller prepares the connection destination before replacing the map.

The eight-path [revision record](../source-revisions/2026-11-03-gateway-publication.json)
compares these inputs with the immutable original inventory. Source HEAD is clean
at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`; later controller session/autosave
work and the ScummVM save backend are excluded. Existing source tests inform the
retry/no-overwrite contracts; their framework and injected backend are not copied.

## Standalone record v1

[OnboardingProfiles](../../src/profiles/onboarding_profile.h) retains the legacy
reader and adds [standalone encoding/publication](../../src/profiles/standalone_onboarding.cpp).
New `.usr` files have these bytes:

| Region | Encoding |
| --- | --- |
| First 8 bytes | ASCII `HEONBD01` |
| Body | UTF-8 JSON, emitted compact with sorted object keys |
| Last 4 bytes | Little-endian CRC32 over the header and body |

The body has exactly version, encoding, registration, gateway, stage, gameplay,
gameplay_sha256, state_schemas and releases. Version is integer 1; encoding is
`UTF-8`. Registration has name/password strings, gateway has index/defcon and
stage is 1 (selected) or 2 (connected). Publication currently accepts only stage 1.

Names satisfy the existing portable preflight, at most 63 UTF-8 bytes. Passwords
are nonempty, at most 32 UTF-8 bytes, and contain no NUL. Neither field is trimmed,
normalized or case-folded in the stored value. Filename agreement uses the existing
ASCII-folded comparison. Passwords are stored as text, as in the legacy checkpoint;
probe output and diagnostics omit them. Legacy non-UTF-8 bytes remain readable
through the old format and are never passed through the new writer unchanged.

Gameplay is the complete M5b2 resolved selection object: runtime-contract tag,
enabled gameplay pack fingerprints/dependencies and target/provider mappings.
Its sorted compact JSON SHA-256 must match gameplay_sha256. state_schemas maps
selected qualified providers to their declared nonzero 32-bit schema versions.
releases records enabled pack release versions for diagnostics, including catalog
packs; it is excluded from compatibility. Schema metadata is not serialized VM
locals or persistent mission state.

Records are limited to 256 KiB; canonical gameplay JSON to 192 KiB. These are
standalone engineering bounds. The strict parser rejects duplicate keys, invalid
UTF-8, nesting beyond 32 levels, unknown record fields, invalid field types,
checksum/hash mismatch and unsupported versions. It checks the gameplay record's
kind/top-level shape; it does not load or trust packages from that object. A later
restore must compare it with a separately validated active ContentSet. Failed
reads preserve caller output. Standalone records have no compression wrapper.

A `.tmp` companion must have matching registration, slot/map and gameplay
identity/schema versions, with stage 2. Diagnostic releases may differ. Mixing
legacy and standalone records fails completion agreement. There is no standalone
completion writer yet.

## Publication and ownership

Frontend constructs the full candidate, including the frozen ContentSet identity,
before storage. The selected gateway provider still decides whether to request a
choice through the same typed API as custom providers. C++ validates representation,
performs storage and enforces one-time committed choice; it adds no second location
policy or default-provider fallback.

Publication uses an explicit existing root, with no HOME lookup or creation:

1. Canonicalize the root and repeat fresh portable-name reservations.
2. Exclusively create a staging directory in that root. On POSIX its permissions
   are owner-only; its entropy does not consume gameplay RNG.
3. Write the complete record, check write/flush/close and set owner-only file
   permissions on POSIX.
4. Hard-link the closed file to the final name. An existing destination fails
   without replacement. The final name exposes complete bytes at once.
5. Remove only owned staging data. A cleanup error is reported separately; once
   published, the profile remains a successful save and the choice is committed.

The filesystem must support hard links. There is no overwriting rename fallback.
This does not promise power-loss durability: there is no fsync/directory flush.
The portable case-folded namespace requires a quiescent directory; concurrent
publication of the same exact filename has one winner, but different case aliases
on case-sensitive filesystems are not a multi-writer protocol. Hostile root or
directory replacement during the operation is unsupported.

Failure preserves map/draft and permits a fresh click after feedback closes.
Success moves the prepared checkpoint into Frontend and blocks later activate
calls. A later feedback-layout error cannot undo the published checkpoint.
Window shutdown releases live owners; Return constructs login before clearing
them and rereads the saved roster. The pending connection message does not claim
a completed connection.

## Legacy and content compatibility

`onboardingCompatibility` compares a decoded checkpoint with an active snapshot:
canonical gameplay, its digest and provider schema versions must match. Releases
do not participate. Missing/changed gameplay or providers returns GameplayMismatch;
legacy null identity returns LegacyImportRequired. Catalog-only changes remain
compatible. This function does not execute scripts or restore live state.

New writes never emit UPLKONBD or infer a legacy provider. The installed probe
reports format plus identity metadata without authorizing restoration. Current
Proceed still decodes and reports the pending destination. M7c3/M9 must apply the
compatibility check before live replacement, define a supported legacy importer
and implement state transport/migrations. No generic Lua persistence or original
world-save import is delivered here.

Six authored feedback IDs replace temporary gateway.selection.unavailable; native
map text remains unchanged. Lua source, hosts/exports, feature, runtime v15, base
0.15.0, dependency pins and toolchains are unchanged. Catalog-only feedback edits
therefore do not change gameplay identity.

## Verification boundary

The profile contracts use independently encoded Python fixtures, C++ publication
decoded by Python, disposable UTF-8 paths and unchanged legacy fixtures. They
cover checksum/shape/size/encoding failures, missing roots, fresh reservations,
no replacement, exact-path competing publication, POSIX permissions, cleanup on
successful writes, identity/schema differences and diagnostic-release independence.
Completion checks reject mixed formats and permit changed release diagnostics.

The gateway contract exercises real Frontend publication after a late conflict
and missing-directory failure, retry, file/live agreement, one-time choice and
Return. Actual resolved selections test catalog-only changes separately from
changed Lua and a missing custom provider. Optional Linux DEFCON/macOS original
retail resources exercise native SDL presentation on the host, with disposable
profiles. This is not execution of those original binaries.

PROGRESS records exact commands/configurations and results. Short-write, close,
hard-link-unsupported and cleanup failures have explicit checked paths but are
not fault-injected locally. Other operating systems, power-loss recovery, native
runtime save/raster parity, connection and session restoration remain unverified.
