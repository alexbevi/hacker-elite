# File banks

[All content contracts](../CONTENT_PACKS.md). Read only the affected domain.

## Gateway file-bank contract

T7a2 implements the gateway portion of the [native bank contract](../evidence/file-banks.md).
T7a3 introduced **session-initialize-v3** under base 0.103.0/runtime v103;
[the current v5 contract](mail.md#canonical-computer-names) also requires message_sender and computer_name.
The old software host and v1/v2 feature declarations are rejected. There is one
mutable inventory per bank. The existing initializer owns initialize, deliver and
initialize_files() -> nil; the [file phase](#remote-banks-and-one-time-file-initialization)
below supplies remote data without rerunning the world initializer.

The selected `org.hackerelite.base:session.initialize` now receives:

```text
gateway_file(title: string, type, size, encrypted, compressed: integer,
             version: number, software_type, memory_start: integer) -> nil
```

This host is valid only during initialize, after hardware has declared capacity.
It inserts an owned value into the first sparse hole and checks placement before
publication. Title is a canonical UTF-8 identity of 1..63 bytes, never translated
for matching. Type, encryption, compression and software_type are nonnegative
int32 values. Size is 0..65536, version finite in (0,1000] converted to binary32,
and memory_start a nonnegative int32. The normal nonzero-size placement must fit
free memory; zero-size values occupy no slots. A failed insert fails the complete
candidate without a default-provider fallback. C++ bounds are 256 sparse entries
and 65536 memory slots; native array limits differ.

Lua owns initial metadata/categories and later gameplay transformations. C++ owns
bank-local instance IDs, the sparse table, slot-to-index map, checked placement,
copy ownership and atomic session publication. IDs survive saves and deletion
never reuses them. Consumers must also validate their owning session/bank; an ID
alone is not a global reference. Native randomized insertion and relayout remain
separate unimplemented policy/RNG contracts. Ordinary insertion does not grow
capacity. Formatted is saved history and stays true after a later insertion.

Memory resolves slots and native type colors. The launcher scans type-2 values
and stored categories in file-entry order, preserving first-title order and the
strictly greatest version. The known three software captions retain catalog
keys desktop.software.program.file_copier, program.file_deleter and
program.tutorial in the base namespace. Additional program titles display their
canonical value; a general catalog-backed label mapping is not added here.
Composer menus include duplicate titles in file-entry order. A click searches
the current bank for its first exact canonical title and copies all metadata.
No match preserves the preceding attachment.

HESESS01 body version 2 introduced gateway.files; current version 7 retains
that gateway/draft schema and adds remote state below:

```text
files = {entries: [null | {id: uint64, data: FileData}],
         memory: [int32], formatted: boolean, next_id: uint64}
FileData = {title: string, type, size, encrypted, compressed: int32,
            version: exact binary32 JSON number, software_type: int32}
draft.attachment = null | FileData
```

Memory uses -1 for a free slot or a live entry index. Entries include trailing
holes. IDs are nonzero, unique within the bank and less than next_id. A bank
with next_id at the uint64 maximum accepts no insertions and keeps its existing
files and counter. Restoration rejects missing, fragmented or excess slot
mappings, invalid IDs and narrowing metadata. The
memory-map length must equal installed gateway capacity. Draft attachment data
owns its value independently of inventory. Persisting it is a standalone
extension; native Message Save/Load omit attached Data.

Stored `FileData` accepts finite binary32 versions from 0 through 1000.
This preserves the [Faith 0.0 delivery](sessions.md#revelation-launch) in
the existing record shape. Builds predating runtime v494 reject a saved
file whose version is zero.

Version-1 standalone records remain readable without filesystem writes, rule
execution, RNG draws or delivery. The converter preserves valid titles,
binary32 versions and occupied slots, assigning entry order/IDs by ascending old
slot order because historical native indices were not stored. Missing metadata
becomes type 2, encryption/compression 0, category 1 for File_Copier/File_Deleter,
10 for Tutorial and explicitly unknown 0 otherwise. A valid occupied attachment
slot becomes a copy; unused in-range slots become null. Invalid old fields reject.
A normal checked save now writes version 7. Older engines reject that new format.

Storage alone does not prove playable mission completion. The
[generated academic journey](../evidence/academic-records.md#ms8c5c-paid-academic-journey)
supplies the later UI/payment/restart check for that family.

## Remote banks and one-time file initialization

T7a3 extends the existing selected session.initialize provider, rather than
introducing a second starting-content rule. The current session-initialize-v6
requires null state_schema, initialize/deliver/initialize_files() -> nil and the
host-free [message_sender](mail.md#raw-sender-facts) and [computer_name](mail.md#canonical-computer-names) queries. Update earlier replacement
manifests and implement initialize_files when moving from v2. No compatibility host or default
fallback is provided for failed custom content.

The phased opening runs initialize_files after placing the fixed services and
before warm-up. The simpler creation path runs it on the created candidate.
File initialization uses a fresh VM. Its hosts can inspect and populate
remote file banks.

| Host | Contract |
| --- | --- |
| has_host(address: string) -> boolean | Read canonical host existence in the candidate. No host is created. |
| remote_bank(address: string, capacity: integer) -> boolean | Known non-gateway host only, capacity 0..65536. Create a missing bank and return true. Return false without changing an existing bank, including an empty or differently sized one. |
| remote_file(address, title: string, type, size, encrypted, compressed: integer, version: number, software_type, memory_start: integer) -> nil | Add only to a bank created by this invocation. The gateway FileData bounds apply. -1 requests first-fit placement; otherwise memory_start is a nonnegative int32. Placement cannot grow capacity. Missing, existing or invalid bank/placement requests fail the complete candidate. |

Default Lua checks has_host before declaring the test machine's bank. It skips
a host absent from an older custom world, without recreating a computer or
rerunning world generation. The default bank has 20 units and three files in
native order: Uplink test data, Random file and Sample program. Their exact
metadata and automatic slots 0,6,9 are in [the evidence](../evidence/file-banks.md).
The default also creates a 100-unit Internal Services bank with the
[Agent Directory](tasks.md#agent-directory) executable and parts 0–3 and 5–9
in that order. It uses the same bank and file hosts and consumes no random
draws during initialization. A custom provider uses the same API to choose other definitions, a zero-capacity
empty bank or no bank at all. These are one-time world definitions, not a live
file-manipulation or mission API.

T9a1's C++ file-server row projection reads this owned memory map, including
free intervals and stable bank-local FileIds. It does not add a Lua UI provider,
host, catalog, feature, runtime version or saved field. Row order is presentation;
selected initialization still owns the file definitions. T9a2b presents and
targets that bank through the selected T9a2a firewall query.
[The native mapping](../evidence/file-server.md)
records which target decisions need game rules and which checks belong to C++.

HESESS01 body **version 3** adds required state.remote_files_initialized:boolean
and a required nullable files field on each host. A present bank uses the same
entries/memory/formatted/next_id schema as gateway.files. Localhost must keep
files null because its gateway owns that bank. IDs are bank-local, qualified by
the owning host and session; matching numbers in two banks are not one identity.
A null remote bank means unmodeled/absent data, not an empty initialized bank.

The engine marks remote_files_initialized only after successful candidate
validation. True prevents reactivation even when a custom provider deliberately
left a bank null or empty. False may coexist with existing banks during upgrade;
the host API protects those banks and permits additions only to missing ones.
This is engine-owned initialization state, not serialized Lua locals/provider
state. Translation-only changes do not alter it or gameplay identity.

Version-1/2 records decode structurally with null remote banks and the marker
false. The codec/storage --load inspector activates no rules and writes nothing.
GameSession preparation calls only initialize_files for a pending world, before
publishing it. It preserves RNG/date, generation, profile, account, messages,
missions and all existing banks, including holes, capacity and deleted/empty
state. initialize, the date rule and deliver do not run. Failed preparation or
cancellation leaves live owners and stored records intact. The existing stale-
snapshot and generation checks still protect publication. No upgrade save is
forced; normal autosave/explicit save writes version 7.

Once initialized, replacing content does not refill or resize those banks. A
future content-state migration needs an explicit operation. Required provider
failures are errors, never reasons to call a default rule. The remote file server,
remote credentials/logs, file-transfer tasks and randomized placement remain
separate work. Persistent recurring gameplay and L3 acceptance remain open.
