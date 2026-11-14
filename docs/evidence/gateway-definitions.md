# Gateway definition catalog

M12a1a supplies the retail metadata needed by hardware inspection; M12a1b later
connects Desktop. [Source comparison](../source-revisions/2026-11-06-gateway-definitions.json)
records the initial bounded parser, tests and consulted resource/hardware inputs.
T12a3b1 extends it with cost, upgrade capacity and raw descriptions for the
[gateway catalogue](gateway-catalogue.md#t12a3b1-retained-resource-metadata).

## Native identity and reachable contract

Read-only recovery on 2026-11-06 used project `/Users/alex/Uplink.gpr`, exact
program `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base 0x08048000. Metadata
identifies the Linux retail executable under the extracted GOG installation.
Its disk SHA-256 matches the reference
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Manager status/instances and PID 9614's open Uplink.rep files identify the project.
Analysis is idle with 6710 functions. Decompiled function bundles report saved
revision 1792877132011:770c9b27:3, unsaved false. Doctor reports the existing
basename/qualified-program mismatch; exact-path metadata and function reads work.
No native execution, annotation or project mutation was performed.

| Qualified anchor | Observed contract |
| --- | --- |
| World::World 0x08171c30 | Opens data/gatewaydefs.txt through RsArchiveFileOpen; missing input asserts. Discards headings, reads the declared count, constructs each definition in order, then assigns gateway/gatewayN.tif and gateway/gateway_tN.tif using the zero-based loop index. |
| GatewayDef::LoadGatewayDefinition 0x081174f0 | Reads the untrimmed name into a 128-byte buffer, then eight signed integers: cost, CPU count, memory count, upgrade capacity, security count, bandwidth, width, height. Consumes whitespace and a description line. Reads labeled CPU/memory/security coordinates when their counts are positive, then modem and power coordinates. Native label tokens are consumed without validating their spelling. |
| Gateway::GetBandwidth 0x08113700 | Requires a selected definition and returns the lesser of installed modem capacity and definition bandwidth. Missing definition reaches the assertion path. |

The native loader clamps negative cost to zero and rewrites one description
substring. Its formatted integer reads allow whitespace between either coordinate.
These behaviors do not establish the stricter source parser's validation limits.
Dynamic data/gateways/*.txt definitions are a separate loader and remain outside
this slice. Hardware captions, layout rendering and their selected Lua mapping
remain subsequent work.

## Standalone mapping and adapters

[GatewayDefinitions](../../src/resources/gateway_definitions.h) owns values and
slot vectors in the resource library. `load(Resources)` requests exactly
`data/gatewaydefs.txt` through existing loose-file/archive precedence.
`load(span)` borrows input only during parsing. Both throw on failure; neither
replaces the old catalog until the complete candidate is valid. Successful reload
invalidates borrowed entries. `find` compares exact name bytes and padding.

The adapted source format has these intentional restrictions:

- One physical heading line, then a nonempty `numgateways N` line with no extra
  fields. Count is 1..128. Blank/ASCII whitespace-only lines between records are
  skipped. LF, CRLF and CR are accepted.
- Names are 1..127 legacy bytes, including padding. Duplicate exact names reject;
  case or padding differences remain distinct. They are resource keys, not UTF-8
  captions or translatable strings.
- All eight numeric fields use 1..9 ASCII decimal digits, without signs. CPU and
  security counts are at most 64; memory count at most 1024. Bandwidth is positive;
  width/height are 1..4096. Cost and upgrade capacity are retained as validated.
- The description is the remainder of that same numeric line after leading ASCII
  whitespace. Internal/trailing bytes are preserved, without UTF-8 conversion or
  semantic correction. Empty descriptions are accepted without consuming the
  following slot line. More than 255 description bytes reject, matching the
  native buffer capacity without truncating. Cross-line description input remains
  outside this stricter parser dialect, unlike native std::ws followed by getline.
- Nonempty slot groups require exact labels cpu, mem and sec in that order.
  Zero-count groups consume no label. Modem and power each require one pair.
  Coordinates are 0..32767. Continuation is allowed between complete pairs;
  splitting a pair across lines or extra tokens after a group's last pair rejects.
  Coordinates are not clamped to diagram dimensions.
- Data after the declared definitions is ignored, as in the source adapter.
  The shared 64 MiB input bound and rejection of any embedded NUL byte are
  explicit standalone validation. Numeric allocation bounds remain source choices.

The asset probe adds `--gateways ARCHIVE MEMBER` and
`--gateways --dataset windows-linux|macos DIRECTORY`. The latter calls the real
resource-loading overload. JSON reports ordered metadata/coordinates, cost and
max_upgrades. `name_hex` and `description_hex` preserve legacy bytes. It prepares
the whole report before output; malformed input produces an error with no partial
catalog or archive fallback.
The probe reuses pinned nlohmann-json; the resource library gains no dependency.

No pack behavior, script host, string ID, session field or persistent schema is
added. Base 0.47.0/runtime org.hackerelite.lua-5.5.1.v47 and gameplay identity stay
fixed. The future hardware provider must own rules/text; this C++ parser owns
retail format validation and resource identity only.

## Verification and limits

The C++ contract checks padded/exact lookup, legacy bytes, ordered diagram/slot
indices, multi-line groups, zero groups, supported line endings, valid numeric/
allocation boundaries, malformed labels/numbers/coordinates, truncation,
duplicates and replacement failure retaining old pointers. The Python probe
checks REDSHIRT input, hex output and both synthetic dataset manifests, including
loose/earlier-archive precedence and malformed override failure without fallback.
Fixtures are authored and require no retail files.

Local Debug/Release and fatal ASan/UBSan resource checks are recorded in
[historical slice log](../STATUS.md#historical-checks). Optional Linux and macOS retail dataset reads
on the macOS host each return ten definitions, ordered indices 0..9, matching
padded first name and first bandwidth 1. Installed-probe checks run outside the
checkout. These are data/parser checks, not native gameplay, UI, image or audio
parity. Hosted Linux/GCC and Windows/MSVC jobs are configured but were not run
locally. No dynamic definition, purchasing or default hardware behavior is added.
