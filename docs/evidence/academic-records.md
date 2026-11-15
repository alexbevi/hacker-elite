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
registered handle. ScriptLibrary::Script33 0x08060ea0 passes its entered
username directly after Agent::SetHandle. There is no separate real-name input
on that path. The standalone candidate API takes the caller-supplied identity.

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
or fixed retail address. The [schema](../CONTENT_PACKS.md#generated-person-and-service-storage)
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
| WorldGenerator::GenerateRecords | 0x081549f0 | Canonical person lookup supplies age. Social, criminal, academic and financial generation run in that order. |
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
[The public API](../CONTENT_PACKS.md#selected-academic-population) defines custom
replacements, empty suppression, errors, text recipes and integrity limits.

Opening prepares company facts then population before initial mission attempts.
Known populations, including known empty ones, skip provider/source access.
Missing saved population prepares once without writing during read or restored
publication. Explicit save persists it. New-session first save includes it.
Neither restore path replays initial offers. Selected-provider errors reject the
whole candidate without fallback or publication of RNG/partial records.

The supported order differs from full native startup: ordinary company facts
currently precede this fixed-service/human subset. Seven banks, other fixed
services, central/LAN computers, social/criminal/financial predecessor records
and their draws, CEO/admin selection, native warm-up and active NPC simulation
remain unfinished. Portable SessionRandom is not native libc seed parity. These
omissions prevent a claim of identical native seeded population. Academic search,
permission/edit UI and paid type-4 jobs remain separate slices.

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
