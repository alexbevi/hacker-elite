# Social-security missions

## MS8d1 native recovery

This is a read-only recovery checkpoint after MS8c5. It enables no computer,
record rule, tool or generated offer. The current standalone supports academic
type-4 missions; the social-security branch remains unavailable without a reroll.

The responding project is `/Users/alex/Uplink.gpr`, program
`/Linux/uplink.bin.x86`, imported from the GOG Linux retail executable.
Language is `x86:LE:32:default`, compiler gcc, image base `0x08048000`,
6710 functions, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Analysis is complete and idle. Function responses retain revision
`1792877132011:770c9b27:4`, with no unsaved changes. Manager doctor reports a
basename/full-path mismatch for the open program; project info and the open
program inventory independently return the exact `/Linux/uplink.bin.x86` path.
Metadata and Program Information confirm the executable identity above.

### Database and population

| Qualified function | Address | Contract |
| --- | --- | --- |
| WorldGenerator::GenerateInternationalSocialSecurityDatabase | 0x0815dbe0 | Create the protected Government computer and its login, search and record screens. |
| RecordGenerator::GenerateRecord_SocialSecurity | 0x08153260 | Generate five raw fields from the person's name/age and five ordered draws. Insert sorted by Social Security. |
| RecordGenerator::GenerateRecords_Player | 0x08153720 | Insert the fixed registered-player social record sorted by Name, separately from ordinary people. |
| RecordGenerator::GenerateRecords | 0x081549f0 | Resolve the canonical person and call social, criminal, academic and financial generation in that order. |
| RecordGenerator::GetSocialSecurity | 0x081528c0 | Resolve the fixed database; translate PLAYER to the registered handle before exact Name lookup. |
| RecordBank::AddRecordSorted | 0x0811c820 | Insert before the first existing field value greater under strcmp; equal values retain insertion order. |

The database has raw name `International Social Security Database`, address
`653.76.235.432`, company Government, type 0, trace speed 15 and trace action 5.
It is not targetable. Placement uses GenerateValidMapPos. Proxy type 1 and
Monitor type 4 are both level 1 and enabled. The UserID difficulty is 120.
Three account records are appended in admin/readwrite/readonly order, with
generated passwords, security values 1/2/4 and a Social Security field of -1.
These accounts and personal data share one bank.

For an ordinary person, the native calls are R(12), R(28), R(99999999), R(5),
R(5), where R(n) is the existing recovered RandomNumber range 0 through n-1.
The first draw chooses month, the second day. Raw fields are:

| Field | Default value |
| --- | --- |
| Name | Canonical person name. |
| D.O.B | `string.format("%d - %d - %d", day + 1, month + 1, 2010 - age)`. The year uses the fixed integer 2010. |
| Social Security | Decimal `10000000 + R(99999999)`. It is not constrained to eight digits. |
| Marital Status | Single, Married, Seperated, Divorced or Widowed, in draw order. The legacy spelling Seperated is data. |
| Personal Status | Employed, Un-Employed, Student, Self-Employed or Deceased, in draw order. |

There is no age-dependent status filter or uniqueness retry for social numbers.
Ordinary records use lexical Social Security insertion, not numeric sorting.
The registered record instead has D.O.B `24 - 3 - 1989`, Social Security
`14011401`, Marital Status Single and Personal Status Self-Employed, with the
registration handle as Name. It consumes no random draw. Its Name-sorted
insertion must not globally reorder the existing bank by a different key.
Malformed native state asserts rather than supplying a missing person or bank.

### Search, drafts and commit

| Qualified function | Address | Contract |
| --- | --- | --- |
| ScriptLibrary::Script17 | 0x080616f0 | Copy the name widget into a 128-byte buffer, open page 6 on the current computer and start the social search. |
| SocialSecurityScreenInterface::Create | 0x080b4300 | Register the record fields and account-dependent Commit button. |
| SocialSecurityScreenInterface::SetSearchName | 0x080b3cd0 | Start at the first non-system-account record and retain the lowercased query. |
| SocialSecurityScreenInterface::Update | 0x080b4070 | While visible, scan one record only when truncated accurate-time delta is strictly greater than 100 ms. |
| SocialSecurityScreenInterface::UpdateScreen | 0x080b3d80 | Display that record and the canonical person's photo; missing fields become empty captions. |
| SocialSecurityScreenInterface::DetailsDraw | 0x080b48c0 | Use highlighted textbutton drawing for values. |
| SocialSecurityScreenInterface::CommitClick | 0x080b49a0 | Reject a running Proxy, then change the four displayed fields on the current record. |
| SocialSecurityScreenInterface::CloseClick / EscapeKeyPressed | 0x080b48e0 / 0x080b4980 | Return to the screen's configured next page without committing drafts. |
| SocialSecurityScreenInterface::Remove | 0x080b4230 | Remove the registered field, title, photo and action controls. |
| RecordBank::FindNextRecordIndexNameNotSystemAccount | 0x0811c6f0 | Skip exact Name values admin, readwrite and readonly. |

The welcome title is Social Security Database, with subtitle Unauthorised
Access will be punished. Page 0 goes to UserID page 1, then Main Menu page 2.
Search Records enters page 5 at security threshold 3; View Logs enters page 4 at
threshold 1. The search dialog has a single name field, Return-bound OK calling
script 17, and Escape-bound Cancel returning to page 2. Generic page 6 uses
screen type 21, subtitle View record and next page 2. Page 3 is a separate
generic Records screen; this recovery does not enable it or View Logs.

The visible scan presents each candidate before comparing its lowercased Name
with the query. A match stops scanning. Exhaustion clears the query on the next
eligible update and leaves the final record visible; there is no not-found
message in this path. Timing and scan state belong to the C++ controller.
Unknown person identity selects image0 without filling the other captions in
UpdateScreen. Do not invent a person or silently report a match for that case.

The photo is at 30,130 with size 128x160. Value fields have x=180, width 200,
height 15. Their y positions are Name 145, Social Security 185, D.O.B 225,
Marital Status 265 and Personal Status 305. The latter four are single-line
editable drafts. Name is not editable. Commit is at 30,335 with size 128x15;
Done is at 30,355 with the same size. Create registers Commit only for security
less than 3. Native field registration itself does not add a security test to
local draft editing. Durable publication must retain validated current access.

Commit is inert when no record index is selected. Otherwise it checks
Security::IsRunning_Proxy before any ChangeField call. A running Proxy produces
Error / Denied access by Proxy Server and leaves the bank untouched. Success
changes Social Security, D.O.B, Marital Status and Personal Status in that order,
then presents Success / Social Security Record updated. It does not change Name,
re-sort the bank, validate dates/status vocabularies or emit a mission result.
The Proxy predicate includes enabled and bypassed state, as in the
[academic commit contract](academic-records.md#ms8c3a-academic-edit-kernel).

### Ordinary offers and completion

MissionGenerator::Generate_ChangeData at 0x0813a850 chooses academic/social/criminal
with one R(3) draw. Social calls Generate_ChangeData_SocialSecurity at 0x081380e0.
Its common difficulty is truncated RandomNormalNumber(4,2), clamped to at least
4. Minimum viewing rank is min(difficulty,10). The payment normal has mean
float(1200*difficulty) and variation float((1200*difficulty)*double(0.3)); the
clamped-low branch uses literal 4800/1440. The result is stored as binary32,
truncated to signed int, then divided and multiplied by 100 using signed integer
arithmetic. Acceptance is min(difficulty+R(2),10). The ceiling truncates the
binary64 payment*1.1 product. The existing extended numeric operations are needed;
the decompiler's ROUND spelling does not imply round-to-nearest.

Disassembly confirms truncating x87 control-word changes at 0x0813810b and
0x08138240, the payment float store at 0x08138198, signed divide-by-100 sequence
at 0x08138278 and mean/variation float stores at 0x081387f0. Raw constant bytes
at 0x081b8988 are `333333333333d33f`, binary64 0.3.

After common payment/acceptance work, R(2) selects exactly one subtype:

| Subtype | Exact bank filter | Objective and description |
| --- | --- | --- |
| 0 | `Personal Status ! Deceased` | Both required fragments Deceased, field Personal Status; Falsify a Social Security document. |
| 1 | `Personal Status = Deceased` | Both required fragments Employed, field Personal Status; Create part of a new identity. |

GetRandomRecord uses the recovered case-sensitive field/filter semantics and
bank order. The selected Name must exist, differ from the player's registered
handle and resolve to a canonical person. Null selection or the player produces
no offer, without retrying the subtype or person. Completion stores the database
address, person Name, Personal Status and the identical two fragments. The
mission has type 4, the selected employer, canonical internal mailbox and one
database link. It edits no record during generation.

Both subtypes have the money answer We need to use the Social Security record
very soon, security answer You will need to bypass the Proxy server., and target
answer You wouldn't recognise the name. The assigned brief supplies the database
location/address, target person and requested status. Text belongs in English
catalogs; raw field/status identities remain Lua data. Initial generation draws
R(96) hours and R(60) minutes to backdate the offer. Running generation still
consumes those draws but retains the mission constructor's current date, matching
the academic contract. No due date is added.

The ordinary deferred evaluator is the existing
[IsMissionComplete_ChangeData](academic-records.md#ms8c4b1-selected-record-predicate)
at 0x08131810. It observes the canonical field at delivery, ASCII-folds the field
and both fragments, and requires both substrings. It is not exact status equality.
Existing retry/payment/type-4 Neuromancer policy applies.
ConsequenceGenerator::MissionCompleted at 0x08123d90 dispatches only types
1/2/6/7 and returns for type 4, so ordinary social completion does not need an
invented news, death or identity-transfer consequence.

DemoPlotGenerator::Generate_ChangeSocialRecordARC at 0x08124290 is a separate
story caller. It changes Social Security rather than Personal Status and retries
target selection. It is MS9 work, not a reason to add rerolls to ordinary jobs.

### Proxy prerequisite

ProxyDisable::GoClick at 0x080d8080 captures the current endpoint, enters phase 1,
sets work to zero and required work to NumSystems*50. ProxyDisable::Tick at
0x080d7b20 runs only with its interface visible and removes an active task if the
current endpoint changes. Phase 1 advances one unit per tick. On crossing its
budget it enters phase 2, resets work, uses NumSystems*100 and begins tracing if
Monitor is running. Phase 2 advances one unit per tick, then iterates enabled,
unbypassed type-1 systems. A system whose level is at most the tool version is
disabled. Higher levels mark failure without undoing lower-level disables.
No eligible Proxy yields Success. This is not a single all-or-nothing level test.

Terminal captions are Failed/Success. The native task stores wall time+2 and
removes itself only after a strict later-time comparison. C++ owns the terminal
presentation delay, controls and visibility; Lua must own work budgets, version
eligibility, trace request and semantic disable outcomes. The task's complete
scheduler/tick, restart, close and reset contract is now recorded in the
[Proxy Disable recovery](proxy-disable.md). Publication remains unimplemented.
No wall-clock gameplay API is proposed here.

SecuritySystem::Disable at 0x0811f630 clears enabled, separately from bypassed.
This state cannot be emulated by changing only a task caption or detached
SecurityComputer copy. The committed SessionComputer and live security owner
must agree, and saves must retain the canonical enabled value.
Computer::ChangeSecurityCodes at 0x0810ac40 re-enables systems on every path and
rotates accounts for the social, criminal and academic fixed addresses as well
as type-2/4 computers. Connection::Disconnect at 0x0811fff0 reaches it for
compromised route accounts according to the existing
[relay-counter contract](connection-tracing.md#host-defaults-and-caught-effects).
The explicit fixed-address bytes at 0x081ae924 include 653.76.235.432.
MS8d3 must recover and map relevant reconnect/reset behavior, not leave a
permanently disabled live copy or invent immediate re-enablement on every close.

### Standalone ownership and acceptance direction

These are proposed additions to `org.hackerelite.base`, not installed APIs:

- records.social-security supplies ordinary and registered fields from canonical
  person facts, the session RNG and Lua-owned raw value pools.
- Selected world preparation supplies the role, computer, systems/accounts and
  records. C++ owns an explicit saved known/missing preparation fact and canonical
  role reference. Adding missing social data must preserve known academic records,
  people, offers and existing IDs without replaying their generation draws. Only
  accepted additions advance the RNG; known-empty selections must not refill on
  restore.
- records.social-security-access supplies semantic commit admission. C++ owns
  single-line drafts, search, focus, dialogs and one checked four-field mutation.
  Security/account, bank, role, route, lifetime and cancellation guards must reject
  stale publication while accepted data edits preserve valid credentials.
- tasks.proxy-disable supplies gameplay work and outcomes. C++ owns the task,
  ordered evaluation/publication, canonical system mutation and tool window.
- missions.generate extends its versioned canonical observations/record-offer
  authorization to the social role only after the mechanisms are playable.
  missions.record-change and world.mail retain the one deferred evaluation and
  reward path. C++ must not infer the objective from a caption or duplicate policy.
- English remote.social-security.* and missions.social-security.* families are
  proposed catalog IDs. Raw names, addresses, field keys, status pools and source
  paths stay independent of display text and remain selectable Lua content.

Concrete signatures, runtime/pack versions and state migrations belong to each
implementing slice. Do not change a required feature silently or provide a
default fallback after a replacement fails. Independent expected field/RNG,
permission, task and generation vectors precede default/custom actual paid UI,
full-record save/restart, changed-catalog and recurring-rule continuation checks.
Tests must cover multiple Proxies, partial disable/failure, active-monitor trace,
stale system/bank state and cancellation at the owning boundary.

### Checks and limits

This checkpoint used manager status/instances/doctor and exact-path Ghidra
metadata, options, function, memory and disassembly reads. No binary, project
annotation or original ScummVM checkout was changed. Local Markdown link/anchor
and staged diff checks cover this documentation-only slice. No build or gameplay
suite is needed because no implementation changes.

The recovery establishes static contracts, not native execution or seeded-world
parity. Full native population order and omitted record-family draws remain
outside the supported startup. Proxy scheduling/reset details, mutable logs,
caught action-5 legal consequences, criminal/financial missions and story jobs
remain unfinished. There is no physical-input, audible, other-OS or hosted-CI
result for this checkpoint.

## MS8d2a selected record rules

[SocialSecurityRecordRule](../../src/game/social_security_record.h) now prepares
ordinary and registered field/RNG candidates through selected
org.hackerelite.base:records.social-security. The
[default script](../../packs/org.hackerelite.base/scripts/social_security_record.lua)
follows GenerateRecord_SocialSecurity 0x08153260 and GenerateRecords_Player
0x08153720 above. Exact-path Ghidra reads rechecked their signatures/revision and
the imported SHA-256; the program retains revision 1792877132011:770c9b27:4 with
no unsaved changes.

Lua owns month/day/social-number selection, the fixed 2010 year, raw status pools,
legacy spellings and registration values. Default generate consumes exactly five
bounded draws in native order. registered consumes none. C++ contains no second
field generator or fallback data. The provider uses ContentSet::activate just as
replacement providers do. [The public contract](../CONTENT_PACKS.md#selected-social-security-record-generation)
defines signatures, input/field bounds, scoped field/random hosts and limits.

PersonRecordRule shares academic generation's field/RNG candidate mechanism:
fresh VM per export, captured Name validation, bounded fields, invalid-caller
handling and sticky failure/cancellation. AcademicRecordRule retains its target,
feature, exports and numeric/random31 hosts. SocialSecurityRecordRule exposes
field/random only. It cannot read resources or a bank, change a session, allocate
a record ID or control presentation. Custom social content can omit default
fields, add raw UTF-8 values or change RNG consumption; C++ requires the captured
identity and generic field integrity rather than a native status vocabulary.

Base 0.153.0/runtime org.hackerelite.lua-5.5.1.v147 add
social-security-record-v1, requiring behaviors-v1. There are 31 modules/behaviors,
62 exports and 33 declared runtime pack files including manifest and English
catalog. All schemas are null. Numeric patches, body 17 and all 1282 English
messages remain unchanged. The resolved gameplay SHA-256 is
`c8667d5917887319f432d901ba16f4040738b84aadaaaefeafdece523eb0761a`.
Existing test pack dependency pins advance to the base version; their remaining
bytes are checked unchanged. Packaging's directory installation already includes
the new Lua source; no sample pack or translation is shipped.

### Local verification

The selected macOS commands are:

```sh
cmake --build --preset dev --target social-security-record-contract academic-record-contract world-population-contract hacker-elite-pack-probe behavior-lifecycle gameplay-pack-contract -j 4
ctest --preset dev -R '^(social-security-record-contract|academic-record-contract|world-population-contract|behavior-selection|behavior-lifecycle|gameplay-pack-contract)$' --output-on-failure -j 2
```

All six checks pass. The new driver compares 134 expected records and final RNG
states from an independent Python integer reference. It covers all 25 marital/
personal-status combinations, all months, first/last allowed days, ages 0/150,
eight-/nine-digit social numbers and high-bit seeds. The registered case checks
every field and unchanged RNG. Custom and minimal providers prove selected field
ownership without native fallback; fresh providers prove no retained VM locals.
Wrong feature/schema/signature/extra-export/no-gameplay contracts reject, as do
module-time field/random, unavailable math/random31/bank, wrong-person output,
late error and budget exhaustion. Failures retire the owner without exposing
private script errors; clearing a cancellation token cannot revive it.

The affected academic contract retains 180 independent numeric/field/RNG vectors
and the shared malformed-field, bounds, UTF-8/NUL, host/range, budget and failure
checks. World-population checks cover its unchanged nested academic consumer,
staged RNG and fresh-process preservation. Selection, lifecycle and gameplay-pack
checks cover the provider and manifest/identity mechanisms. Changed Python/JSON
syntax, local documentation links/anchors and the complete diff are checked.

This is candidate generation, not a playable social-security mission. It inserts
no live bank record and adds no social host, role/preparation state, edit screen,
Proxy work or mission offer. MS8d2b owns world/storage integration; the later
tool/UI/generation slices retain their paid, fresh-process and recurring checks.
No native executable, full startup RNG, visual/audio, physical input, other OS
or hosted-CI parity is claimed.

## MS8d2b1 social role storage

The social world milestone is split into storage and selected preparation.
This checkpoint adds C++ SessionSocialSecurity and record body 18. It connects
no initializer and creates no computer or record. MS8d2b2 retains that work.
The native database and shared-bank recovery in MS8d1 establish the identity
being stored; the preparation marker and wire schema are standalone design.

SessionState owns the optional social fact independently of the already saved
population and academic role. Null means not prepared. A known fact with no host
means deliberately no database. A known host identifies one canonical
SessionComputer. It cannot identify only a SessionHost/localhost or alias the
academic role. That last restriction is an integrity limit for unambiguous
connected controller ownership, not a recovered native gameplay rule. No fixed
retail name, address, owner, type or status pool appears in the C++ validator.

Body 18 requires social_security, either null or an object containing exactly
host, which is null or the address string. It stores no second bank. The existing
computer preserves its record IDs, retired gaps/counter, account projection,
personal fields and enabled security values. Unknown, known absence and a role
remain distinct under decode and normal two-slot saves.

Bodies 1..17 leave social preparation unknown without inferring it from stored
names or fields. A new key under an older body, missing body-18 key, malformed
object/value, extra key, invalid reference or academic alias rejects. Decoding
and read-only storage inspection invoke no Lua, resource access, RNG, initialization
or file publication. Older engines reject body 18. The HESESS01 envelope,
checksum and four-MiB bound are unchanged. [The public schema](../CONTENT_PACKS.md#social-security-role-storage)
records the compatibility contract.

The read-only probes report the role fact without including its bank/passwords.
Base 0.153.0/runtime v147, 31 providers/62 exports, numeric patches, catalogs and
resolved gameplay identity are unchanged because no Lua surface or pack changes.
The active selection still supplies future rules; saved fingerprints stay
diagnostic. No provider-state schema or raw retail-save import is added.

### Local checks

Selected macOS commands are:

```sh
cmake --build --preset dev --target session-record-contract session-storage-contract hacker-elite-session-probe hacker-elite-session-storage-probe hacker-elite-pack-probe mission-board-contract -j 4
ctest --preset dev -R '^(session-record-contract|session-record-probe|session-storage-contract|session-storage-probe|session-creation-probe|mission-board-contract)$' --output-on-failure -j 2
```

All six checks pass. The C++ record owner checks three-state round trips,
canonical credentials/data with stable IDs and gaps, unchanged people/academic
facts, dates/RNG/missions, malformed objects/references, exact old/new-version
boundaries and invalid UTF-8. Existing legacy account, population, objective,
schedule and Contact cases retain their intended boundaries after removing the
new key from older framed inputs. Their failures are not masked by an unrelated
body-18 field.

The storage CLI uses independent wire fixtures and a new process for every
load/save. Unknown and known-absent facts stay distinct. A custom-name computer's
role, full canonical bank, retired IDs/counter, raw UTF-8/empty/CRLF values,
credentials and disabled Proxy survive successive explicit saves. Date, RNG,
account, missions and messages remain unchanged; read-only inspections preserve
profile files, and passwords do not appear in probe output. The C++ storage
failure/retry matrix now carries a known-absent social fact through failed first
publication, stale save, partial write, retry and restoration. Creation CLI and
mission-board legacy checks cover affected probe/schema consumers.

Changed Python syntax, local documentation links/anchors and the complete diff
are checked. No application UI, native executable, complete startup RNG,
physical-input, audible, other-OS or hosted-CI parity is established by this
storage slice. Selected role/computer/accounts/social-field preparation is next;
Proxy work, search/edit and paid recurring missions remain later checkpoints.

## MS8d2b2 selected world preparation

This checkpoint connects the stored social preparation fact to selected Lua
world content. It reuses the MS8d1 database/record contracts above. The current
Ghidra connection again reports project `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86/gcc/base 0x08048000 and 6710 functions. Read-only
decompilation of WorldGenerator::GenerateInternationalSocialSecurityDatabase
0x0815dbe0 at revision `1792877132011:770c9b27:4` confirms placement, canonical
name/address/owner, type 0, trace 15/action 5, protected link, Proxy/Monitor
level 1, login difficulty 120 and ordered admin/readwrite/readonly records with
security 1/2/4 and Social Security=-1. No native program or Ghidra mutation runs.
The exact imported executable hash is recorded in MS8d1; metadata is not a
native execution or full startup-parity check.

### Selected contract and ownership

The existing `org.hackerelite.base:world.population` provider now requires
world-population-v2. It retains `initialize(registered_name)` for academic/person
preparation and adds `social_security(registered_name)`. Both return explicit nil;
replacements must declare both. The retired v1 requirement rejects. Every
activation goes through ContentSet::activate, with no default fallback after
replacement errors, invalid declarations, exhaustion or cancellation.

C++ prepareSocialSecurity copies the session only when the independent social
fact is unknown and requires known company/person facts. The selected provider
may declare known absence or one new canonical computer. Known roles and absence
skip provider activation and all source access, even with changed/broken rules.
The existing company creation/resource/RNG/math mechanisms are reused. The map
is loaded lazily on first land observation in this phase. Queries see captured
existing companies and people; writes target newly created computers only.

The nine additional hosts are company_exists, person_count, person_id, person_name,
person_age, social, account_field, social_record and social_registered_record.
The public [API](../CONTENT_PACKS.md#selected-social-world-preparation) defines
their signatures, invocation phase and bounds. Person IDs are durable identities,
not indices. account_field changes only an exact Name/Password-bearing account
on a new computer. Nested social record calls resolve the selected
records.social-security provider for the captured person's name/age or registered
handle. They insert before the first greater caller-selected field, preserve IDs
and equal-value order, then advance only candidate RNG. Missing sort fields reject.
No native identity, source path, cohort/filter, status pool or insertion key is
chosen in C++. People/academic creation hosts remain initialize-only; social
hosts are unavailable from initialize and module-time host use rejects.

The default Lua export first checks for Government. Its absence explicitly
prepares no role, with no source read or RNG consumption. This custom-world case
is a standalone policy; native startup supplies Government. Otherwise Lua reads
data/wordlist.txt, chooses placement, declares the recovered computer/security/
accounts and their sentinel fields, then visits existing people in saved order.
It invokes selected ordinary fields with Social Security sorting and the selected
registered fields with Name sorting. A default 80-person world gains one
computer and 84 records. Lua may replace source paths, use embedded tables,
choose different roles/accounts/security, filter/reorder people, choose other
sort fields, replace nested records or declare absence. Existing company naming
also remains selected Lua policy: the default chooses companya.txt/companyb.txt,
while alternate paths and literal-name providers use the same host API.

Opening prepares company, academic/person and social domains before mail/board/
initial offers and authentication/security construction. A failure in a later
phase discards earlier staged changes. Known academic banks and people are never
regenerated to add social data. Restore prepares missing facts in memory without
writing the inspected profile; explicit save persists them. New-world publication
uses the existing checked first save. Body 18, HESESS01, provider-state schemas
and English catalog bytes are unchanged. Base 0.154.0/runtime
org.hackerelite.lua-5.5.1.v148 have 31 modules/behaviors, 63 exports, null schemas,
33 declared runtime pack files and 1,282 English messages. Resolved gameplay SHA-256
is `b8526b34d8cdae4b4fde8973278b5628a310e1947803faf147ddbe96580158db`.

This supported startup appends social preparation after the existing academic
population. Native startup creates fixed services earlier and interleaves social,
criminal, academic and financial records per person. Those omitted families,
full ordering, native RNG implementation and warm-up remain explicit differences.
No full native seeded-world parity is claimed. Proxy work, social search/edit
and generated social missions remain gated on their later mechanisms.

### Local checks

The changed contract is selected world.population v2 and its session-opening
consumer. Selected macOS commands build only these owners and affected consumers:

```sh
cmake --build --preset dev --target social-security-world-contract world-population-contract company-world-contract social-security-record-contract academic-page-contract mission-journey-contract hacker-elite-pack-probe behavior-lifecycle gameplay-pack-contract -j 4
ctest --preset dev -R '^(social-security-world-contract|world-population-contract|company-world-contract|social-security-record-contract|academic-page-contract|behavior-selection|behavior-lifecycle|gameplay-pack-contract)$' --output-on-failure -j 2
ctest --preset dev -R '^social-security-world-contract$' --output-on-failure
ctest --preset dev -R '^(mission-journey-contract|deletion-mission-journey-contract|encrypted-mission-journey-contract|academic-mission-journey-contract)$' --output-on-failure -j 2
```

All eight owner/consumer checks pass. The social owner passes again after adding
cross-phase opening rollback. Its independent Python reference checks three
position/password/field/insertion/RNG cases, including a high-bit seed and forced
occupied-position retry. It compares every field, stable ID, order and final RNG.
A separate custom world uses different identities/accounts/security, reverse
person iteration, an age filter, equal Tag sorting and a replacement nested record
provider. Alternate password resources reach only their Lua-selected path.
Known absence, missing Government, fixed-coordinate and known-role cases need no
source. Full-record comparisons preserve all existing people/academic/world data.

Wrong feature/export/signature/schema, retired v1, module-time calls, wrong-phase
hosts, foreign computers/accounts, invalid people/sort/resource keys, late/nested
errors, exhaustion and cancellation all reject without partial state or private
script messages. A sentinel source read proves a new/missing-state opening reaches
the failure after academic population and all social records are staged; the saved
record remains byte-identical. New opening saves the new role normally. Missing
social restore and publication do not save until requested. A fresh process with
broken world/record providers and unavailable sources preserves the complete
saved record, profile bytes and modification times.

Paid journeys cover initial-generation consumers because new social draws alter
the RNG entering offer attempts. The old seed no longer supplied all required
Beginner fixtures. The recovered startup makes 20 attempts rather than guaranteeing
a particular job; the rule is unchanged. Fixture seed 11 supplies basic theft,
deletion and encrypted cases. Basic selectors explicitly require difficulty 2,
retaining independent score/rank assertions under custom acceptance policy.
All four paid journey checks pass, each with default/custom execution and a
fresh-process inspection: theft 158.47 s, deletion 158.96 s, encrypted 261.21 s
and academic 312.75 s. Their existing independent reward/rank, bank/UI, exact
record and recurring continuation assertions are retained.

Changed Python/JSON syntax, local documentation links/anchors and the complete
diff pass review. Eighty-five other test files change only exact base dependency
pins; the academic/population/journey driver migrations are checked separately.

No native executable, retail-font raster, physical-input, audible, other-OS or
hosted-CI result is established by these local synthetic checks.

## MS8d4a edit permissions and checked publication

The current Ghidra project/program, x86/gcc/base, analyzed state and pinned SHA-256
were verified again. Manager doctor retains the known basename/path mismatch;
exact MCP project/program and metadata identify the binary independently.
Read-only Create/CommitClick at 0x080b4300/0x080b49a0 retain revision
1792877132011:770c9b27:4 without unsaved changes. Create makes all four value
fields editable and registers Commit only below security 3. Commit checks the
Proxy before writing Social Security, D.O.B, Marital Status and Personal Status;
Name, order and other fields are unchanged. There is no date/status validation,
re-sort, RNG/time advance or mission consequence in this callback.

Academic CommitClick 0x08089cb0 calls the same IsRunning_Proxy/IsRunning
0x0811e400/0x0811e310 predicate. Any enabled, nonbypassed type-1 system blocks,
including a later duplicate after an earlier bypassed entry. The standalone
canonical saved systems prohibit bypass flags; transient descriptions retain
those flags. The old academic kernel read canonical state and could not observe
a bypass. Both edit kernels now read GameSession::securityComputer and capture
the live-security epoch, alongside the complete world and session/access epochs.
An intervening security publication rejects the old edit even when durable
fields and access are unchanged. No saved bypass or relaxed record validation
is introduced. There is still no installed general Proxy Bypass tool.

This mixed contract maps game permission to
org.hackerelite.base:records.social-security-access, feature
social-security-access-v1 and one fresh permits(string, integer, boolean) query.
Default Lua owns the security/Proxy outcomes; C++ supplies captured observations,
stable IDs, copied field edits and checked publication. The edit operation means
Commit eligibility, not a gate on local draft input. Future C++ Social UI owns
focus, scan, timing, captions and result preflight. No UX Lua host is added.
[The API](../CONTENT_PACKS.md#social-security-edit-permissions-and-publication)
defines signatures, bounds, selection/error semantics and save behavior.

recordEditAccess shares query validation/activation with academic access while
keeping providers independent. SessionSocialSecurityEdit changes four fields in
one canonical bank and preserves Name, unknown fields, other records, IDs/order,
next ID, credentials, bank object, valid authority, RNG/date and other world data.
Missing fields are added. Only RecordBank's UTF-8/NUL/field bounds constrain raw
values. Password-bearing records are protected by the existing standalone data/
credential boundary. Explicit saves persist accepted data under body 20; restore
runs no access provider and restores no grant.

Base 0.162.0/runtime v155 add one module/provider/export, reaching 35 behaviors,
70 exports and 37 runtime files with null schemas. Body 20 and the 1308 English
messages are unchanged. Numeric patches and existing export signatures are
unchanged. The selection probe reports gameplay SHA-256
469d7dbd0e13e7e44f6c04bebcbd94a32183da7a459b89b0dfd47c1a8ced4490.

Local macOS checks:

- Built social-security-edit-contract, academic-edit-contract, academic-page-contract,
  hacker-elite-pack-probe and hacker-elite. Recompiling session creation retained
  its existing missing-contactTerms initializer warning; the touched edit code
  compiled without warnings.
- Social and academic kernel checks pass default thresholds, independent raw-field
  expectations, unchanged IDs/order/credentials and atomic denial/failure, custom
  permission outcomes, malformed providers, cancellation, foreign/moved/consumed
  commands, stale records/roles/routes/security and fresh-process restoration.
  Social coverage includes two data records and a changed lexical sort value;
  both domains check selected transient bypasses, duplicate Proxies and a security
  publication that changes neither the encoded record nor access epoch.
- Academic UI passes its retained controller/default/custom/failure and fresh-process
  checks. Its isolated fixture now explicitly declares no initialized services
  and binds the retained mounted reader for its disconnect/reset probe. Production
  preparation and reset guards remain intact.
- behavior-selection and gameplay-pack-probe pass. All prior academic permission
  fixture payloads are identical after moving their builder into the shared
  record_edit_fixture.py; the new transient-security pack is additional. Eighty-five
  other fixture files change only exact base/runtime pins. Python/JSON syntax,
  documentation links/anchors and complete diffs are checked.

Social welcome/search/edit UI and generated paid missions remain separate.
Synthetic admission/publication and academic UI checks do not prove social UI,
physical input, native execution, audio or other-OS/hosted-CI parity.
