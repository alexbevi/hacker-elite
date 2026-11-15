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

## MS8c2a selected record rules

The same project/program/hash and revision were revalidated through the responding
MCP project, exact program metadata and the local imported ELF's SHA-256. Manager
status reports Ghidra 12.2/MCP 7.0.0. Its doctor still compares the exact path
against a basename-only program inventory and reports that program check false;
exact-path MCP reads succeed. No repair or mutation was attempted.

| Qualified function | Address | Recovered rule |
| --- | --- | --- |
| WorldGenerator::GenerateAll / GenerateSpecifics | 0x08162650 / 0x081625e0 | Specific computers, then player, then random world, then dynamics. The academic database exists before ordinary people. |
| WorldGenerator::GenerateRandomWorld | 0x0815abb0 | Creates 30 ordinary companies, seven banks, 50 people, 30 agents, then 20 mission attempts. Company CEO/admin selection follows. |
| WorldGenerator::GeneratePerson | 0x08156cc0 | Name, personal computer and phone, then age from normal(30,20), photo and voice, canonical Person creation, connection reset and GenerateRecords. |
| WorldGenerator::GenerateAgent | 0x08156780 | Two person-name calls, two alias calls, devices, normal(30,10) age, photo/voice, rating and records. The first name/alias calls are consumed by length checking. |
| NameGenerator::LoadNames / GeneratePersonName | 0x0813ff40 / 0x081406a0 | Loads fornames/surnames from data/fornames.txt and data/surnames.txt. The future Lua population provider must own these resource choices. Native selection draws one from each, joins with one space, removes the surname and reloads an exhausted pool. Name capacity is 127 bytes. LoadNames also loads the alias/company lists when empty. |
| RecordGenerator::GenerateRecords | 0x081549f0 | Requires a canonical person; passes its age to social, criminal, academic and financial generation in that order. |
| RecordGenerator::GenerateRecord_Academic | 0x08153a00 | Always writes Name, IQ, College, University and Other, then inserts sorted by Name in the academic bank. |
| RecordGenerator::GenerateRecords_Player | 0x08153720 | Writes separate fixed social/criminal/academic registration records. Academic registration consumes no random draw. |
| NumberGenerator::RandomNormalNumber / RandomNumber | 0x08143d90 / 0x08143e80 | Twelve normalized draws with binary32 running stores and an extended final value; the one-argument choice draws even when its bound is zero, then clamps the result to -1. |

GenerateRecord_Academic first truncates normal(50,50) to ability. IQ is ability+50.
Disassembly at 0x08153a1d..0x08153a48 sets the x87 rounding control to truncation
before FISTP, with no intermediate binary32 store of the normal result.

Under age 16 College is None and no college-count draw occurs. Otherwise the
count is RandomNumber(ability/10), including the zero-bound draw. Counts below
one produce None. Each selected subject draws an index from the remaining
11-entry list, then normal(100-ability,40). Its grade index is trunc(normal/15+1),
clamped to 0..6 for ABCDEFG. Disassembly at 0x08153c9b..0x08153ce5 confirms the
binary32 normal input, extended divide/add and truncating integer store. Each
row is subject + six spaces + grade + newline. History retains its trailing
space, so it has seven spaces before the grade. Subjects are removed after use.

University is None below age 21 or ability 51. Otherwise one of ten subjects is
chosen and followed by `, Class ` and integer (100-ability)/25+1. Other is None
below age 19 or ability 51; otherwise one of five professional qualifications is
chosen. University selection precedes Other selection. The default Lua tables
retain the raw spelling/case/spacing shown by the native branches. These values
are record data consumed by mission predicates, not independent UI captions.

Registration writes IQ 172, the four fixed College lines without a final newline,
Computer Science, Class 1 and Registered Uplink Agent. Name remains the supplied
registered real identity. The standalone candidate API takes that identity from
its caller; it does not infer a real name from a login handle.

[AcademicRecordRule](../../src/game/academic_record.cpp) activates selected
org.hackerelite.base:records.academic for each generate/registered query. Lua owns
all qualification rules and raw data. C++ owns scoped declarations, a copied RNG,
field/identity validation, cancellation and failure retirement. Only the completed
owned fields/final seed return. No bank, durable ID, session or disk is mutated.
Custom providers may omit default qualification fields or add others, but cannot
change the captured person's Name. The [public contract](../CONTENT_PACKS.md#selected-academic-record-generation)
defines this adaptation and its limits.

Base 0.146.0/runtime v141 add academic-record-v1 and two exports, for 27 behaviors
and 57 exports with null schemas. Numeric patches, body 15 and the English
catalog remain unchanged. Eighty-five existing test files change exact base
version pins only. The new provider adds no resource access or UI hosts.

Native libc seed parity is not claimed. The existing portable SessionRandom and
inclusive choices remain the standalone RNG contract. The reference vectors
check recovered arithmetic, field bytes, conditional draw counts/order and
resulting portable seed independently of the engine's implementation.

World population remains MS8c2b. It must create canonical people/host identities
and stage selected record candidates with their RNG before publication. Native
personal computers/phones, Government's company/hosts and social/criminal/financial
record predecessors are distinct dependencies; the rule query does not pretend
to generate them. Known banks must survive provider changes and reopening.
Search/edit screens, type-4 objectives/claims and generated paid jobs remain open.

### MS8c2a local checks

The local macOS application and required owner/pack/record targets build:

```sh
cmake --build --preset dev --target academic-record-contract gameplay-pack-contract hacker-elite-pack-probe behavior-lifecycle company-world-contract session-record-contract hacker-elite-session-probe hacker-elite
ctest --preset dev -R '^(academic-record-contract|gameplay-pack-contract|behavior-selection|behavior-lifecycle|company-world-contract|session-record-contract)$' --output-on-failure
```

All six selected checks pass. The academic check uses 180 independently computed
binary80/binary32 field/portable-RNG vectors, with age 15/16, 18/19 and 20/21
boundaries, abilities 0/9/10/49/50/51/74/75/99/100, eight-subject output, all grade
letters, all ten degree subjects and all five professional qualifications. Fixed
registration preserves its exact four College lines and seed. Replacement cases
change fields and random consumption, omit default qualifications, add Unicode
and empty fields, and check fresh exports. Invalid identity/types/bytes/bounds,
duplicate fields, unsupported features/signatures/schemas, module-time hosts,
invalid random ranges, absent live-bank hosts, late errors, budgets, heap and
cancellation reject without fallback or a usable failed owner. Private provider
error text stays out of returned diagnostics.

The initial reference fixture lacked an eight-subject input; it now selects a
separate independently calculated seed for that coverage. No rule change was
needed. Existing test-file changes were mechanically compared with HEAD: all 85
contain exact version-pin updates only. JSON/Python syntax, documentation targets,
manifest behavior/export counts, all 29 staged runtime-pack bytes and diff checks
pass. Existing manifest formatting outside the new declaration is retained.

These checks prove the selected record-preparation contract and the affected
existing owners. They do not prove an initialized academic population, its live
storage/publication, record screens, a paid ChangeData mission or full recurring
custom gameplay acceptance. No native executable, other OS, container, remote
host or hosted CI was run; no new visual/audio parity is claimed.
