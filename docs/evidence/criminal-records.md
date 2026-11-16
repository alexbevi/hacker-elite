# Criminal records and mission dependencies

## MS8e1 native record foundation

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
There is no attempt-count draw when the probability gate fails.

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
selects a valid pool index. The supported dense pool has no index holes.
[Shared password recovery](proxy-disable.md#ms8d3a3a-selected-reset-candidates)
records the disassembly and exceptional assertion path.

The welcome enters HighSecurity page 1. It lists UserID/password page 2 and
elliptic-curve cypher page 3, then proceeds to main menu page 4. Both challenges
have difficulty 180 and return to page 1. Search Records opens dialog page 7 at
security threshold 10, with script 15 opening criminal page 8. View Logs is page 6
at threshold 1; Security is page 9 at threshold 1. Generic page 5 has type 11;
criminal page 8 has type 16. The name dialog has the familiar 200x15 entry,
OK/Cancel and Return/Escape bindings.

HighSecurityScreenInterface::ProceedClick at 0x0809bf40 takes the maximum recorded
security of its options. Only a value below 10 permits the configured next page;
it publishes Valid/security, resets the challenge statuses and increments the
player's access counter. Create at 0x0809b8c0 records the current remote security
for the option whose page equals the previous screen, only when below 10. Any
completed option on a monitored host starts tracing. SystemClick at 0x0809c0e0
opens that option's page. A readonly password level 4 plus cypher level 1 therefore
produces final level 4, not an admin upgrade.

HighSecurityScreen::ResetSecurity at 0x0810eb30 writes 10 to each option and has
one direct caller, the final Proceed. HighSecurityScreen::Save/Load at
0x0810ec40/0x0810ecb0 serialize its option list. MenuScreenOption::Save/Load at
0x0810fdf0/0x0810fe90 serialize both the page at 0xc4 and security at 0xc8.
Completed challenge levels are native saved computer facts, not merely transient
UI flags. Reconnect/removal/reset callers and explicit restore tests remain
required before choosing standalone persistence and authority semantics.
RunNewLocation at 0x080aed20 destroys the current interface, resets previous/current
page and Guest/security 10, but does not reset HighSecurityScreen option facts.
CypherScreenInterface::Remove at 0x08096ae0 removes controls, not saved challenges.

CypherScreenInterface::ProceedClick at 0x08096ed0 requires NumUnLocked()==0 and
publishes Admin/1 before returning to its configured page. Its bypass at
0x08097000 publishes the same result directly. Cell state is 30x14, 420 total.
CypherLock(row,column) at 0x080969a0 counts a cell once and sets its digit to 9.
Random CypherLock at 0x08096d60 draws row R(30), column R(14), retrying locked cells.
Cycle at 0x08096dc0 changes unlocked digits and counts locked digits down to zero.
Update at 0x08096e70 cycles only after a strict 75 ms interval. These presentation
details belong to a C++ controller; game permission/work remains selected policy.

Decypher::SetTarget at 0x080bce80 accepts a cypher screen only while idle, moves to
the target control, stages ApplyVariance(difficulty*42,15), starts monitored
tracing when applicable, reveals Decyphering... and enters work. Tick at
0x080bc680 runs only while its interface is visible. It observes the current
cypher screen, accumulates CPU*version work, adjusts progress and locks cells.
At completion it locks all remaining cells, enters terminal state and retires
on a subsequent tick. Interface recreation, movement ordering and same-ID
retarget behavior still need bounded lifetime recovery. A password-only criminal
entry would omit a required native mechanism.

The task constructor at 0x080bd400 starts idle with zero work/total. Close at
0x080bc970 removes that task. ClickCypher at 0x08097120 dispatches the active
cypher screen to the selected program; it does not manually solve cells. Tick
retires an active task if the current interface has another ScreenID. It uses
the current cypher interface rather than retaining its original host, so same-ID
screen replacement needs an explicit native/standalone lifetime decision.

SetTarget instructions at 0x080bcf34..0x080bcf5f truncate difficulty*42 directly
from x87 before ApplyVariance. ApplyVariance at 0x08143e10 computes a normal
offset with mean 0/variation 15 and truncates total*(offset+100)/100 in x87.
Tick at 0x080bc76f..0x080bc7a3 truncates CPU units times binary32 installed version
without storing that product to binary32 first. Its progress width is truncated
work/total*120; the integer percent used to reveal locked cells is also truncated.
Independent vectors and actual task/clock tests remain required.

Retail SOFTWARE_UPGRADES rows 7..9 at 0x0818fda8..0x0818fdef were re-read through
MCP. The title pointer is 0x0818f7fa, category 4, size 2 for every version.
Versions 1/2/3 cost 3000/5000/8000. These match the existing selected market data.
The [catalogue evidence](software-market.md#catalogue-construction) owns the table
layout and [row record](software-catalogue.json). Market availability currently
does not imply an implemented Decypher task.

## Search and mutations

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| CriminalScreenInterface::Create | 0x080959b0 | Photo, name/border and history; Add/Clear/Arrest controls only at remote security below 3. Done returns without a draft commit. |
| CriminalScreenInterface::SetSearchName | 0x080954c0 | Start at the first non-system-account record and retain lowercased query. |
| CriminalScreenInterface::Update | 0x08095730 | Visible-only scan, one record after a strict truncated 100 ms interval. Show each candidate before comparing its lowercased name. |
| CriminalScreenInterface::UpdateScreen | 0x08095570 | Read Name/Convictions and use canonical photo or image0. Missing text fields retain their captions. |
| CriminalScreenInterface::ClearClick | 0x08095f30 | Require selected record and no running Proxy; replace Convictions with exact None and refresh, without success modal. |
| CriminalScreenInterface::AddConvictionClick | 0x08096300 | Require selected record and no running Proxy; append the input with the case-sensitive None rule below, clear input and refresh. |
| CriminalScreenInterface::ArrestClick | 0x08096570 | Check record/Proxy and the raw parole/newline predicate, then schedule an arrest and warning or reject. |

Add reads the live input caption. If Convictions exists and contains exact None
anywhere, it discards the previous text and uses only the input. Otherwise it
uses previous text, a newline and the input. An empty input has no separate
rejection. A missing Convictions field is not created. The input still clears.
Proxy denial uses Error / Denied access by Proxy Server and changes no record.
HistoryDraw at 0x080961c0 always calls textbutton_draw with the highlighted flag.

Arrest counts newline bytes in Convictions and accepts only more than one newline
plus a substring parole or Parole. It schedules ArrestEvent for current time
+180 minutes, reason breaking parole after 2 previous convictions, with a warning
two minutes earlier. The UI says the man will be arrested in 3 hours. Otherwise
it gives Arrest Not Authorised and the two-prior-convictions/parole explanation.
Downstream NPC/player arrest, warning/news and saved event identity are not yet
recovered here. Do not implement a success-only arrest button.

## Ordinary type-4 generation

MissionGenerator::Generate_ChangeData_CriminalRecord at 0x08136de0 uses minimum
difficulty 5, normal parameters 5/2, payment mean difficulty*1500 and variation
0.3 of that mean, acceptance min(difficulty+R(2),10), visibility min(difficulty,10).
The shared family dispatcher at 0x0813a850 chooses criminal with family 2.

Disassembly at 0x08136e0b..0x08136e2d selects x87 truncation for difficulty.
The payment normal is stored to binary32 at 0x08136e98 before acceptance R(2).
At 0x08136f40..0x08136f8d it truncates, divides signed by 100 toward zero and
multiplies by 100. The non-clamped difficulty path at 0x081374a0..0x081374d2
multiplies the integer mean by a binary64 0.3 constant and stores variation and
mean to binary32. The clamped path passes 7500/2250. The Contact ceiling at
0x081372d7..0x08137310 multiplies integer payment by binary64 1.1 from 0x081b29c8
and truncates the extended product without an intervening binary64 store.
These observations still need independent arithmetic/RNG generation vectors.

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
current creation time. Full predicate bytes and numeric/RNG/order vectors remain
required before enabling this branch.

## Ownership and next bounded work

Raw conviction lists, probability/count/outcome rules, initialized metadata,
permissions and mission objectives belong in selected Lua. Display text belongs
in English catalogs. C++ owns canonical record/role validation, staged publication,
two-part authentication, the scan/controller, Decypher task lifetime and
UI timing. Challenge levels need explicit saved C++ mechanism state; cell/task
progress and callback authority have separate lifetimes. Arrest needs a real
saved event and downstream world mechanism.

The [mission plan](../MISSIONS_PLAN.md#implementation-sequence) uses this order:

1. Add selected criminal record generation with independent conditional RNG/raw
   byte vectors and custom lists. Do not insert records or enable offers yet.
2. Add independent known/missing/absent role storage and selected preparation.
   Preserve known people/social/academic/initialized facts and explicit save policy.
   Resolve the existing playerConvictions projection against canonical ownership.
3. Finish cypher/task and challenge lifetime recovery. Then add saved challenge
   state, usable HighSecurity/cypher and selected Decypher work before opening the
   database UI. Prove partial/full authority, scope retirement and failures.
4. Add search/Add/Clear with selected permissions and real Proxy work. Keep Arrest
   explicitly unavailable until its event/consequences are implemented.
5. Validate/enable the three ordinary type-4 subtypes, then complete default/custom
   paid, recurring, save/reload, changed-rule and retail-asset UI acceptance.

These are proposed boundaries, not implemented pack IDs, host APIs or schemas.

## MS8e1 checks and limits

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

## MS8e2 selected criminal record rules

The recovered record generator maps to org.hackerelite.base:records.criminal,
criminal-record-v1. Lua owns the raw conviction lists, ordinary/agent gate,
attempt count, normal draws, skipped IDs and exact None/trailing-newline output.
registered emits Name/None without RNG. The [public contract](../CONTENT_PACKS.md#selected-criminal-record-generation)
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

### MS8e2 checks and limits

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

## MS8e3a role and cypher storage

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

## MS8e3b selected criminal world candidates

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
initializer. The canonical bank/history projection and opening activation are
separate work. Supported phases do not reproduce the native interleaving of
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

The public API is [the current pack contract](../CONTENT_PACKS.md#selected-criminal-world-preparation).
This mechanism does not activate criminal session opening or supply two-part
login, challenge grants/completion, Decypher, editing, Arrest or mission offers.

## MS8e3c1 canonical registered history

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
The [current ownership contract](../CONTENT_PACKS.md#canonical-player-criminal-history)
adds no script API, provider, runtime or save schema. Normal criminal opening,
two-part authentication and playable mission mechanisms remain subsequent work.
