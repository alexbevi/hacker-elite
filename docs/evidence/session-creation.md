# Complete supported session candidates

M9a3 prepares the supported source-engine starting state from a compatible connected
checkpoint, a map mask, explicit RNG and selected content. The returned value owns
its profile, hardware/account, hosts/links/codes, date/RNG, initial mail/mission and
empty draft. It is validated before return. It is not yet persisted, activated or
handed to boot.

## Native evidence and source scope

Read-only manager status/instances/doctor, PID 9614's Uplink.rep handles and exact
metadata/options/functions verify `/Users/alex/Uplink.gpr`, `/Linux/uplink.bin.x86`,
x86:LE:32:default, gcc, base `0x08048000`, analyzed state and 6710 functions.
Imported/on-disk SHA-256 is
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Saved revision `1792877132011:770c9b27:3` has no unsaved changes. Doctor retains
the known basename/path mismatch; exact queries work. No Ghidra mutation or native
executable run was performed.

| Anchor | Address | Checked contract |
| --- | --- | --- |
| GenerateLocalMachine / GenerateInterNIC | `0x081557a0` / `0x0815cb20` | Fresh name/company/address reads confirm Gateway/Player and InterNIC/Government labels and their fixed addresses. |
| GeneratePlayer | `0x08155e70` | PLAYER identity, age 21, localhost, initial ratings 0/5/10, gateway hardware/software and public/InterNIC links. Script33 later sets Uplink rating 1. |
| GiveStartingHardware / SetGatewayStart | `0x08114c00` / `0x08114af0` | CPU 60, modem 1, memory 24; padded Gateway ALPHA lookup with native fallback to an available definition. The supported source retains ALPHA's identifier. |
| GiveStartingSoftware | `0x08113b20` | File_Copier/File_Deleter/Tutorial, slots 14/15/17, sizes 1/1/4, version 1.0. Other native Data attributes/execution remain outside the source model. |
| WorldGenerator::Initialise | `0x08162680` | Select original/DEFCON mask, scale to 594x315, flip native bottom-up image vertically. Standalone decoding already yields top-left rows. |
| GenerateValidMapPos / GenerateLocation | `0x08155fd0` / `0x081564c0` | Nonzero-red sampling in x 0..592/y 0..313, one-pixel occupancy neighbourhood and retry exit after 33 occupied samples. Native generation uses rejection sampling and four exclusive-1000 address draws. |
| City tables | `0x0818fc00` / `0x0818fc80` | Fresh 256-byte read confirms both eight-entry original/DEFCON tables. See the earlier [map evidence](gateway-map.md) for values/projection. |
| BankComputer constructor / GenerateUniqueAccountNumber | `0x081096f0` / `0x081091b0` | Initial counter plus another draw below 999999; native existing-account collisions can add further draws. |
| Script33 / Person::CreateNewAccount | `0x08060ea0` / `0x08164460` | Disassembly at 0x08061244..0x08061268 passes cash 0 and loan 3000. CreateNewAccount passes cash+loan as balance, yielding balance 3000 and loan 3000. |
| Computer::GenerateAccessCode | `0x08109bd0` | Opaque NAME/CODE single-quote syntax, without added escaping. Credentials are storage data, not display templates. |
| Script33 / Agent::GiveLink | `0x08060ea0` / `0x08100cf0` | Native welcome text/attachment and test mission. Link delivery prepends and marks displayed. The source subset's resulting five-link order is preserved explicitly in Lua. |

The [twelve-path source record](../source-revisions/2026-11-03-session-creation.json)
compares inspected bytes with the immutable inventory at clean source HEAD
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. It separates adapted model/validation
from reference-only profile, image and gateway-definition code. Common/Graphics,
source save backends, interface inheritance, clock/autosave and native save import
are not copied.

This creates the source's six-host/one-account subset. It samples an ordered
precomputed land list, uses the portable M9a2 RNG and omits native world simulation,
record banks, additional generated companies/accounts/missions and intervening draws.
Native RNG/distribution/complete-world or exact startup-date parity is not claimed.
Gateway definitions are retained by identifier; their catalogue/layout consumer
remains later hardware-inspection work, without inventing a fallback definition.

## One shared location mapping

[gateway_locations.lua](../../packs/org.hackerelite.base/scripts/gateway_locations.lua)
now owns both native coordinate arrays. The map's original arrays are removed;
its default rule requests coordinates through a narrow host operation. The
[resolver](../../src/game/gateway_locations.h) validates the selected pure-query
behavior and all eight world points. Session creation uses the same resolver and
checkpoint slot/variant. Defaults and custom replacements use ContentSet::activate.
There is no C++ coordinate table or default-provider fallback.

This defines logical slot positions. A custom map presentation that calls location
directly still controls its presentation, but changing physical slot semantics
requires replacing world.gateway-locations. Providers must return deterministic
coordinates for the same input snapshot. The default has no random/time/text input.
Initial localhost must match that selected slot; later host movement is not part
of this creation API.

## Owned candidate and policy

[SessionState](../../src/game/session_state.h) owns standard values without SDL or
Lua objects. Display fields use SessionText producer targets, keys and typed
arguments. The engine stamps the creating behavior; rendering authorizes keys
through that target's frozen provider and dependencies. Future mission producers
can retain their own catalog authority. User drafts, game
addresses, mailbox PLAYER, resource/data identifiers and access codes remain values.
Software versions are stored as binary32, matching the supported source field.

[createSession](../../src/game/session_creation.h) first validates standalone
checkpoint fields/UTF-8, connected stage and frozen gameplay/schema compatibility.
Diagnostic releases/catalog-only additions do not affect compatibility. It validates
the prepared RGBA mask, builds the native-bounds nonzero-red land list and resolves
the selected gateway data. No additional vertical flip is applied.

The selected session.initialize rule runs initialize, building hardware, hosts,
account, credentials and ordered links. The existing selected session.start-date
rule then receives that same copied generator. Its returned state becomes the
delivery RNG, and deliver creates mail/mission values stamped with the chosen date.
Custom delivery draws therefore also belong to the candidate's final RNG state.
No repeated creation/delivery on restore is implied; M9b must restore saved values.

Only active phase hosts are available. Counts/ranges, duplicate IDs/addresses,
host references, software bounds/overlap, versions, routing origin, text permissions/
signatures, mission argument/field consistency and profile identity are checked
before return. The engine owns generation 0, boot-incomplete, disconnected localhost
route and empty draft lifecycle values.
Lua owns starting statistics, hardware/software, placement retry/order, generated
address/account choices, amounts, links and delivery policy. There is one active
implementation of each rule.

Inputs are borrowed read-only or copied; failures/cancellation cannot replace live
state, consume caller RNG or write files. A new random generator may be acquired
through std::random_device; its explicit state is retained by the caller. Later
persistence retry must retain the prepared candidate rather than acquire another
seed. Seed-source failure propagates; there is no time-based fallback.

## Text and compatibility

Fourteen base keys cover six host labels, three owner labels, welcome sender/
subject/body and test mission description/details. The details formatter takes
string target_file/contact. The native display spelling Uplink Test Data and
protocol data identifier Uplink test data remain distinct. Contact/file arguments
are inserted literally; catalogs own surrounding text, quoting and line breaks.
No English display result is stored in the state. Locale changes render the same
references and cannot change hosts, account, date or RNG.

Base 0.20.0/runtime v20 identify gateway-locations-v1, session-initialize-v1 and the
new scoped hosts. API 1, Lua/numeric patches, HEONBD01 and dependency/toolchain pins
stay fixed. Gameplay identity changes; earlier checkpoints need explicit migration.
Base provider state schemas are null; VM locals are transient, while schema metadata
is retained in the frozen checkpoint identity. Arbitrary persisted Lua state remains
unimplemented. [The pack guide](../CONTENT_PACKS.md#implemented-m9a3-session-creation)
defines signatures/phases and [provenance](../../packs/org.hackerelite.base/provenance/session-creation.json)
maps text, protocol exceptions and native/source differences.

## Checks and remaining work

C++ checks cover complete defaults, all sixteen gateway slot/variant choices,
deterministic replay, invalid checkpoints/masks, pre-cancel/failure preservation and
corrupt state references/inventory/text. Python independently encodes checkpoints
and TIFF, predicts positions/address/account/date/final RNG, checks the occupied
33-attempt path and excluded mask borders, custom policy/shared data/locales,
secret-free inspection, unchanged input files and automatic seed acquisition.
The map contract separately checks a custom shared coordinate provider.

The installed probe prints inspection JSON with catalog references and rendered
text, omitting password/access-code values. That JSON is not a save schema. See
[PROGRESS.md](../../PROGRESS.md) for exact final build/install/retail checks and
tested platforms. Persistence, live ownership/publication, clock advancement,
boot/startup, tutorial/tasks, mail sending and mission execution remain pending.
