# File banks and the software-list migration

T7a1 recovers the native storage contract. T7a2 implements its gateway model,
versioned save conversion and current UI consumers as mapped below. T7a3 adds
persistent remote banks and their selected one-time initialization/upgrade.

## Reference

Read-only inspection on 2026-11-11 identifies `/Users/alex/Uplink.gpr` through
PID 9614's Uplink.rep handles and exact program `/Linux/uplink.bin.x86`:
x86:LE:32:default/gcc, base `0x08048000`, 6,710 functions, analyzed true, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Reads retain saved revision `1792877132011:770c9b27:3`, unsaved false. Manager
doctor retains its basename/exact-path mismatch; exact MCP reads succeed. No
annotations, native execution or original-save import were performed.

## Data values

Data is a 0x5c-byte object. The recovered constructor, copy and serialization
paths contain metadata, with no file-payload buffer. File Copier must eventually
copy an owned Data value; this contract does not require extracting fabricated
bytes from retail archives.

| Field | Native representation | Evidence |
| --- | --- | --- |
| Title | Fixed 64-byte array at +4; SetTitle accepts at most 63 bytes and terminates it. | SetTitle 0x08111ec0 |
| Type | int32 at +0x44; Memory draws type 1 green, type 2 red and other types gray. | SetDetails 0x08111960; MemoryBlockDraw 0x0807b2a0 |
| Size | int32 at +0x48; number of occupied memory units for an ordinary placed file. | SetDetails; PutData 0x081124a0 |
| Encrypted | int32 at +0x4c; not a boolean. The test machine's Random file has value 4. | Print 0x08111a60; generator 0x0815efb0 |
| Compressed | int32 at +0x50. | Print; SetDetails |
| Version | binary32 at +0x54, copied/stored without decimal reformatting. | Copy 0x08112060; Save 0x08111c10 |
| softwareTYPE | int32 at +0x58, used as the launcher category. | Print; ToggleSubMenu 0x08080000 |

Data::Data at 0x081121a0 initializes Empty, type/size/encryption/compression/category
zero and version 1.0. Copy at 0x08112060 copies the title and all six numeric
fields. Save/Load at 0x08111c10/0x08111d10 write/read those same fields. There is
no native durable instance ID in this value. Do not turn formatted version text,
translated captions, titles or memory locations into instance identity.

## Bank identity, placement and deletion

DataBank at 0x08111fe0 owns two separate arrays: sparse Data pointers at +4 and
memory-slot → file-index entries at +0x14. Its +0x24 byte is Formatted, confirmed
by Print at 0x08112320. It starts false; it is not a generic dirty flag.

| Native operation | Address | Contract |
| --- | --- | --- |
| GetSize / GetDataSize / NumDataFiles | 0x081119c0 / 0x081119e0 / 0x081119d0 | Memory capacity, file-array extent and occupied file-entry count are different quantities. |
| DArray<Data*> constructor / PutData | 0x08112fb0 / 0x08113210 | Default growth is one entry. Insert into the first unused file-array position, otherwise append. |
| DArray<Data*>::RemoveData | 0x081134b0 | Clear validity only; do not shift entries or shrink the array, including trailing holes. |
| GetDataFile | 0x081128f0 | Resolve a file-array index; holes/out-of-range return null. |
| GetDataIndex / GetData | 0x081125c0 / 0x08112640 | Resolve a memory slot through the separate index map; invalid slots/references return -1/null. |
| GetMemoryIndex | 0x081126c0 | Return the first mapped memory slot for a file index, or -1. |
| IsValidPlacement | 0x08111ac0 | Return 0 for free, 1 for occupied and 2 for outside the bank. Scan proposed slots in ascending order and return the first failure. |
| FindValidPlacement / PutData(Data*) | 0x08111b80 / 0x08112540 | First valid placement in ascending memory order. Failure returns -1/false without insertion or capacity growth. |
| PutData(Data*, int) | 0x081124a0 | Insert a file-array entry, then map each occupied memory unit to that index. This overload does not call placement validation. |
| RemoveDataFile / RemoveData | 0x08112940 / 0x08112a00 | Delete by file index, or resolve an occupied memory slot first. Clear every map entry for that file. Deleting the last file sets Formatted true. |
| Format | 0x08112ca0 | Delete files and clear both arrays, retain memory capacity, set Formatted true. |
| SetSize | 0x08112480 | Resize the memory array; this does not establish a safe arbitrary live-bank shrink operation. |

PutData does not reset Formatted. An initially empty bank and a formatted empty
bank therefore differ, and inserting another file does not erase that history.
The new model must store the flag rather than derive it from file count.
The indexed memory write at 0x080562c0 asserts on an out-of-range index; it does
not grow the array. Checked standalone publication must validate before inserting
the file entry, rather than copy the native partial mutation followed by abort.

The placement failure order is observable: with capacity 8 and occupied slot 3,
a six-unit request starting at 3 reports occupied before reaching out-of-bank
slot 8. Starting at 4 with five units reports outside the bank. A whole-range
bounds check followed by an overlap check would change that native result.

Zero-size Data is a separate edge: IsValidPlacement's loop does not execute for
size zero, and a nonnegative start succeeds even beyond capacity. Automatic
placement still fails for a zero-capacity bank because no start is attempted.
An inserted zero-size file has a file entry but no memory-map entries, so
GetMemoryIndex returns -1. Negative sizes and signed-overflow inputs are not
safe storage contracts to copy. Implementation must state its checked bounds
and distinguish supported empty values from malformed input.

Two further operations must remain distinct from ordinary placement:

- InsertData at 0x08112a50 chooses a random file-array position in a nonempty
  bank. It can move the displaced entry to the array end and rewrite its memory
  references. It grows memory when necessary. This is not PutData's failure
  behavior.
- RandomizeDataPlacement at 0x08112720 collects live pointers, makes two RNG
  draws per collected entry for swaps, then rebuilds file indices and contiguous
  memory placement. The same Data object can acquire another file index.

These reads establish why an engine instance ID must be separate from both
indices. Defrag uses fixed-position and first-fit placement, with no random
reordering observed in its scan and close paths.

### Gateway memory defragmentation

The Linux x86 launcher at `0x080dbd50` dispatches the installed Defrag task
to its constructor at `0x080be090`. Go (`0x080be5b0`) captures the occupied
file count and allocates three work units per memory slot. Tick
(`0x080be280`) advances by one work unit per
[admitted scheduler call](task-cpu-policy.md), independent of the allocated
work count, and scans through the rounded progress position from slot zero.

The scan (`0x080bdd70`) takes a copy of each encountered file before removing
it and appending the copy to the transit queue. It tracks the earliest free
position. When the scanned span is large enough, it places the queue's first
file at that position, at most once per scanned slot. It then advances the
free position or clears it when the next slot is occupied. The scan observes
memory order independently of the sparse file-array order.

A changed occupied file count interrupts Tick. Both interruption and
Close (`0x080be520`) call `StopDefrag` (`0x080be110`), which returns any
files still in transit to the bank in queue order using first-fit placement.
Close then removes the task. Normal completion marks the progress result
finished. The read-only comparison used `/Linux/uplink.bin.x86`,
SHA-256 `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`,
at Ghidra revision `1792877132011:0c9fe5fc:15`. It did not execute the
retail task.

## Initial records and consumers

Gateway::GiveStartingSoftware at 0x08113b20 declares:

| Title | Type | Size | Encrypted | Compressed | Version | Category | Memory start |
| --- | --- | --- | --- | --- | --- | --- | --- |
| File_Copier | 2 | 1 | 0 | 0 | 1.0 | 1 | 14 |
| File_Deleter | 2 | 1 | 0 | 0 | 1.0 | 1 | 15 |
| Tutorial | 2 | 4 | 0 | 0 | 1.0 | 10 | 17 |

On an empty bank those become file indices 0,1,2, independently of memory starts
14,15,17. No table field here is a translated display identity.

World::CreateComputer/Computer::Computer at 0x08170c80/0x0810b920 construct an empty
bank. GenerateUplinkTestMachine at 0x0815efb0 sets capacity 20 and automatically
places these records in order:

| Title | Type | Size | Encrypted | Compressed | Version | Category | File index / memory start |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Uplink test data | 1 | 6 | 0 | 0 | 1.0 | 0 | 0 / 0 |
| Random file | 1 | 3 | 4 | 1 | 1.0 | 0 | 1 / 6 |
| Sample program | 2 | 2 | 0 | 0 | 1.0 | 0 | 2 / 9 |

MemoryBlockDraw/Click at 0x0807b2a0/0x0807af10 use memory positions, resolve their
file indices and group adjacent equal indices. SWInterface::ToggleSubMenu at
0x08080000 instead scans sparse file indices, filters type 2/category, retains
first title order and replaces its version only for a strictly higher value.
SoftwareClick at 0x080812f0 rescans current file indices for canonical title and
the reparsed binary32 version. It does not use a displayed row as authority.

SendMailInterface::ToggleFileList/AttachFileClick at 0x0807e3e0/0x0807e990 list
live file indices in order, including duplicate titles. Clicking searches the
current bank for the first exact raw-title match and attaches a Data copy.
No match leaves the previous attachment intact. Message::AttachData at
0x08162ec0 replaces its owned attachment with another value copy; reproducing
the caller's redundant temporary allocation is unnecessary.

Message::Save/Load at 0x08162cb0/0x08162d60 do not serialize the attached Data
pointer at +0x0c. This is not evidence for native persistence of a composed
attachment. The standalone already persists draft metadata; replacing that
with a saved owned snapshot must be labeled an engine extension.

## Native persistence and current gaps

DataBank::Save/Load at 0x08112370/0x081123e0 serialize both arrays and Formatted.
The object/int SaveDArray paths at 0x08058040/0x08057d80 preserve array extents,
entry indices and holes; LoadDArray at 0x08058d70/0x080585c0 restores them. Native
read guards permit at most 0x40000 array positions. Standalone saves remain a
separate format; this is not an original-save importer.

At standalone commit 1fc518f:

| Current owner | Gap to replace |
| --- | --- |
| [SessionSoftware/SessionGateway](../../src/game/session_state.h) | Title, size, start slot and version only; no sparse indices, instance IDs, type/category/encryption/compression or remote banks. |
| [Session creation](../../src/game/session_creation.cpp) and [default Lua](../../packs/org.hackerelite.base/scripts/session_initialize.lua) | software(title,slot,size,version) cannot declare the full recovered value. |
| [Session record](../../src/game/session_record.cpp) | HESESS01/body version 1 requires the old software array and integer draft attachment; strict fields make a silent schema change invalid. |
| [Memory](../../src/ui/memory_pane.cpp), [launcher](../../src/ui/software_launcher.cpp), [task admission](../../src/game/game_session.cpp) | Read the software-only model; the launcher infers three categories through temporary C++ metadata. |
| [Composer](../../src/ui/mail_composer.cpp) | Orders by memory slot, retains a slot instead of Data, and clears missing-title selection. Those source adapters differ from native behavior. |

A read-only inspection of a save written by the v100 build under the installed
v101 engine confirms the three saved software starts 14,15,17 and an integer
draft attachment. Its bytes/timestamps remain unchanged. Lost native fields and
historical file indices cannot be recovered from that record.

## Implementation requirements

The [architecture decision](../../ARCHITECTURE.md#runtime-ownership) and
[pack guide](../content/files.md#gateway-file-bank-contract) assign ownership.
T7a2 must replace the active gateway inventory and all dependent consumers in
one verified migration, with explicit old-save conversion. T7a3 must initialize
and persist real remote banks through selected content, including the old-save
upgrade path. Neither step may keep a second mutable software inventory.

Useful checks must cover sparse-hole reuse, index order differing from memory
order, placement failure precedence/full-bank atomicity, formatted history,
owned copies after source deletion, stale IDs, binary32 fields, old-save
conversion, native duplicate-title selection and default/custom initialization.
Zero-size handling and any rejected malformed domain need explicit cases.
Use synthetic values; do not require retail assets for these contracts.

This slice is static recovery and migration design. It adds no model, binding,
save version, runtime behavior or runnable file operation. Native runtime,
physical UI, listening and other-platform parity remain unverified.

<a id="t7a2-standalone-mapping"></a>

## Gateway file banks

FileData/FileBank in src/game/file_bank.* replace the active software list.
Session initialization supplies the recovered default metadata through selected
Lua gateway_file. Memory uses the bank map and native type palettes; launcher
and composer use sparse-entry order. C++ owns copy/storage/UI mechanisms, with
no new UX Lua provider. The default fields above now live in the base initializer.

The bank keeps trailing holes, Formatted and durable bank-local IDs independent
of native indices. IDs increase through deletion and Format; references still
need their session/bank owner. Standalone bounds are 256 entries/65536 slots,
nonnegative metadata and contiguous occupied runs, not the native raw loader's
0x40000 bound or unchecked insertion domain. Zero-size explicit/automatic
placement follows the recovered distinction. Randomized policies remain deferred.

Session record version 2 stores the full table/map/flag/counter and owned draft
values. Version 1 converts valid software in ascending memory order, preserving
slots/version and declaring missing type/flags/category as documented in the
[pack contract](../content/files.md#gateway-file-bank-contract). Historical file
indices cannot be reconstructed. Inspection does not write, initialize content
or consume RNG. Persisted attachment copies are an explicit standalone extension.

Focused checks cover storage failure atomicity, hole reuse/stale IDs, malformed
restore, native menu order and duplicate selection, custom initialization and
old-record conversion. No remote bank or runnable copy/purchase operation
is implemented by this gateway migration.

<a id="t7a3-remote-bank-mapping"></a>

## Remote bank mapping

Fresh exact-program reads retain the reference identity/revision above.
GenerateUplinkTestMachine 0x0815efb0 again confirms the 20-unit bank and three
ordinary PutData calls with the recorded full metadata. Computer::Save/Load at
0x0810a340/0x0810a570 call DataBank serialization for the owned bank at +0xf0.
Remote persistence is therefore grounded in the computer's real bank, not a
synthetic file-server list. No Ghidra annotations or native execution occurred.

SessionHost now owns an optional FileBank. Base session.initialize declares the
native test-machine values through initialize_files and the public has_host,
remote_bank/remote_file hosts. C++ prepares a checked copy and preserves any
bank owned before that invocation. This API/upgrade phase is an engine design,
not a recovered native migration function. It exposes no RNG or UX operations.

Record version 3 persists nullable host banks and remote_files_initialized.
Versions 1/2 decode as uninitialized without invoking rules. Session preparation
upgrades only missing bank state through the selected file export, then preserves
empty/null choices on restart. It does not run initialize/date/deliver, recreate
missing hosts, consume unrelated RNG or force a save. Existing capacities,
entries/holes/IDs, deleted files and Formatted history remain intact. The gateway
is never duplicated in a localhost host bank. Failure/cancellation leaves the
input, live session and stored records unchanged.

The [pack guide](../content/files.md#remote-banks-and-one-time-file-initialization)
defines exact exports/hosts/schema and custom-provider behavior. [historical slice log](../STATUS.md#historical-checks)
records default/custom, persistence, old-save and failure checks. The file server,
password-breaking/purchase/copy tools, randomized insertion and native runtime/
physical/listening/platform acceptance remain separate work.
