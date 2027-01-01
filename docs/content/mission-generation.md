# Mission generation

The selected rule builds initial, starter and recurring offers from captured
world facts. The [scheduler](mission-scheduling.md) owns deadlines. The
[board](missions.md) owns visibility and admission.

Jump to the [ordinary host API](#ordinary-generation-context), [starter jobs](#opening-starter-missions),
[file jobs](#single-file-target-selection) or [financial jobs](#financial-generation-policy).

## Initial ordinary mission generation

Selected `hacker-elite:missions.generate` uses mission-generation-v25,
behaviors-v1, API 1/Lua 5.5 and null state_schema.
Its exports are `initialize(date, rank: integer) -> nil`,
`generate(date, rank: integer, connected_address: string) -> nil`,
`computer_hacked(date, computer: integer, captured_hacker: string) -> string`,
`money_transferred(date: integer, captured_hacker: string, initial: boolean) -> string`,
`file_completed(date: integer, captured_hacker: string) -> string` and
`next_deadline(date: integer, initial: boolean) -> integer`. Initial population
and live attempts use the [ordinary generation context](#ordinary-generation-context). The cadence query has no
domain hosts. These are stateless command activations; VM locals are not a saved
cursor. Investigation exports use [separate contexts](fines-and-investigations.md#investigations)
without financial hosts. Retired generation features reject without fallback.

### Generation feature compatibility

The base pack ships [v25 and the six command exports](../../packs/hacker-elite/manifest.json).
The selected provider negotiates the highest declared supported feature, from
v15 through v25. Host additions are cumulative. Versions below v15 are rejected
as unknown pack features. The [manifest rules](manifest.md) allow v25 in
catalog-only packs. Earlier generations and mission generation effects require
`behaviors-v1`, and effects also require a supported generation version. The
[base and v15 generation cases](../../tests/mission_generation.py) cover the
current and oldest contracts. Other fixtures still exercise older bindings,
including [v16 incident handling](../../tests/npc_transfer_attempt.py),
[v17 and v18 account-change behavior](../../tests/account_change_generation.py),
[v19 removal behavior](../../tests/remove_computer_generation.py),
[v21 account-change play](../../tests/account_change_journey.py) and
[v24 live dispatch](../../tests/all_theft_dispatch.py).

V22 is a candidate for a future support review. It adds the financial target
queries, and the repository has no fixture selecting v22 as its highest version.
The newer versions still use those queries. External packs may require v22
exactly, so retain it unless an explicit support policy allows retirement.
[Session restore](sessions.md#saves-and-compatibility) reads saved mission
records independently of the active generation feature. Packs referenced
by the saved records must remain available. The diagnostic fingerprint captures
the original selection, while further generation uses
the provider selected at login. Pack releases and save body versions have
their own compatibility rules.

### Ordinary generation context

The default dispatches ordinary file theft and deletion, financial record
lookup, academic/social-security/criminal changes, framing, account change,
computer removal and user removal. The [native dispatcher](../evidence/ordinary-missions.md#where-offers-come-from)
returns no ordinary offer for kinds 0, 6 and 9. Breaches, completed jobs,
transfers and LAN catches have separate type-6 investigation paths.
Generation v7 and earlier reject at load.

New sessions run the selected stateless
`hacker-elite:session.opening-missions.prepare(can_generate_offers: boolean) -> nil`
with `opening-missions-v1`. After company and mail preparation, the bundled
script calls `prepare_board()`. When company facts are known, its
`opening-mission-rules-v1` surface takes
`generate_initial_offers(generation, contacts)`. Both behavior IDs must belong
to Hacker Elite or to the selected opening provider. The bundled flow names
`hacker-elite:missions.generate` and `hacker-elite:missions.contact-facts`.
Earlier opening providers keep the zero-argument call with these defaults.

The host invokes the caller's before-offers observer if supplied, with the
prepared board. It runs the selected generator on the private world and RNG
before company officials are assigned. The selected Contact rule captures
facts for the offers and supplies any later Contact preparation in that
opening. Missing, repeated or out-of-order steps and rule failures reject
the candidate. Tools with an unknown company world prepare the board alone.

Restoring a save bypasses the opening flow. Board preparation may fill an
unknown board. Saved boards and their offers keep their captured state,
including an empty board.
The [saved schedule](mission-scheduling.md#scheduled-world-events) supplies later
attempts without replaying startup.

All domain hosts require an active initialize or generate invocation. They expose
canonical observations and candidate operations, without filesystem, UI or live
container access:

```text
company_count() -> integer
company_name(index: integer) -> string
company_type(index: integer) -> integer
computer_count() -> integer
academic_computer() -> integer
social_security_computer() -> integer
criminal_computer() -> integer
financial_bank(target: integer) -> boolean
financial_count(target: integer) -> integer
financial_number(target, account_index: integer) -> integer
financial_owner(target, account: integer) -> string
player_name() -> string
person_known(name: string) -> boolean
record_count(target: integer) -> integer
record_has(target, record_index: integer, field: string) -> boolean
record_value(target, record_index: integer, field: string) -> string
contains(value, fragment: string) -> boolean
computer_text(index: integer, field: string) -> string
computer_integer(index: integer, field: string) -> integer
computer_flag(index: integer, field: string) -> boolean
system_enabled(index, system_type: integer) -> boolean
system_running(index, system_type: integer) -> boolean
bank_capacity(target: integer) -> integer
bank_count(target: integer) -> integer
bank_live_count(target: integer) -> integer
bank_fits(target, size: integer) -> boolean
bank_resize(target, capacity: integer) -> nil
file_offer(kind, employer, target: integer, title: string,
           size, encrypted, insertion_index, difficulty, payment, minimum_rating,
           accept_rating, created_date: integer,
           employer_id, description_id, public_details_id, assigned_details_id: string) -> integer
record_offer(employer, target: integer, record, field, first, second: string,
             difficulty, payment, minimum_rating, accept_rating, created_date: integer,
             employer_id, description_id, public_details_id, assigned_details_id: string) -> integer
financial_offer(employer, target, account: integer, mode: string,
                difficulty, payment, minimum_rating, accept_rating, created_date: integer,
                employer_id, description_id, public_details_id, assigned_details_id: string) -> integer
offer_contact(offer_id, maximum_payment: integer,
              money_reason_id, target_information_id, security_information_id: string) -> nil
bank_swap(target, left, right: integer) -> nil
bank_pack(target: integer) -> nil
offer_count() -> integer
offer_date(index: integer) -> integer
offer_move(offer_id, index: integer) -> nil
offer_text(offer_id: integer, field, argument, value: string) -> nil
offer_integer(offer_id: integer, field, argument: string, value: integer) -> nil
offer_reference(offer_id: integer, field, argument, qualified_string_id: string) -> nil
random(minimum, maximum: integer) -> integer
random31() -> integer
```

Company/computer/offer indices are one-based in their saved provider/emission
order. File entry indices are zero-based, independently of stable FileIds and
memory slots. Computer text fields are name/company/address; integer fields
are type/trace-action; flags are running/open/targetable/bank. Unknown fields or
indices reject. system_enabled reads the canonical enabled flags, including
enabled systems with an active bypass. mission-generation-v24 retains the v23
bindings and adds system_running to ordinary and starter attempts. It returns
true if any matching device is enabled and has no active bypass. Incident and
cadence exports keep their existing bindings. Unknown company state has count
zero. The existing ten extended-math hosts plus ext_store_float preserve the
recovered binary80 expressions and binary32 stores.
RNG bounds are inclusive int32; random31 draws 0..INT32_MAX, including fixed
ranges consuming a draw, from the candidate's SessionRandom stream.

file_offer creates a type-1, uncompressed Data object, version 1, software type 0,
and its named-file offer together. encrypted is authored nonnegative int32
metadata (0..INT32_MAX); C++ does not impose the default provider's level cap. kind selects mission type
1 or 2; Data type stays 1. Other objective types reject. Target must be canonical
type 2 with a bank. Title is nonempty valid UTF-8, at most 63 bytes and cannot
be ALL; size is 1..65536 and must fit. C++ allocates monotonic FileId and mission
ID values. With an empty bank the insertion index is zero. Otherwise it selects
an existing entry: a live entry moves to the end, its memory references are
updated, and the new file takes its index and first valid memory placement.
The bank and board remain bounded to 256 entries/offers; exhausted identities
reject. There is no implicit growth, payment or upfront award in this host.
Lua decides terms, eligibility and whether to request generation at all.

academic_computer, social_security_computer and criminal_computer return the
canonical computer's one-based index from its saved role, or zero when
that role is unknown or prepared absent. They do not match English names
or create a computer. player_name returns the registered raw name. person_known
checks exact generated person names, independently of captions and agent handles;
its nonempty input is at most 127 bytes. The registered player is not part of that
generated collection; default Lua excludes that name before checking the person.

record_count observes a canonical computer's complete ordered RecordBank, including
accounts. Record indices are one-based bank positions for this invocation, not
stable IDs. record_has distinguishes missing fields from present empty values;
record_value rejects a missing field. Field keys are nonempty and at most 127
bytes. No filtering, name sanitation or case folding occurs in C++. contains
performs a case-sensitive byte substring check on two strings of at most 32768
bytes; an empty fragment matches. There is no record mutation host. Lua chooses
which fields to read and which records match before drawing an index.

record_offer creates one type-4 offer with its record/field/two-fragment objective,
empty file identities and target link. Both indices must identify canonical
employer/computer facts; the target need not be type 2 or have a file bank.
The objective has the existing body-17 constraints: each string is at most 63
bytes, record/field are nonempty, and fragments may be empty. The host does not
require an existing person, matching record or particular field value: those are
selected generation policy. Default Lua requires the selected record and person.
Assigned details start with contact only. Identity, date, rating, payment,
producer and final text validation use the same bounds as file_offer.

offer_contact attaches terms once to an offer created in this invocation,
including a file offer. Maximum payment is signed int32. Empty information IDs
mean known absence; other IDs create zero-argument recipes owned by
missions.generate. Known terms bypass missing-fact preparation. Unknown terms
retain that existing preparation path; there is no fallback after its failure.
Both hosts only stage changes. Any later error, bad objective/text, budget
exhaustion or cancellation discards offers, terms, IDs, banks and RNG together.

bank_count returns the sparse entry-array extent; bank_live_count counts its live
files. Default shuffle compacts after insertion before applying its chosen swaps,
so holes consume neither file swaps nor extra RNG draws. Connected targets retain
their physical layout and skip that compaction/shuffle.

bank_resize only grows, up to 65536 slots, preserving files/IDs and existing
placement. bank_swap swaps entries and their memory references; bank_pack
compacts live entries and places their Data contiguously from slot zero,
preserving IDs/metadata/capacity/counter. Lua chooses all random indices, growth
and relayout policy. C++ validates each resulting bank before replacing it in
the world candidate. These hosts do not mutate canonical computer security.

Generated offers retain the canonical employer mailbox, target address/file and
target link independently of captions. Payment is int32; difficulty/minimum are
0..65535, acceptance is -1..65535 and creation date is 1..UINT32_MAX. As with the
board API, catalog IDs are qualified; the producer is missions.generate. Text
argument hosts allow fields employer/description/public-details/details, unique
literal/reference names and at most 64 arguments per recipe. Assigned details
start with exact string arguments target_file/contact for file offers and contact
for record offers; further named arguments
are supported and validated by the selected catalog. offer_move changes only an
offer created in this invocation, using a one-based board position; the argument
hosts likewise cannot edit preexisting offers. C++ does not impose date sorting.

The default Lua module uses the native 17-rank/11-type weights and makes 20
initial attempts. Each attempt draws the kind before the employer, including
kinds whose result is null. New-session preparation runs this phase before assigning
company officials. New offers use newest-first ordering and keep
their arrival order at equal dates. The [opening starter attempts](#opening-starter-missions)
run after the separate initial board phase.

Company and filtered computer selections scale portable 31-bit draws to
the index size, including starter selection. Company rejection uses the full
index and consumes each retry. A single eligible computer still consumes a
draw. Empty pools draw the owner and invoke the selected constructor.
[Native selection](../evidence/ordinary-missions.md#scaled-ordinary-mission-selection)
records the shared call order.

Kinds 1 and 2 scale the single-file/ALL draw to bound two. Single-file jobs
select a low-security type-2 target. A same-owner or missing-file-bank target
yields no offer. Private targets use the same-company relay admission. Deletion uses
difficulty*800 payment, binary32 payment stores, and signed truncation to
hundreds. Its size truncates the extended normal result before adding one.
Theft uses a binary32 size store and can draw encryption. ALL jobs use the
[selected theft](#live-all-theft-generation) and
[selected deletion](#live-all-deletion-generation) factories. The
[numeric evidence](../evidence/ordinary-missions.md#ms3-initial-supported-offers)
records the single-file constructor's conversions and placement order. The
default scales its 31-bit draws to the acceptance, filename suffix, insertion,
shuffle, description and backdate bounds. Empty file arrays skip the insertion
draw. Connected targets skip the shuffle. Live offers consume both backdate
draws and keep the current date.

For type 4, Lua consumes the native three-way family draw: academic at 0, social
at 1 and criminal at 2. It calculates difficulty using twelve draws before
resolving the selected service. An unknown or absent role ends the attempt
without an offer, retaining those draws. The original game asserts if its
required named service is missing. [Missing service replay](../evidence/ordinary-missions.md#missing-record-services-in-type-4-offers).

With a known academic role, Lua preserves its four subtype filters, conditional
subject/qualification selection, registered-player exclusion, payment conversions
and date-draw order.
It uses the canonical employer mailbox; default world.companies supplies the native
internal@<company>.net value. Custom world providers retain their own mailbox.
Live academic offers still consume both unused backdating draws. Empty match
lists consume no record-selection draw; selecting the player ends the attempt.
Subject/qualification pools, filtering and reuse belong to Lua, independently of
the population rule's distinct qualification pool. C++ does not parse degree classes.
English academic briefs and Contact answers use the missions.academic catalog
family. Record and fragment identities remain separate Lua data.
[Academic offer checks](../../tests/academic_mission_generation.cpp) cover saved Accept,
Contact and expiry. See [NPC uptake](../../tests/npc_mission_uptake.cpp) and the
[paid academic replay](../evidence/academic-records.md#ms8c5c-paid-academic-journey)
for continuation and settlement.

Three `missions.deletion.description.*` entries plus `missions.deletion.public`
and `missions.deletion.details` preserve native wording. Public deletion
terms have payment/difficulty/rank but no storage requirement; assigned details
carry employer/location/address/filename/size/contact and request destruction
followed by a completion notice. Contact facts use the existing deletion ceiling
and explanation rule. See [numeric/text recovery](../evidence/file-deleter.md#ms8a3b-generated-deletion-missions).

MS8b3 publishes the encryption draw instead of discarding its job. Difficulty 2
keeps level zero without that draw. Other theft difficulties use direct extended
normal truncation with a default cap of 7, after naming and before placement.
Theft assigned details choose missions.theft.details.encrypted for levels 1..4
or missions.theft.details.heavy-encryption above 4; zero retains the existing
recipe. Both new ICU messages use the same named arguments and native blank
lines. File copy preserves the encrypted metadata. Decrypter transforms the local
copy, and an encrypted mail submission still gets a retry without payment or
assignment removal. No generation, task or claim rule is duplicated in C++.
See [native numeric and content mapping](../evidence/decrypter.md#ms8b3-generated-encrypted-theft).

mission-generation-v15/v16 retain criminal_computer, financial trace construction,
NPC settlement composition and the ordinary generation exports. Replacements
must declare v15 or v16 explicitly. Retired features reject at load; invalid host calls discard the candidate without
fallback. Known saved offers, Data, IDs, RNG and schedules restore without
replaying initialization; selected live attempts use the current rules. The
runtime inventory owns current version/count/schema information.

The default scales one draw over the three record families, academic, Social
Security and criminal. The branch draws difficulty, payment, acceptance and
subtype before looking up eligible records. The academic qualification subtype
also selects a qualification before the lookup. An empty result ends the
attempt with the draws already consumed and the board unchanged.
If the selected record matches the registered Player name, the attempt
ends after the selection draw. The three generation checks compare the
board and RNG across the record round trip.
[Empty result replay](../evidence/ordinary-missions.md#empty-record-pools-in-type-4-offers),
[Player record replay](../evidence/ordinary-missions.md#player-record-selection-in-type-4-offers).

With a canonical role, difficulty is max(4,trunc(normal(4,2))); payment uses a
binary32-stored normal with mean 1200*difficulty and a binary32 variation from
the binary64 0.3 constant, then truncation and signed rounding toward zero to
hundreds. Acceptance is min(difficulty+R(2),10), minimum view rank is
min(difficulty,10), and the Contact ceiling truncates the extended payment*1.1
product using its binary64 constant.

One R(2) subtype selects Personal Status not equal to Deceased for a Deceased
objective, or equal to Deceased for an Employed objective. Equality is raw and
case-sensitive. Missing fields do not match; present empty values may match.
The default scans all bank records in existing order, draws one matching index
including singleton ranges, then rejects the registered player without reroll.
The selected Name must resolve to a canonical generated person. Both objective
fragments contain the desired status. Generation changes neither records nor
security. Initial jobs backdate by R(96) hours/R(60) minutes; live jobs consume
the same draws but keep the current date. The default scales the acceptance,
subtype, matching-record index and backdating draws. Equal-date order remains stable.

The eight missions.social-security.* English entries own descriptions, public
terms, assigned briefs and the three Contact answers. Public terms take payment,
difficulty and rank; briefs take location/address/person/contact. Raw record and
field/status identities remain Lua data. Existing type-4 deferred
record evaluation and mail rewards handle completion; there is no second social
completion callback. The [paid social journey](../evidence/social-security.md#ms8d5b1-paid-social-journey)
checks default/custom earned access, purchased Proxy Disable, Contact, retry,
record editing and deferred rewards through the C++ UI. Fresh processes restore
all four fields and match complete saved records and three controlled recurring
world/RNG/queue projections without profile writes.
[Social Security offer checks](../../tests/social_mission_generation.cpp) cover
Accept, Contact and expiry. The [NPC replay](npc.md#checked-npc-uptake) checks
saved uptake. [Live recurrence](../evidence/social-security.md#ms8d5b2-live-recurrence-and-rule-reselection)
checks reopening and changed providers.

For criminal offers, difficulty is max(5,trunc(normal(5,2))). Payment uses the
same binary32 and signed-hundreds conversions with mean 1500*difficulty and a
binary32 variation from the binary64 0.3 product. Acceptance is
min(difficulty+R(2),10), minimum rank is min(difficulty,10), and Contact's ceiling
truncates the extended payment*1.1 product. R(3) selects rival, hacker or clear.
The first two filter exact Convictions = None and request Robbery or High tech
fraud in both fragments; clear filters Convictions ! None and requests None in
both. Missing fields never match, while empty values match clear. The hacker
branch has no agent-only filter. Bank order, singleton draws, player no-reroll,
canonical-person checks and initial/live backdating follow the record contracts
above. There are no record/security edits during generation.

Thirteen missions.criminal.* English entries supply three descriptions, public
terms, three assigned briefs and Contact answers. Public terms take payment,
difficulty and rank; briefs take location/address/person/contact. Conviction
identities and target selection remain Lua data. C++ emits existing type-4
objectives through record_offer and preserves their IDs, terms, text recipes and
fragments in body 22. Completion reuses the existing deferred record evaluator
and mail rewards. [Criminal offer checks](../../tests/criminal_mission_generation.py) cover generation,
Accept, Contact and expiry. See [NPC uptake](npc.md#checked-npc-uptake) and the
[paid criminal replay](../evidence/criminal-records.md#paid-missions-and-saved-continuation).

Financial type-3 Balance/Loan/TraceTransfer offers use the existing
[financial world](financial-world.md#financial-world-storage), [customer views](authentication.md#customer-bank-pages)
and [deferred claim contract](record-missions.md#financial-mission-objectives-and-claims).
See [financial generation](#financial-generation-policy) for bank observations
and settlement.
TraceTransfer stages its silent credit and selected NPC settlement with the offer
and RNG. The current-account alternative still binds the existing player account
without copying money or logs; general Player transfers remain unavailable.
[Financial offer checks](../../tests/financial_mission_generation.py) cover saved
Accept, Contact, expiry and NPC uptake while retaining prior settlement.

Custom providers use the same activation and hosts to choose names, templates,
terms, placement and initial population. A provider may emit no offers; that is
distinct from failure. Invalid references/data, module/export errors, budgets or
cancellation discard all file, capacity, placement, offer, ID and RNG changes.
No default is invoked after custom failure. Generator and cadence failures expose
bounded provider messages; typed Lua limit/cancellation reasons remain available
to their callers without forwarding raw error payloads. Saved file/offer facts and text
recipes use the existing codec; no generator closure or VM local is persisted.
Catalog-only edits keep canonical terms and raw references intact.

The [paid UI/restart check](../evidence/ordinary-missions.md#ms4-paid-mission-ui-and-restart)
combines default generation with actual admission, target access, copying and
deferred company mail. A separate replacement changes generated Data/terms and
the award through the same UI; both saved outcomes reopen in a fresh process.
See [scheduled world events](mission-scheduling.md#scheduled-world-events)
for recurring attempts.

### Employer and fallback-owner draws

`mission-generation-v23` retains the v22 bindings and adds the read-only
`company_index(position: integer) -> integer` host to ordinary and starter
attempts. It maps a one-based company-name preorder position to the canonical
company index used by company queries and factories. The default draws from
the full index and repeats after hitting a zero-type company, Player,
Government, Uplink, Sample Company, ARC, Arunmor or Darwin Research Associates.
Employers and fallback owners use the same draw.

Version 25 adds `company_index_count() -> integer` for the extent of the
registered company tree and uses that extent for `company_index` positions.
Player and personal computer owners occupy positions in the same tree.
The default rule rejects those rows after drawing them. Each registered
occurrence of a repeated bank name has its own position, and both positions
resolve to the first company with that name. `company_count` enumerates
all saved owners. Earlier feature versions retain their original bindings.
[Native selection path](../evidence/ordinary-missions.md#ms3-initial-supported-offers).

Type-20 fines use separate rules. See [fine assignment, payment and expiry](fines-and-investigations.md).

### Target index order

Company, computer and actor index hosts invoke the selected
[`missions.target-order` rule](../../packs/hacker-elite/src/game/missions/target_order.lua)
on the saved insertion order of the relevant collection. It requires
`mission-target-order-v1` and a stateless `run(count) -> nil` export.
`host.name_compare(left, right)` compares saved names bytewise.
`host.visit(index)` must emit each one-based input index once. The default
rebuilds the retail name preorder, including equal keys. The company host
applies its versioned first-registration lookup to the resulting indices.

## Opening starter missions

`hacker-elite:missions.starter` declares `starter-missions-v1`,
stateless `starter(date: integer, deletion: boolean) -> nil`, and uses the
same checked generation hosts and single-file builders as ordinary offers.
The default draws an [employer](#employer-and-fallback-owner-draws), then a running, targetable low-security
type-2 target. If both have the same owner it redraws them in the same order.
It reuses the selected Internal Services factory for an empty type-2 pool.
If the resulting pools cannot supply a pair with different owner names, the
gate yields no offer. Repeated employer names keep their draw slots. A
single-file constructor that yields no offer ends that attempt.

Each successful gate inserts one theft or deletion offer at the current date
and sets viewing rank to 2. The difficulty, acceptance threshold and other
terms come from the single-file builder. The candidate retains its new file,
Contact terms, board position and consumed RNG. The C++ host checks the
kind and permits at most one offer per gate. The [opening calendar](sessions.md#session-starting-date-and-world-warm-up)
sets the gates and controls their order relative to the scheduler.
[The generation check](../../tests/mission_generation.cpp) drives the final
warm-up iteration with same-owner pairs for theft and deletion. It verifies the
redrawn pair's offer and file, along with the RNG state, after the resulting
world is saved and reopened.

## Scheduled offer admission

For a missing recurring generation event, the
[opening scheduler](mission-scheduling.md#opening-registration) selects a
stateless `seed_allowed(company_world_known, board_known, offer_count) -> boolean`
rule. The bundled `missions.generation-opening` rule requires a prepared
company world and mission board, including an empty board. A replacement can
decline seeding based on the current offer count. The rule runs without
generation or RNG operations. An existing event keeps its deadline and queue
position through opening.

## File offer generation

### Single-file target selection

The recurring and opening ordinary attempts draw the kind and employer before
the single/ALL draw. The single-file branch filters the computer-name preorder
by mask 2, targetable and running flags, and non-Government ownership. Each
name occurrence resolves to its first match. From a nonempty pool it redraws
until neither Proxy nor Firewall is running and trace action is at most 7.
A running system is enabled and has no active bypass. On scheduled generation,
the host reads enabled flags from the candidate, including earlier changes in
the same update, and bypass flags from the current connection to that computer.
A bypass does not change the saved enabled flag.
[Native running-state check](../evidence/ordinary-missions.md#live-bypasses-in-single-file-selection).
When a reset and generation share a deadline, generation uses the reset's
enabled flags if the reset was inserted first.
[Tied callback check](../evidence/ordinary-missions.md#tied-security-reset-and-single-file-generation).

When the full computer index is known and nonempty but the filtered pool is
empty, the branch draws a company and requests one Internal Services birth.
It uses the resulting computer directly. The birth, including files, logs,
credentials and RNG, is retained when it has the employer's owner or when
its security prevents an offer. The candidate has no extra target draw or
same-owner redraw. The separate starter path still redraws a same-owner pair.
[The scheduled generation check](../../tests/mission_generation.cpp)
reopens a same-owner single-file decline with its newborn Internal Services
computer, saved RNG and successor, then dispatches the next generation
attempt from that checkpoint. Separate saves of the same generated theft
or deletion offer verify Accept and Contact at their recorded ranks. Both
preserve the offer ID, payment terms and source link without changing the
target file bank. Each generated offer survives the 30-day cutoff, then
expires and rejects a prepared Accept. The NPC branches retain the
same offer and source through the seven-day cutoff and queue the named
attempt. After reopening, the attempt consumes the queue entry after its
deadline without modifying the generated file or its host.

An attempt ends without a birth if the full index is empty or every computer
in a populated mask-2 pool is ineligible. This bounds the native rejection
loop and assertion paths. Older providers without the computer-index host use their
available computer order. [Native evidence](../evidence/ordinary-missions.md#single-file-target-birth).

### ALL theft generation candidates

`hacker-elite:missions.all-theft-generation` requires
all-theft-generation-v1, behaviors-v1, API 1/Lua 5.5 and null state_schema. Its
sole export is `create(date: integer, initial: boolean, connected: string) -> nil`.
It shares mission_generation.lua's numeric and password helpers with the other
generation commands through a separate selected activation.
The default declares limits of 8 MiB heap, 1000000 instructions and 65536 host
calls, matching the existing mission generator's bounded arithmetic work.

[prepareAllFileGeneration](../../src/game/all_file_generation.h) takes an exact
captured employer name, source-computer address and initial/live flag. The source
must have a file bank and the mission board must be known. The parent owns target
selection and same-company admission. The result owns the complete private world,
including one new board offer, shared nextMissionId, delivery account/code, victim
files, delivery capacity and resulting RNG. It does not assign a job, publish live
hosts, navigate, advance time or emit a committed tracing success. Existing
generic storage retains all outcomes without another record-format change.
Known ALL objectives keep contact and target state in protocol fields; their
native details recipe does not need the older contact/target_file argument copies.

| Host | Result and scope |
| --- | --- |
| employer(), source_text(field), source_kind() | Captured raw employer; source name/company/address; source type. |
| random(low, high), random31() | Shared candidate RNG, inclusive int32 bounds. Extended math and binary32 stores have invocation-local handles. |
| file_server() | Invoke selected world.file-server once for this employer at the current RNG position; import its owned world/RNG result and return its address. |
| delivery_name() | Selected delivery computer's raw name. |
| resource(key) | Mounted data/ resource, cached per invocation, at most eight files and 65536 bytes each. Reject absolute, traversal, empty components, NUL, backslash and protocol paths. |
| account(name, password, security) | Add one validated account to the selected delivery computer and return its raw UserID access code. |
| file_capacity(), file_fits(size), file_resize(capacity), file_put(title, size, encrypted) | Read or grow the captured victim bank and insert type-1/version-1 uncompressed data through first-free placement. Preserve existing file IDs and holes. |
| file_count(), file_pack(), file_swap(left, right) | Physical zero-based extent, live compaction and index swaps in the victim bank. Pack remaps memory without drawing RNG. |
| delivery_capacity(), delivery_resize(capacity) | Read or grow only the selected delivery bank. |
| offer(difficulty, payment, minimum, accept, date, count, total, category, description_key, public_key, details_key, money_key, maximum, code) | Stage one type-1 ALL offer with typed objective, employer/contact, source-first links and the exact newly created delivery code. |
| text(field, key, value), text_integer(field, key, value), text_reference(field, key, catalog_key) | Add unique named arguments/references to public, details or target recipes. |
| offer_count(), offer_date(index), offer_position(index) | Read original board dates and insert the staged offer at one zero-based position. |

All hosts require the active create call. There are no financial, person,
navigation, live-publication, arbitrary-account or other-computer write hosts.
Missing/duplicate results, invalid fields/catalog authority, capacity/identity
exhaustion, resource/provider failures and cancellation discard the whole
candidate. Selected child failures discard the parent candidate and preserve their typed
reason. Private error payloads are redacted; typed script failures survive. No
default provider runs after a custom error.

The default preserves native difficulty/type increments, binary32 payment store,
acceptance draw and delivery factory before password/account/file draws. It scales
the portable 31-bit draw to each direct bound, including the bounds used in
password selection, login, category, shuffle and backdating. It retries vacant
slots in the wordlist's 100-slot blocks before drawing the reversed temp-name
letters. It uses the four native categories, truncated file-count,
encryption and size normals, repeated size-only victim growth, first-free insertion
and connected-target shuffle suppression. Delivery grows to the generated total
only when necessary. Both date draws occur for initial and live work; live offers
retain the current date. It supplies the native full texts, rounded storage hint,
LAN line, maximum negotiation payment and newest-first/stable-equal-date insertion.
English IDs use missions.theft.all.*; raw filenames, names, codes and objectives
stay independent of those captions.

Custom providers can change these rules, numbers, text and RNG within the same
source/delivery/one-offer scope, and the delivery factory is independently
replaceable. The generator uses the standalone portable RNG.
Unsupported raw filename bytes, account collisions or
address collisions fail without fabricated success, truncation or rerolling.
[Native recovery](../evidence/all-file-theft.md#selected-generation-candidates),
[default/custom and saved-query checks](../../tests/all_theft_generation.py).
[Captured dedicated layouts](authentication.md#dedicated-file-server-interface) now
route through UserID and support live transfers.
[Default target selection and checked publication](#live-all-theft-generation)
compose this child for captured and empty-pool targets. The
[paid Desktop journey](../evidence/all-file-theft.md#paid-desktop-continuation)
covers captured/newborn ordinary targets and native-generated protected Internal
Services sources through the Firewall tool. See the
[paid mainframe](../evidence/all-file-theft.md#paid-mainframe-all-theft) and
[generated LAN](../evidence/all-file-theft.md#paid-generated-lan-all-theft) journeys
for the other two eligible source types.

### Live ALL theft generation

mission-generation-v17 retains v15/v16's six exports and
all_theft(employer, target: integer) -> nil in the initialize/generate context.
Indices are one-based positions in the current candidate company/computer arrays.
all_theft activates the selected missions.all-theft-generation child
at the parent's current RNG state, imports its computer/host/board/RNG candidate,
and preserves that child's text ownership. The child still owns its target-scoped
writes. The parent cannot rewrite its recipes with the ordinary offer setters.
There is no such host in incident or cadence calls. Module-time use rejects.

v16 adds internal_services(company: integer) -> integer in that same attempt
context. It activates selected
[world.internal-services](world.md#selected-internal-services-creation) at the
parent's current RNG, imports its new host/computer and returns its current
one-based computer position. The board object and existing fields remain owned
by the parent. Lua chooses the company and when to request creation; C++ supplies
scoped resources, integrity checks and one private result. v15 providers remain
supported with their original hosts; they do not receive internal_services.
There is no fallback from an erroring or legacy provider to v16/default policy.

The default type-1 and type-2 paths first draw the single/ALL family. The
[single-file branch](#single-file-target-selection) uses low-security selection.
ALL uses the same name-tree traversal and first-match resolution as
[kind 8](#remove-computer-generation), then filters the pool by type
mask 0x46 and targetable/running flags, excluding raw Government ownership.
It ignores Proxy, Firewall, trace action and external openness. One
uniform target draw precedes the raw same-company check for a nonempty pool.
For an empty pool, the rule uses the
[company-name index draw](#employer-and-fallback-owner-draws). It requests Internal Services and
uses the returned target directly, without another target-selection draw.
Creation precedes the same-company check. A match produces no offer but retains
the new computer, background files/logs, admin account and consumed RNG. There is
no reroll or ALL-theft child activation for that match. A changed computer count
refreshes the cached low-security/bank pools before later attempts, so newborns
and selected delivery births are visible in the same invocation.
Mainframe and LAN sources retain the child factory's native difficulty and
LAN-text rules. The empty-pool factory keeps its
explicit raw-name/address/UTF-8 integrity limits; rejected creation discards the
whole candidate. The ALL deletion parent uses the same selection/birth mechanism
through the [selected theft factory](#all-theft-generation-candidates).

The C++ parent borrows CompanyWorldSource synchronously. Opening uses its explicit
population source when supplied; otherwise it uses the retained mounted reader,
with a lazy mask. Recurring generation uses that reader through the existing world
dispatcher. An explicitly supplied source failure never selects a different
source. Direct standalone calls without a source reject if the selected child
needs one. Known saved offers and worlds do not rerun initialization or repair
missing layout by guessing from an objective.

GameSession publishes source birth/background files/logs/accounts even when no
offer is made, plus any victim files, delivery birth/reuse, captured layout, paired
empty log storage, account/code, typed offer, next ID and RNG with the existing
world queue and prior-event recurrence. Preparation leaves live state and slots
unchanged. Existing borrowed file-bank owners survive accepted appends. A failed
child, parent, resource, Contact preparation or cadence discards the whole world;
stale publication rejects it. Failed rule owners retire without a default retry.
New computers get staged security descriptions and current account authority.
Reserved owner capacity is checked before preparation completes and again before
publication; legal-only actor edits remain separate. [Body 53](sessions.md#saved-world-capacity)
allows 512 hosts, so normal population plus per-employer delivery births fits.
Private generation and its diagnostics remain candidates, without claiming an
access-log hop or investigation. Mission v3 diagnostics include target/provider,
known-bank/resource availability and captured host/computer counts, without raw
accounts, log bodies or file contents.

[Parent numeric vectors](../../tests/mission_generation.py) compose the independent
rational/binary32 child oracle with single-file work, source files and RNG.
[Live dispatch checks](../../tests/all_theft_dispatch.py) cover selected children,
opening, protected/type-mask targets, no-job draw order, failure/rollback, stale
publication, logging equality and fresh-process recurrence. The Contact branch
opens a saved copy of the same offer used for Accept. It retains the objective
and both links, and the saved delivery grant opens the File Server's files
after reopening the assignment.
The saved expiry branch preserves the generated offer at the 30-day cutoff,
then removes it and rejects a prepared Accept. The source files, delivery
account and next expiry remain after reopening.
The [NPC attempt check](npc.md#npc-attempt-commands-and-bounce-evidence)
follows the generated offer from the seven-day uptake cutoff through assignment
and reopen. The named attempt preserves the source and delivery files and
publishes theft news with the captured category, owner and rounded size.
[Empty-pool checks](../../tests/all_theft_birth.py) cover selected target birth,
same-employer retention, later target visibility, company rejection draws,
account authority, failure/capacity/stale guards and saved opening. These synthetic checks
cover private generation and publication. The separate
[paid Desktop check](../../tests/all_theft_journey.py) covers default/custom
ordinary low-security targets and generated Monitor/Proxy/Firewall sources,
including refused file targeting, live Firewall work, transfers, rewards and two
saved recurring boundaries. The [mainframe theft journey](../evidence/all-file-theft.md#paid-mainframe-all-theft)
checks the private grant, Firewall work with Proxy retained and scrolling gateway
Memory. The [generated LAN journey](../evidence/all-file-theft.md#paid-generated-lan-all-theft)
checks the LAN-specific offer, staged discovery and main-server file grant. Both
use real Desktop delivery, saved claims and two generation boundaries with
synthetic macOS fixtures. [Native mapping](../evidence/all-file-theft.md#live-generation-selection-and-publication).

### ALL deletion generation candidates

`hacker-elite:missions.all-deletion-generation` requires
all-deletion-generation-v1, behaviors-v1, API 1/Lua 5.5 and null state_schema.
Its sole export is `create(date: integer, initial: boolean, connected: string) -> nil`.
The default uses the same limits and numeric helpers as ALL theft. C++
[prepareAllFileGeneration](../../src/game/all_file_generation.h) selects this
provider for AllFileGenerationKind::Deletion. The parent captures the employer,
source address and initial/live flag; it owns target selection and same-company
admission. The source must have a known file bank and the board must be known.

The returned private world contains one new type-2/raw-ALL board offer, its
captured raw category, source bank and resulting RNG. It does not publish a live
world or create news. [Body 55](sessions.md#saved-all-deletion-categories) retains
the category independently of display recipes. Missing old categories remain
unknown. Theft and deletion share C++ bank/offer mechanisms through distinct
selected activations. No theft provider is invoked by deletion.

Deletion supplies the theft factory's employer/source observations, RNG/extended
math, source-bank placement/compaction, text-argument and board-position hosts.
Its `contact() -> string` observes the captured employer mailbox. Its offer host is
`offer(difficulty, payment, minimum, accept, date: integer, category,
description_key, public_key, details_key, money_key: string, maximum: integer) -> nil`.
It captures employer/contact, the exact source, one source link and no access
codes or theft objective. The target recipe is missions.delete.all.target.
There are no file_server, delivery_name, resource, account, delivery_capacity or
delivery_resize hosts. Providers cannot create an unrelated host/account or
change financial/person facts. Module-load host calls fail. Missing/duplicate
results, invalid values/catalog authority, identity/capacity exhaustion,
cancellation and script failures discard the candidate without fallback.

Lua owns native difficulty and type increments, payment mean difficulty*1400,
binary32 payment storage and truncation, acceptance draw, category, file-count,
uncapped encryption and per-file sizes. The default scales portable 31-bit
draws to the acceptance, category, file shuffle and backdate bounds. It
preserves source growth and connected shuffle suppression. Both backdate
draws occur for initial and live work, and live offers use the current date.
It supplies native description and full details, public terms with the optional
LAN line, maximum negotiation payment and stable-equal/newest-first insertion.
English IDs use missions.delete.all.*. Custom providers can change these rules
and raw categories within the same one-offer/source scope.
Runtime v253 adds this activation/host contract; the base version remains 0.1.0.
[Native evidence](../evidence/file-deleter.md#all-generation-and-destruction-news)
and [independent default/custom vectors](../../tests/all_deletion_generation.py)
cover generated files, exact texts, saved state and rollback. Default parent
generation uses the [live deletion path](#live-all-deletion-generation).
[Paid ordinary type-2 UI continuation](../evidence/file-deleter.md#paid-all-deletion-continuation)
covers captured and newborn sources under default/custom generation.
[Destruction-news production](security.md#all-deletion-news-candidates) now
composes the pending flag, news, credentials and RNG through security processing.

### Live ALL deletion generation

mission-generation-v17 retains the six v15/v16 exports and adds
`all_deletion(employer, target: integer) -> nil` to initialize/generate contexts.
This host activates the selected missions.all-deletion-generation child. Legacy
v15/v16 providers keep their existing hosts; they cannot request the new command.
Runtime v258 records the added binding and default family. The base remains 0.1.0
and storage remains body 55.

The default type-2 parent draws the single/ALL family with R(2). ALL uses the
same native 0x46 target pool and selected empty-pool Internal Services birth as
the [live theft path](#live-all-theft-generation). It compares raw employer/target company names after target
selection or creation. Equality returns no offer without rerolling; a newly born
source remains in the candidate. Later attempts observe that source. Selection,
constructor effects, generated Data, one source-only offer and shared RNG publish
in the existing checked opening/recurring transaction. Deletion creates no
unrelated delivery server/account/code. A captured source needs no resource
reader from this child; source birth still uses its selected constructor/resources.
The [scheduled generation check](../../tests/mission_generation.cpp) exercises
this decline for both ALL theft and ALL deletion. Reopening retains the
newborn source, consumed RNG and recurring deadline with the board and its
next offer ID intact.

Source and board changes remain private until complete-world, storage-capacity
and authentication preflight succeeds. Failure in the selected constructor,
deletion child, parent, Contact preparation or deadline discards all effects.
Module/provider errors do not select a default child. Cancellation/stale
publication and read-only saved opening retain their existing guards.
Default automatic/Contact admission preserves the captured category, source link
and no access code. Claim evaluation uses the
[existing ALL news predicate](fines-and-investigations.md#all-deletion-investigation-admission) and
[security-produced destruction news](security.md#all-deletion-news-candidates).
It does not infer completion from current bank contents.

[Initial/live vectors](../../tests/mission_generation.py),
[checked dispatch/admission and saved continuation](../../tests/all_deletion_dispatch.py)
and [empty-pool source births](../../tests/all_deletion_birth.py) cover default
and independently selected providers, same-company rejection, resource/capacity
boundaries, rollback and logging equality. Mainframe and LAN generation retain
their native type adjustments. Contact from a saved copy of the same offer used
for Accept preserves its ID, category, terms and source-only access on reopen.
A separate save keeps the generated deletion offer at 30 days and expires it
after the cutoff. The source, its files and the next expiry survive reopening.
The [NPC attempt check](npc.md#npc-attempt-commands-and-bounce-evidence) follows a generated
deletion offer across the seven-day uptake cutoff and reopens its named
attempt. The attempt formats the captured source and consumes the queue entry.
The [paid deletion journey](../../tests/all_deletion_journey.py) checks default/custom
captured and newborn ordinary type-2 sources through real Password Breaker and
File Deleter tasks, retries before destruction news, saved pending flags, scheduled
news/credential rotation, exact rewards, moral changes and Player investigations.
Finance, Status and completion mail display the selected reward. Uninterrupted
and restarted worlds agree after payment and two further generation deadlines.
The fixture suppresses initial offers and postpones competition/expiry/loan events;
it retains the selected recurring parent, source factory, file factory, security
sweep and mail rules. The [mainframe deletion journey](../evidence/file-deleter.md#paid-mainframe-all-deletion)
checks the private route, password and parent grant, Proxy/Firewall work and
File Deleter against a generated type-4 bank. The
[generated LAN deletion journey](../evidence/file-deleter.md#paid-generated-lan-all-deletion)
checks discovery, main-server file access, Proxy work and depletion of a
generated type-64 bank. Both rulesets resume from pending destruction news
through payment and two generation boundaries. These checks use synthetic
assets and SDL input on macOS.

## Record, destruction and financial offer generation

### Frame-user generation

mission-generation-v21 retains the v20 bindings and adds four operations to
initial and recurring attempts.

| Host | Result |
| --- | --- |
| `person_local_host(person: string) -> string` | Resolve the exact known actor name to its saved local computer address. Runtime v495 returns an empty string when that actor has no captured residence. |
| `computer_index(position: integer) -> integer` | Map a one-based position in the computer-name preorder to a canonical computer index. Reconstruct the name tree from saved insertion order, including repeated names. |
| `public_bank(company: integer) -> integer` | Stage a new [public bank](world.md#selected-public-bank-creation) for the indexed company and return its computer index. |
| `frame_user_offer(employer, person, crime, site, difficulty, payment, minimum, accept, date, employer_key, description_key, public_key, details_key) -> integer` | Stage a type-5 offer. The crime takes the [saved token](sessions.md#saved-frame-user-objectives). Site is a one-based computer index for financial or destruction, or zero for hacking. Capture the local address and optional site link in that order. Return the allocated offer ID. |

Lua selects the person before drawing difficulty and payment, then uses scaled
draws for acceptance and the crime subtype. Remove User shares the person pool.
If the captured pool has no eligible person, the rule uses the new person from
the ordinary fallback factory without a selection draw. Missing actor or NPC
history defers the branch without another family draw.
Financial and destruction draw from the name index with mask 8 or
2 and use the selected public-bank or Internal Services factory when empty.
The default filters targetable, running computers outside Government and
preserves multiple occurrences of the first computer associated with a name.
An empty pool draws a company before the child factory. The employer can also
own the chosen site.

The Player stays outside the eligible pool. If a selected actor has no captured
residence, Lua ends that attempt after both date draws. It preserves the RNG
and any target created during the attempt. The host requires a known residence
to publish an offer, and the normal generation deadline still advances.
[Native target cases](../evidence/ordinary-missions.md#framing-with-a-blank-residence-or-a-staged-player).

The authored English board text shows the rounded quote. Site-specific offers
store the amount times 1.2 and negotiate against that adjusted value. The two
scaled date draws are discarded. Publication uses the current world date. Accept and
Contact preserve the typed objective and payment terms, reveal its links and
grant no codes. If both links point to the same address, the assignment keeps
both entries and the shared address is revealed once. Offer, birth, RNG and
successor use one checked world publication. The body 62 claim shape remains
the same. [Generation checks](../../tests/frame_user_generation.py) reopen
separate copies of each generated offer for Accept and Contact, then reopen
the assignments with their original IDs, terms and access grants.
Separate saves follow the generated destruction offer whose two links share
one address. The NPC dispatch leaves it on the board at exactly seven days,
then assigns the same objective with one access grant and no payment. The
reopened attempt consumes the queue head without changing the target. The expiry
branch retains the offer at exactly 30 days, then removes it and invalidates a
prepared Accept. Reopening preserves the removal and its successor deadline.
[Native recovery](../evidence/ordinary-missions.md#frame-user-offer-factory).

### Remove-user generation

mission-generation-v20 retains the selected exports and earlier bindings. Its
initial and recurring attempt contexts add these operations.

| Host | Result |
| --- | --- |
| `person_count()`, `person_name(index)`, `person_targetable(index)`, `person_status(index)` | Capture a one-based traversal of the saved actor name index. Count is zero when the actor or NPC cohort is unavailable. Status requires a known value. Player is untargetable. |
| `create_person() -> string` | Invoke the selected ordinary `world.person-factory` with the current private RNG and mounted source callbacks. Stage the new person, devices, records, accounts and naming pools. Return the raw name. |
| `remove_user_offer(employer, person, difficulty, payment, minimum, accept, date, employer_key, description_key, public_key, details_key) -> integer` | Publish a private type-10 offer for the exact known person name, with the usual bounded offer fields and employer mailbox. Return its allocated offer ID. The offer has no computer target, links or codes. |

The actor snapshot reconstructs name-tree preorder from saved insertion order.
Lua filters targetable actors at status zero and makes one scaled draw from the
resulting pool. When that pool is empty, the selected factory supplies the target
without another draw. Missing cohort history defers the branch without rerolling the
family. Subsequent attempts include companies and people added by a birth.

Difficulty, payment, acceptance, target selection and date draws follow the
[native order](../evidence/ordinary-missions.md#remove-user-generation-and-completion).
The acceptance increment and backdate offsets use scaled bounds. Live offers
consume the backdate draws and use the current game date.
The default uses the captured employer mailbox and authored English offer text.
It supplies negotiation payment and money and security answers. Automatic and
Contact admission preserve the raw name, terms and payment status through the
usual transaction. NPC attempt processing consumes the head without further
effects, as it does in the retail dispatcher. [Selected claims](mail.md#remove-user-completion-mail)
match the saved name against arrest news.

The offer, person birth, authorities, RNG and successor share one checked world
publication. Preparation and restore retain the existing rollback and selection
rules. Runtime v279 adds these hosts, and saves retain the existing type-10
shape in body 61. [Generation and admission checks](../../tests/remove_user_generation.py)
cover the ordered target pool, selected birth and live publication. Accept and
Contact reopen separate copies of the same generated offer and preserve its ID,
target name and terms across assignment and reload. At the viewing threshold, a
separate copy keeps the offer visible when its higher acceptance rank causes
Accept to fail. Saving and reopening preserves the offer and world state. The
empty-pool check compares the scheduled birth to an isolated factory call and
reopens the assigned objective and new character in a fresh process. The
existing-person case follows the generated offer through age-based NPC uptake
and reopens the queued attempt. The attempt consumes the assignment without
changing the target or producing a claim outcome. A separate branch checks the
30-day offer expiry, rejection of a prepared Accept after removal, and reopening
of the retired board.
Remove User can use a known mailbox actor whose residence is unknown.
The [paired check](../evidence/ordinary-missions.md#remove-user-with-an-unknown-residence)
verifies this at the next saved deadline after framing declines that actor.

### Remove-computer generation

mission-generation-v19 retains the six exports and v18 bindings. During
initialize/generate only, it adds:

| Host | Result and scope |
| --- | --- |
| central_mainframe(company: integer) -> integer | Invoke selected world.central-mainframe for the indexed company with the current private world and session RNG. Stage its complete new host/computer and return the one-based computer index. Source callbacks must be available. |
| remove_computer_offer(employer, target, difficulty, payment, minimum, accept, date: integer, employer_key, description_key, public_key, details_key: string) -> integer | Append a type-8 offer using an existing company/computer. Target, completion data and sole link capture the target's exact address. Difficulty/minimum are 0..65535; accept is -1..65535, payment is signed int32 and date is positive uint32. Return the allocated offer ID. |

The offer has no file, account, record or expiry objective and grants no codes.
Details initially receive contact; existing named offer setters supply catalog
arguments. offer_contact supplies the maximum payment and optional answer recipes.
The default uses missions.remove-computer.* for its description, public/full
text, money reason and target ownership, with native wording and spelling.
Host validation covers identities, capacity, date, recipe authority and complete
persistent-state integrity. Lua chooses eligibility, values, pool order and RNG.
Incident, cadence and module-time calls cannot use the new hosts. Older v15..v18
providers retain their prior bindings and do not gain the new operations.

Default attempts use the native rank-weighted family draw, followed by employer
selection. Kind 8 visits the computer-name tree in preorder and resolves each
raw name occurrence to its first computer, then filters by type bit 4, running,
targetable and company other than Government. Repeated names can contribute
multiple entries for that first computer. It draws once from a nonempty pool,
including a target owned by the employer. An empty pool selects a company with
the existing rejection draws and creates its mainframe before offer draws. The
new IP becomes the offer target even when an earlier mainframe has the same name.
A new host appends to the canonical cohort. LAN type 0x40 is outside this mask.
[Native name lookup](../evidence/ordinary-missions.md#same-name-mainframe-fallback).

The default preserves direct x87 difficulty truncation, lower bound 6, separate
binary32 mean/deviation arguments, the binary32 payment-result store, signed
hundred-credit rounding and direct x87 conversion of the 1.1 maximum payment.
The automatic rank and backdate draws use scaled bounds. Initial offers use the
backdated timestamp. Live offers consume the same draws and use the current game
date. [Native arithmetic and birth order](../evidence/ordinary-missions.md#remove-computer-offer-arithmetic-and-target-birth).

GameSession publishes a due birth, authority, offer, RNG and successor together
through its existing checked generation transaction. Preparation changes no live
owners; errors, cancellation or stale world/access discard the entire candidate.
Existing file-bank addresses survive append publication. Saves retain generated
facts and terms without rerunning the generator or factory on restore. Runtime
v277 includes the same-company type-4 name rule. Base remains 0.1.0 and save
body remains 60.

Default automatic admission now accepts type 8 after its rating check. Contact
uses its generated terms and the existing minimum-rating/conviction and
negotiation rules. Both publish assignment and grants through the shared checked
mechanism. [Claims](mail.md#remove-computer-completion-mail) remain tied to the
selected news predicate. [Generation checks](../../tests/remove_computer_generation.py)
retain independent numeric/birth coverage and reopen separate copies of the
same generated offer for Accept and Contact. Both preserve the offer ID and
mainframe target through assignment and reload. A separate saved board keeps
the generated offer at exactly 30 days, then expires it and rejects a prepared
Accept. Reopening preserves the expiry and the generated mainframe. The
[NPC shutdown check](../../tests/npc_shutdown_attempt.cpp) follows a default
generated offer through age-based uptake and a saved attempt against its
captured target. The
[paid Desktop continuation](../evidence/ordinary-missions.md#paid-remove-computer-continuation)
composes default/custom admission, directory/contact discovery, earned voice
access, actual Console work, deferred claims and saved recurring offers.

### Account-change generation

mission-generation-v18 retains the six exports and v17 bindings. It adds two
hosts in initialize/generate calls only:

| Host | Result and scope |
| --- | --- |
| financial_balance(computer, account: integer) -> integer | Read the canonical signed int32 balance for an existing account. Computer indices are one-based. Missing accounts reject. |
| account_change_offer(employer, source, source_account, destination, destination_account, amount, difficulty, payment, minimum, accept, date: integer, employer_key, description_key, public_key, details_key: string) -> integer | Append a typed ordinary type-7 offer using current computer/account identities and capture both current balances. Return the allocated offer ID. Amount/payment are signed int32; difficulty/minimum are 0..65535, accept is -1..65535 and date is positive uint32. |

The offer owns only its source link, source target and employer mailbox. It has
no access codes, fine or expiry objective. Details initially contain contact;
existing named offer setters supply the other catalog arguments. v18 also admits
contact-target in those setters after offer_contact has supplied that answer.
Duplicate/missing arguments, unauthorized recipes and invalid dates/identities
reject the candidate. Older v15/v16/v17 providers retain
their existing bindings. Incident, cadence and module-time calls cannot use the
new hosts. The runtime contract identifies these bindings; base remains 0.1.0.
The [save contract](sessions.md#saves-and-compatibility) owns the current body version.

Lua owns the native rank weights, independent bank/account draws, owner-name
rejection, Normal arithmetic, payment/amount rounding, Contact terms and stable
newest-first insertion. The default scales the acceptance and backdate draws.
Initial offers retain their generated dates and live offers use current world
time. The rule permits the same source and destination account. If a selected canonical bank has no accounts, the default
keeps the terms draws and consumes an account draw on each populated side.
It then declines that attempt and allows the scheduled batch to continue.
Unknown canonical banks leave the attempt unsupported. Each decline keeps the
original bank selections and rank weights. Generation does not transfer money
or change loans, logs or passwords. C++ owns canonical lookup, objective capture,
IDs, validation and the existing private publication boundary. Custom providers can change
selection, amounts, terms, texts and cadence through these same operations.
When a scheduled attempt creates an empty fallback bank and declines, the
bank, consumed RNG and successor deadline publish together and survive reopen.

The [NPC transfer check](../../tests/npc_transfer_attempt.cpp) follows a
generated account-change offer through age-based uptake, saved assignment and
settlement. Reopening preserves the selected accounts, transfer amount and
receipt histories. When expiry and NPC dispatch share a deadline, expiry first
retires the generated offer without changing either account. Dispatch first
keeps the assignment in the NPC queue. The reopened attempt transfers the
captured amount and writes the two receipts.

[Native arithmetic/order](../evidence/account-change-missions.md#generation-and-arithmetic)
and [independent default/custom checks](../../tests/account_change_generation.py)
cover initial/live offers and typed save/load. Automatic/Contact assignment and
claims follow the [account-change completion contract](record-missions.md#account-change-mission-completion-candidates). [Generated paid UI continuation](../evidence/account-change-missions.md#generated-paid-ui-continuation)
checks default/custom rules across accepted, partially transferred and paid
restarts, catalog changes, two further offers and tracing modes.

### Financial generation policy

mission-generation-v15/v16 observe canonical financial banks and stage NPC financial
changes in the same private generation candidate as offers and RNG. The existing
reads and new active-attempt hosts are:

```text
financial_bank(target: integer) -> boolean
financial_count(target: integer) -> integer
financial_number(target, position: integer) -> integer
financial_owner(target, account: integer) -> string
financial_player_account(target, account: integer) -> boolean
financial_person(target, account: integer) -> integer
financial_credit(target, account, amount: integer) -> nil
financial_transfer(source_target, source_account, receiver_target, receiver_account,
                   amount, actor: integer) -> string
```

financial_bank reports whether the canonical computer has a financial declaration.
financial_count requires that declaration and counts all entries. financial_number
uses one-based decimal-key tree preorder, independently of sorted credentials.
financial_owner returns the canonical NPC name or the Player account's stored
holder. Player accounts without a stored holder use the registered handle. Unknown banks/accounts and invalid indices reject the other reads. They do
not select Finance or reveal passwords, credit or raw logs.

financial_player_account compares the complete bank/account reference with
the captured Player account list, including the current alias, independently
of owner text. Providers through v21 and worlds with an unknown list check
the current account. financial_person uses a captured NPC account's canonical
PersonId. financial_credit
silently adds a signed-32 amount with signed wrapping to an owned balance. It
preserves loans, account order/cursors and both log copies. It creates no log,
account or player money. Zero/negative credits are valid mechanism inputs; Lua
owns when and how much to credit.

financial_transfer resolves canonical computer/account references and a positive
uint32 actor ID, then invokes the selected [bank.transfer](financial-world.md#npc-bank-transfer-candidates)
rule over the credited candidate. The actor must be an existing NPC. A transferred
result composes only its owned financial changes; refused returns without undoing
an earlier credit. Unsupported facts, invalid results, capacity failures, provider
errors and cancellation reject the whole generation candidate. Nested ScriptError
categories survive the Lua callback boundary, even if Lua catches the callback
error. No default fallback occurs. The transfer observes a structurally valid
candidate, so call it before constructing an incomplete offer.

financial_offer retains its numeric account/mode contract. financial_trace_offer
replaces the mode argument with a captured receiver name:

```text
financial_offer(employer, target, account: integer, mode: string,
                difficulty, payment, minimum_rating, accept_rating, created: integer,
                employer_id, description_id, public_id, details_id: string) -> integer
financial_trace_offer(employer, target, account: integer, receiver: string,
                      difficulty, payment, minimum_rating, accept_rating, created: integer,
                      employer_id, description_id, public_id, details_id: string) -> integer
```

Both require a canonical source account and retain common ID,
date/rating/payment/producer/text bounds, empty file identities and the target
link. Trace names use the [objective bound](record-missions.md#financial-mission-objectives-and-claims).
The trace constructor does not require a prior transfer; custom generation owns
that policy through the same public API. Module-load calls reject. Exports and
null provider-state schemas remain unchanged; older generation features reject.

Default attempts use the existing rank-weighted type draw and walk the
computer-name preorder using the TYPE-8 mask, running and targetable flags,
and raw Government exclusion. Each name occurrence resolves to the first
match. External openness does not affect this pool.

mission-generation-v22 adds the active-attempt query financial_world_known().
With a nonempty global computer index, an empty filtered pool and a known
financial world, the default draws a company and calls the selected public_bank
factory. The first selector uses the returned bank directly. Type 7 runs its
second selector after refreshing the pool, so a singleton bank still consumes
one destination draw. Older providers keep
their earlier host set.

A selected undeclared bank stops the branch after selection. A known empty
source declines after the terms draws. An empty TraceTransfer receiver
declines after its bank draw and before the transfer amount. Neither consumes
an account draw for the empty bank. A successful bank birth and its consumed RNG
remain in the private candidate even when the mission declines.
The [scheduled financial check](../../tests/financial_mission_generation.cpp)
reopens empty-source and empty-receiver declines under the bundled rules.
Both keep the ledger and board intact and retain the RNG state for the next
attempt. The empty-source fixture then issues a Loan query from the populated
bank with the first unused offer ID.
[Native evidence](../evidence/financial-missions.md#empty-financial-target-pool).

With a declared bank, difficulty truncates normal(5,2). Below 5, payment truncates
normal(6000,1800) and difficulty becomes 5. Otherwise payment truncates a normal
with mean 1200*difficulty and binary32 variation from mean times binary64 0.3.
Payment has no intervening binary32 store. Acceptance draws R(2), adds difficulty
and caps at 10; minimum viewing rank is min(difficulty,10). Payment rounds to
signed hundreds; maximum Contact payment truncates its extended product with
binary64 1.1. A singleton still consumes its account draw. Exact registered-owner
rejection precedes R(3), which chooses Balance, Loan or
TraceTransfer. Numeric modes add no money/log effects. TraceTransfer draws another
eligible bank and one account, then rejects the same reference or either Player
reference without rerolling. It truncates extended normal(1000000,700000), rounds
to signed multiples of 100000, credits the source, and requests a transfer as its
canonical person. Ordinary refusal is deliberately unchecked. The offer captures
the receiver's owner with no later identity lookup. Receiver names equal to the
player handle do not imply Player-account membership.

Every surviving subtype consumes R(96)/R(60) for backdating, including live attempts
that replace the result with current time. Initial offers retain the backdate.
Offers sort newest-first and retain their relative order at equal dates. The default
scales one 31-bit draw per acceptance, subtype and backdate bound. The two trace
catalog IDs join the seven existing
missions.financial.* IDs. Briefs expose the source owner/account, without revealing
the captured receiver or creating a credential/code grant. No due date is added.

C++ validates the complete financial/offer/RNG candidate before publication. Any
later host/text/reference failure discards every effect, including a pre-credit
and successful earlier settlement. Known saved offers/schedules and account/log
values restore without generation; current providers own later attempts. Body 26
and query/board/mail contracts are unchanged. [Independent checks](../evidence/financial-missions.md#selected-financial-mission-generation)
cover default initial/live outcomes, wrapping balances, paired logs/originals,
custom credit/settlement/offer composition, replacement refusal and failures.
The [paid trace journey](../evidence/financial-missions.md#default-paid-financial-journey)
checks source-statement discovery, receiver account names, default/custom claims
and rewards, retained objectives and recurring saved rule/catalog continuation.
