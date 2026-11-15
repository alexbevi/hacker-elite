# Academic records

## Reference and scope

Read-only recovery uses `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, image base 0x08048000,
SHA-256 ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
The responding program has 6,710 functions. Reads retain revision
1792877132011:770c9b27:4 with unsaved changes false. No binary was executed or
modified. Findings here apply to this Linux reference.

## Shared record mechanism

| Qualified function | Address | Recovered contract |
| --- | --- | --- |
| Record::GetField / BTree<char*>::LookupTree | 0x0811c6c0 / 0x080a9e50 | Exact strcmp field keys. A missing field returns null; an empty owned value remains present. |
| Record::AddField(char*,char*) | 0x0811c9d0 | Copies the supplied value into the field tree. |
| Record::ChangeField(char*,char*) | 0x0811cc20 | Replaces an existing value; warns and adds the field when absent. |
| Record::DeleteField | 0x0811c9b0 | Removes the field. |
| RecordBank::AddRecord / LList<Record*>::PutData | 0x0811c480 / 0x0811dd90 | Appends to the bank through PutDataAtEnd. |
| RecordBank::AddRecordSorted | 0x0811c820 | Requires the new sort field, scans in bank order and inserts before the first strcmp value greater than the new value. Every compared record must have the field. Otherwise appends. Equal values retain order; it does not sort the existing bank. |
| RecordBank::GetRecords / GetRecord(char*) | 0x0811cfe0 / 0x0811d590 | ANDs field conditions, retaining bank order. Missing fields fail. Equality/inequality use strcmp; contains/does-not-contain use strstr. Duplicate matches warn but GetRecord returns the first. |
| RecordBank::MakeSafeField | 0x0811ca20 | Copies a query argument, replacing semicolons with periods. No other normalization. |
| RecordBank::GetRecordFromName / GetRecordFromNamePassword | 0x0811d8f0 / 0x0811d7c0 | Constructs queries using Name and Password after MakeSafeField. |

The native textual query grammar and its semicolon wrapper are not a new public
standalone API. The existing Lua authentication rule retains its own recovered
input sanitation; the generic C++ bank performs exact field/value lookup.

## Academic dependencies

WorldGenerator::GenerateInternationalAcademicDatabase 0x0815cf60 creates the
International Academic Database at 443.65.765.2, owned by Government. Its one
RecordBank receives accounts with fields Name, Password and Security: admin/1,
readwrite/2 and readonly/4, each with a generated password. RecordGenerator::
GenerateRecord_Academic 0x08153a00 places Name/IQ/College/University/Other records
in that same bank, sorted by Name. Accounts and academic data have one owner.

MissionGenerator::IsMissionComplete 0x081325e0 dispatches type 4 to
IsMissionComplete_ChangeData 0x08131810. That evaluator resolves the completion
computer, finds the named record, reads the named field, lowercases it and both
required fragments, and requires both substrings. A failed comparison reports
that the data has not yet changed; missing computers/records follow native
assertion paths. ConsequenceGenerator::MissionCompleted 0x08123d90 has no
type-4-specific consequence dispatch. Generate_ChangeData_AcademicRecord
0x08138f10 still needs full numeric, person-selection and subtype recovery before
its rules can be enabled.

## MS8c1 canonical storage

[RecordBank](../../src/game/record_bank.h) implements the recovered ordered field
mechanism. SessionComputer owns one bank. Existing account observations project
Password-bearing records into typed Name/Password/Security values; no mutable
account vector remains. A data record may share an account's Name without a
Password field. The selected Lua authentication and company-generation APIs,
policies and RNG sequence are unchanged.

Monotonic bank-local uint64 IDs are a standalone integrity adaptation. Erasure
does not reuse an ID; changing fields preserves it. Missing sort fields and
invalid values reject before mutation rather than reproducing native aborts.
UTF-8/NUL validation, 4,096 records, 64 fields, 127-byte nonempty keys and
32,768-byte values are standalone bounds, not native population rules. Empty
values and duplicate data names remain valid. The outer record retains its
4-MiB bound. Account uniqueness, 256-account limit and credential bounds retain
the preceding contract; Security uses canonical nonnegative int32 decimal text.

Body 15 stores fields, order, IDs and next ID once. Bodies 10..14 convert their
ordered typed accounts to records 1..N without Lua, RNG or writes. This preserves
known credentials; it does not generate academic facts or declare their
population initialized. Bodies 1..9 still leave company facts unknown. See the
[save schema](../CONTENT_PACKS.md#computer-record-banks).

Academic population/person rules, search/edit permissions, C++ record screens,
type-4 objective storage/evaluation and generated paid jobs remain unsupported.
Their game decisions belong in selected Lua providers; stable references and
checked publication belong in C++. There is no new behavior, Lua host, catalog
entry or persistent provider schema in this storage slice.

## Local verification

The macOS build passed for record-bank-contract, session-record-contract,
hacker-elite-session-probe, hacker-elite-pack-probe, company-world-contract,
world-authentication-contract, password-task-contract, hacker-elite,
mission-journey-contract and hacker-elite-session-storage-probe.

```sh
ctest --preset dev -R '^(record-bank-contract|session-record-contract|session-record-probe|company-world-contract|password-task-contract)$' --output-on-failure
ctest --preset dev -R '^world-authentication-contract$' --output-on-failure
ctest --preset dev -R '^session-storage-probe$' --output-on-failure
```

The first selection passed four owner checks and exposed a CLI fixture that
called now-supported version 15 a future version. After changing that fixture
to version 16, the selected session-record-probe rerun passed all eleven cases.
The other selected checks passed, including nine storage CLI cases. No production
code change was needed for that failure. The storage fixture also now uses 16
for its unsupported version and expects 15 after a normal save.

The bank check covers unsorted insertion, stable equal values, duplicate names,
exact key/value case, missing versus empty, field creation/removal, invalid-input
rollback, exhausted/retired IDs, bounds and one canonical account projection.
Codec checks retain generic Unicode/empty fields, order and ID gaps across
reload; independently framed bodies 10..14 convert accounts in order and reject
duplicates. Forged current wire fields reject malformed IDs/counters/values and
account records. Authentication checks mixed data/accounts, frozen credentials,
stale authority and selected policies. Company checks retain independent default
numeric/name vectors, Lua-selected resource paths, Lua-owned names with no reads,
failure rollback and fresh-process preservation without record writes.

Python syntax, local document targets and diff whitespace checks pass. These
checks establish storage and affected existing contracts. They do not establish
academic population, live record editing, paid type-4 gameplay, native executable,
visual/audio parity or another OS. No containers, remote hosts or CI were used.
