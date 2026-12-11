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
type-4-specific consequence dispatch. The [academic generator recovery](#ms8c5a-academic-generator-recovery)
establishes its numeric, person-selection and subtype contract. Enabling that
generator and checking its paid journey remain separate work.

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
[save schema](../content/records.md#computer-record-banks).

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
chosen. University selection precedes Other selection. The count, subject,
university and Other call sites are `0x08153bb0`, `0x08153c59`, `0x08153f92`
and `0x08153f35`. Disassembly of the pinned Linux x86 executable confirms
that all four call `NumberGenerator::RandomNumber` at `0x08143e80`. The base
Lua rule scales one portable 31-bit sample for each call and clamps a zero
bound to -1 after consuming its sample. The default Lua tables
retain the raw spelling/case/spacing shown by the native branches. These values
are record data consumed by mission predicates, not independent UI captions.

Registration writes IQ 172, the four fixed College lines without a final newline,
Computer Science, Class 1 and Registered Uplink Agent. Name remains the supplied
registered handle. ScriptLibrary::Script33 0x08060ea0 passes its entered
username directly after Agent::SetHandle. There is no separate real-name input
on that path. The standalone candidate API takes the caller-supplied identity.

[AcademicRecordRule](../../src/game/academic_record.cpp) activates selected
org.hackerelite.base:records.academic for each generate/registered query. Lua owns
all qualification rules and raw data. C++ owns scoped declarations, a copied RNG,
field/identity validation, cancellation and failure retirement. Only the completed
owned fields/final seed return. No bank, durable ID, session or disk is mutated.
Custom providers may omit default qualification fields or add others, but cannot
change the captured person's Name. The [public contract](../content/records.md#selected-academic-record-generation)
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

## MS8c2b1 person and owner storage

Read-only recovery retains the reference identity above and revision
1792877132011:770c9b27:4. The native person/device path reveals two distinct
ownership requirements before population can be published.

| Qualified function | Address | Recovered contract |
| --- | --- | --- |
| WorldGenerator::GeneratePersonalComputer | 0x081565f0 | Generates a location, marks it unlisted, creates a company named after the person, and creates a type-16 computer with that owner, speed 0/action 1 and targetability false. The personal owner is not generated through GenerateCompany's service-producing path. |
| WorldGenerator::GenerateVoicePhoneSystem | 0x08156190 | Generates a map position and ten digits in reverse argument-evaluation order, composes `(0dddd)dddddd`, marks the location unlisted and creates a type-32 computer with the same owner, speed 0/action 1 and targetability false. |
| World::CreateCompany(char*) / Company::Company | 0x08170d70 / 0x081030d0 | Creates/name-registers a plain company, with zero numeric defaults. It creates no public computer, internal service or employer-mail person. |
| Company::SetName / Computer::SetName | 0x08102fb0 / 0x0810b400 | Both enforce 63-byte raw names. The standalone bounds remain unchanged. A larger temporary name-generator buffer does not establish a larger stored name. |
| NameGenerator::GeneratePersonalComputerName / GenerateVoicePhoneSystemName | 0x0813f660 / 0x0813f5e0 | Compose person name plus `'s Personal Computer` or `'s Voice Phone System` in a 128-byte temporary buffer. The downstream Computer name bound still applies. |
| Person::SetLocalHost / SetRemoteHost / SetPhoneNumber | 0x08164c60 / 0x08164b50 / 0x08164a40 | Store distinct NUL-terminated 23-byte location identities and require the referenced VLocation to exist. They do not parse all three as IPv4 addresses. |
| Person::Person / SetAge / SetPhotoIndex / SetVoiceIndex | 0x081650b0 / 0x081637e0 / 0x08163800 / 0x08163820 | Constructor starts with age -1 and targetability true. The three setters assign integer facts without bounds checks. Generated people supply explicit values; the standalone storage limits below are adaptations. |
| Person::Save | 0x08163d60 | Saves name, three independent location strings, age/photo/voice and further person state. This slice does not claim to implement the complete native Person serialization. |
| ScriptLibrary::Script33 | 0x08060ea0 | Reads the registration username, calls Agent::SetHandle and passes that same value to GenerateRecords_Player. This corrects the preceding wording about a separately supplied real identity: the academic record uses the registered handle. |

[SessionState](../../src/game/session_state.h) now owns optional SessionPopulation
for generated humans, outside the frozen account/security world. Each human has
a standalone uint32 stable ID, raw name, local/remote/phone references, age,
photo/voice indices, targetability and optional agent handle/Uplink rank. The
registered player and canonical employer-mail adapters retain their current
owners. These entries do not duplicate player or account state. An optional
academic-host role references the canonical computer independently of its caption
or fixed retail address. The [schema](../content/records.md#generated-person-and-service-storage)
defines known-empty/unknown, reference checks and explicit bounds.

Stable IDs/counters, 256 generated humans, age 0..150, nonnegative int32 indices
and agent rank, reserved PLAYER and UTF-8 validation are standalone integrity
choices. They are not inferred native setter restrictions or a new C++ person
policy. Gaps/order and a counter at UINT32_MAX persist. The future population
producer must reject exhaustion rather than reuse a retired ID. Local and remote
locations may differ; aliases need not be unique and are never the stable ID.

Body 16 also permits known-absent public_host/mailbox values on personal-owner
companies. Multiple owners may lack services. Present values retain their
reference/uniqueness checks; an absent mailbox has targetability false and adds
no mail-routing observation. No public server or mailbox is invented. Bodies
10..15 retain their original nonempty-service requirement on decode, so malformed
older records are not reinterpreted as personal owners. company-world-v1 still
requires both services during declaration. Its default/custom outputs and VM
contract are unchanged; the separate person-population API is still pending.

Pure bodies 1..15 decoding leaves population unknown and runs no rules, RNG or
writes. Body 16 requires its population key and validates the owned references.
Whole-world/mail publication captures the encoded population, preventing a
changed person's location from being replaced by an older prepared candidate.
The separate population owner does not make a human's movement an account edit.

The current opening path still creates no people, personal devices or academic
host. Selected population production must add these together, call selected
records.academic for the actual canonical person/age or registered handle, and
publish records/RNG only with the complete candidate. Social/criminal/financial
predecessors, full native startup order and NPC simulation remain explicit
unfinished work. This storage slice enables no academic UI or mission family.
Base 0.146.0/runtime v141, 27 behaviors/57 exports, null schemas and the English
catalog remain unchanged.

### MS8c2b1 local checks

The local macOS app and owning record, storage, mail, company and authentication
targets build. Selected checks:

```sh
cmake --build --preset dev --target session-record-contract hacker-elite-session-probe hacker-elite-pack-probe hacker-elite-session-storage-probe session-mail-contract company-world-contract world-authentication-contract hacker-elite
ctest --preset dev -R '^(session-record-contract|session-record-probe|session-storage-probe|session-mail-contract|company-world-contract|world-authentication-contract)$' --output-on-failure
python3 tests/session_storage.py build/dev/hacker-elite-session-storage-probe build/dev/hacker-elite-session-probe build/dev/hacker-elite-pack-probe build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base SessionStorage.test_population_survives_fresh_process_saves
```

All six selected owner/CLI checks pass. Record checks distinguish unknown/empty,
retain raw Unicode names, ID order/gaps/counter, independent local/remote/phone
identities, targetability and present/absent agent/academic facts. Forged wire
cases reject invalid types, duplicate/reserved names, IDs/counters, bounds,
missing/extra keys and dangling references. Current personal-owner records
round-trip without invented services; body 15 rejects that new layout and leaves
population unknown when its original layout is valid. Existing legacy conversion
checks remove the new field explicitly so their older event/Contact/type rejection
assertions still exercise the intended contracts.

Mail checks complete canonical employer jobs with two personal owners present,
retain post-removal delivery/reload behavior, reject a world update captured before
a person's remote-host change, and preserve population through a valid publication.
Company checks retain Lua-owned naming/default numeric vectors and reject absent
services under company-world-v1. Authentication's existing canonical tests pass.
The record CLI matrix passes eleven cases; the existing storage matrix passes
nine. The additional targeted storage case then hand-authors population facts and
runs separate load/save processes, checking retained people/counter and unchanged
read-only files across both alternating slots. Its addition does not alter the
previous nine scenarios.

Changed Python syntax, local documentation targets and diff checks pass. No
unresolved selected failure remains. These checks do not establish native seeded
population, live person creation, academic insertion/search/edit, paid type-4
missions or NPC simulation. No other OS, container, remote host, hosted CI or
native executable was run. No new visual or audible parity is claimed.

## Person naming pool lifetime

The reference and revision above apply. Read-only recovery establishes these
boundaries for reusable person/agent creation.

| Qualified function | Address | Recovered contract |
| --- | --- | --- |
| NameGenerator::LoadNames | 0x0813ff40 | Independently fills empty forename, surname and alias lists from data/fornames.txt, data/surnames.txt and data/agentaliases.txt. Reads whitespace tokens and removes the final token. Loading consumes no RNG. Company-name lists are also filled when empty. |
| NameGenerator::GeneratePersonName | 0x081406a0 | Loads missing lists, draws a forename and surname, joins with one space and removes the selected surname. Forenames remain available. Native output is bounded to 127 bytes. |
| NameGenerator::GenerateAgentAlias | 0x081405d0 | Loads missing lists, draws and removes one alias. |
| NameGenerator::Initialise / Shutdown | 0x0813f440 / 0x081409c0 | Initialise is empty. Shutdown clears the lists; World destructors call it. |
| World::Save / Load | 0x08170470 / 0x08170530 | Serializes date, events, plot generators and four world trees. Neither operation serializes the global naming lists. |

In the pinned Linux x86 executable, name calls `0x081406d0` and `0x081406da`
scale the forename and surname list sizes through `NumberGenerator::RandomNumber`.
The alias call at `0x081405ec` also uses the current linked-list size.
The person and Agent constructors then scale the portrait bound 21 and voice
bound 4 after age, adding one to the voice. The call pairs are `0x08156d70` and
`0x08156d7e` for people, and `0x0815687a` and `0x08156888` for Agents.

SessionPersonNames and body 35 retain three bounded ordered token-text pools
without changing the native draw/removal policy. Persisting their consumed state
is a deliberate standalone adaptation so the selected factory can continue the same
name stream after reload. It does not establish native cold-load parity. The
codec preserves raw UTF-8/whitespace and known-empty pools, rejects malformed or
older-body fields, and performs no resource access, RNG or rules.
[The storage contract](../content/records.md#person-naming-pool-storage) owns the
wire layout. Dynamic creation is not implemented by storage.
The codec and fresh-process storage owners cover bounds, exhausted pools,
complete-world comparison, failed saves and changed-provider preservation.

The selected world.population v3 initializer now reads known pools without
discarding another token, reloads exhausted pools through its chosen resource
paths and captures the remaining tokens with population/records/RNG. The v2
custom API remains accepted without naming hosts. Known populations still skip
initialization, including when old records have unknown pools.
Independent initial-population vectors also compare the remaining pools. Focused
checks cover known/exhausted input, custom capture, v2 preservation, phase and
feature restrictions, rollback, limits, cancellation and changed-provider restart.
These initializer checks preserve the supported initial draw sequence. The
dynamic factory has its own owner below; administrator replacement and native
cold-load naming behavior remain outside these checks.

## Dynamic person and agent creation

Read-only recovery uses the pinned /Linux/uplink.bin.x86 identity above and
revision 1792877132011:770c9b27:4. GeneratePerson 0x08156cc0 and GenerateAgent
0x08156780 retain the recovered name/device/numeric order below. The constructor
and insertion boundaries add these facts:

| Qualified function | Address | Recovered contract |
| --- | --- | --- |
| Person::Person | 0x081650b0 | Sets targetable at +0x220 to one and status at +0x224 to zero. Connection and Rating constructors run before generated fields are assigned. |
| Person::SetStatus | 0x08164a20 | Writes status. Zero returns without administrator replacement; nonzero calls ReplaceAdminCompanies. |
| Agent::Agent | 0x08102110 | Runs Person construction, then initializes empty links, codes and mission lists at +0x228, +0x23c and +0x24c. |
| Connection::Reset | 0x08120a40 | Clears connection locations, adds the owner's local host and resets active/state. This is distinct from the Agent's empty grants. |
| WorldGenerator::GeneratePersonalComputer | 0x081565f0 | Generates an unlisted location, personal company and type-16 computer with trace zero/action one, targetable false and no external login menu. |
| WorldGenerator::GenerateVoicePhoneSystem | 0x08156190 | Generates a position, ten digits in reverse evaluation order, unlisted type-32 phone with trace zero/action one and targetable false. |
| Computer::Computer | 0x0810b920 | Constructs LogBank, RecordBank, DataBank and Security values. New device logs are empty, independently of displayed menus. |
| World::CreatePerson | 0x081709e0 | Inserts the name/person into the canonical tree without a collision guard or retry. |
| RecordGenerator::GenerateRecords | 0x081549f0 | Looks up the canonical person and runs Social, Criminal, Academic, Financial in that order. |

The [selected factory contract](../content/records.md#selected-person-and-agent-creation)
maps this mixed native path to world.person-factory create, selected record rules
and C++ identity/storage mechanisms. Default status zero and device/record policy
live in Lua. The candidate captures known empty device logs and personal-company
administrator Unlisted, appends the actor after existing actors, and preserves
player and prior NPC grants/queues. It does not implement nonzero-status replacement.

Consumed name persistence remains a deliberate standalone reload adaptation.
Unique-name validation and the existing 256-person/company/host limits reject
collisions or exhaustion without native-style ambiguous tree insertion or an
invented retry. Existing 63-byte computer-name validation can reject a generated
name earlier than the native person-name bound. Financial declaration-order bank
selection and missing-bank refusal retain the adaptations documented in the
financial evidence. No terminal guard is inferred for this private factory.

The focused owner compares ten ordinary/agent creation vectors, all four record
outputs and final RNG against independent integer/extended arithmetic references.
It separately checks custom outcomes, scoped host failures, late nested failure,
source reload/cache, cancellation, rollback and fresh-process continuation.
The shared population owner retains initial-generation vectors. These checks do
not prove live assignment, native complete-cohort order, native cold-load parity,
physical input or other-platform behavior.

## MS8c2b selected population

Read-only recovery retains the reference identity and revision above. This adds
production/opening for the supported academic subset, not full native startup.

| Qualified function | Address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateAll / GenerateSpecifics | 0x08162650 / 0x081625e0 | Fixed services precede player and random-world generation. Government and the academic database exist before ordinary human records. |
| WorldGenerator::GenerateRandomWorld | 0x0815abb0 | Generates 30 companies, seven banks, 50 ordinary humans and 30 agents before 20 mission attempts and subsequent owner assignment. |
| WorldGenerator::GeneratePerson | 0x08156cc0 | One composed name, home, phone, normal age 30/20, photo RandomNumber(21), voice RandomNumber(4)+1, person registration and record generation in order. Local/remote initially share home. |
| WorldGenerator::GenerateAgent | 0x08156780 | Valid path consumes two person names and two aliases, retaining the second of each; devices precede normal age 30/10, photo/voice and normal Uplink rank 7/7, then records. |
| NameGenerator::GeneratePersonName / GenerateAgentAlias | 0x081406a0 / 0x081405d0 | Name draws forename then surname and removes only the surname. Alias removes its selected token. Empty pools reload. |
| NameGenerator::LoadNames | 0x0813ff40 | Reads data/fornames.txt, data/surnames.txt and data/agentaliases.txt as whitespace tokens and removes each final token. |
| WorldGenerator::GenerateValidMapPos | 0x08155fd0 | Draws x in 0..592/y in 0..313 until land; retries proximity within square margin one, accepting the 33rd candidate even if occupied. |
| WorldGenerator::GenerateCompany_Government | 0x0815adf0 | GenerateCompany arguments are Government, size 5, type 1, growth 10, alignment -20. |
| WorldGenerator::GenerateInternationalAcademicDatabase | 0x0815cf60 | Fixed address 443.65.765.2, Government owner, trace speed 35/action 3, difficulty 90, password system type 4/level 1 and admin/readwrite/readonly credentials with security 1/2/4. Not mission-targetable. |
| RecordGenerator::GenerateRecords | 0x081549f0 | Canonical person lookup supplies age. Social, criminal, academic and financial generation run in that order. |
| VLocation::VLocation / SetDisplayed | 0x08170000 / 0x0816f680 | Constructor sets displayed true at offset 0x65; the setter confirms that field. Personal/phone paths set listed false independently. |

Person disassembly at 0x08156d5e/64/6a and agent disassembly at
0x08156868/6e/74 confirm extended-return age truncation with FISTP under a
truncating control word, before photo/voice draws. Agent rank truncates directly
at 0x08156959/5f/63. There is no intervening binary32 store for those values.
The existing normal helper retains binary32 running stores and its final extended
expression. Phone digits retain reverse argument-evaluation order as recovered
in MS8c2b1.

### Ownership and supported subset

Base world.population Lua owns names, resource paths, whitespace/final-token
parsing, pool removal/reload, counts, devices, attributes and qualification calls.
The default adds Government's public/internal pair and the academic database,
50 ordinary humans and 30 agents. Each human owns a plain company, personal
computer and phone. The increment is 81 companies, 163 hosts/computers, 80 humans
and 84 academic bank records including three accounts and the registered handle.
The fixed registered record still uses profile.registration.name, never PLAYER.

C++ [preparePopulation](../../src/game/world_population.h) shares the bounded
world declaration mechanisms in company_world.cpp, scopes writes to new objects,
allocates stable human IDs and inserts selected records.academic fields into the
new academic bank. Qualification preparation receives the captured canonical
person name/age or registered handle, and the current staged RNG. Returned RNG
advances only that copied candidate. No second qualification rule lives in C++.
[The public API](../content/records.md#selected-academic-population) defines custom
replacements, empty suppression, errors, text recipes and integrity limits.

Company and population preparation finish before initial mission attempts.
Known populations, including known empty ones, skip provider/source access.
Missing saved population prepares once without writing during read or restored
publication. Explicit save persists it. New-session first save includes it.
Neither restore path replays initial offers. Selected-provider errors reject the
whole candidate without fallback or publication of RNG/partial records.

In the pinned Linux x86 program at revision `1792877132011:57ded7a6:3`,
`GenerateSpecifics` `0x081625e0` creates Government, then the criminal,
social and academic databases before the random world. `GenerateRecords`
uses the social, criminal, academic and financial order inside each birth.
The [default standalone opening](../content/records.md#new-session-record-opening)
follows both relative orders and [prepares the supported fixed services](../content/world.md#fixed-services-during-session-opening)
before ordinary companies. The [native warm-up](session-start-date.md#native-world-warm-up)
and the portable RNG also affect startup parity.

Base 0.147.0/runtime v142 add world-population-v1, one selected provider/export,
for 28 modules/behaviors and 58 exports, all null schemas. Body 16 remains current.
The English catalog adds one ICU identity message with argument value, for 1233
messages, 1133 plain and 100 ICU. All retail naming paths remain Lua-owned;
custom provider resource reads use mounted data precedence, not pack files.

### MS8c2b local checks

The local macOS application and eight selected contract targets build:

```sh
cmake --preset dev
cmake --build --preset dev --target hacker-elite world-population-contract company-world-contract academic-record-contract session-startup-contract login-restore-contract ordinary-target-contract mission-generation-contract base-catalog-contract -j 4
ctest --preset dev -R '^(world-population-contract|company-world-contract|academic-record-contract|session-startup-contract|login-restore-contract|ordinary-target-contract|mission-generation-contract|base-catalog-contract)$' --output-on-failure -j 2
```

All eight selected checks pass after correcting two fixtures. The new-session
factory resets its generation after the earlier explicit save. The ordinary
file UI fixture declares a known empty human population and replaces its target
bank with its two authored files before testing display/copy controls. Initial
mission generation now places Data there, so its old fixed empty slots were no
longer valid. The shared Frontend resource fixture supplies person/alias pools;
restore-only startup/login fixtures prepare known population before denying mask
access. No production rule was weakened for those fixtures.

world-population-contract compares two complete cohorts against an independent
Python binary80/binary32 reference: 160 person/name/alias/attribute/qualification
cases, 326 generated computer/location cases, Government capacity/passwords,
canonical bank field bytes/IDs/insertion order and final RNG. Existing facts and
the input record remain unchanged. Lua-selected name paths are checked separately.
A resource-free custom population changes counts, addresses, attributes and agent
rank, then invokes a separately replaced qualification provider with staged RNG.
Known-empty suppression, invalid declarations/references/signatures, old-object
writes, module/late/nested errors, budget and cancellation reject without partial
state or fallback. New/missing-state preparation and first/explicit saves retain
facts. A separate process uses failing population/academic modules and unavailable
sources, preserving the complete saved state and RNG; profile bytes and mtimes
remain unchanged during restore.

The existing company vectors/replacements, 180 academic rule vectors, initial
mission generation, startup/login restore, ordinary target UI and base English
catalog checks pass. The application build does not establish visual, audible or
full native gameplay parity. No native executable, other OS, container, remote
host or hosted CI was run. Academic search/edit, paid type-4 jobs and recurring
custom academic gameplay acceptance remain unverified and unfinished.

All 85 existing Python/manifest fixture changes are exact dependency-pin updates
from 0.146.0 to 0.147.0. The five other existing test-file diffs are the scoped
company/population/startup/ordinary-target changes described above. Changed Python
and JSON parse, 1,637 local documentation targets resolve, all 30 declared staged
pack files match source bytes, and diff checks pass.

## MS8c3a academic edit kernel

Read-only recovery retains the exact project/program, hash, language/base and
revision above. Manager status and PID 9614 are ready. Doctor still compares the
full path with the reported basename and reports a program mismatch; exact-path
MCP reads and the imported-file SHA-256 confirm the reference independently.
No program was executed or modified.

| Qualified function | Address | Recovered contract |
| --- | --- | --- |
| WorldGenerator::GenerateInternationalAcademicDatabase | 0x0815cf60 | Welcome page 0 leads to UserID 1 then menu 2. Search Records goes to dialog 5 with maximum security 3; View Logs goes to page 4 with maximum security 1. Dialog Enter invokes Script16; Escape/Cancel returns to menu 2. |
| ScriptLibrary::Script16 | 0x08061860 | Captures up to 127 name bytes, runs academic page 6/type 0x12 and calls SetSearchName. |
| AcademicScreenInterface::SetSearchName | 0x08089140 | Starts at the first nonsystem record, resets the prior search and stores a lowercase copy of the requested name. No eligible record means no active search. |
| RecordBank::FindNextRecordIndexNameNotSystemAccount | 0x0811c6f0 | Traverses bank order, skipping exact case-sensitive Name values admin, readwrite and readonly. Missing records or Name assert. It does not classify arbitrary Password-bearing records. |
| LowerCaseString | 0x0804fee0 | Folds ASCII A..Z only; other bytes are unchanged. |
| AcademicScreenInterface::Update | 0x08089480 | While visible/searching and elapsed time is strictly over 100 ms, presents one current record, compares lowercased Name for exact equality and either stops or advances. Exhaustion clears the search/index on a subsequent eligible update. No fuzzy search, sorting or bulk instant result. |
| AcademicScreenInterface::UpdateScreen | 0x080891f0 | Looks up the current record's person. Unknown person selects image0 and leaves field captions unchanged. A known person selects photos/imageN.tif, sets Name and College/University/Other; missing qualification fields show empty. IQ is not displayed. |
| AcademicScreenInterface::Create / DetailsDraw | 0x080896f0 / 0x08089bd0 | Registers photo/name and three qualification fields, with all three fields editable. Commit appears only below security 3; Done always appears. Details use textbutton drawing with highlight forced true. |
| AcademicScreenInterface::CommitClick | 0x08089cb0 | With a current index, checks IsRunning_Proxy. A running Proxy produces Error/Denied access by Proxy Server. Otherwise ChangeField writes College, University and Other from captions and reports Success/Academic record updated. No Name/IQ edit, RNG/time draw, payment or mission consequence. |
| Security::IsRunning_Proxy / IsRunning | 0x0811e400 / 0x0811e310 | Proxy is type 1. Any enabled, nonbypassed matching system is running. Disabled/bypassed entries do not block; scanning continues through duplicates. |
| AcademicScreenInterface::CloseClick / EscapeKeyPressed | 0x08089bf0 / 0x08089c90 | Done/Escape returns to the current screen's next page, menu 2, without committing field captions. |

The view geometry at the reference resolution is title 80,60,350,25; subtitle
80,80,350,20; photo 30,130,128,160; name 180,130,200,15; College heading/field
180,150,200,15 and 180,165,200,105; graduate heading/field 180,270,200,15 and
180,285,200,30; other heading/field 180,325,200,15 and 180,340,200,30; Commit
30,335,128,15 and Done 30,355,128,15. Search input is 150,200,200,15 with OK at
150,240,80,15 and Cancel at 270,240,80,15. These are recovered UI contracts for
MS8c3b, not delivered UI in this kernel slice.

### Mapping and integrity

Selected records.academic-access Lua owns edit/commit permission and semantic
access/proxy outcomes. It has no domain hosts, UI, credentials, RNG or bank.
Default edit eligibility is security <3; commit additionally rejects a running
Proxy. The existing world.authentication default adds native records.read <=3
and logs.read <=1 admission for canonical type-0 computers. The C++ academic
owner still requires the current canonical population academic role; this does
not implement other database screens.

[GameSession's edit transaction](../../src/game/academic_edit.cpp) captures one
stable record ID, accepted route/access and complete encoded world. Only College,
University and Other are staged in a copied bank. Name, IQ, extra fields,
credentials, IDs/order/counter and unrelated state remain intact. Missing fields
are added as ChangeField does. A checked no-throw swap publishes only after
presentation preflight. Denied, foreign, moved, consumed, stale or cancelled
preparations cannot publish. Explicit save persists edits; restore runs no access
rule and restores no transient authentication.

Standalone integrity additions are stable IDs, complete captured-world guards,
raw UTF-8/field bounds and refusing Password-bearing records through this data
edit API. Native search skips three names instead; the stronger C++ credential
boundary does not choose qualification values or replace Lua permissions. Native
Commit relies on control visibility for its security threshold; the callable
standalone kernel rechecks selected permissions at preparation.

WorldAuthentication previously compared the complete computer RecordBank, so any
academic field edit would revoke login and trace authority. It now compares
company/computer metadata, security and projected Name/Password/Security accounts.
Noncredential data changes do not revoke authority. Credential changes or failed
account projection still invalidate it. Whole-world transaction snapshots retain
all record data, preventing stale effects from overwriting a newer edit.

Base 0.148.0/runtime v143 add academic-access-v1 and one selected export, for 29
modules/behaviors and 59 exports with null schemas. Numeric patches, English
catalog and record body 16 are unchanged. The [public contract](../content/records.md#academic-edit-permissions-and-publication)
defines the authoring and persistence semantics. Search/dialog/presentation,
physical input, paid ChangeData jobs and recurring academic gameplay remain
unfinished; MS8c3 as a whole is not complete.

The save contract currently rejects persisted bypass flags, and active bypass
mechanisms are not implemented. Local integration checks use enabled and disabled
canonical Proxy systems. The native bypass branch is recovered above, not a claim
that a live Proxy Bypass tool is delivered by this slice.

### MS8c3a local checks

The local macOS application and selected targets build:

```sh
cmake --preset dev
cmake --build --preset dev --target hacker-elite academic-edit-contract world-authentication-contract session-security-contract password-task-contract academic-record-contract world-population-contract base-catalog-contract -j 4
ctest --preset dev -R '^(academic-edit-contract|world-authentication-contract|session-security-contract|password-task-contract|academic-record-contract|world-population-contract|base-catalog-contract)$' --output-on-failure -j 2
```

All seven selected checks pass after scoped fixture corrections. The initial
header insertion placed the transaction class inside SessionOpening; it was
moved to namespace scope before successful compilation. The new Proxy fixture
now uses a disabled canonical system, respecting the existing prohibition on
persisted bypass flags. The direct trace fixture keeps only its interest event;
its large manual date advances otherwise cross unrelated mission-board deadlines
and correctly reject the trace-only update API. Its trace/lifetime/default/custom
assertions remain intact, and no production event rule was weakened.

academic-edit-contract checks edit and commit thresholds at security 0,1,2,3,4
and INT32_MAX with/without Proxy, fresh exports, custom semantic outcomes and
invalid feature/schema/signature/result/budget/host/module cases. Live default
and replacement sessions check native read/edit separation, guest denial,
active/disabled Proxy, selected permission failures, changed gameplay selection,
field bounds/UTF-8/NUL rejection and cancellation. Only three fields publish;
Name/IQ/extra fields, account projection, record ID/order/counter, RNG and date
remain intact. Login and tracing survive accepted data edits. Credential changes
still invalidate authority; a world update prepared before the edit rejects.

Foreign, moved, consumed, disconnected, replaced-record, changed-bank/role/date
and account-stale edits reject without replacing newer state. Default and custom
Proxy-permitted edits are explicitly saved. A separate process reloads both
with a failing academic-access module, checks exact qualification bytes and IDs,
retains account facts and restores no transient grant. File bytes and mtimes stay
unchanged during that read-only opening/publication.

The final edit check was rerun after active-selection validation and its added
world-staleness/custom-restoration assertions. The other six selected checks
retain passing results with unchanged inputs to their paths. The application
build is not UI, physical-input, visual, audible or native executable parity.
Actual academic controls and paid/recurring type-4 gameplay remain incomplete.
No other OS, container, remote host or hosted CI was run.

All 85 existing Python/manifest fixture diffs are exact base-version dependency
pins from 0.147.0 to 0.148.0. The other existing test-file change is the trace
queue scope described above. Changed Python/JSON parse, 1,645 local documentation
targets resolve, all 31 declared staged runtime pack files match source bytes and
diff checks pass.

## MS8c3b academic screens

Read-only reads retain the exact project/program identity and revision above.
The already recovered academic screen/Commit contracts are implemented through
[PersonRecordPage](../../src/app/person_record_page.h), RemoteComputerPage and Desktop.
Additional bounded reads resolve generic keyboard, border and bitmap behavior:

| Qualified function | Address | Contract |
| --- | --- | --- |
| DialogScreenInterface::Create | 0x08097a80 | Widget type 1 uses passive button_draw, so the four search borders retain ordinary gradients. Type 3 is editable text; OK invokes the script and Cancel the next page. |
| keyboard / textbutton_keypress | 0x08050e80 / 0x08054280 | Return first asks the active screen, then appends LF to a focused editable field if unhandled. Escape clears a focused editable field before invoking screen Escape; Tab follows editable registration order. No game-speed check appears in this keyboard path. |
| RemoteInterfaceScreen::ReturnKeyPressed | 0x080af280 | Returns false; Academic has no Return override. Its three fields therefore receive generic LF rather than a commit command. |
| AcademicScreenInterface::Remove | 0x08089640 | Removes controls without resetting the retained search timestamp. The standalone Desktop retains its academic scan tick across page replacement. |
| EclRegisterButton / opengl_initialise | 0x08179710 / 0x08051970 | Default draw/down/move are button_draw/button_click/button_highlight; mouse-up is null. Academic qualification headings retain those defaults. |
| button_draw | 0x08054490 | Draws the selected normal/highlighted/clicked gradient and centers caption text. |
| AcademicScreenInterface::DetailsDraw / textbutton_draw | 0x08089bd0 / 0x080554b0 | Details force the clicked/highlight argument true, so name and qualification fields keep TextBorder visible, independently of focus. |
| button_assignbitmap / imagebutton_draw / Image::Draw | 0x08053020 / 0x08055b00 / 0x08175530 | Assignment changes the draw callback, retaining default pointer callbacks. Image::Draw disables blending; its stored alpha does not make the photo translucent. |

### Controller and ownership

Desktop recognizes population.academic_host, including a Lua-selected custom
address, and connects its welcome, UserID and two-option menu. PersonRecordPage owns
the search dialog, clocked traversal, person/photo lookup, qualified fields,
focus and result preflight. View Logs has an explicit unavailable result; no
log bank or bypass tool is invented. The new kind is excluded from the existing
FileServerPage's supported-kind guard rather than falling through as a test host.

The scan folds ASCII letters only and follows current bank order, skipping the
three exact system-account names. It presents one record strictly after 100 ms,
retaining the preceding tick across screen replacement. Unknown people use
photo0 and retain earlier captions. No match leaves the last captions but no
current record, so Commit has no effect. The current stable ID follows the native
scan index: a nonmatching display can precede a cursor advance until the next
tick. There is no invented instant/fuzzy search or generated qualification.

A captured bank prevents an old form from overwriting newer data. Each field,
name and photo replacement is prepared before publication. Commit prepares the
existing kernel candidate, selected outcome and modal/glyph draw before swapping
the accepted bank. Permission/provider/catalog/photo/input failure leaves the
bank unpublished and uses the existing generic error presentation. Modal and
control replacement rollback preserves prior owners. Done or unfocused Escape
returns without committing; focused Escape clears first. Field editing, scan
presentation and commit do not resume game speed or advance date/RNG.

The shared C++ LoginInput adds TextArea, preserving highlighted-field/Tab order,
grapheme Backspace and scoped IME lifetime. Generic Return appends LF; IME Return
stays with composition until SDL commits text. Hard breaks wrap and clip without
shortening raw values. CR/LF use shaped line splitting when needed, and the IME
candidate area follows the active line. Single-line submit/control rejection stays
unchanged. The 127-byte search capture stops at a whole grapheme boundary as a
UTF-8 extension; native capture can split legacy bytes. Stable-ID, credential and
complete-world guards remain the explicit standalone integrity adaptations.

All navigation, presentation time, field focus and photo resource paths live in
C++; Lua owns the saved people/records and admission/edit/Proxy permissions.
The English remote.academic.* catalog adds 34 messages, including title/value
recipes with named computer/value arguments, for 1267 messages, 1165 plain and
102 ICU. Base 0.149.0 retains runtime v143, 29 behaviors/59 exports, null schemas,
numeric patches and body 16. Only accepted field bytes persist. Scan, IME,
uncommitted edits and connection grants remain transient.

### Local checks and limits

The macOS application and academic-page-contract targets build. The final
`ctest --preset dev -R '^academic-page-contract$' --output-on-failure` passes
all twelve scenarios and separate-process default/custom restoration. It covers
the actual Desktop dial/welcome/UserID/menu/search/edit path, strict 100/101-ms
scan boundaries, retained captions for an unknown person, ASCII-only matching,
bounded UTF-8 search, native readonly denial, custom admission/edit permission,
Proxy rejection, stale records and failed entry/field/result/photo preparation.
A failed photo scan leaves Done usable without enabling Commit. Disconnect and
destruction retire callbacks and text-input ownership. Paused editing retains
game speed, date and RNG; multiline Tab/Return, IME confirmation and candidate
placement use SDL events. Accepted default/custom fields and unrelated record
facts survive explicit save and fresh-process UI restoration without rewriting
profile bytes or mtimes during reopening.

Here, default means the base permission/edit rules with Lua-authored synthetic
people, records, passwords and photos. The custom case also changes the academic
address, computer title, owner and permission provider. This does not exercise
the complete default generated population through the UI or establish retail
font/photo parity. A captured synthetic record view was visually inspected for
geometry, photo placement, fields and buttons. It uses fixture glyphs. Physical
keyboard/IME input, audible output and native executable parity remain unchecked.

The selected existing login-input-contract, internal-services-contract,
test-machine-contract, ordinary-target-contract and base-catalog-contract checks
pass. Login input and ordinary targets were rerun after their final shared-input
and supported-kind changes. The company-world-contract also passes its custom
resource-path, Lua-owned naming, rollback and fresh-process checks. No other OS,
container, remote host or hosted CI was used.

The resolved gameplay SHA-256 remains
`79f1e94d9af9ab70b02cb06d0c18186294ceaee7665be0e26dd6daa5a9aab384`
when comparing the previous committed pack with this catalog-only version bump
through the pack probe. All 85 existing Python/manifest fixture diffs are exact
0.148.0-to-0.149.0 dependency pins. Changed Python/JSON parse, all 1652 local
targets in changed documents resolve, declared runtime pack files match staged
source bytes and diff checks pass. Type-4 claims, generation and their paid
journey remain separate unfinished slices.

## MS8c4a record objective storage

Read-only recovery for this slice rechecked the same exact project/program,
language/compiler, image base, 6710-function inventory and imported executable
SHA-256 above. Reads retain revision 1792877132011:770c9b27:4, unsaved false.
Manager status/instances identify the responding Uplink process. Doctor retains
its basename/qualified-path mismatch; MCP inventory confirms /Linux/uplink.bin.x86.
No native program was executed or modified.

| Qualified function | Address | Contract |
| --- | --- | --- |
| Mission::SetCompletion | 0x08104e80 | Five independent 64-byte NUL-terminated completion slots, each source limited to 63 bytes. They occupy offsets 0x184, 0x1c4, 0x204, 0x244 and 0x284. |
| MissionGenerator::IsMissionComplete / IsMissionComplete_ChangeData | 0x081325e0 / 0x08131810 | Type 4 uses the slots as completion address, record name, field name and two required fragments. A missing location/computer asserts and a missing record aborts. A missing field is incomplete. Otherwise ASCII-fold the field and both fragments and require both substrings, independently of order or adjacency. |
| RecordBank::GetRecordFromName / MakeSafeField | 0x0811d8f0 / 0x0811ca20 | Lookup sanitizes semicolons to periods in the name and returns the first matching record through the exact Name query. This is evaluation behavior, not a storage rewrite. |
| LowerCaseString | 0x0804fee0 | Copies bytes, changing only ASCII A..Z to a..z. |
| Person::Update | 0x08163a20 | Processes the first recipient message, checks PLAYER sender and exact contact, then a case-sensitive captured description substring. Successful evaluation removes the assignment; failed evaluation retains it. The loop increments after removal. |
| MissionGenerator::MissionNotCompleted / MissionCompleted | 0x0812f380 / 0x0812f480 | Incomplete replies retain the assignment; completion uses shared payment-status, rating, link-hiding and reply handling. |
| ConsequenceGenerator::MissionCompleted | 0x08123d90 | Dispatches family-specific consequences for types 1,2,6,7, with no type-4-specific branch. Shared Neuromancer table values still need explicit recovery before enabling academic awards. |

The C++ [SessionRecordChange](../../src/game/session_state.h) owns the four
record-specific slots as record, field, firstFragment and secondFragment.
SessionMission.target retains the completion address. There is no borrowed
record pointer, generated qualification, live query, secondary bank or saved
lookup result. [Body 17](../content/record-missions.md#record-change-objective-storage)
stores record_change only for type 4; file types retain their existing shape.
All raw bytes survive storage, including semicolons, casing, CR/LF and empty
fragments. Names are nonempty and bounded UTF-8 without NUL as explicit
standalone integrity constraints; every slot retains the native 63-byte cap.

Type 4 requires empty data/display_file instead of invented file identities.
Common Contact terms, captured claims and board/assignment IDs remain under
their existing owners. Storage validates the target host but does not require
a current canonical computer, named record or field. MS8c4b must distinguish
missing facts and selected failures rather than reproducing native aborts or
silently treating absence as success. No default type-4 authoring, evaluation,
award or generation is enabled by this storage slice.

Bodies 1..16 decode under their prior mission-type limits without invoking Lua
or creating objectives. Ordinary type-1/2 mission wire fields are unchanged;
normal explicit saves emit body 17. The read-only session probes expose a typed
record_change only when present. Base 0.149.0/runtime v143, catalogs, numeric
patches, the 29 behaviors/59 exports and gameplay selection identity are unchanged.

### Local checks and remaining work

On macOS, this focused build passes:

```sh
cmake --build --preset dev --target hacker-elite session-record-contract \
  hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-pack-probe -j 4
ctest --preset dev -R '^(session-record-contract|session-record-probe)$' --output-on-failure -j 2
```

The record contract covers typed assignment/offer round trips, exact CR/LF and
UTF-8/semicolon retention, empty fragments, all four 63-byte boundaries,
payment/Contact/ID preservation and body-16 inspection. Forged wire cases check
missing/extra/null/wrongly typed fields, oversized values, cross-family data,
invalid NUL/UTF-8 and forbidden older-version type 4. It uses a synthetic
record-specific catalog recipe with contact only, demonstrating that no file
argument is required. The contract was rerun after adding that final recipe
case and passes. The CLI matrix includes an independently constructed type-4
record and body-16 rejection, and retains its broader checksum, field, version,
provider-state, credential and no-write inspection assertions.

The three focused SessionStorage methods also pass through separate probe
processes: test_record_change_objectives_survive_fresh_process_saves,
test_population_survives_fresh_process_saves and
test_explicit_save_persists_custom_schedule_without_reseeding_on_load. They use
tests/session_storage.py with the built storage/session/pack probes, the build's
icudt79l.dat and the source base pack. Two explicit saves retain objective bytes,
missions, date and RNG across alternating generations; read-only load preserves
files. Existing body-16 population and older schedule cases emit body 17 on
explicit save without replaying rules.

These are storage and read-only inspection checks. They do not establish a
playable type-4 mission, default/custom completion, payment, Contact/abandonment
or UI/physical-input/native executable parity. Selected authoring/evaluation
remains MS8c4b and generated/recurring paid journeys remain MS8c5. No other OS,
container, remote host or hosted CI was used.

Changed Python files parse, all 1659 local targets in changed documents resolve,
pack sources are unchanged and staged diff checks pass.

## MS8c4b1 selected record predicate

Read-only Ghidra queries retain the exact project/program identity, imported
hash and revision stated above. Additional reads of RecordBank::GetRecords
0x0811cfe0 and GetRecord 0x0811d590 prove exact Name comparison without trimming
and first-bank-order duplicate selection, including a first match missing the
requested field. They supplement IsMissionComplete_ChangeData 0x08131810,
GetRecordFromName 0x0811d8f0, MakeSafeField 0x0811ca20, LowerCaseString 0x0804fee0
and Person::Update 0x08163a20 recovered in MS8c4a. No native execution or Ghidra
mutation was performed.

The new [missions.record-change provider](../../packs/org.hackerelite.base/scripts/record_change_mission.lua)
owns exact recipient/contact admission, the case-sensitive captured-description
substring, semicolon-to-period correction and ASCII-only field/fragment folding.
It requires both substrings without imposing order, adjacency or non-overlap.
Either fragment may be empty. Missing fields are unchanged, including when both
fragments are empty; a present empty field matches two empty fragments. Missing
computer/record returns unsupported as a deliberate replacement for native
assert/abort paths. Names/field keys remain exact; no whitespace trimming,
Unicode case folding or normalization is added.

[evaluateRecordChange](../../src/game/record_change_mission.cpp) validates the
typed objective and matching claim ID, then activates a fresh selected VM. Its
five read-only domain hosts expose only one captured optional bank and the exact
objective field, with bounded exact record queries and byte substring reads.
No live session, edit, queue, response, payment, time or RNG host exists. The
base provider and replacements use the same ContentSet::activate path. Module
load cannot read the snapshot. Invalid contracts/queries/results, provider errors,
budgets and cancellation reject without fallback or a published outcome.

The [public contract](../content/record-missions.md#selected-record-change-predicate)
defines record-change-mission-v1 and the eight-string evaluate signature. Each
query uses a new VM, so there is no stored module counter or provider state.
The optional snapshot distinguishes unavailable computers from known empty banks.
Raw qualification values retain their 32768-byte record bound. The default's
1 MiB heap, 1,000,000 instructions and 32 host calls are standalone limits, not
native constants. Lua byte loops implement correction/folding inside the existing
restricted VM; pattern functions remain removed. No library/VM policy was widened.

Base 0.150.0/runtime v144 add one provider/export for 30 behaviors/60 exports,
all null schemas. This versions the new VM host set and changes the resolved
gameplay identity. Body 17, existing Lua APIs, numeric patches and English
catalogs remain unchanged. The 1267 messages retain 1165 plain and 102 ICU entries.
The new script is a declared runtime pack file. Mail dispatch still rejects
type-4 jobs and the initializer/generator expose no type-4 authoring operation.
MS8c4b2 must connect these rules to captured deferred observations and checked
reply/reward/removal publication; MS8c5 remains the generated paid journey.

### Local verification

The macOS build passes for record-change-mission-contract, hacker-elite,
hacker-elite-pack-probe, behavior-lifecycle and gameplay-pack-contract. These
selected checks pass:

```sh
ctest --preset dev -R '^(record-change-mission-contract|behavior-selection|behavior-lifecycle|gameplay-pack-contract)$' --output-on-failure -j 2
```

The evaluator check was rerun after its Lua byte-loop correction; the other
three checks retain passing results with unchanged inputs to their paths.
Twenty independent expected record cases cover first duplicates, missing versus
empty fields, exact/padded names, semicolon correction, case-sensitive keys, ASCII/UTF-8 differences,
fragment ordering, overlap, empty fragments and CR/LF retention. Separate cases
check exact recipient/description matching. A valid 32768-byte field also
completes within the default budget. Later queries observe
changed bank data instead of retaining an earlier value. Custom providers test
different semantic outcomes and fresh locals, including deliberate acceptance
with no bank, independently of the default native predicate.

Failure cases cover missing feature, non-null schema, invalid/extra exports,
wrong result, provider/module error, module-load reads, instruction/heap/host
budgets, missing bank/record/field reads, wrong arity/computer requests, mutation
attempts and malformed query names. A pre-cancelled token and invalid typed
caller inputs reject. Provider error text stays out of reported failures.

These checks establish the selected read-only query contract against recovered
native branches. They do not compare results from an executed native binary or
establish deferred mail, payment, Contact/abandonment, save/restart gameplay or UI
parity. No other OS, container, remote host or hosted CI was used.

The resolved gameplay SHA-256 is
`9ee02938f110c04a7ae4b0c6442157cab93fd3e7b7468bb37efc788e224b0b89`
under the current v144 pack probe. The 85 existing Python/manifest fixture changes
are exact 0.149.0-to-0.150.0 dependency pins. Python/JSON syntax, local documentation
targets and staged diff checks pass. All 32 declared runtime pack files match
staged source and packaged bytes.

## MS8c4b2 authored and delivered claims

Current read-only MCP inventory confirms /Users/alex/Uplink.gpr's
/Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000 and 6710 functions.
The imported executable's SHA-256 was rechecked against the identity above.
Function reads retain revision 1792877132011:770c9b27:4, unsaved false. No Ghidra
mutation or native execution was performed.

| Native evidence | Address | Contract |
| --- | --- | --- |
| MissionGenerator::MissionCompleted | 0x0812f480 | Shared completion sends its response, pays full/half/nothing according to status 0/1/other, adds difficulty and the type-indexed Neuromancer delta, invokes consequences and hides targetable links. Half uses signed truncation. |
| Type-indexed table load | 0x0812f61c | Reads int32 at 0x0818fbc0 + type*4. Type 4's bytes at 0x0818fbd0 are fb ff ff ff, or -5. Existing Rating::ChangeNeuromancerScore at 0x08166b60 supplies signed wrapping/rank behavior. |
| MissionGenerator::IsMissionComplete_ChangeData incomplete branch | 0x08131922 | Pushes the literal at 0x081b4d14 to MissionNotCompleted. Raw bytes are ASCII `You haven't changed the data yet`, followed by NUL, without a period or escaped apostrophe. |
| MissionGenerator::MissionNotCompleted | 0x0812f380 | Appends two LFs and the automated-response suffix; subject is Mission NOT completed. This does not remove the assignment. |
| ConsequenceGenerator::MissionCompleted | 0x08123d90 | No type-4-specific consequence branch, as established in MS8c4a. |

### Ownership and authoring

The [public contract](../content/record-missions.md#authored-and-delivered-record-missions)
defines initializer v6, board v3 and mail v6 under base 0.151.0/runtime v145.
The previous API feature versions reject at load. Exports remain unchanged for
30 behaviors/60 exports, all null schemas. Numeric patches and body 17 are unchanged.

Selected session.initialize can declare type-4 assignments using mission_record,
mission_detail_text and mission_contact. Selected missions.board adds offer_record
and offer_contact, and its argument operations can populate the details recipe.
These are candidate-only mechanisms, scoped to deliver or board initialize.
They preserve raw objective values and the existing allocated IDs. Record jobs
use empty file identities and contact-only initial detail arguments. Catalog
recipes retain their authoring behavior as producer; no display string becomes
a lookup key. Known authored Contact terms survive selected preparation/reload.
Unknown generic type-4 terms remain unsupported for Contact; no subtype answers
or ceiling are guessed. Actual native academic generation/terms remain MS8c5.

Default board admission recognizes type 4 under the existing rank/upfront rules.
The existing C++ Contact owner consumes authored terms and selected negotiation
without changing record objectives. Abandonment recognizes type 4 through the
existing Lua -2*difficulty penalty, without refund, Neuromancer change or record
mutation. No Lua UX host/controller is introduced.

### Delivery and publication

[SessionMail](../../src/game/session_mail.cpp) copies canonical banks at recipient
delivery preparation, once per completion address. An absent computer stays
unavailable; a known empty bank remains present. [MailRule](../../src/game/mail_rule.cpp)
exposes record_result only for a remaining mission with a captured claim, invoking
the selected fresh record predicate on those observations. Send neither reads the
bank nor promises completion. Record data changed after Send but before delivery
therefore affects the outcome.

Lua world.mail owns the unchanged reply, completion/payment/rating candidates,
native -5 Neuromancer delta and assignment removal. It reuses payment status and
rank-notice ordering, including signed-32 wrapping. A completed result does not
edit records. C++ validates and publishes through existing full-world, queue,
session/access guards; changed records reject a stale prepared completion.
Dropped, unsupported or failed candidates publish no partial reward/response or
queue consumption. Removing the assignment prevents repeated payment. Publication
does not save. Explicit saves retain objective/record/Contact/claim bytes; restore
runs no authoring rule and resumes no grant or Contact conversation. Current
selected rules evaluate a restored pending claim.

The one new English catalog key mail.incomplete.not-changed retains the native
sentence and suffix. There are now 1268 messages, 1166 plain and 102 ICU. All six
new domain hosts are functional mechanisms; C++ retains UI navigation, rendering,
focus, notification preflight and audio ownership.

### Local checks and limits

On macOS, the application and selected record-mission, world-mail, session-mail,
mission-board, session-creation and base-catalog targets build. These named checks
pass, with failed/new cases rerun after their corrections:

```sh
ctest --preset dev -R '^(record-mission-contract|world-mail-contract|session-mail-contract|mission-board-contract|session-creation-contract|base-catalog-contract)$' --output-on-failure -j 2
```

The record integration check uses Lua-authored assignments/offers and Contact
terms, synthetic canonical bank data and the base evaluator/reward rules. It
checks incomplete retry, edits between Send/delivery, dropped/stale/duplicate
candidates, changed-bank retry, missing computer/record/field observations,
selected predicate failure and late reward failure. After removal, a repeated
notice cannot pay again. Default payment/score/record/link facts are asserted;
custom predicate and +17 reward differences use the same selection/queue path.
Canonical record fields/IDs, other files and RNG are retained.

Actual GameSession Contact and automatic admission retain type-4 objectives.
Authored money/target answers are observed, more-money/half-upfront agreement
keeps native odd halves, and completion pays the remaining half. Abandoning an
already-paid record mission preserves balance/bank data and applies only failure
policy. Twenty-two malformed-authoring cases cover missing/duplicate objectives,
duplicate terms/text arguments, phase, ID, bound, signed-ceiling, cross-family,
late-failure and retired-feature paths. A retired mail-v5 provider also rejects.

The mail rule check adds fifteen independent -5 score/rank vectors, including
INT32_MIN wrap, and nine full/half/already-paid signed-payment cases. Existing
file theft/deletion, shared publication, board and initializer checks retain
their assertions. The board's synthetic body-8 conversion now removes population,
which that older schema never allowed; strict production decoding is unchanged.
The new initializer's deliberately authored failure uses an ordinary diagnostic;
private-body rejection checks remain on deferred provider/reward failures.

Default/custom pending claims are explicitly saved. Separate processes restore
them, compare the complete prepared record against uninterrupted evaluation and
commit in memory. Profile bytes and mtimes remain unchanged during read-only
restoration. This is a backend authored-content check, not the default generated
academic population/offer sequence or a paid UI journey. Native executable,
physical-input, visual and audible parity remain unverified. MS8c5 still owns
generated/recurring academic offers and their actual board/hack/edit/mail journey.
No other OS, container, remote host or hosted CI was used.

The resolved gameplay SHA-256 is
`ada27c69d57439a6b5e139246de84c967b5c1c4c8b6c1c6fb72407279dac02eb`
under runtime v145. Across existing fixtures, 85 dependency-pin updates and ten
feature-version updates overlap in four files; their remaining bytes are exact.
The other existing test changes are the body-8 fixture correction and the new
mail vectors. Changed Python/JSON parse, local documentation targets resolve,
and staged diff checks pass. All 32 declared runtime pack files match staged
source and packaged bytes.

## MS8c5a academic generator recovery

Read-only recovery at standalone baseline dd60424 rechecked the responding Uplink
project, exact /Linux/uplink.bin.x86 program, language/compiler/base, 6,710
functions and imported-file SHA-256 against the reference above. Function reads
retain revision 1792877132011:770c9b27:4, unsaved false. Manager reports the ready
Uplink instance at PID 9614; its doctor still reports the basename/path mismatch.
Exact-program MCP reads succeed. No native executable or Ghidra mutation was used.

| Qualified native function | Address | Contract |
| --- | --- | --- |
| MissionGenerator::GenerateMission() / GenerateMission(int) / GenerateMission(int,Company*) | 0x0813ef70 / 0x0813ef50 / 0x0813ee60 | Draw the rank-weighted mission type, select an employer, then dispatch. Type 4 calls Generate_ChangeData. |
| MissionGenerator::Generate_ChangeData | 0x0813a850 | Draw RandomNumber(3): 0 selects academic, 1 social security, 2 criminal records. No retry for an unsupported or null result. |
| MissionGenerator::Generate_ChangeData_AcademicRecord | 0x08138f10 | Prepare common difficulty/payment, choose one academic subtype, select its person and construct the type-4 offer. |
| RecordBank::GetRecords / GetRandomRecord | 0x0811cfe0 / 0x0811d4f0 | Filter in bank order, then draw one index only when the match list exists. Zero matches return null without a selection draw. A one-record list still draws. |
| World::GetPerson | 0x08170870 | Resolve the selected raw name through the person tree, with a special registered-player-name lookup. The generator separately excludes the registered player first. |
| NumberGenerator::RandomNormalNumber / RandomNumber | 0x08143d90 / 0x08143e80 | Existing extended/binary32 normal arithmetic and bounded integer selection. These are not a standard Gaussian or modulo selection. |
| Mission::Mission / SetPayment | 0x08105ae0 / 0x081040e0 | Information pointers start null. Explicit maximum payment is retained; only a maximum of -1 substitutes the base payment. |
| CompanyUplink::CreateMission | 0x08103920 | Replace the uninitialized creation date with the current world date, then insert before the first older offer. Equal dates retain earlier order. |

### Numeric and draw order

After requiring an employer, the academic generator performs these operations:

1. Draw RandomNormalNumber(3,2), truncate its extended result toward zero and
   clamp difficulty to at least 3. Minimum viewing rank is min(difficulty,10).
2. Resolve the computer named International Academic Database. Missing target
   asserts before payment or subtype draws. For difficulty below 3 before the
   clamp, payment mean/variation are the binary32 constants 3000/900. Otherwise
   mean is difficulty*1000 stored as binary32, and variation is that integer
   product multiplied by binary64 0.3 and stored as binary32.
3. Draw the payment normal, store its result as binary32, then draw
   RandomNumber(2). Acceptance rank is min(difficulty+draw,10). Truncate the
   stored payment toward zero, divide by signed 100 toward zero and multiply
   by 100. There is no rounding to nearest hundred.
4. Draw RandomNumber(4) for the subtype below. Selection and any qualification
   draw occur in that subtype's order. Failed selection returns null.
5. For a successful person, draw RandomNumber(96), then RandomNumber(60), and
   subtract those hours/minutes from a copy of world time. Both draws happen
   during live generation too. Only a non-running game installs the backdated
   value; a live offer receives current time through CreateMission.
6. Set base payment and truncate the extended product of the integer payment
   and binary64 1.1 toward zero for its maximum. There is no intervening
   binary32 store. Construct and insert exactly one offer.

Disassembly at 0x08138f3b..0x08138f5d and 0x08139070..0x081390ba explicitly
sets x87 truncation for difficulty/payment. The payment store is 0x08138fc8.
Variation uses FMUL double at 0x0813968e followed by FSTP float at 0x0813969d.
The raw double at 0x081b8988 is 333333333333d33f, or binary64 0.3. Maximum
payment uses FMUL double at 0x081394d9 and FISTP under truncation at 0x081394fe;
0x081b29c8 contains 9a9999999999f13f, or binary64 1.1. The normal helper stores
each accumulated sum to binary32 but retains the final pre-store extended sum
for its formula, as in the existing generation rules.

### Subtypes and target selection

The shared record-family call at `0x0813a861` uses `NumberGenerator::RandomNumber`
with bound 3. Academic acceptance and subtype use the same routine at
`0x08138fce` and `0x081391f4`. The degree and qualification draws call it at
`0x0813a068` and `0x08139729`. Backdating calls it at `0x08139425` and
`0x0813943f`. The default rule scales its portable draws at those sites
and in the matching-record pool.

GetRecords uses case-sensitive exact field keys and values. `!` means unequal,
`+` means contains and `-` means does not contain. Conditions are ANDed; a
missing field fails even an inequality. The literal digit checks below match
any occurrence of `1`, not a parsed degree class. They perform no ASCII folding.

| Draw | Native filter | Additional draw order | Objective field and fragments | Description | Money reason |
| --- | --- | --- | --- | --- | --- |
| 0 | University = None | Select record, exclude player, resolve person, then draw one of ten degree subjects. | University; chosen subject; 1 | Generate a University Degree for a friend | We really need this qualification |
| 1 | University ! None ; University - 1 | Select record, exclude player, resolve person. | University; 1; 1 | Improve our associates' academic standing | This qualification will be very useful to us |
| 2 | University ! None ; University + 1 | Select record, exclude player, resolve person. | University; 3; 3 | Help us prove a fellow employee is over-rated | We really dont like the target |
| 3 | Other - chosen qualification | Draw one of five qualifications, then select record, exclude player and resolve person. | Other; chosen qualification twice | Qualifications required for wealthy professional | This qualification is needed to gain entry |

The ten subjects in draw order are Computing, Physics, Electrical Engineering,
Mechanical Engineering, Software Engineering, Systems Engineering, Management,
Artificial Intelligence, Philosophy and Media studies. Subtype 0 requests class
1. Subtype 1 requests a first-class degree; subtype 2 requests a third-class
replacement. The subtype-2 narrative joins its two sentences without inserting
a space after the first period.

The five mission qualifications in draw order are Diploma in Computing, IEEE
Accreditation, Certified systems engineer, Btec in IT and Registered Uplink
Agent. They are recovered from the subtype switch's little-endian immediate
stores. The fifth differs from the population rule's Systems Engineering
diploma. Do not reuse that population list for mission generation.

After selecting a record, missing Name asserts. An exact registered-player name
returns null without selecting another record; subtype 0 then consumes no
degree draw. A missing person asserts. The objective uses the resolved person's
raw name, not a display caption. Native temporary name/address buffers and the
existing 63-byte completion slots impose their separate capacity assertions.

Within the academic function, a successful subtype 1/2 consumes 29 random draws;
subtype 0/3 consumes 30. Each normal accounts for twelve draws. An empty match
list consumes 26 for subtypes 0/1/2 and 27 for subtype 3. A selected player
consumes one more selection draw, without successful-person date draws. These
counts exclude the outer mission-type/employer/record-family draws.

### Authored terms, ownership and implementation gates

Every successful subtype uses raw internal@<employer>.net, the academic target
address as its supplied link, and the target-information sentence "He's just a
friend of ours." The full brief contains target name/address, subtype request,
resolved person name and completion mailbox. Public details contain payment,
difficulty and the acceptance-rating caption. There is no storage requirement
or file identity. The generator sets no security-information answer; its
constructor-initialized pointer remains null.

This is a mixed contract. The existing selected missions.generate behavior
must own family/subtype gates, record filters and selection, raw subject and
qualification tables, numeric/RNG order, authored terms, backdating and ordered
insertion requests. Display descriptions, briefs and Contact answers belong in
English catalogs. C++ must expose bounded canonical computer/record/person
observations and candidate offer/objective/Contact operations, validate the
combined world and retain atomic ID/RNG publication. It must not choose names,
qualifications, policy or success, and must not add a fallback generator.
Company-name paths, pools, composition and reuse remain in selected
[world.companies](../content/world.md#selected-company-generation).

The target mapping must use the saved academic role and canonical records,
including custom target names/addresses, rather than add a second host with a
hardcoded English identity. Existing body-17 objectives and authored Contact
facts already cover persistence; no new saved subtype is required. New host
semantics require an explicit generation feature/runtime revision and public
contract in the implementation slice. This recovery does not define those APIs.

MS8c5b must enable only the academic branch of the three-way record-family draw.
Unsupported social/criminal choices return no offer, without rerolling. Check
independent numeric/selection/draw-order vectors, custom generation and atomic
failure separately. MS8c5c retains the default/custom actual
board/hack/edit/mail/payment journey, exact fresh-process restoration and saved
recurring continuation. Recovery alone does not complete MS8c5.

### Verification scope

This documentation-only checkpoint checks local links and diff consistency.
The existing company-world-contract build and macOS test also pass, including
custom resource paths, Lua-owned lists and fresh-process world retention. That
check confirms the user's company-name configurability requirement; it does
not validate an academic generator. No production script/API, catalog, runtime
identity, saved record or gameplay behavior changes here. Native execution,
generated academic gameplay and visual/audio parity remain unverified.

## MS8c5b selected academic generation

The preceding read-only recovery supplies the native contract. Base 0.152.0 and
runtime v146 add generation v5, retaining the existing missions.generate target,
three exports, null state schema, numeric patches and body 17. The public
[generation API](../content/missions.md#initial-ordinary-mission-generation) defines
the new observation and candidate operations independently of native layouts.

[mission_generation.lua](../../packs/org.hackerelite.base/scripts/mission_generation.lua)
owns the outer record-family draw, all four academic subtypes, case-sensitive
bank-order filters, player exclusion, subject/qualification pools, native
extended/binary32 conversions, Contact terms and date/order policy. It does not
reuse the population qualification table. It consumes no selection draw for an
empty qualifying cohort, and never retries a selected player or unsupported
family. Live offers still consume the two unused backdating draws.

[mission_generation.cpp](../../src/game/mission_generation.cpp) exposes the saved
academic role, exact raw player/person and ordered record observations, and byte
substring matching. Candidate record_offer and offer_contact operations retain
the existing canonical employer mailbox, allocated mission ID, target address,
typed objective, producer-authorized text and known terms. They do not change
record or file banks. C++ validates the combined candidate and publishes no
partial offers, terms, IDs or RNG after a failure. Default/replacement providers
use ContentSet::activate; retired generation APIs reject rather than fall back.

The fourteen missions.academic catalog keys map the recovered four descriptions,
four money reasons, friend answer, public terms and four subtype briefs. Raw
subjects and qualifications remain Lua game data. The formatted qualification
brief doubles ICU apostrophes so the displayed quotes match native bytes.
The English catalog has 1282 messages, 1175 plain and 107 ICU. Other existing
message values are unchanged. There are still 30 behaviors, 60 exports and
32 declared runtime pack files.

The saved academic role replaces native's fixed English target lookup, supporting
custom raw names/addresses. An unknown role yields no offer after the family and
difficulty draws. The original game asserts at its required-computer lookup.
[Missing service replay](ordinary-missions.md#missing-record-services-in-type-4-offers).
A selected record without Name or a matching person ends the attempt without
a reroll.
The canonical mailbox equals native internal@<company>.net under default
world.companies, while custom company providers retain their authored mailbox.
Native libc seeded-world parity remains outside the portable RNG/startup subset.

### Populated-world update cost

The existing paid journeys exposed full save encoding/validation on every idle
Desktop frame after the earlier 80-person population extension. A local stack
sample during a single journey reached currentSecurity -> encodeSessionRecord
-> decodeSessionRecord during a connection animation. Two concurrent journeys
hit their 360-second driver limits. No result from that failed batch is counted
as acceptance.

C++ now encodes the complete-world guard only when the selected security rule changes
the dispatch cursor, before recipients/events run. Those candidates retain the
complete-world guard and existing combined publication. Idle candidates use the
existing security guards and publish no world collections; unrelated edits
remain untouched. Owner-liveness checks remain on every world-update command.
Desktop uses dispatchesWorld to preflight/publish world views only for a captured
dispatch preview. Security/trace updates continue on idle frames. Scheduling
policy and the strict selected clock boundary remain in Lua.

The security check distinguishes preserving an unrelated draft edit on an idle
candidate from rejecting the same edit after actual dispatch preparation. The
generation stale-queue check now advances to a selected dispatch before testing
its full-world guard. Existing mail and record-claim checks retain their captured
bank, pending queue, stale, failure, payment-once and fresh-process assertions.

### Verification scope

The academic generation check compares 218 independently expected initial/live
cases, including empty qualifying cohorts, a selected player, maximum-length
fields, case-sensitive digit/None filters, duplicate names, unknown role and
rank-dependent family choices. The fixtures cover every degree subject,
professional qualification and subtype, exact public/assigned/Contact text,
payment/maximum/date/order, final RNG and codec round trips. The target has a
custom UTF-8 name and a non-retail address. Canonical people/records/file banks,
balances and the caller remain unchanged.

Separate replacement checks author different fragments, difficulty, payment,
Contact ceiling/answer and catalog text. Fourteen invalid-provider cases cover
phase, index, field, bounds, foreign IDs, duplicate terms, missing catalogs,
late errors and cadence-host access. Retired feature, exhausted/full board,
cancellation and missing Name/person checks retain the complete input state;
failed retained owners reject subsequent commands. Thirty-five ordinary
initial/live/sparse vectors preserve theft/deletion/encryption coverage after
the added family draw, including an independently selected heavy-encryption seed.

Passing local macOS results are retained for academic-mission-generation-contract,
mission-generation-contract, session-security-contract, session-mail-contract,
record-mission-contract, behavior-selection, behavior-lifecycle,
gameplay-pack-contract and base-catalog-contract. The app and required focused
targets build. The ordinary vector check was rerun after making its stale-queue
case an actual dispatch. The other shared publication checks retain their
passing results with unchanged behavior inputs.

The plain/deletion CTest journeys pass under their original time limits for
default/custom play, full saved-record hashes, fresh-process UI, profile bytes/
mtimes and recurring continuation. Their world assertions now check the earlier
population extension's 111 companies, 223 computers and 80 people. Recurrence
waits for a selected-visible offer rather than treating any new identity as a
clickable row. The encrypted default scenario passed decryption, its 3100-credit
reward, complete record/UI restore and recurring continuation. Its custom case
was rerun separately after moving the custom payment override after academic
rounding; it passes with 794 credits through the same restart checks. No default
encrypted rerun is claimed for that custom-only fixture change.

The final plain/deletion command was:

```sh
ctest --preset dev -R '^(mission-journey-contract|deletion-mission-journey-contract)$' --output-on-failure -j 1
```

The corrected encrypted custom scenario used:

```sh
env SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy python3 tests/mission_journey.py build/dev/mission-journey-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --encrypted --scenario encrypted-custom
```

Across existing tests, 85 files contain only exact dependency/feature revisions.
Other existing test changes update the ordinary vectors and stale dispatch,
populated-world/visibility assertions, custom payment injection and idle versus
dispatch guards. Changed Python/JSON parse and local documentation links resolve.
All 32 declared runtime pack files match staged source bytes. The resolved
gameplay SHA-256 under v146 is
`f5504ec300ee64535dac7d7f55478107ff5f68bad06aa3c050aee95d88ec97b4`.

These checks prove generated candidates and their contracts, not the new paid
academic UI journey. MS8c5c still owns default/custom actual
board/hack/edit/mail/Finance/Status, fresh-process and recurring acceptance.
Native executable, physical-input, visual/audio parity and other OS results are
not claimed.

## MS8c5c paid academic journey

The [paid journey harness](../../tests/mission_journey.cpp) and
[fixture driver](../../tests/mission_journey.py) now cover default/custom generated
academic missions through Desktop. They use the native contracts recovered above;
this acceptance slice changes no shipped code, Lua provider, host API, catalog,
runtime identity or save schema. Base 0.152.0/runtime v146, 30 behaviors/60 exports,
body 17 and the preceding resolved gameplay digest remain unchanged.

### Play, save and presentation

Both scenarios buy Password Breaker through the shop, complete the real starter
assignment and earn Novice access through paid ordinary work. No C++ fixture
assigns their ratings or inserts an academic mission. The selected generated type-4 job
uses its canonical academic role and person. Existing C++ controls present the
board/public terms, Contact money/target answers and agreement, with no upfront
award. Reply/Send carries the typed claim without an attachment. An unchanged
record produces the native incomplete response and retains the assignment.

The player then connects through the map with a relay route, discovers the actual
academic admin password, uses Proceed, searches the generated person and edits
the requested qualification through keyboard/text events. University class changes
retain the subject; added Other qualifications retain earlier entries. Commit
must show the exact success dialog. A complete expected-bank comparison checks
the new field, untouched fields/records/accounts, stable IDs and next ID. Valid
academic access survives the data edit.

The next Reply/Send reaches deferred completion and removes the original
assignment once. The default pays 3200 credits in this controlled world. The
replacement pays 794, changes the Uplink award and uses +37 rather than native -5
for the type-4 Neuromancer delta. Account logs, scores/ranks, notices and exact
balances are checked; the existing Finance, Status and paid-response UI presents
those outcomes. The protected academic target and its link remain available.

The same clock/scheduler then generates a later visible academic job. The custom
rule's live attempts choose the academic family and Other qualification with
`Lua qualification é`, while retaining player exclusion. Its cadence is thirty
minutes rather than the default twelve hours. That later job is accepted through
Contact, and the existing Mission pane displays its complete authored brief,
including the custom qualification. The explicit save contains that active typed
assignment and the completed record edit; the accepted offer must stay removed.

### Process and rule continuation

A separate process first matches the complete saved record hash, including the
active assignment, all banks, roles, RNG, counters and ordered schedule. It
restores no principal, connection or running task. The new process selects an
English catalog-only contributor that changes all four academic description
captions, with no rule replacement. Saved gameplay identity and raw objectives
remain unchanged. Finance/Status/reply views, remembered-code login, academic
search and committed qualification captions reopen through the normal controls.
The saved Mission description uses the changed catalog while its brief retains
the authored objective. A further academic job reaches the board without replaying
the completed payment or initialization.

After the explicit save, the original live GameSession continues uninterrupted
over three successive generation deadlines. A separate process restores that
save and evaluates the same controlled date inputs. Each dispatch commits before
the next boundary.
Complete resulting record hashes must match, covering world, RNG, assignment,
offer dates/IDs, successor deadlines and event insertion order. This is a
controlled continuation check alongside the actual UI clock/board continuation;
it does not substitute direct state edits for the paid journey. Existing
generation/mail/record-owner checks supply the stale, failed-publication,
unsupported and provider-error coverage rather than duplicating those matrices.

### Local checks and limits

The selected macOS commands are:

```sh
cmake --build --preset dev --target mission-journey-contract
ctest --preset dev -R '^academic-mission-journey-contract$' --output-on-failure
env SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy python3 tests/mission_journey.py build/dev/mission-journey-contract build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base --scenario default
```

The registered academic check covers both scenarios, their fresh processes and
profile bytes/mtimes remaining unchanged during reopening and continuation. The
representative file scenario covers the factored starter/offer helpers.

Captured synthetic record/update/restart layouts were inspected outside the
repository. Their placeholder fonts/artwork cannot establish retail readability
or pixel parity; caption/state/render-preflight assertions supply the scoped UI
evidence. No native executable, physical keyboard/IME, audible output, other OS,
container, remote host or hosted CI check is claimed. MS8c5 closes the academic
family; broader mission families and NPC/plot work remain in the mission plan.
