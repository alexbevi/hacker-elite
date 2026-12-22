# Criminal records and mission dependencies

<a id="ms8e1-native-record-foundation"></a>

## Native record foundation

Read-only recovery on 2026-11-16 uses project /Users/alex/Uplink.gpr, exact open
program /Linux/uplink.bin.x86, x86:LE:32:default, gcc, base 0x08048000. Imported
Program Information reports SHA-256
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
Analysis is complete and idle. Manager doctor accepts the program's basename;
its full-path comparison reports a mismatch against the basename inventory.
The MCP project/open-program and metadata/options checks independently establish
the exact program. No analysis, naming or type annotations were changed.

This checkpoint establishes ordinary/registered record fields, conditional RNG,
database metadata, the three ordinary objectives and numeric stores. It also
identifies the required cypher and saved challenge mechanisms. It enables no
criminal role, screen, rule or offer. Authentication invalidation, task/interface
lifetime and downstream arrest effects retain separate recovery/implementation
gates below.

## Records

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| RecordGenerator::GenerateRecords | 0x081549f0 | Pass the canonical person's age to social, criminal, academic and financial generators in that order. |
| RecordGenerator::GenerateRecord_Criminal | 0x08154470 | Produce Name/Convictions from age, native Uplink rating and the conditional draws below. Insert by Name. |
| RecordGenerator::GenerateRecords_Player | 0x08153720 | Registered-player criminal record has Name and exact Convictions None, with no criminal RNG draw. |
| RecordGenerator::GetCriminal | 0x08152800 | Resolve the fixed Global Criminal Database and Name; exact PLAYER maps to the registered handle. |

GenerateRecord_Criminal looks up the canonical person and reads its Uplink rating
at offset 0x20c. Rating zero takes the ordinary branch. R(100) values 0..19 enter
generation; others produce None. Attempts are R(4) + age/10. Nonzero rating takes
the agent branch. R(100) values 0..39 enter generation; attempts are rating + R(2).
Both branches call `NumberGenerator::RandomNumber` `0x08143e80` for the gate
and for the attempt count. The gate call sites are `0x08144c8` and `0x0814559`.
The count call sites are `0x08144ee` and `0x0814809`. The pinned Linux x86
instructions confirm that a failed gate skips the count call. The base rule
scales one portable 31-bit draw at each of these sites.

Each attempt draws RandomNormalNumber(6,6), truncates it to an integer and selects
the table below. IDs 4..7 consume the draw without appending a conviction. There
is no reroll. If no attempt appends text, the result is exact None. Every appended
conviction includes its trailing newline. A missing person or database asserts;
an unrecognized conviction ID aborts. The resulting record is inserted with
AddRecordSorted(...,"Name").

| ID | Ordinary raw bytes before newline | Agent raw bytes before newline |
| --- | --- | --- |
| 0 | Murder | High tech fraud |
| 1 | Armed Robbery | Willful destruction of data |
| 2 | Robbery | Theft of sensitive data |
| 3 | Petty theft | Unlawful access of classified data |
| 8 | Disturbing the peace | Falsifying academic results |
| 9 | Reckless driving | Illegal modification of credit rating |
| 10 | Man-slaughter | Illegally transfering funds |
| 11 | G-B-H | Credit card fraud |
| 12 | Rape | Destruction of financial data |

Disassembly at 0x08154514..0x08154536 and 0x08154834..0x08154856 saves the x87
control word, selects truncation with AH=0x0c, uses FISTP and restores the word.
The decompiler's ROUND spelling must not become nearest-integer rounding in Lua.
The existing extended-math/RNG contract needs independent vectors for this rule.

## Database and entry dependency

WorldGenerator::GenerateGlobalCriminalDatabase at 0x0815e470 creates the type-0
Global Criminal Database, Government owner, address 785.234.87.124, trace speed 10,
trace action 9 and targetable false. It adds Monitor type 1 and Proxy type 4,
both level 1 with data -1. Accounts are admin/readwrite/readonly, security 1/2/4.
The first two use GenerateComplexPassword; readonly uses GeneratePassword.
GenerateValidMapPos 0x08155fd0 runs before account generation. It draws x from
0..592 and y from 0..313 until the mask red channel is nonzero, then rejects
locations within one pixel in both axes. After 33 occupied attempts it accepts
the last land position. GenerateComplexPassword 0x0813fe10 consumes a discarded
pool word for the eight-byte length check, a second copied word, R(5), then
R(8)/R(26) mutation pairs. Its padded eight-byte buffer ends at the first NUL;
mutations beyond an earlier NUL remain invisible. GeneratePassword 0x0813fd80
samples the allocated wordlist extent and retries vacant slots. The selected
criminal constructor retains those retries.
[Record database password draws](password-administration.md#record-database-password-draws)

The welcome enters HighSecurity page 1. It lists UserID/password page 2 and
elliptic-curve cypher page 3, then proceeds to main menu page 4. Both challenges
have difficulty 180 and return to page 1. Search Records opens dialog page 7 at
security threshold 10, with script 15 opening criminal page 8. View Logs is page 6
at threshold 1; Security is page 9 at threshold 1. Generic page 5 has type 11;
criminal page 8 has type 16. The name dialog has the familiar 200x15 entry,
OK/Cancel and Return/Escape bindings.

The [authentication and Decypher contract](criminal-authentication.md) records
the recovered authority, persistence, grid, work and interface lifetime. Final
Proceed aggregates max(1, all option levels), opens the destination, resets the
options and increments the saved High Security Hacks score. Partial levels
survive reconnect and credential rotation. The 30-column, 14-row digit grid and
running task work have separate transient lifetimes. A password-only criminal
entry would omit a required mechanism.

SetTarget instructions at 0x080bcf34..0x080bcf5f truncate difficulty*42 directly
from x87 before ApplyVariance. ApplyVariance at 0x08143e10 computes a normal
offset with mean 0/variation 15 and truncates total*(offset+100)/100 in x87.
The linked contract records admitted Tick arithmetic and same-class retarget
behavior. Independent vectors and actual task/clock tests remain required.

Retail SOFTWARE_UPGRADES rows 7..9 at 0x0818fda8..0x0818fdef were re-read through
MCP. The title pointer is 0x0818f7fa, category 4, size 2 for every version.
Versions 1/2/3 cost 3000/5000/8000. These match the existing selected market data.
The [catalogue evidence](software-market.md#catalogue-construction) owns the table
layout and [row record](../../tests/fixtures/software-catalogue.json). The [purchased Decypher task](criminal-authentication.md#task-controls-and-targeting)
consumes these installed versions.

## Search and mutations

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| CriminalScreenInterface::Create | 0x080959b0 | Photo, name/border and history; Add/Clear/Arrest controls only at remote security below 3. Done returns without a draft commit. |
| CriminalScreenInterface::SetSearchName | 0x080954c0 | Start at the first non-system-account record and retain lowercased query. |
| CriminalScreenInterface::Update | 0x08095730 | Visible-only scan, one record after a strict truncated 100 ms interval. Show each candidate before comparing its lowercased name. |
| CriminalScreenInterface::UpdateScreen | 0x08095570 | Present Name even without a matching person; use the person's photo or image0. Missing Convictions retains its caption. |
| CriminalScreenInterface::ClearClick | 0x08095f30 | Require selected record and no running Proxy; replace Convictions with exact None and refresh, without success modal. |
| CriminalScreenInterface::AddConvictionClick | 0x08096300 | Require selected record and no running Proxy; append the input with the case-sensitive None rule below, clear input and refresh. |
| CriminalScreenInterface::ArrestClick | 0x08096570 | Check record/Proxy and the raw parole/newline predicate, then schedule an arrest and warning or reject. |

Add reads the live input caption. If Convictions exists and contains exact None
anywhere, it discards the previous text and uses only the input. Otherwise it
uses previous text, a newline and the input. An empty input has no separate
rejection. A missing Convictions field is not created. The input still clears.
Proxy denial uses Error / Denied access by Proxy Server and changes no record.
Clear's Record::ChangeField(char*,char*) call is 0x0811cc20. It calls AddField
when Convictions is absent, unlike Add's explicit GetField guard. A missing field
therefore remains absent after Add but becomes None after Clear. Fresh exact
program reads of these callbacks and ChangeField retain the pinned identity and
revision above.

Selected records.criminal-edit maps this mixed contract to a pure edit-permission
query and owned change candidates. Lua owns the security/Proxy and raw-history
policy; C++ validates the current canonical data record and publishes only its
Convictions field after complete-world/access/security guards. The explicit
full-principal and noncredential-record checks are standalone integrity boundaries,
not new native callback branches. C++ owns selection, input clearing after an
accepted Add, caption retention/refresh and dialogs. There is no UI host or extra
success outcome. The [public API](../content/records.md#criminal-edit-rules-and-publication)
keeps controller and Arrest/offer work separate.

The [kernel check](../../tests/criminal_edit.py) compares 896 independent default
candidates, then tests custom permissions/content, fresh VMs, malformed contracts,
module/phase/late errors, budget/cancellation and canonical checked publication.
It verifies raw bytes/field limits, bank-only changes, retained account/trace and
history authority, stale/foreign/moved commands and separate-process saved edits
without provider activation or writes. It does not exercise native execution,
record controls, physical input, actual Proxy work or paid criminal missions.

The constructors at 0x08096280/0x080962c0 initialize the per-interface timestamp
to zero. Update truncates the sampled accurate clock, requires a signed elapsed
interval strictly greater than 100 ms, and admits one record without catch-up.
IsVisible at 0x080954a0 checks the criminal_photo registration. After displaying
a nonmatch, Update advances the mutation cursor to the next record while leaving
the previous record displayed. Add/Clear use that advanced cursor and refresh it
without cancelling the query or changing the scan timestamp. An exhausted cursor
does nothing, including leaving the input intact.

WorldGenerator::GenerateGlobalCriminalDatabase at 0x0815e470 creates dialog 7:
name 0 0 at 150,200,200,15, OK 15 -1 at 150,240,80,15 and Cancel 4 -1 at
270,240,80,15. Script 15 opens records page 8; Cancel returns to menu 4.
Create places photo at 30,130,128,160, Name at 190,146,190,38 and history at
180,215,210,140. The initial Name is a single space and history is empty.
The optional new-conviction input is 180,354,180,16, Add is 360,355,30,15,
Clear is 30,315,128,15, Arrest is 30,335,128,15 and Done is 30,355,128,15.
CloseClick at 0x08096090 follows the configured menu without committing a draft.
No Return binding invokes Add.

NameDraw at 0x08096160 calls RemoteInterfaceScreen::DrawMainTitle at 0x080af550
with clipping, MenuText and large font 7. It draws one line at x,y+5+h/2.
NameBorderDraw at 0x08096150 calls border_draw at 0x080529a0 after the name,
inheriting MenuText. HistoryDraw at 0x080961c0 always calls textbutton_draw at
0x080554b0 with the highlighted flag. It clears the control, wraps to its full
width and draws DefaultText at x+10,y+10 with 15-pixel line steps, clipping
overflow and retaining the TextBorder. The new input uses the same border.
These exact-program reads use analyzed revision 1792877132011:770c9b27:4.

The standalone [CriminalRecordPage](../../src/app/criminal_record_page.h) maps
these presentation contracts to C++ and the remote.criminal.* catalog IDs.
Its view/input preflight surrounds the checked edit kernel without adding Lua
UI hosts or saved state. Requiring the original registrations and captured bank
is a standalone stale-view guard. The integer frame-clock bridge and Unicode
layout are explicit adaptations described in the
[controller contract](../content/records.md#criminal-record-presentation).
The [UI check](../../tests/criminal_record_page.py) covers native scan/cursor and
Add/Clear differences, real installed Proxy work, custom permissions/text,
rollback, retired controls, clipping pixels and disconnected saved views without
writes. Synthetic and retail-asset captures were inspected on macOS. The entry
fixture locks cells through the C++ grid mechanism; purchased Decypher remains
separately checked. These checks do not execute retail code or establish physical
input, audio, paid criminal missions or full native parity.

### Authorise Arrest

In the pinned Linux build, the Create callback registers Authorise Arrest for
security values below 3. ArrestClick is inert when the mutation cursor is -1.
It checks the criminal database Proxy before reading the selected row. A
missing Convictions field rejects the request. The predicate counts raw LF
bytes and requires more than one plus either literal substring `parole` or
`Parole`. It does not inspect the displayed draft or parse individual charges.

A successful click schedules the arrest at world time +180 minutes with the
row's raw Name and reason `breaking parole after 2 previous convictions`.
The constructor at `0x08167cc0` clears the address and the click never sets
it. The warning is inserted second, at +178 minutes, with the wrapped
arrest's date. The accepted dialog states the three-hour delay. A rejected
predicate produces the parole explanation and inserts neither event.

The [legal event runner](caught-legal-events.md#warning-and-due-execution)
resolves the captured name when the arrest becomes due. World::GetPerson
(`0x08170870`) checks for the registered Player handle before looking up
the raw name. The warning calls the base no-op implementation. The terminal
event updates status and produces arrest news. These paths were inspected
read-only in `/Linux/uplink.bin.x86` at revision
`1792877132011:0c9fe5fc:15`.

## Ordinary type-4 generation

MissionGenerator::Generate_ChangeData_CriminalRecord at 0x08136de0 uses minimum
difficulty 5, normal parameters 5/2, payment mean difficulty*1500 and variation
0.3 of that mean, acceptance min(difficulty+R(2),10), visibility min(difficulty,10).
The shared family dispatcher at `0x0813a850` chooses criminal with family 2.
The pinned Linux x86 calls for acceptance, subtype and backdating are
`0x08136e9e`, `0x081370c4`, `0x0813722f` and `0x08137249`. Each uses
`NumberGenerator::RandomNumber` `0x08143e80`. The default Lua provider scales
those draws and the matching-record index.

Disassembly at 0x08136e0b..0x08136e2d selects x87 truncation for difficulty.
The payment normal is stored to binary32 at 0x08136e98 before acceptance R(2).
At 0x08136f40..0x08136f8d it truncates, divides signed by 100 toward zero and
multiplies by 100. The non-clamped difficulty path at 0x081374a0..0x081374d2
multiplies the integer mean by a binary64 0.3 constant and stores variation and
mean to binary32. The clamped path passes 7500/2250. The Contact ceiling at
0x081372d7..0x08137310 multiplies integer payment by binary64 1.1 from 0x081b29c8
and truncates the extended product without an intervening binary64 store.
The independent generator model below checks these stores and RNG order.

R(3) selects:

- Discredit a rival: Convictions = None filter, objective Robbery in both fragments.
- Stop a hacker: Convictions = None filter, objective High tech fraud in both fragments.
- Clear a record: Convictions ! None filter, objective None in both fragments.

The selected record supplies Name. Choosing the registered player rejects without
reroll; the canonical person must exist. Empty matches produce no job. All use
the shared type-4 completion path. The hacker subtype does not add an agent-only
filter to Convictions = None. Success consumes hour R(96)/minute R(60)
backdating draws, Contact money/target/security answers, links and ordinary board
publication. Initial generation applies the date; live generation retains its
current creation time. The independent model below compares these predicate
bytes and numeric/RNG/order outcomes.

Fresh exact-program reads retain the pinned imported identity and analyzed
revision 1792877132011:770c9b27:4, with no unsaved changes. In addition to the
generator and family dispatcher, RecordBank::GetRecords at 0x0811cfe0 proves
case-sensitive strcmp equality/inequality and exclusion of absent fields.
GetRandomRecord at 0x0811d4f0 selects once in retained bank order, including a
singleton draw; its empty-list path consumes no index draw. The generator then
rejects the registered player without another selection. The hacker branch uses
the same Convictions = None query as rival and has no agent-only predicate.

missions.generate maps this family to Lua's criminal function and
mission-generation-v7. The new criminal_computer host observes the saved
canonical role's one-based computer index, independently of name/type/address,
or zero for an unknown/absent role. Standalone retains the family and difficulty
draws and returns without an offer. The original game asserts at its
required-computer lookup. [Missing service replay](ordinary-missions.md#missing-record-services-in-type-4-offers).
C++ validates owned candidates through the existing record_offer and Contact
operations.
The thirteen missions.criminal.* catalog entries preserve recovered descriptions,
brief whitespace/spelling, public terms and Contact answers. Conviction/filter
identities remain Lua data. [The pack contract](../content/mission-generation.md#initial-ordinary-mission-generation)
defines the API and deliberate differences.

[The generator check](../../tests/criminal_mission_generation.py) independently
models the type/family/employer draws, binary32 normal stores, signed truncation,
payment/Contact ceiling, all three subtype filters, bank order, player rejection,
backdating and complete formatted text. Its default cases include empty,
singleton/player, duplicate-name, absent/empty/case-sensitive/max-size fields and
unknown/absent roles. Custom candidates change terms/fragments/cadence through
the same API; phase/late errors and retired v6 reject without candidate/RNG
publication. Existing academic/social/file checks retain their own contracts.
The paid journey below checks gameplay and saved continuation separately from
these generator comparisons.

## Paid missions and saved continuation

[The journey driver](../../tests/mission_journey.py) supports --criminal with
criminal-default and criminal-custom. Paid file work earns Intermediate rank
and funds actual Decypher/Proxy Disable purchases. Password Breaker and Decypher
work drive the two-part entry, followed by the recovered scan, Proxy denial/work,
Add or Clear, incomplete retry and deferred payment. Complete-bank edit checks
protect IDs, unrelated fields and credentials. Later recurrence permits the
reset owner's password updates while comparing all other fields. Finance,
Status and employer mail present the accepted reward and rating consequences.
The fixture supplies discovered real relay links to allow the native work/trace
timing; it does not establish native world generation or route/input parity.

The default paid case adds High tech fraud. The custom case clears a record at
a relocated Lua-owned database and changes rewards. Its later live generator
supplies a UTF-8 conviction, brief, payment and cadence through the existing
providers and C++ controls. Both save an accepted recurring assignment.
Fresh processes compare the complete saved record and three controlled
world/RNG/queue projections at generation boundaries. Actual later assignments
also reach the board, Contact and mission brief under the live frame clock.
The controlled projections and live UI observations have separate assertions.

Catalog-only changes replace the saved descriptions without changing known
facts. Another selected generator uses fifteen-minute recurrence, payment 888
and a different UTF-8 conviction; both saved origins produce two further
assignments through the same controls. Custom known criminal facts skip an
erroring initializer, and known-world source reads are forbidden. Restores start
disconnected without grants or tasks; another actual entry presents saved
history. Profile bytes and mtimes remain unchanged during all inspection phases.

Both synthetic journeys and retail-asset saved views pass on macOS. Record/photo
and authored UTF-8 brief captures were inspected with the standalone software
renderer. Existing default file and custom social journeys also pass. No shipped
rule, VM API or saved schema changes in this acceptance work.
Native executable, physical input and audible parity remain unverified. Arrest,
Logs, Security and broader mission families retain their separate mechanisms.

## Criminal record ownership

Raw conviction lists, probability/count/outcome rules, initialized metadata,
permissions and mission objectives belong in selected Lua. C++ owns canonical
record/role validation, staged publication, two-part authentication and the
Decypher task. Challenge levels require saved C++ state. Cell/task progress and
callback authority have separate lifetimes. Arrest needs the native event
mechanism and its downstream effects.

See the [current records contract](../content/records.md) for the implemented
boundary and the [audit](../../AUDIT.md) for remaining record gameplay.

<a id="ms8e1-checks-and-limits"></a>

## Checks and limits

Current MCP program options match the pinned imported hash; metadata and analysis
state match the reference above. Direct function reads establish record draw
branches, insertion, registration, generator filters and Contact/date order.
Disassembly confirms the record/generator truncations and binary32 stores.
The three market rows and their Decypher title bytes match the retained catalogue.
Native save/load functions establish persisted challenge levels, independently
of how a future standalone UI presents them. The shared admitted-CPU cadence
remains owned by [the CPU contract](task-cpu-policy.md).

Local document targets, provenance/address review and diff checks pass. This
documentation-only checkpoint needs no build or gameplay suite. It does not
execute native Uplink or establish a playable criminal family, full startup/RNG
parity, standalone partial-challenge persistence or any arrest consequence.

<a id="ms8e2-selected-criminal-record-rules"></a>

## Selected criminal record rules

The recovered record generator maps to org.hackerelite.base:records.criminal,
criminal-record-v1. Lua owns the raw conviction lists, ordinary/agent gate,
attempt count, normal draws, skipped IDs and exact None/trailing-newline output.
registered emits Name/None without RNG. The [public contract](../content/records.md#selected-criminal-record-generation)
defines name/age/rating inputs and bounded candidate hosts explicitly; it does
not expose native pointers or use a UI script.

CriminalRecordRule supplies the extra captured Uplink-rating argument through
the shared PersonRecordRule mechanism. Academic/social keep their existing
name/age signatures. C++ validates the selected feature/schema/signatures,
input ranges, exact Name, raw fields, invocation/cancellation and owned RNG
candidate. It contains no conviction table or generation choice. Each call
activates a fresh selected VM; no provider locals survive. No world record, ID,
role, screen, assignment or save is changed by this candidate API.

The agent-count addition at 0x0815480e is a 32-bit LEA followed by signed TEST/JLE
at 0x08154811..0x08154813. Default Lua therefore wraps rating+R(2) before the
positive-count loop. INT32_MAX plus one consumes its two gate/count draws and
produces None. A huge positive count instead hits invocation limits and rejects
without returning partial fields/RNG. Custom providers may handle the same
nonnegative signed-32 rating without that default loop.

Runtime v157/base 0.164.0 adds one provider, two exports and one Lua script:
36 providers/scripts, 72 exports, 38 manifest/script/catalog runtime files.
All schemas stay null, the English catalog remains 1352 and records remain body
20. Existing Lua providers are unchanged. Eighty-five existing test files advance
only their exact active base dependency pin. Criminal role/world preparation,
playerConvictions projection, cypher access, editing and generation remain gated.

<a id="ms8e2-checks-and-limits"></a>

### Checks and limits

Local macOS checks pass:

```sh
cmake --preset dev
cmake --build --preset dev --target criminal-record-contract academic-record-contract social-security-record-contract hacker-elite-pack-probe hacker-elite
ctest --preset dev -R '^(criminal-record-contract|academic-record-contract|social-security-record-contract|behavior-selection|gameplay-pack-probe)$' --output-on-failure
```

All five selected tests pass in 16.06 seconds. The criminal driver compares 234
vectors against an independent Python rational/binary80/binary32 RNG model.
They cover both probability boundaries, all thirteen conviction IDs for both
branches, zero attempts, positive attempts that append nothing, trailing newlines,
age boundaries, ordinary/agent ratings, extreme seeds and signed count wrapping.
Fields and final RNG must both match. The registered export consumes no draw.
Separate replacements change raw lists, use all three inputs, author UTF-8/CRLF
fields, omit Convictions and prove fresh VM locals. Invalid declarations,
module-time host calls, private late errors, large default work and cancellation
reject without fallback or revival. Shared malformed-field/RNG validation remains
owned by the academic/social contracts; both regressions pass unchanged.

The initial test compilation required explicit JSON conversions under the
project's JSON configuration. That driver-only error is corrected. The final
focused build and app build pass without warnings. Source and staged manifests,
catalogs, 38 runtime files and resolved gameplay identity match. The selected
digest is cc3461d84f5ffd0c2f1f169fd300419be68df60eed784beae995626d3b2fe8d0.
Python/JSON syntax, pin-only payload comparisons, document targets and staged
diff checks pass.

These are pure rule, binding, candidate-validation and staging checks. They do
not establish criminal world insertion or save/reload, usable cypher/editing,
paid criminal gameplay, native startup/RNG-stream or UI/audio/physical parity.
The existing paid journeys were not replayed for an unused record provider and
version-only fixture pins. No other-OS, VM/container or hosted check ran.

<a id="ms8e3a-role-and-cypher-storage"></a>

## Role and cypher storage

The native constructor and challenge contracts above establish two independent
facts. GenerateGlobalCriminalDatabase 0x0815e470 creates the canonical database,
while password and cypher pages each receive difficulty 180. Equal defaults do
not make those difficulties one field. HighSecurityScreen option security is a
third saved fact; its authority and reset contract remains a separate slice.
This checkpoint reuses the verified program identity above and adds no new
native or executable-parity claim.

SessionCriminalDatabase stores only an optional canonical host reference.
SessionState.criminal is independently optional, preserving unknown preparation,
prepared absence and a present role. The existing SessionComputer/RecordBank
owns accounts, raw Convictions, deleted-ID gaps and record order. Its new optional
cypherDifficulty is independent of loginDifficulty. C++ owns transport and
integrity. Lua will own role selection, difficulties, sources/accounts and
selected field insertion during world preparation. No Lua host, provider or UI
controller is added by persistence alone.

HESESS01 body 21 requires criminal and per-computer cypher_difficulty. Older
bodies decode both as unknown without inference, Lua, RNG or file writes.
Present references must resolve to a canonical computer and cannot alias
academic, social or initialized roles. Known absence needs no company world.
Difficulty is null or a nonnegative int32, with zero and INT32_MAX retained.
These are standalone integrity limits, not a new native work formula.

The codec checks unknown/absent/present distinctions, separate difficulty values,
private bank bytes/IDs, independent legacy playerConvictions, malformed shapes,
missing/extra fields, numeric types/bounds, dangling roles and all initialized
role collisions. Existing legacy conversions remove only the new fields before
exercising their original version-specific rejection and preservation assertions.
The CLI matrix checks legacy role absence and current-body framing. Fresh
processes inspect and explicitly save custom metadata/history through alternating
slots, compare the complete state, retain original slots after failed publication
and retry, and preserve profile bytes/names/mtimes during inspection. Sanitized
probe output exposes the role only, excluding new private bank contents.

Selected local macOS checks build session-record-contract,
session-storage-contract, hacker-elite-session-probe,
hacker-elite-session-storage-probe, hacker-elite-pack-probe and
company-world-contract, then run:

```sh
ctest --preset dev -R '^(session-record-contract|session-record-probe|session-storage-contract|session-storage-probe|company-world-contract)$' --output-on-failure
```

The company check separately verifies Lua-selected name sources/composition.
The four non-storage-probe CTests pass. The storage probe ran 17 cases; 16 passed,
and the new unknown/absent case initially used the fixture generation instead
of the supplied saved generation in its expectation. After correcting that
expectation, its named rerun passes both phases:

```sh
SDL_AUDIO_DRIVER=dummy /usr/local/bin/python3 tests/session_storage.py build/dev/hacker-elite-session-storage-probe build/dev/hacker-elite-session-probe build/dev/hacker-elite-pack-probe build/dev/_deps/icu_source-src/source/data/in/icudt79l.dat packs/org.hackerelite.base SessionStorage.test_criminal_preparation_unknown_and_known_absent_survive
```

The remaining passing checks were not repeated. Python syntax, new local links
and the complete diff also pass inspection. No world initializer, canonical
player-history projection, authentication grant, saved challenge levels, cypher task, criminal
editing or offer is enabled here. Runtime v157/base 0.164.0, the 1352-message
catalog and null provider schemas remain unchanged. This storage check does not
establish visual, audible, paid-gameplay or native executable parity.

<a id="ms8e3b-selected-criminal-world-candidates"></a>

## Selected criminal world candidates

The pinned project/program, language/compiler/base/hash and idle analyzed state
were reverified before reading GenerateGlobalCriminalDatabase 0x0815e470,
GenerateValidMapPos 0x08155fd0, GenerateComplexPassword 0x0813fe10,
GeneratePassword 0x0813fd80 and GenerateRecords_Player 0x08153720. The responding
program remains /Linux/uplink.bin.x86, revision 1792877132011:770c9b27:4, without
unsaved changes. No Ghidra annotations or analysis were changed.

Selected world.criminal maps the recovered database/password setup and calls
selected records.criminal for captured people and the registered handle. Lua
chooses raw metadata, difficulty, passwords/resources, cohort/order, sorting and
legacy history copying. C++ reuses the scoped world builder to validate new
objects and stable bank IDs, and returns the whole candidate with RNG. Existing
companies/computers, people, independent phases and banks remain read-only.
An already known phase skips activation and sources, including known absence.
The independent provider preserves world.population's existing exports.

The default uses the native raw values/accounts and Name insertion above.
A known legacy playerConvictions value, including empty bytes, replaces the
new registered Convictions field in Lua. Unknown legacy history uses the selected
registered rule. This preserves known facts without installing a second active
initializer. The canonical projection and opening integration below consume
these candidates. Supported phases do not reproduce the native interleaving of
social, criminal, academic and financial generation, so they retain a supported
deterministic stream rather than claim full native startup RNG equivalence.

[criminal_world.py](../../tests/criminal_world.py) models placement, discarded and
copied password draws, padded mutation buffers, exact criminal fields and sorted
insertion independently. Nine vectors combine three seeds with ordinary,
occupied-first-position and short-password inputs. Its model reuses the
independent rational/binary80/binary32 criminal arithmetic reference.
[criminal_world.cpp](../../tests/criminal_world.cpp) compares every resulting
record ID/field and final RNG, metadata, accounts, challenge difficulties and
existing complete session bytes after removing only the appended candidate.

Custom selection changes endpoints, names/owners, independent difficulties,
sources, cohort/filter/order, sort key, nested raw fields and RNG. A new-record
field patch uses its returned stable ID. Invalid exports/features/schema,
module/late/nested errors, budgets, old-computer/record writes, duplicate setup,
unknown IDs/history, invalid keys and cancellation discard the candidate.
Default legacy-history preservation and deliberate absence have separate checks.
Explicit default/custom/absent saves reopen in a fresh process under an erroring
replacement without activation, source access, record/RNG changes or file writes.

The public API is [the current pack contract](../content/world.md#selected-criminal-world-preparation).
Normal session opening activates this mechanism as described below. Entry and
Decypher have their [own contract](criminal-authentication.md); editing, Arrest
and criminal mission offers remain separate.

<a id="ms8e3c1-canonical-registered-history"></a>

## Canonical registered history

A fresh exact-program read of RecordGenerator::GetCriminal 0x08152800 confirms
that PLAYER maps to the registered handle before Name lookup in the criminal
bank. ContactScreenInterface::SetMission 0x080950d0 calls that lookup, requires
Convictions and counts LF bytes. Exactly-minimum rank plus at least one LF
exposes refusal; higher rank passes. Missing record/field asserts natively.
GetRecordFromName 0x0811d8f0 builds a Name query after MakeSafeField 0x0811ca20
replaces semicolons with periods. GetRecord 0x0811d590 returns the first query
result, including when several records match. The standalone typed bank lookup
uses exact saved Name bytes, an explicit extension of its raw-field contract
rather than the native query-language sanitization. These reads retain the
pinned x86/gcc identity and revision above.

SessionState::playerCriminalHistory projects the registered record's raw field
from the canonical role. Contact passes this owned optional string to selected
eligibility. Missing canonical data remains unknown; known empty remains known.
Fact preparation suppresses its legacy convictions export for a present role,
even with missing canonical fields, while independently preparing missing terms.
Unknown/absent roles retain legacy history as an explicit standalone compatibility
choice. No bank field is generated merely to make Contact succeed.

A new role candidate must preserve a known compatibility carrier's history.
Default Lua copies it through the existing public host, and custom candidates
that lose it reject without publication. Already known roles skip initialization
and this migration check, retaining later edits over stale compatibility bytes.
Live Contact tests deliberately conflict the two sources, including missing
records/fields and higher-rank behavior. Fact and migration checks cover raw
empty/CR/LF/UTF-8 bytes, independent terms, failing legacy initializers, custom
preservation/rejection and fresh-process restoration without file writes.
The [current ownership contract](../content/records.md#canonical-player-criminal-history)
adds no script API, provider, runtime or save schema. Normal opening below uses
this authority; criminal record editing and mission mechanisms follow separately.

## Normal session opening

Fresh read-only recovery at the pinned project/program and revision above confirms
WorldGenerator::GenerateAll 0x08162650 calls GenerateSpecifics before
GeneratePlayer and GenerateRandomWorld. GenerateGlobalCriminalDatabase 0x0815e470
creates the bank and accounts. ScriptLibrary::Script33 0x08060ea0 calls
RecordGenerator::GenerateRecords_Player 0x08153720 after registration. That
routine inserts the registered Name and exact Convictions None directly into
the criminal bank, without a separate criminal RNG draw. GetCriminal 0x08152800
resolves the registered record for subsequent observations. These native
owners establish canonical history, not a new modding API or full seeded-world
parity.

Frontend's full-world creation mode defers Contact terms and legacy history.
prepareSession in game_session.cpp prepares selected criminal facts after initialized
computers, then missing high-security requirements, initial offers and Contact
facts. A new canonical role therefore receives selected registered history
without an earlier compatibility None overwriting it. Known legacy bytes migrate
unchanged; known roles skip that check so later canonical edits win over a stale
compatibility carrier. The existing starter/probe mode retains its compatibility
behavior. The supported phase order retains the previously documented differences
from native interleaved generation.

[The opening contract](../../tests/criminal_opening.py) checks full default/custom
worlds, selected registered fields, known absence, migration, failed preparation
and canonical password-only partial authority. Explicit saved history/levels
reopen in another process under erroring criminal providers and forbidden
sources, without record or storage changes. The Frontend startup owner checks
new opening and known-world restore. Existing independent criminal vectors own
native field/RNG comparisons; these checks do not establish native full-world
RNG, physical-input, audible or full gameplay parity. Criminal record editing and
ordinary offers use the controller, generator and paid journey contracts above.
