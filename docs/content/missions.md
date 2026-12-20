# Mission generation and offers

[All content contracts](../CONTENT_PACKS.md). Read only the affected domain.

Selected campaign scenes and replies can issue and settle direct Player
[special assignments](sessions.md#special-assignments). Their type-0 records
use the shared mission ID counter. Selected scenes can also list these
objectives for Accept or Contact. Confirmed Abandon uses the shared failure
rule. [Campaign board offers](sessions.md#campaign-board-offers)
[Campaign abandonment](mission-contact.md#campaign-assignment-abandonment)

## Initial ordinary mission generation

Selected `org.hackerelite.base:missions.generate` uses mission-generation-v25,
behaviors-v1, API 1/Lua 5.5 and null state_schema.
Its exports are `initialize(date, rank: integer) -> nil`,
`generate(date, rank: integer, connected_address: string) -> nil`,
`computer_hacked(date, computer: integer, captured_hacker: string) -> string`,
`money_transferred(date: integer, captured_hacker: string, initial: boolean) -> string`,
`file_completed(date: integer, captured_hacker: string) -> string` and
`next_deadline(date: integer, initial: boolean) -> integer`. Initial population
and live attempts use the same validated hosts below. The cadence query has no
domain hosts. These are stateless command activations; VM locals are not a saved
cursor. Investigation exports use the separate contexts below and omit financial
hosts. Retired generation features reject without fallback.

### Generation feature compatibility

The base pack ships [v25 and the six command exports](../../packs/org.hackerelite.base/manifest.json).
The selected provider negotiates the highest declared supported feature, from
v15 through v25. Host additions are cumulative. Versions below v15 are rejected
as unknown pack features. The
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
records independently of the active generation feature. Its diagnostic
fingerprint captures the original selection, while further generation uses
the provider selected at login. Pack releases and save body versions have
their own compatibility rules.

### Employer and fallback-owner draws

`mission-generation-v23` retains the v22 bindings and adds the read-only
`company_index(position: integer) -> integer` host to ordinary and starter
attempts. It maps a one-based company-name preorder position to the canonical
company index used by company queries and factories. The name tree is rebuilt
from saved insertion order. The default draws from the full index and repeats
after hitting a zero-type company, Player, Government, Uplink, Sample Company,
ARC, Arunmor or Darwin Research Associates. Employers and fallback owners use
the same draw.

Version 25 adds `company_index_count() -> integer` for the extent of the
registered company tree and uses that extent for `company_index` positions.
Player and personal computer owners occupy positions in the same tree.
The default rule rejects those rows after drawing them. Each registered
occurrence of a repeated bank name has its own position, and both positions
resolve to the first company with that name. `company_count` enumerates
all saved owners. Earlier feature versions retain their original bindings.
[Native selection path](../evidence/ordinary-missions.md#ms3-initial-supported-offers).

Type-20 fines are not admitted by these exports. The
[native fine contract](../evidence/fines.md) records generation, confirmation and
daily overdue behavior. [Typed fine storage](sessions.md#saved-fine-objectives)
now preserves the captured objective and offence. The selected factory below
prepares private missions and [caught response](security.md#caught-warning-and-code-change-candidates)
composes private Player assignment. [Queued confirmation](mail.md#fine-confirmation-mail)
composes payment queries with replies/removal. Unpaid-fine legal requests are
described below; daily due processing and live callers remain unimplemented.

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
claims use their existing contracts below. [Generated paid UI continuation](../evidence/account-change-missions.md#generated-paid-ui-continuation)
checks default/custom rules across accepted, partially transferred and paid
restarts, catalog changes, two further offers and tracing modes.

### ALL theft generation candidates

`org.hackerelite.base:missions.all-theft-generation` requires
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

### ALL deletion generation candidates

`org.hackerelite.base:missions.all-deletion-generation` requires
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
generation is composed through the live path below.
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
the theft path below. It compares raw employer/target company names after target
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
[existing ALL news predicate](#all-deletion-investigation-admission) and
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
through the separate child described above.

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

### Selected fine generation

org.hackerelite.base:missions.fine requires fine-mission-v2 and behaviors-v1,
API 1/Lua 5.5 and null state_schema. It exports exactly
generate(amount: integer, due: integer, raw_payer: string) -> nil.
[generateFine](../../src/game/fine_generation.h) takes a validated session and a
request containing the canonical payer actor, raw employer company, signed-int32
amount, nonzero uint32 due date and captured SessionText offence. It returns one
SessionMission using the current nextMissionId plus the resulting RNG state.

This is a factory candidate, not an assigned mission or offer. Its parent must
check the destination assignment owner's capacity, append the result, advance
nextMissionId and publish RNG in the same checked world transaction. A full Player
list does not constrain creation of a mission that a different parent may assign.
The input world stays immutable on success, error or cancellation. Each invocation
uses a fresh selected activation; provider failures have no default retry.

Hosts use one-based computer/account indices. Computer indices retain the saved
provider append sequence; account indices retain FinancialBank's decimal-key
preorder. Raw names are independent of display captions and addresses.

fine-mission-v2 replaces computer_open with computer_targetable. The latter reads
validated SessionHost targetability, independently of listed/display state.
Retired v1 requirements reject at load; calling the removed host rejects the
candidate. External openness is not part of default destination eligibility.

| Host | Result and scope |
| --- | --- |
| computer_count() | Captured computer count. |
| computer_compare(a, b) | Raw-name byte comparison for reconstructing the insertion tree. |
| computer_type(i), computer_owner(i) | Type bits and raw company. |
| computer_running(i), computer_targetable(i) | Captured running flag and canonical host targetability. |
| account_count(i) | Canonical bank account count; unknown banks reject. |
| company_name(), player_name() | Captured employer name and current registered handle. |
| random(low, high) | Shared candidate RNG with inclusive int32 bounds; singleton ranges draw. |
| fine(bank, account, amount, due, payer, contact, payment, payment_status, difficulty, employer_key, description_key, details_key) | Emit exactly one typed result. |

fine validates captured bank/account indices, signed amount/payment, nonzero uint32
due date, payer UTF-8 up to 63 bytes, contact UTF-8 up to 127 bytes, status -1..2,
difficulty 0..65535 and catalog authority. Strings reject NUL. It supplies employer
argument company, description argument amount, and full-detail arguments offence,
bank, address, account, amount, due and contact. Offence renders the captured recipe
for the full instructions; the independent objective retains that original recipe.
due uses the existing C++ long-date formatter. Other objective families and grants
cannot be emitted through these hosts. Missing, duplicate or invalid results fail.

The default sorts captured indices by the existing raw-byte comparator to obtain
name ranks, then reconstructs the insertion tree in the original captured order.
It walks native preorder and filters type bit 8, running, targetable and
non-Government computers. Rank comparisons keep a skewed 512-host world within
the existing two-million-instruction and 65,536-host-call limits, preserving the
tree, saved order and RNG. It draws a bank and account,
maps raw PLAYER to the current handle, then consumes the otherwise-discarded
R(96)/R(60) creation-date draws. It emits payment 0/status -1, difficulty 0 and no
links/codes. Empty eligible pools and selected empty banks fail without births,
account fabrication or RNG publication. The assigned record gains no creation date.
Amount/deadline/offence decisions remain with the caller. Custom providers may
choose different captured destinations, payer, financial values, text and RNG
ordering within host bounds; these are authored differences from the default.

English keys are org.hackerelite.base:missions.fine.description and
org.hackerelite.base:missions.fine.details. Existing
org.hackerelite.base:world.company.name owns employer display. No successful tracing record is emitted
for this private work. [Native mapping](../evidence/fines.md#selected-fine-generation),
[default/custom and saved-value checks](../../tests/fine_generation.py).

### Selected Player fine assignment

org.hackerelite.base:missions.fine-assignment requires fine-assignment-v1 and
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its sole export is
assign(payment, status: integer) -> nil. The independently selected missions.fine
factory retains its fine-mission-v2 contract.

[prepareFineAssignment](../../src/game/fine_assignment.h) accepts the factory's
request, scoped to Player assignments. It requires known mission identity storage
and room in the assignment list. It stages the selected generated mission,
nextMissionId and RNG together, then activates the selected assignment provider
with the generated payment/status. It never creates an offer, infers a creation
date, seeds a due event or publishes a tracing record.

Assignment exposes only host.pay(amount: integer, description_key: string) -> nil,
at most once during assign. It validates a signed-int32 amount and retains the
assignment provider's catalog authority, then composes the selected
[Player balance change](financial-world.md#selected-player-balance-changes).
The current-account change wraps and appends its paired type-1 log even for zero.
Any selected overdraft fine, its assignment advance, IDs and RNG finish before
pay returns. This never spreads the debit over linked accounts.

Generation hosts are absent; module-load calls reject. Every nested fine appends
an assignment before its advance. The existing 256-assignment/log capacities and
mission-ID range bound chains without a second fine policy or a new depth limit.
A failed factory, assignment, payment, budget or cancellation discards the whole
private candidate, including earlier caught warning/code effects. Child failures
retain their typed reason and reject the parent. Replacements never trigger a
default fallback.

The default applies native GiveMission advance policy: status 1 pays half with
truncation toward zero, status 2 pays the whole value, and other statuses pay
nothing. The default factory's payment 0/status -1 therefore changes no balance
or account log. Custom assignment providers can choose another valid advance
without C++ reapplying the status predicate. This is authored extension policy.
The factory cannot emit links/codes, so assignment grants none. Current-account
selection, additional-account consumers and generic NPC assignment remain separate work.

[The caught response](security.md#caught-warning-and-code-change-candidates)
uses this operation between its warning/code phase and final bit-4 code change.
[Assignment checks](../../tests/fine_assignment.py) cover selected factory and
advance policy, caught order and logging equality. The independent
[balance-composition check](../../tests/fine_advance_balance.py) covers wrapped
advances, selected children, nested chains, ID/list/log bounds, typed child limits,
late rollback and saved continuation. The binding change updates the execution
contract without adding saved fields.
[Saved type-6 attempts](npc.md#saved-trace-attempt-execution) now publish supported
Player caught fines. [Active tracing](security.md#active-caught-publication) now
uses the same response phase.
[Earned primary-account payment](../evidence/fines.md#earned-primary-account-payment)
now has default/custom saved UI checks. [Earned expiry](../evidence/fines.md#earned-unpaid-fine-expiry)
also covers saved warning/terminal requests and Disavowed/report UI under default
and custom cadence. [Earned abandonment](../evidence/fines.md#earned-fine-abandonment)
also checks confirmation, failure mail and saved legal/UI follow-up.
[Additional-account payment](../evidence/fines.md#earned-additional-account-payment)
checks a retained second-bank payer, actual debit/credit and saved original receipt
through confirmation and two daily boundaries.
[Additional-account failure](../evidence/fines.md#earned-additional-account-failure)
covers saved expiry/abandonment and the combined balance in terminal reports.
[Payment rule selection after reload](../evidence/fines.md#fine-payment-rule-selection-after-reload)
now checks both outcome changes with unchanged opening facts and receipt data.
[Expiry and failure rule selection after reload](../evidence/fines.md#fine-expiry-and-failure-rule-selection-after-reload)
checks changed active eligibility, cadence and legal timing while preserving the
captured fine, known daily phase and accepted requests. These synthetic checks
do not prove native parity.

### Selected fine payment query

`org.hackerelite.base:missions.fine-payment` requires `fine-payment-v1` and
`behaviors-v1`, API 1/Lua 5.5 and null `state_schema`. Its sole export is
`evaluate(payer: string, amount: integer) -> string`, returning exactly `paid`,
`unpaid` or `unsupported`. Each call uses a fresh selected activation, without
default retry after replacement failure.

[`evaluateFinePayment`](../../src/game/fine_payment.h) validates the captured
FineObjective and supplies deferred observations through FinePaymentSource.
C++ captures one owned destination AccessLogBank, the registered Player handle,
linked-account count and each requested raw linked-account owner at most once.
The destination callback receives the objective's exact bank/account reference.
Null ledger, handle or count means unavailable history. A linked owner separately
reports Known, Missing or Unavailable: a deleted account is skipped; unknown raw
owner history prevents a default result when that lookup is needed. Known empty
owner names remain distinct. The source must describe one consistent parent world.

| Host | Result and scope |
| --- | --- |
| destination_known() | Whether the captured destination ledger is available. |
| log_count(), log_exists(slot), log_type(slot) | Physical original slots, including holes. |
| log_data_mask(slot), log_data(slot, field) | Nullable data mask and populated field bytes. Bits/fields 0, 1, 2 correspond to native data1, data2, data3. |
| player_handle_known(), player_handle() | Availability and registered handle. |
| links_known(), linked_count() | Availability and count of the ordered Player links. |
| owner_state(slot), owner(slot) | `known`, `missing` or `unavailable`, and the raw owner for Known only. |

Slots and fields are zero-based. C++ bounds links to 256, validates owner/handle
UTF-8 without NUL up to 127 bytes and rejects invalid indices or field access.
Only original log records are exposed. A source exception aborts the invocation
before later callbacks or a result. The sandbox excludes `pcall` and `xpcall`.
Typed limits/cancellation retain their reason. Private error text is not returned
to callers.

The default scans original type-7 slots in order. Both data2 and data3 must exist
before comparing data2 to the exact signed decimal amount and data3 to the captured
payer. A direct match returns before later malformed rows or deferred Player facts.
After an unsuccessful complete scan, only a payer equal to the current Player
handle may use linked owners, in order, skipping missing accounts. Needed unknown
facts or malformed receipts return `unsupported`. No dates, sums, receipt consumption,
data1, source or log-header owner participate. Amount-matching names are cached
after that initial scan instead of rescanning immutable logs for each linked owner;
this preserves outcomes and observation order at the maximum log/link bounds.

Custom providers may select another outcome from these observations. The query
has no mutation, clock, RNG, balance or UI hosts. It neither matches confirmation
mail, sends a reply nor removes an assignment. The
[queued mail owner](mail.md#fine-confirmation-mail) now composes those effects with
deferred canonical observations. Current-account raw receipt history, assignment
admission remain unfinished. Selected daily due processing is implemented below;
existing opening/admission gates remain.
[Native mapping](../evidence/fines.md#selected-payment-predicate),
[default oracle and replacement checks](../../tests/fine_payment.py).

### Unpaid-fine legal requests

`org.hackerelite.base:missions.fine-failure` requires `fine-failure-v1` and
`behaviors-v1`, API 1/Lua 5.5 and null `state_schema`. Its sole export is
`schedule(now: integer, amount: integer, player: boolean) -> nil`.
[`prepareUnpaidFine`](../../src/game/fine_failure.h) captures the current session
date, signed-int32 fine amount and canonical actor. It returns a private world
candidate with legal requests only. The actor and event queue must be known.
The caller owns identifying the fine, strict due checks, assignment removal and
any explicit failure rating/mail effects. No destination, payer, offence or receipt
lookup participates in this request policy.

| Host | Result and scope |
| --- | --- |
| seizure(run_date, amount, reason_key) | Capture a gateway seizure for the scoped actor and current Player gateway ID; return an invocation-local integer handle. Unknown gateway history rejects only when requested. The reason receives integer amount. |
| arrest(run_date, amount, years, reason_key) | Capture an arrest for the scoped actor with a null address; return a handle. The reason receives integer amount and years. |
| warning(handle, run_date) | Insert one independent warning copy with the terminal's original date retained in wrappedDate. |
| schedule(handle) | Insert the captured terminal at most once. |

Dates are nonzero uint32; amounts and years are signed int32. Handles are zero-based
and local to one activation, with at most 256 captures. Unscheduled captures do
not allocate queue sequences. C++ validates catalog authority and uses
[`LegalEventRequests`](../../src/game/world_schedule.h) for owned warning copies,
queue limits, stable equal-date insertion and sequence allocation. Caught legal
requests use the same mechanism with their existing public contract. Duplicate
warnings/schedules and invalid handles reject. The queued records retain their
existing body-47 storage; no new recurring phase or saved VM state is added.

The default requests a warning at processing time +178 minutes, then a terminal
at +180 minutes. Player uses seizure and `missions.fine-failure.player.reason`.
Other actors use arrest and `missions.fine-failure.person.reason`, with jail years
equal to amount / 1000 truncated toward zero. These catalog IDs have prefix
`org.hackerelite.base:`. The fine's old deadline does not supply these request dates.
NPC arrest retains a null computer address. This path queries no receipts and
sends no generic failure mail or rating change.

Replacements may omit requests, change dates, reason keys, amounts/years or call
order within the host bounds. They may insert a terminal before its warning or
create only one of the pair. Each invocation is fresh. Provider/resource failures,
queue exhaustion and cancellation discard the complete candidate without retrying
the default rule; typed script failure reasons survive. Pending requests preserve
their captured values under rule replacement and execute through the existing legal
dispatcher. Default/custom checks and changed-provider saved NPC arrest execution
are in [fine-failure-contract](../../tests/fine_failure.py).

The [selected expiry candidate](#selected-fine-expiry) now composes due-list
traversal and removal through the shared daily dispatcher.
[Explicit abandonment](mission-contact.md#explicit-fine-abandonment) composes
the same child with distinct rating/mail effects. Live fine admission remains unfinished.
[Native mapping](../evidence/fines.md#selected-unpaid-fine-requests).

### Selected fine expiry

`org.hackerelite.base:missions.fine-expiry` requires `fine-expiry-v2` and
`behaviors-v1`, API 1/Lua 5.5 and null `state_schema`. It exports
`check(now: integer) -> nil`,
`next_deadline(previous: integer, initial: boolean) -> integer` and
`initialize(now: integer, new_world: boolean) -> integer`. Version 1 providers
are rejected because they lack explicit missing-phase policy.
[`prepareFineExpiry`](../../src/game/fine_expiry.h) returns a private complete-world
candidate. The event queue must be known. It activates `check` with the current
processing date and these invocation-only hosts:

| Host | Result and scope |
| --- | --- |
| mission_count() | Current Player assignment count. |
| mission_type(index) | Signed mission type at the current zero-based physical index. |
| due(index) | Captured nonzero uint32 due date of a typed fine. Other families reject. |
| fail(index) | Compose a fresh selected missions.fine-failure invocation for Player and this fine's signed amount, then remove the assignment at this index. Other families reject. |

Removal compacts the private list immediately, so subsequent host calls observe
shifted indices. The default visits assignments in order and fails only type 20
with `now > due`. Equality stays assigned, and removal rechecks the same index.
Legal requests use processing time through the independently selected child;
neither receipt matching nor generic failure effects run. Captured offences,
destination availability and payer names do not determine expiry. There is no
reward, advance refund, rating penalty, failure mail or RNG draw in this path.

Replacements may choose which typed fines fail, including future ones, or omit
failures. They cannot remove another family or bypass the selected legal-request
provider. That provider retains its independent replacement contract. C++ owns
list mutation, bounds, queue sequence allocation and complete-world validation.
A late parent/child error, exhausted queue/sequence, unknown required gateway,
cancellation or VM limit discards all earlier removals and requests. Nested
script failure categories survive; default policy is never retried.

`fineExpiryDeadline` is a separate host-free query. The default returns `previous`
for an initial request and `previous + 1440 * 60` for recurrence. Inputs/results
must be positive uint32 dates; overflow rejects without clamping. Recurrence
uses the prior event date, independently of late processing time. Replacement
policy may choose another bounded deadline. This query neither seeds nor persists
a recurring event. Known saved phases use it through the dispatcher below.
The initialization policy below now seeds unknown phases.
[Explicit abandonment](mission-contact.md#explicit-fine-abandonment) uses distinct
rating/mail effects. Live fine admission remains unfinished.

Existing body-47 mission and legal-event codecs persist the candidate without a
new schema or saved VM. [Checks](../../tests/fine_expiry.py) compare default order,
strict deadlines, unchanged non-fine owners, independent child replacement,
rollback, resource failures, logging equality and saved continuation.
[Native mapping](../evidence/fines.md#selected-fine-expiry).

### Known daily phase dispatch

SessionSecurity executes a saved enabled MissionDueCheck through the selected
fine-expiry rule after recipient/mail preparation. It preserves strict event-date
comparison, the detached due-prefix order and at most two scheduler passes. Each
callback composes all selected fine removals and legal requests, then asks
next_deadline with the prior event date. The dispatcher requires a strictly later
successor and inserts it after the legal requests, preserving equal-date sequence
allocation. When several checks are due together, each uses the assignments
left by the preceding callbacks and schedules its own successor. Default
recurrence remains 1440 minutes, even when processing is late.
[Native paired dispatch](../evidence/fines.md#tied-daily-checks).

The dispatcher owns the private world and its detached queue while callbacks run.
Fine expiry stages removals in that world, and its unpaid-fine child supplies
captured requests to the same queue. Complete SessionState validation runs after
all due callbacks and successors have been composed and the queue is reattached.
The standalone `prepareFineExpiry` entry point returns a fully attached candidate.
A child, later callback, deadline, capacity or sequence failure discards the
private world and queue. Stale publication rejects the whole prepared result.

Desktop uses its existing mission-count notification preflight before publication.
Due removal adds no completed-mission count, so it does not stage the completion
success cue. Rendered and audible acceptance remains separate from these checks.

Opening retains known phase dates and enabled/disabled history without running
expiry. The initialization policy below prepares only unknown history. Assigned
Player fines may reopen; fine offers and NPC queues retain their opening gates. This
executes the saved mechanism without adding a Lua host, feature or schema.
[Checks](../../tests/fine_due_dispatch.py) cover default/custom due policy and
cadence, processing-time legal dates, adjacent removals, confirmation before due
checks, strict equality, two-pass catch-up, equal-date insertion, late child and
deadline failures, queue bounds, stale publication and saved continuation. These
checks use authored runtime facts and do not establish earned fine admission or
recurring UI/gameplay acceptance.

### Daily phase initialization and diagnostics

`initialize(now, new_world)` is a host-free query. Zero explicitly disables an
unknown phase; a positive uint32 result requests its initial `mission-due-check`
event. The default starts at now in new worlds, following native type 4 after
security reset and before offer expiry. Restored unknown history starts at now
+1,440 minutes. This is standalone migration policy because native warm-up is
absent; it does not reconstruct old checks or inspect receipts. Replacement
policy may choose another bounded initial date or disable the phase. Known
false/true `missionDueEnabled` history skips initialization, including under an
erroring replacement. Decode and read-only inspection never run this query.
Opening preserves existing event dates/order and allocates an identity only for
a requested new event. Initialization errors or queue/identity exhaustion discard
the whole opening candidate without a default fallback.

The existing [body-48 representation](sessions.md#saved-mission-due-check-phase)
and [queue-aware dispatcher](#known-daily-phase-dispatch) remain the owners of
saved state and execution. No second phase field or clock is added. Assigned
Player fines may reopen; board/Contact and NPC fine admission remain gated.

Committed tracing v1 reports actual expiry removal/request counts and both
selected providers; v2 reports removed IDs. Empty scans, preparation, dropped or
stale candidates and failures emit no successful expiry record. Records omit
offence, payer, destination, receipt and message text. They do not claim a legal
outcome or log-led hop. Provider identifiers are captured during preparation so
publication performs no content lookup. [Checks](../../tests/fine_schedule.py)
cover native new-world order, explicit restored policy, disabled/preserved phases,
minimum/maximum initial dates, restored-date overflow, instruction/heap/cancellation
failures and malformed providers, plus late rollback, logging equality, bounded
catch-up and fresh-process captured legal continuation under erroring
initializer/request replacements.

### Money-transfer investigation candidates

`MissionGeneration::playerMoneyTransferred` and `npcMoneyTransferred` prepare an
owned candidate through the selected `money_transferred` export. The request
captures exact source/destination bank/account references and a signed int32
amount. The Player wrapper supplies the actual Player token; the NPC wrapper
requires a nonzero canonical PersonId. A person with the same name as the
registered player remains an NPC. This call neither settles a transfer nor
requires matching transfer evidence. A later checked completion transaction owns
publication of the candidate with payment, scores, queue and mail.

The invocation receives common portable math/debug hosts, RNG, read-only
company/computer/person facts, existing offer observations/placement and
new-offer text/terms/priority/code setters. It omits file-bank mutation,
ordinary file/record/financial offer creation, `financial_*`, resource,
temporary-account and computer-incident hosts. Six captured-fact hosts are added:

```text
transfer_source() -> integer
transfer_account(), transfer_amount() -> integer
transfer_receiver(), transfer_password(), transfer_code() -> string
```

`transfer_source` returns the one-based source-computer index. Account and amount
return the captured signed values. Receiver is the destination owner's captured
name. Password comes from the credential record with that exact Account Number,
independently of its current Name. Noncredential rows do not supply passwords.
Code remains the numeric UserID protocol grant, including after a record Name
rewrite. Account lookup is lazy, so an NPC chance refusal
can finish before resolving missing accounts. A fact query requiring an absent
account fails explicitly. No credential is generated or account created.

`trace_offer` is scoped to this source and hacker and installs the captured
receiver. A `created` result requires one new type-6 offer and its exact existing
source-account code. Other accepted results are `chance` and `declined`, which
create no offer. C++ checks that prior offers, their relative order and every
world fact outside the new offer and RNG remain unchanged. Cancellation, bounds,
late script/catalog failure, missing credentials or an incorrect grant discard
the private candidate and retire the owner. Errors never select the default
provider. There is no new save schema beyond the existing body-31 receiver.

Default Lua always proceeds for actual Player completion. NPC completion draws
scaled R(100) first and proceeds only below 30. It uses difficulty truncation of
Normal(8,2), minimum 8, payment Normal(d*1800, binary32(d*1800*0.3)), direct
extended-result truncation followed by signed truncation to a multiple of 100, acceptance
min(d+R(3),10), minimum rating min(d,10) and maximum payment trunc(payment*1.1).
The acceptance increment and both backdate offsets use scaled draws. The live
offer uses the current date and the initial offer uses the backdated one. The
brief always gives the incident date. The source bank's company supplies the
employer. The grant contains the source link and code. Player
culprits set NPC priority. Existing matching investigations do not suppress this
factory, and no computer trace-action gate or breach counter applies.

Custom providers may decline, change terms/payment/priority, consume different
RNG or choose authorized text and placement. They retain the captured identities
and exact source credential grant. Default vectors and replacement failures are
checked separately by [money-transfer-investigation-contract](../../tests/money_transfer_investigation.py).
The [native mapping](../evidence/account-change-missions.md#selected-money-transfer-factory)
records numeric/order evidence. [Scheduled NPC type-7 attempts](npc.md#npc-file-attempts-and-bounce-evidence)
now compose this factory after selected settlement, including a refused settlement
under the default policy. [Typed Player claims](mail.md#account-change-completion-mail)
now compose the query, reward and this factory in one checked transaction.
Typed offers use ordinary automatic/Contact admission and default generation.
[Generated paid UI continuation](../evidence/account-change-missions.md#generated-paid-ui-continuation)
checks the existing transfer, retry, reward and investigation path across restarts.

### Breach investigation admission

The existing security-reset sweep invokes computer_hacked on its private world.
Computer is the existing one-based canonical computer index. The default increments
the target's two int32 recent-hack counters with wrapping addition, prepares hacked
news, then applies the numeric trace-action gate, actor lookup, conditional NPC chance and pending
type-6 duplicate scan. It does not compare a duplicate's date or assigned jobs.
Native eligibility, draw order, casts and factory text are recorded in
[the evidence](../evidence/access-log-tracing.md#investigation-admission).

Default constructor logs have suspicion zero. Earlier saves can contain
space-owned records with reversed type and suspicion. If the sweep reaches
suspicion 2 on a record with a single-space owner and no matching actor, the
default declines before changing counters, news or RNG. The sweep marks both
copies processed through the ordinary 2-to-3 transition. The saved type and
owner stay as recorded. Missing named actors still reject the candidate.

The result is exactly created, trace-action, chance, duplicate or declined.
Created requires exactly one new type-6 offer for this target and captured hacker.
For a type-2 computer, the default draws a password from the allocated wordlist
slots, retrying vacant slots before drawing the four temporary-name letters.
`trace_offer` also captures a known empty receiver for computer and file-completion
investigations. Money-transfer investigations retain the actual destination-owner
name described above. This immutable objective capture belongs to the C++ mechanism;
Lua chooses whether to create the investigation. It applies to every supported
selected provider without changing host arguments or exports. Existing offers and
assignments keep their saved facts, including an omitted unknown receiver.
Other outcomes cannot allocate an offer. A replacement may decline without incident
effects, change eligibility/costs/priority or use authorized catalog text. There is
no default fallback after an error. Preparation emits no committed tracing record.

This invocation retains ordinary company/computer, text/offer placement and portable
numeric/RNG hosts, omits financial_* hosts, and adds:

```text
offer_type(position: integer) -> integer
offer_hacker(position: integer), offer_first_link(position: integer) -> string
hack_actor_known() -> boolean
hack_incident(computer, delta: integer) -> nil
hack_recent() -> integer
hack_date() -> string
hack_news(computer: integer, headline_id, details_id: string) -> nil
hack_news_argument(field, argument, value: string) -> nil
resource(data_path: string) -> string
trace_account(computer: integer, username, password: string, security: integer) -> string
trace_offer(computer: integer, hacker: string, difficulty, payment, minimum_rating,
            accept_rating, date: integer, contact, employer_id, description_id,
            public_details_id, assigned_details_id: string) -> integer
offer_priority(offer: integer, priority: boolean) -> nil
offer_code(offer: integer, address, value: string) -> nil
offer_date_reference(offer: integer, field, argument, string_id: string, date: integer) -> nil
```

Pending positions are one-based. Incident/account/trace-offer hosts are restricted
to this computer; incident and account declarations occur at most once. Incident
delta is int32. Account creation uses existing unique-name, UTF-8, 256-account and
4096-record bounds. It returns the UserID protocol code and does not reroll a
collision or grant that code to the player. Resource reads are invocation-cached,
limited to eight normalized data/ paths of at most 65536 bytes each, and use the
runtime reader with cancellation checks. Empty/NUL password pools fail explicitly.

The breach callback carries the visible triggering AccessLog, including its owner
and occurrence date. hack_recent observes this target's current recent counter;
hack_date formats the occurrence date through calendar.long in the selected English
catalog. It does not substitute the later sweep date. hack_news declares at most
one type-1 entry with the current world date and target address. Runtime v475
stores a single space as the second data field for new entries. Saved entries
keep their original value. Known history and room within its 4096 entries are
required. Arguments target headline or details and must have distinct names and
bounded text. Final world validation checks authorized IDs, formatting and text lengths.
The news entry is prepended without sorting or changing existing entries.

Lua selects exact native social/academic/criminal names before the TYPE-8 bank
fallback. Counts 0/1, 2 and 3 select fixed variants. Other signed values consume three
scaled RandomNumber(3) draws before the eligibility and admission checks. Catalog
IDs missions.hacked.* retain native paragraph spacing and wording. The default
emits no news for other computers. Replacement rules can omit news, choose other
authorized text or change the draws. Unknown/full history and malformed output
fail the complete transaction without initialization or default fallback.

Trace offers use the ordinary board's 256-offer and uint32-ID limits, existing
rating/payment/date/text validation, a captured canonical hacker name of at most
63 UTF-8 bytes, and the target as their first link. New-offer setters cannot edit
existing offers. Codes require known hosts, distinct pairs and the existing
bounded UserID protocol. Date references supply integer hour/minute/day/month/year
arguments through GameDate; Lua chooses their authorized catalog ID. Default text
uses missions.trace.*, calendar.short and the existing rank/company catalog IDs.
Credentials and captured names never appear in tracing diagnostics.
The bundled type-6 factory scales 31-bit portable draws for the acceptance
increment, temporary password slots and four login letters. Vacant password
slots consume a draw before retrying. [Native factory draws](../evidence/access-log-tracing.md#scaled-trace-factory-draws).

SessionSecurity applies staged reset prefixes before nested admission, shares the
resulting RNG with the remaining sweep and returns all changed log banks once.
Checked world publication adopts accounts, counters, news, board, logs and RNG
together. Dropped/stale/failed candidates publish none of them. Separate
completion callers retain their own admission contracts. Checked NPC uptake and
saved type-6 attempts now consume the resulting offers, including caught legal
requests; other attempt types and news UI remain unfinished. [News vectors](../../tests/computer_hacked_news.py) check native
variants, occurrence dates, draw order and save round trips; the
[live breach check](../../tests/trace_breach.py) checks default/replacement
publication, stale/error rollback and fresh-process continuation.

### LAN catch investigation

On a caught LAN pursuit the world first selects an eligible investigator using
the shared [NPC selection rule](npc.md#checked-npc-uptake). It can create an
agent when the eligible cohort is empty. The selected
`org.hackerelite.base:missions.lan-investigation` behavior requires
`lan-pursuit-v1` and exports
`lan_caught(date: integer, target: integer, hacker: string) -> string`.
The target is the one-based canonical computer index and the hacker is PLAYER.
The default calls the same type-6 factory as other computer investigations,
with no ordinary breach gate, duplicate check or news event. The provider must
publish a matching mission and return `created`.

The catch removes the generated offer from the board and prepends its mission
to the chosen agent's queue. This direct transfer skips ordinary NPC uptake,
advance payment and link/code grants. After the factory draws,
`world.lan-pursuit.investigation_date` supplies the game date for the named
`npc-attempt` event. The queue, named event, RNG, connection and presentation
publish together. Save records use the existing NPC queue and event fields.
Reopening resumes the event and its trace through the ordinary NPC attempt
owner.

### ALL deletion investigation admission

file_completed runs in a fresh selected missions.generate activation after the
selected mail predicate completes a type-2 ALL job. Its captured mission is an
read-only input to the C++ mechanism. completed_target() lazily resolves the
first attached location to its owning computer's one-based index. This can
differ from the completion target used by the news predicate. The default
always proceeds for PLAYER. NPC completion consumes scaled R(100) and proceeds
for 0..29.
The adapter resolves an explicit population PersonId for NPC callers.

The default calls the existing trace factory without ComputerHacked's numeric
trace-action gate, pending-board deduplication, counter changes or hacked news.
It preserves difficulty/payment/rating RNG, temporary TYPE-2 account creation,
code, priority and ordinary board ordering. Accepted outcomes are created, chance
and declined. Created requires one matching type-6 offer; other outcomes cannot
allocate one. Default/candidate checks compare the native factory with the breach
factory while accounting for their different admission rules.

This context keeps portable numeric/RNG, company/computer reads and scoped trace
offer/account/resource/text operations. hack_* and financial_* hosts are absent.
Resources and temporary accounts retain the breach context's bounds; prior offers
cannot be edited through new-offer setters. Replacements may decline or alter
policy within these operations; provider failure never invokes the default.
The v14 completion context also accepts a type-1 ALL mission with its captured
objective, through the separate theft path below. Live mail composes both ALL
completion paths through checked publication. Automatic/Contact admission now
accepts known typed ALL theft objectives; unknown older objectives stay unsupported.

SessionMail captures the completed mission before removal and consumes the queued
submission in its private world before requesting the factory. No presentation or
save occurs between these steps. SessionSecurity rechecks the complete source
world and stages canonical record/authority publication alongside rewards, mail,
board and RNG. Stale or failed work publishes none of them. Pending jobs use the
existing body-46 storage. [Live checks](../../tests/all_deletion_completion.py)
cover both providers, retained duplicate jobs, a distinct first link, stale news,
late failure, logging equality and fresh-process continuation.
[NPC ALL-file attempts](npc.md#npc-file-attempts-and-bounce-evidence) now invoke
the same consequences after connection/evidence work and source formatting.
Default ALL-deletion parent generation now composes its selected factory.
[Running-computer destruction news](security.md#all-deletion-news-candidates)
is now produced by selected security sweeps.

### ALL theft news and investigation candidates

`MissionGeneration::fileCompleted` now accepts a type-1 ALL mission with a known
AllFileTheftObjective as well as type-2 ALL deletion. It borrows the captured
mission synchronously, copies the supplied world and activates a fresh selected
`missions.generate:file_completed(date, captured_hacker)` command. This is a
private consequence API. The caller must already establish completion, preserve
the partial-payment notice/common rewards order and later publish the complete
mail/news/investigation candidate together.

mission-generation-v15/v16 retain the six export signatures and these
invocation-only completion hosts:

| Host | Contract |
| --- | --- |
| `completed_kind() -> integer` | Captured mission kind, 1 or 2. |
| `theft_source() -> integer` | One-based index of the computer owning the captured source location. Requires ALL theft and a resolvable source. |
| `theft_recent() -> integer` | Source host's raw signed recent-hack counter; no increment or period summation. |
| `theft_total() -> integer` / `theft_category() -> string` | Captured signed total size and raw category. Destination/count are not observed by this consequence. |
| `theft_news(headline_id, details_id: string) -> nil` | At most one catalog-backed type-4 item, stamped with the processing date, the source computer's primary address and a single-space second metadata field. Requires known news history below 4096 entries. |
| `theft_news_argument(field, argument, value: string) -> nil` | Add one unique string argument to declared headline/details; same 64-argument and 32768-byte value bounds as breach news. |

Theft hosts reject deletion calls, module-time use, absent facts and undeclared
or duplicate fields/news. The completion context still excludes hack_* and
financial_* operations. Prior offers/news and caller inputs remain immutable;
trace account/resource/offer setters keep their existing bounded scope.

The default prepares theft news before the NPC chance draw or first-link lookup.
It reads the source company and existing recent counter without changing either.
Counts 0/1, 2, 3 and all other signed values select first, second, third and repeated
wording. Captured size rounds by signed `/10*10` toward zero. No news step consumes
RNG. Two `missions.theft.news.*` English messages retain the native headline and
three-paragraph body. Category selectors preserve SCIENTIFIC/CORPORATE/CUSTOMER/
SOFTWARE wording. RESEARCH and other categories have an empty headline and empty
second/third paragraphs, including both separators. Numeric text uses a raw string
argument to preserve native digits without locale grouping.

After news declaration, Player always enters the existing trace factory; NPC
completion consumes scaled R(100) and proceeds for 0..29. A chance refusal
still returns the news candidate. The investigation resolves the first attached link only if
it proceeds; this can differ from the source used by news. No breach-action,
deduplication or counter mutation is added. The prepared news is prepended with
old order intact only after the command succeeds. It publishes with any offer,
temporary account/code and RNG through the later parent transaction.

Replacements can omit news, choose compatible catalog text, decline or alter the
chance/factory policy within these operations. C++ does not force default news
or source reads after a custom decline. Bad metadata/results/catalogs, capacity,
resource/provider failure or cancellation returns no candidate, retires the
owner and never falls back. No independent news publication or committed-hop
log is emitted here. Body 49 already preserves the captured objective and news;
there is no save-format change.

[Native mapping](../evidence/all-file-theft.md#news-and-investigation-consequence),
[default/custom, failure and saved-candidate checks](../../tests/all_theft_consequence.py).
The [theft mail journey](mail.md#all-theft-completion-mail) now composes this
private result through live checked publication. The deletion journey separately
verifies its caller remains intact.

### Remove-computer completion query

[evaluateRemoveComputerMission](../../src/game/remove_computer_mission.h)
activates `org.hackerelite.base:missions.remove-computer` through the public
ContentSet API for each synchronous query. The provider requires
remove-computer-mission-v1 and behaviors-v1, a null state_schema and exactly
`evaluate(address: string) -> string`. The default is
[remove_computer_mission.lua](../../packs/org.hackerelite.base/scripts/remove_computer_mission.lua).
This read-only rule decides completion from news; it does not shut down a
computer, change payment or send mail.

The caller supplies the captured completion address, a nonempty UTF-8 value of
at most 23 bytes without NUL. The live mail owner resolves it to a canonical
computer before invoking this rule. The borrowed ordered MissionNews span has
at most 4,096 rows, each with a signed-32 type and a UTF-8/NUL-free target of at
most 127 bytes. These are metadata projections from the saved news list;
headlines, details and dates are not script observations. Unknown news stays
unsupported in the parent, distinct from a captured empty span.

Only an active evaluate invocation can call these hosts:

```text
news_count() -> integer
news_type(index: integer) -> integer
news_target(index: integer) -> string
```

Indices are zero-based and checked against the captured span. The default scans
in order and returns completed for the first type-6/exact-address match, partial
for the first type-5/exact-address match, or awaiting-news if neither occurs.
It does not prefer full destruction over an earlier partial match. No case
folding, trimming, prefix matching, running-state test or news-date test applies.
The result set also admits unsupported for a replacement's explicit refusal.
No clock, RNG, catalog, live mutation, storage or UI host is available.

Each activation has a fresh VM. The default limits are 2 MiB heap, 1,000,000
instructions and 16,384 host calls, enough for the bounded complete scan. Invalid
input, provider features/schema/signature, host use, results, execution, budgets
or cancellation reject without fallback and without exposing input or script
error text. The default/native ordering vectors and independent permutations
live in [fixtures](../../tests/fixtures/remove-computer-mission.json) and
[the driver](../../tests/remove_computer_mission.py). Replacements separately
cover changed decisions, fresh VMs and failed/forbidden calls.
[Deferred mail](mail.md#remove-computer-completion-mail) composes this predicate
with partial settlement, counters and common rewards. Native mapping and
remaining gameplay dependencies belong to [ordinary missions](../evidence/ordinary-missions.md#remove-computer-generation-and-completion).

### Ordinary generation context

The default dispatches ordinary file theft and deletion, financial record
lookup, academic/social-security/criminal changes, framing, account change,
computer removal and user removal. The [native dispatcher](../evidence/ordinary-missions.md#where-offers-come-from)
returns no ordinary offer for kinds 0, 6 and 9. Breaches, completed jobs,
transfers and LAN catches have separate type-6 investigation paths.
Generation v7 and earlier reject at load.

[prepareInitialMissionOffers](../../src/game/mission_generation.cpp) activates the
selected provider on a copied, validated world and RNG. `prepareSession` invokes
it only for a newly created, disconnected session with known company facts,
after company, mail and board preparation, before the opening is saved or published. The
existing board initializer declares the bank; this provider owns world-aware
initial offers. Restoring any record never replays initial generation, including
when its saved board is empty or its company facts need preparation. Tools
without a company source may still create an unknown world and empty board.
The saved schedule below supplies subsequent attempts without replaying startup.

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
The [scheduled generation check](../../tests/academic_mission_generation.cpp)
reopens copies of one generated offer. At rank 3 it is visible and Contact can
assign it after Accept declines. At rank 4, Accept assigns it directly. Both
paths preserve its objective and terms across another save and reopen.
An expiry branch preserves the generated offer at exactly 30 days. The next
weekly sweep removes it from the second board row and leaves the first row
intact. A prepared Accept cannot restore the expired offer, and the removal
and next sweep persist across reopening.
The [NPC uptake check](../../tests/npc_mission_uptake.cpp) follows a generated
academic offer from the strict seven-day age gate through assignment and reopen.
Its named attempt consumes the queued mission after its deadline, with no record
edit or payment.
The [MS8c5c paid journey](../evidence/academic-records.md#ms8c5c-paid-academic-journey)
checks default/custom generation through existing Desktop controllers, real
qualification edits, incomplete retry, payment and Finance/Status. A test-only
replacement changes the endpoint, live qualification selection, cadence and
awards using these public providers. Exact saved records/fields and three
controlled due boundaries match after process restart with catalog-only changes;
later academic offers reach the board. This acceptance changes no public API,
shipped content or runtime/save version. It does not establish native executable,
physical-input, audible or retail pixel parity.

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
The [generated Social Security offer check](../../tests/social_mission_generation.cpp)
reopens separate saves for Accept and Contact. The pinned offer accepts at
rank 5. At rank 4 it stays on the board after automatic refusal and can be
accepted through Contact. Both assignments retain the ID, status objective,
payment terms and target link on reopen. The same offer also exercises
[weekly expiry](#offer-ageing-and-expiry) at the 30-day cutoff.
The [generated NPC uptake check](npc.md#checked-npc-uptake) retains the Social
Security offer's ID and typed status objective across assignment and reopen.
The saved attempt consumes the queued mission without altering the record or
paying out.
The [live social acceptance](../evidence/social-security.md#ms8d5b2-live-recurrence-and-rule-reselection)
also checks recurring assignments before/after process restart, changed catalog
captions and both saved origins under a new fifteen-minute generator. Its UTF-8
objective and payment reach the existing C++ brief UI, with three exact future
record comparisons and unchanged profile files. A retained custom pack removes
its generation replacement explicitly; the new provider declares the dependency
needed to authorize its saved private text. Local retail-asset views also pass.
This changes acceptance coverage, not the public API or saved schema.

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
and mail rewards. [The focused generation check](../../tests/criminal_mission_generation.py)
compares independent default numeric/RNG/filter/text vectors and selected custom
terms, scoped failures and candidate rollback. Separate saves of the generated
Robbery offer verify Accept at rank 6 and Contact at rank 5 with a known clean
Player record. Both assignments keep the original offer ID, conviction objective,
payment terms and target link on reopen. Admission leaves both records unchanged.
The offer also survives the 30-day cutoff, expires on the next weekly sweep and
rejects a stale Accept after expiry. A separate [NPC branch](npc.md#checked-npc-uptake) retains the
generated objective across assignment and reopen, then consumes the attempt
without editing the record or paying out. The
[paid criminal journey](../evidence/criminal-records.md#paid-missions-and-saved-continuation)
checks earned rank/purchases, actual two-part tool entry, Proxy/Add/Clear,
retry/rewards and recurring assignments. Default/custom saved history, complete
records and controlled world/RNG/queue continuations survive process restart.
Changed catalogs and a reselected fifteen-minute rule with a different UTF-8
objective/payment reach the existing C++ UI. Known facts skip initialization,
and profile files remain unchanged during inspections. Retail-asset saved views
are checked locally on macOS; this does not establish native execution, physical
input or audio parity.

Financial type-3 Balance/Loan/TraceTransfer offers use the existing
[financial world](financial-world.md#financial-world-storage), [customer views](authentication.md#customer-bank-pages)
and [deferred claim contract](record-missions.md#financial-mission-objectives-and-claims).
The financial generation observations/publication and default policy are defined below.
TraceTransfer stages its silent credit and selected NPC settlement with the offer
and RNG. The current-account alternative still binds the existing player account
without copying money or logs; general Player transfers remain unavailable.
The [saved offer checks](../../tests/financial_mission_generation.py) verify
Accept and Contact for generated Balance, Loan and TraceTransfer offers.
Balance is visible at rank 5 and accepts automatically at rank 6. The
pinned Loan and TraceTransfer offers allow both paths at rank 5. The saved
assignments preserve the original offer and query, including TraceTransfer's
credit and paired ledger entries. Separate copies cover the 30-day cutoff,
a prepared Accept rejected after expiry and the reopened board.
Separate copies follow the same three offers through NPC dispatch. Each stays
on the board at exactly seven days and then moves to the investigator's queue.
The reopened attempt consumes the queued offer after its deadline and leaves
the accounts, including the existing TraceTransfer settlement, intact.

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
This covers initial jobs. The following contract adds recurring attempts.

## Opening starter missions

`org.hackerelite.base:missions.starter` declares `starter-missions-v1`,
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

## Scheduled world events

Body 11 introduced optional `world_schedule`, containing `next_sequence` and ordered
`events` with `kind`, `date` and `sequence`. Bodies 12/13 support `mission-generation`,
`offer-expiry` and `loan-interest`; body 11 accepts only generation/interest.
Body 19 also supports [security-reset](security.md#scheduled-security-resets).
Body 28 adds the [saved NPC dispatch/attempt forms](npc.md#npc-status-queues-and-attempt-storage).
Body 36 adds [captured seizure/warning forms](sessions.md#saved-seizures-and-terminal-results)
with independent owned payloads. Body 81 adds the payload-free
[recent-hack check](security.md#scheduled-recent-hack-updates). Body 82 adds the
payload-free [monthly membership fee](financial-world.md#monthly-membership-fee).
Body 84 adds [monthly company growth](world.md#monthly-company-growth). Selected uptake
initialization and saved type-6 execution use the [NPC contract](npc.md#checked-npc-uptake).
Captured legal outcomes
use the [security contract](security.md#caught-legal-request-candidates). A due
unsupported form discards the private update.
Arbitrary callback/module names are invalid. Dates are
nonzero uint32 seconds; insertion sequences are distinct nonzero uint64 values
below next_sequence. The queue holds up to 256 ordinary events plus one recent-hack check,
one membership fee, one company growth event and one campaign scene. The first
pending entry of each reserved kind uses its reservation. Additional entries use
ordinary slots. [Campaign scenes](sessions.md#campaign-scene-queue) count toward
this limit while retained without a provider. The recent-hack check
requires known canonical computers. The membership fee requires known actor
and financial domains and mail. Growth requires known company stock histories.
A complete queue has at least one interest event. Separate reset events retain
their own dates and insertion sequences.
Generation requires known company and board facts. Expiry requires a
known board. Generation and expiry can each have multiple pending events.

C++ inserts before the first row with a later date and uses insertion IDs
to break ties. The fast clock can shift the head one second in place.
A subsequent insertion leaves existing rows in their original order. A new
event at the old deadline can precede the shifted row, while the older tied
event remains behind it. The scheduler detaches only the strictly due prefix,
so the shifted row can hold back that older event. Validation allows a row
to be at most one second earlier than the latest date preceding it.
Known queues restore exactly, including overdue events and insertion identities.
Their wire `loan_interest_next` is null. The decoder derives the C++
`loanInterestNext` view from the first pending interest event in queue order,
including when the clock has shifted the head. With `world_schedule` null,
`loan_interest_next` retains its body-9/10 nonzero form for unprepared worlds
and tools. Bodies 1..10 decode without creating a queue, invoking Lua, advancing
time or writing storage.

Opening preparation preserves the selected interest deadline. Missing generation
uses next_deadline(current_date, new_world). Default new worlds start at the
current date, matching the native type-2 opening event. Restored worlds missing a
generation schedule start 12 hours later as a standalone migration policy. Adding company facts to a known queue adds
its missing generation event. Existing dates never reseed when providers change. Missing expiry uses its selected
next_deadline(current_date, new_world); the default starts now for new worlds
and one week later for restored worlds. This restored-world phase is an explicit
migration choice. If the save already has an expiry event, the active provider
processes that deadline and chooses its successor. With equal deadlines in a
new queue, company growth precedes generation, and generation precedes expiry
and interest. Adding an event to a known queue preserves equal-date insertion
order within the sorted queue.

Under the shared strict world gate, C++ prepares computer activity, visits the
person tree, then updates the event queue. On an ordered connected tick, the
Player's security update runs at the Player node in the person tree.
Each scheduler pass detaches the complete strictly due
prefix before invoking its callbacks. A second pass runs only if callbacks changed
the remaining list count. There are at most two passes, including during large
jumps; no rule has an independent catch-up loop. Newly generated jobs observe ranks
changed by earlier mail. The default live rule consumes backdating draws and
publishes the current world date.
It skips shuffle/pack and their RNG draws when connected_address names the target.
Each pending generation event gets one attempt on the state left by the
preceding callbacks. A no-offer result keeps its draws and schedules a
successor, just as a published offer does. Multiple pending events and their
successors use ordinary queue capacity and retain independent insertion IDs.
The [generation check](../../tests/mission_generation.py) exercises consecutive
no-offer attempts across save and reload with both the default and a replacement
rule. With unknown actor history, the weighted framing and Remove User attempts
consume the type and employer draws, preserve the board, and leave the history
unknown across the next saved deadline. The check also compares dispatch from
the same pending world before and after reopening with the Linux-compatible
stream. Two preparations from the same deadline produce equivalent candidates.
Publishing one makes the other stale, so a duplicate commit cannot advance the
RNG or add another successor. If the second of two tied callbacks exhausts
event insertion IDs, preparation discards the staged offer, RNG advances and
queue changes from the batch. The default cases reject same-owner targets in
both file-selection paths.
The [windowed opening replay](../evidence/session-start-date.md#mission-offers-around-registration)
checks offers and their file and bank effects on both sides of the rank change
at registration.

After generation, next_deadline(prior_event_date, false) must return a nonzero
uint32 strictly later than that event date. Default cadence is 720 minutes.
Custom providers choose different cadence and job consequences through these same
exports. There is no C++ default period, extra reroll or fallback after failure.
Each interest callback uses its own captured date for the selected schedule
operation and inserts a separate successor. After dispatch, the deadline view
follows the first pending interest event.

Queue, offers, target bank changes, RNG, earlier mail, loan and scores share one
candidate/publication. Host and FileBank object addresses remain stable; file-page
and copier references continue to resolve the current memory slot as native does.
Open board/file pages prepare replacement rows before the world commit. Failures,
stale records, cancellation, capacity/identity exhaustion and unrepresentable
successors discard the complete world candidate. A failed generation, expiry or
interest owner stays inactive for that session; no custom error calls the default provider.
Clock stepping and its head mutation are a preceding atomic operation, described
below. Normal save/autosave owns storage. No VM closure or UI timer is persisted.

See [native recovery and checks](../evidence/ordinary-missions.md#ms5a-scheduled-generation).
[Checked NPC uptake](npc.md#checked-npc-uptake) and selected trace, ALL-file and
bank-transfer/shutdown attempts share this dispatcher. Remaining native event
families stay unsupported.

## Offer ageing and expiry

Selected `org.hackerelite.base:missions.expire` uses mission-expiry-v1,
behaviors-v1, API 1/Lua 5.5 and null state_schema under base 0.151.0/runtime v145.
It exports exactly `expire(now: integer) -> nil` and
`next_deadline(date: integer, initial: boolean) -> integer`. Each command uses a
fresh VM. The cadence query has no domain hosts; its result must be a nonzero
uint32, at least date for initial preparation and strictly later otherwise.
There is no persisted provider-local state or C++ fallback cadence.

During expire only, the owner registers:

```text
offer_count() -> integer
offer_id(index: integer) -> integer
offer_date(index: integer) -> integer
remove(mission_id: integer) -> nil
```

Indices are one-based into an immutable captured list of available offers.
Removal stages a unique, nonzero uint32 ID from that list. Unknown, assigned or
duplicate IDs, invalid indices and module-load host calls reject. Observations
retain their original indices after staged removals. C++ applies removals only
after successful invocation and validation, preserving surviving order, the
monotonic next mission ID, target Data and all assigned missions. Failure retires
the rule owner and discards the entire enclosing world candidate, including any
earlier mail or generation effects. It never retries the default provider.

The default Lua rule scans backward from the last entry through the second. It
retains the native first-entry exception, including a singleton list, and removes
an offer only when creation date plus 43,200 minutes is strictly before now.
Exactly 30 days survives. Successors use the captured event date plus 10,080
minutes, including any preceding fast-clock head mutation. Custom providers may
change the age, first-entry policy and cadence, or choose no removals. Opening the
board does not run expiry. C++ preflights open board rows and clears selection and
details when the selected ID disappears; a stale Accept cannot transfer a new job.

The [NPC uptake check](../../tests/npc_mission_uptake.cpp) reopens with expiry
and uptake due together. Expiry first removes the contested offer before
uptake can assign it. Uptake first moves it to the NPC queue and stages its
advance and named attempt before expiry. Both orders preserve the first board
entry and their recurring successor sequence across another reopen.
A generated Trace Hacker offer follows both saved orders with its original
priority, terms and code. In the dispatch-first replay the Player's Accept and
Contact both refuse the self-trace, preserving the offer and Player grants.
Expiry first retires the offer before the NPC can receive its code. Dispatch
first grants the code and queues a named attempt. The reopened attempt waits
through its deadline and then consumes the assignment with the caught outcome.
The tied callbacks leave the ledger intact.

The [generated trace admission replay](../../tests/trace_admission.cpp)
follows an offer naming another Agent. It verifies Accept at rank 9 and
Contact at rank 7 after a refused Accept. Both saved assignments retain the
original ID, suspect, known empty receiver, payment terms, link and access
code.

### Type-8 housekeeping

Runtime v317 exposes two additional hosts to expiry providers that declare
`world-housekeeping-v1` alongside `mission-expiry-v1`:

```text
expire_logs(cutoff: integer) -> nil
expire_news(cutoff: integer, keep_first: boolean) -> nil
```

Call each at most once during `expire`. Signed cutoffs use the session clock
and remove entries with dates strictly below them. Log maintenance visits
known computer banks, uses the visible date and compacts surviving pairs.
News retention can preserve index zero regardless of its date. Unknown news
and log banks remain unknown. Older expiry providers retain their offer API.
The default requests 40 days for computer logs and 30 days for news, with
its first entry protected. It then performs its existing offer pass.

These effects share the same private world update as earlier due work. A save
can retain multiple pending housekeeping events within ordinary queue capacity.
Each event runs against the current state and schedules a successor from its own
deadline. The default rule draws no RNG. Existing Logs pages
preflight replacement rows before the commit. The news archive refreshes from
the committed list. [Native evidence and checks](../evidence/ordinary-missions.md#type-8-log-and-news-housekeeping).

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
one destination draw. Runtime v339 includes the query. Older providers keep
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

## Mission board data and visibility

`org.hackerelite.base:missions.board` uses mission-board-v6, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Automatic admission was introduced under v2;
v3 added record objectives, authored Contact terms and detail arguments described
below. Numeric and captured-name financial objectives use offer_financial and
offer_financial_trace. Older board features reject. The three exports retain
null state_schema; admit now receives the captured hacker independently of contact.
Providers export exactly:

```text
initialize(next_mission_id: integer, world_date: integer) -> nil
visible(uplink_rank: integer, minimum_rating: integer) -> boolean
admit(uplink_rank, accept_rating, type, payment, payment_status: integer,
      contact, captured_hacker: string) -> string
```

[prepareMissionBoard](../../src/game/mission_board.cpp) activates the selected
initializer only for unknown board state, during new/restored session preparation.
It operates on an isolated candidate. Call bank exactly once, emit any offers,
and return explicit nil. Module-load calls, omitted/duplicate declarations,
invalid data, errors, budget exhaustion or cancellation reject the candidate;
there is no default fallback. The caller's world and RNG remain unchanged.
A known bank, including a known-empty bank, is validated and retained without
instantiating the initializer. Catalog/producer references must still resolve.

Only initialization has these hosts:

```text
bank() -> nil
offer(created_date, minimum_rating, accept_rating, type, difficulty, payment: integer,
      employer_id, contact, description_id, public_details_id, assigned_details_id,
      target_host, data_title, display_file: string) -> integer
offer_link(offer_id: integer, address: string) -> nil
offer_text(offer_id: integer, field, argument, value: string) -> nil
offer_integer(offer_id: integer, field, argument: string, value: integer) -> nil
offer_reference(offer_id: integer, field, argument, qualified_string_id: string) -> nil
```

C++ allocates the returned nonzero uint32 identity. Lua cannot supply or reuse it.
A bank holds at most 256 offers, in emission order. Native CreateMission inserts
newest first, retaining equal-date insertion order; a provider must emit its
ordered candidate because C++ does not impose game-policy sorting. Types 1/2/3/4
are supported. Type 3 requires offer_financial before initialization returns. Creation dates are 1..UINT32_MAX;
minimum rating/difficulty are 0..65535; accept rating is -1..65535; payment is
signed int32. Viewing and acceptance thresholds remain distinct facts. The latter
is used by automatic admission; [Contact negotiation](mission-contact.md#contact-eligibility-and-negotiation)
uses its separately selected rule.

Text IDs are qualified catalog IDs, independent of resource paths and translated
captions. The recipe producer is the stable missions.board target, resolved to
the selected provider by the existing authority checks. Fields for the argument
hosts are exactly public-details, description, employer and details. Argument names are
unique across literal/reference maps, 1..64 UTF-8 bytes, with at most 64 per
recipe. Text/integer hosts retain their primitive type. A reference supplies a
leaf SessionText recipe under the same producer; nested reference emission is
not exposed. File details retain exact target_file/contact string arguments,
populated from display_file/contact. Type-4 details begin with contact only;
offer_text can add named arguments. The typed objective and Contact setters
are documented under [record authoring](record-missions.md#authored-and-delivered-record-missions). Links use known host
addresses. Existing SessionState bounds, UTF-8, formatting and producer checks
apply to every completed candidate.

[MissionBoardRule](../../src/game/mission_board.h) activates the same selected
provider for visible with no permitted hosts. Inputs are rank/minimum 0..65535. The default
returns rank >= minimum, including equality. Bad caller inputs reject before Lua;
provider failures or cancellation retire that rule owner. UI code must consume
the result without duplicating the threshold. T12a1c retains one owner per
prepared GameSession. missionOfferVisible checks the current Internal Services
principal/ListMissions permission and live offer identity before querying rank.
The authenticated C++ page consumes this result; it never recomputes visibility.

Body 8 introduced mission_board, retained in current body 28, as null for unknown state or an object containing
next_mission_id and offers. Each offer holds the existing mission payload, date,
public_details, minimum_rating and accept_rating. Offers and assigned missions
have disjoint IDs; no offer may use a saved draft or queued claim's identity.
The cursor is strictly above every assigned/offered/claim ID, survives emptying
the bank and never decreases. UINT32_MAX+1 is a saved exhausted sentinel; further
allocation rejects. Initial preparation seeds it above every existing assigned
mission and draft/queued claim. This reserves retired claim identities without
inventing an available job. Acceptance transfers the same identity.

Bodies 1..7 decode with unknown bank state, without running Lua or writing files.
Session preparation fills only that missing state; normal explicit saves write
body 22. A changed provider cannot refill an already known-empty bank. These are
canonical world values, not persistent provider state; non-null state_schema
remains unsupported. The HESESS01 envelope/checksum is unchanged.

The [native evidence](../evidence/mission-board.md) separates the constructor's
empty list from populated NewGame startup. The default board initializer
declares an empty bank. [Ordinary generation](#ordinary-generation-context)
populates it during new-session preparation and scheduled updates. Full
career and startup parity remain open in the [mission plan](../MISSIONS_PLAN.md#open-work).
The [custom-provider fixture](../../tests/fixtures/rule-packs/org.example.mission-board/manifest.json)
emits two authored offers and permits viewing one rank earlier. It owns an
English catalog and uses typed arguments and references. The board contract
checks both initialization policies, bounds, failures, unchanged caller and
RNG, identity exhaustion, known and unknown restore, and read-only inspection.

### Mission contribution offer preparation

A [registered mission](manifest.md#mission-declarations) exports
`offer(date: integer) -> nil`. New-game preparation activates its selected
behavior after base offers and opening warm-up. Definitions run in qualified ID
order. Contributed jobs belong to the Player board and are skipped by NPC
dispatch. The
callback may add one file job and must explicitly return nil.

```text
file_offer(target, file, contact, employer_key, title_key, public_key, briefing_key: string,
           minimum_rating, accept_rating, reward: integer) -> nil
```

The target must exist in the world. The file is a literal name. Caption keys
are authorized through the selected behavior. The briefing receives `contact`
and `target_file`. The board assigns the instance ID and current date, retains
the qualified definition and links the target. Contact terms are captured
with the offer using the selected Contact facts rule. Errors, cancellation
and capacity limits discard the candidate board. Restore retains saved offers
without invoking this callback.

An optional `deadline(accepted_at: integer) -> integer` export chooses an
absolute game date when the Player accepts the assignment. Zero declines
expiry. A nonzero date must follow acceptance. C++ saves it with the
assignment ID in the world schedule. Equal dates follow insertion order.
The assignment expires when the world reaches a date strictly past its
deadline. Recipient mail settles before due events in the same sweep.
Completion and abandonment remove the pending deadline with the assignment.

### Automatic admission

MS1 adds the selected admit export. It returns exactly accepted, contact-required,
insufficient-rating, denied or unsupported. The default tests accept_rating=-1
first, then excludes type 6 whose captured hacker is PLAYER, then compares Uplink rank to
accept_rating inclusively. Viewing rank is not an admission requirement. The
default admits supported type-1/2/3/4/6/7 payloads, including type-2 ALL and type-1
ALL with a known captured AllFileTheftObjective. Older ALL theft offers with
unknown objectives remain unsupported. Non-self type-6 jobs retain their captured
culprit/receiver, payment terms and first-link target through assignment. Their
[deferred claims](mail.md#trace-user-completion-mail) publish identification and
caught effects only after a successful query. Trace missions are generated
through the investigation export, not the board initializer. Mission-owned codes survive storage and are granted
through the existing checked automatic/Contact assignment mechanism.
Typed account-change offers retain source/destination references, amount and both
captured balances through that same mechanism. Admission performs no transfer
or completion query. Full/half advances precede link/code grants, and later
[deferred claims](mail.md#account-change-completion-mail) settle the captured
remaining payment and selected investigation. The default now generates typed
[account-change offers](#account-change-generation).
[Generated default/custom paid UI checks](../evidence/account-change-missions.md#generated-paid-ui-continuation)
cover admission, transfers, retries and rewards across saved boundaries.

Only admit may call `pay(amount: integer, description_id: string) -> nil`, at
most once and only with an accepted outcome. Amount is signed int32, including
zero. Description is a producer-authorized catalog recipe with no arguments.
The default requests signed payment/2 for payment_status=1, full payment for
status=2 and no payment otherwise. Division truncates toward zero. Status stays
on the assigned mission so deferred world.mail completion pays the remaining
native amount once. For odd amounts, two half payments deliberately total one
less than the full positive amount. Custom admission/payment differences remain
custom; C++ does not substitute native policy after a provider error.

GameSession::prepareMissionAdmission requires current Internal Services access
and a live offer ID. It copies and validates the world, stages the original
mission into the assigned list, removes its offer, prepends newly granted links
in native order, reveals their map locations and remembers their codes. Existing links are not duplicated
or reordered; existing orange display flags remain. A requested payment composes
the selected [Player balance change](financial-world.md#selected-player-balance-changes)
after assignment and before grants. It changes only the current account, wraps
int32 arithmetic and stages a paired log even at zero. The selected consequence
may generate and assign a fine, consuming the shared mission ID and RNG.
Account-log/assignment capacity, required missing history, child failures and
cancellation discard the complete candidate.

The offer moves out of the private board before the balance child validates
the world, so its identity has one owner. Native removes it after GiveMission.
This integrity adaptation publishes nothing early and changes no callback host
facts. The accepted mission's links/codes are granted after the balance child;
child validation never receives a duplicate assignment/offer identity.

Commit rechecks the complete captured world, selected owner, session/access
epochs and authorization, allowing save-generation changes only. It publishes
account, assigned missions, available bank, RNG, known links and display flags once
without replacing SessionState or rerunning Lua. Dropped, stale, repeated and
failed preparations leave live state/storage intact. Provider errors retire the
rule; expected host-capacity failures leave it available for a later retry.
Balance/fine child failures do not retire the selected board rule. Its lifetime
cancellation token also reaches those child activations. Contact agreement uses
this same mechanism with the selected Contact amount and description authority.
[Advance checks](../../tests/mission_advance_balance.py) compare native signed
terms and fine draws independently from custom consequence policy, including
zero/no-payment distinctions, saved reopening and stale/failing publication.

The board requests admission through Desktop. Board text, scrollbar replacement,
callbacks, notifications and any affected Finance/Status presentation preflight
before the session commits. C++ then publishes prepared controls without new
allocation. Success clears selection/details while retaining the board page.
Rejected admission animates the native feedback in bbs_details using the default
50 ms/byte duration. New English IDs are mission.board.ui.accept.contact-required,
mission.board.ui.accept.insufficient-rating and mission.board.ui.accept.denied.
Contact retains explicit unsupported feedback. There is no unsolicited save.

### Mission board presentation

T12a1c adds MissionBoardPage and the real Internal Services Mission list route.
C++ owns row registration, dates, captions/colors, scroll/selection, reveal and
Exit/Escape navigation. Public details use formatSessionTextSelection, preserving
producer authority, typed arguments/references and the actual resolved language
for shaping. Stable BBmessage/bbs_* identities remain untranslated. UI labels,
tooltips, encrypted/unknown captions, denial and unsupported feedback use the
mission.board.ui.* catalog IDs recorded in the native evidence. New English text and
pseudo translations do not change gameplay identity.

The 1024x768 view retains native W=620, 26 slots, a separate scrollbar window
size of twelve and 2000-ms details reveal. Localized action controls expand from
70 to 124 pixels; bounded row/details layout shapes complete UTF-8. Native Escape
returns to the same computer's menu only at positive game speed. Return has no
assigned action. Modal, foreign-window, session/access-epoch and stale-control
checks prevent old requests. Invalid/empty rows retain selection. A removed offer
clears selection/details instead of silently targeting the replacement at its
old index; that stable-ID guard is an explicit standalone safety choice.

Candidate text/layout/rendering precede page publication. Provider errors never
fall back; failed entry retains the authenticated menu. A failed row/details
preparation latches feedback while keeping Exit/Escape available. No-selection
Accept/Contact are inert. With a selected offer, Contact shows explicit unsupported
feedback. Accept uses the automatic-admission contract above.

The initial browsing slice added no Lua host/export or saved field. MS1 extends
the selected admission contract above without changing the board's stored shape.
Native offer generation remains separate work; browsing/acceptance do not prove
recurring generation or paid ordinary gameplay.

## File-mission acceptance

T10b2a adds `org.hackerelite.base:missions.file-copy` under `file-mission-v1`,
`behaviors-v1` and null `state_schema`. Base 0.112.0/runtime v112 now has fourteen
game providers. API 1, Lua/numeric patches, dependency/toolchain pins and body-6
records are unchanged. The runtime/version change updates gameplay identity;
saved fingerprints remain diagnostic under the current restore policy. Existing
examples and fixtures pin the new base release.

[FileMissionRule](../../src/game/file_mission.h) activates the selected provider
through ContentSet::activate and exports exactly:

```text
evaluate(recipient, body, contact, description, target: string,
         attached: boolean, title: string, file_type, size, encrypted, compressed: integer,
         version: number, software_type: integer) -> string
```

The only host is `contains(body: string, needle: string) -> boolean`, a literal
byte search. Both inputs must be valid UTF-8 without NUL and at most 32,768 bytes.
It uses no pattern syntax, normalization or case folding; an empty needle matches.
It is callable only during evaluate and consumes the normal host-call budget.
Lua decides when to use the query and what a match means. The sandbox's pattern
functions remain disabled. No locale, time, RNG, filesystem, UI or publication
capability is exposed. All arguments are copied primitive values. For an absent attachment,
title is empty and all numeric metadata is zero, including version. Present
metadata is the actual owned FileData; binary32 version is widened exactly to
binary64. The subject is intentionally absent because native matching ignores it.

The C++ call requires a supported type-1 SessionMission and an owned
[MissionClaim](../../src/game/mission_claim.h) with that mission's nonzero ID. The
claim description is a snapshot captured with the body, not an active catalog
lookup during evaluation. Recipient/contact are bounded to 127 UTF-8 bytes,
body/description to 32,768 and target to 63. NUL/invalid UTF-8 and invalid present
FileData reject before invoking Lua. An empty description retains native
`strstr(body, "")` matching. Limits and identity checks are integrity constraints,
not game acceptance policy. Other mission families need their own supported rule
boundary rather than passing through this binding.

The default checks exact recipient/contact equality and a literal, case-sensitive
description substring in the body. It then returns `unsupported` for the native
ALL marker, `missing-file` for absent/wrong-title Data, `encrypted-file` for
positive encryption and `completed` for matching unencrypted Data. It does not
check type, size, compression, version or source. C++ already excludes negative
encryption. See [native recovery](../evidence/mission-mail.md).

The accepted results are `unmatched`, `missing-file`, `encrypted-file`,
`completed`, `rejected` and `unsupported`. `rejected` lets a replacement decline
data for its own conditions. A replacement can change matching/acceptance using
the same complete metadata. Unknown values, wrong return types, callback errors,
limits or cancellation discard the result and retire that instance. There is no
default fallback or retry. Invalid caller inputs leave a healthy instance usable.

Capture claim identity/text when composing a mission reply and retain both with
the raw body through later edits, dispatch and save/reload. Lua searches the
actual submitted body, so deleting/changing the claimed description no longer
matches. Translation changes must not regenerate an already captured claim.
New localized replies capture their own description. This extends native English
matching without turning a rendered caption into a mission identity. A claim
whose ID differs from the supplied mission is rejected before invocation. Live
dispatch must also validate the current session and active mission lifetime.

T10b3/T10b4 now capture and persist claims with drafts and queued Data. The
query itself sends no message and awards nothing: selected world.mail supplies
routing/payment/score/log/narrative candidates, and C++ stages ordered
publication with Desktop preflight. Candidate checks remain separate from the
live Send/restore checks. This stateless query does not satisfy L3 recurring
gameplay acceptance.

The [replacement test fixture](../../tests/fixtures/rule-packs/org.example.file-mission/manifest.json)
requires type-1, uncompressed version-2 data of at least six units and software
type zero. It declares an explicit replacement and exact base dependency. The
focused `file-mission-contract` checks that changed acceptance separately from
native defaults, captured Unicode claims and failures. No new display strings
are added; result names and file identities are protocol data.
