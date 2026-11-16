# Standalone architecture

## Shipped content

The project ships only the English catalog. Custom-provider packs used by tests
live under `tests/fixtures/rule-packs` and are not installed. Historical evidence
records retain the content and locales used at their recorded revisions.

[STATUS](docs/STATUS.md) owns implemented scope, remaining local acceptance and
future work. [The runtime inventory](docs/runtime-inventory.md) lists active
providers, exports, hosts and saved-state lifetimes; [source mappings](docs/migration-source.md)
identify the ScummVM families and their standalone owners. The migration and
C++/Lua ownership correction are implemented. Numbered milestone sections below
retain technical decisions at their recorded revisions, not an active work queue.
Use the current inventory and ownership contract when an older API has retired.

## Pack attribution and development evidence

The manifest retains author, license and source attribution. Native contracts,
text use sites, deliberate adaptations and unresolved questions live under
[docs/evidence](docs/evidence/README.md). Consolidated origin notes supplement
those contracts; they are not a runtime API or a per-slice status ledger.
Current APIs and owners have one home in CONTENT_PACKS.md/runtime-inventory.md.
Independent inventories remain test inputs; source imports retain their notices
and dated comparisons. Git carries retired APIs and release history.
Build staging copies only the manifest, scripts and catalogs. Installation adds
project license/notices; it excludes README files, recovery records and test
inventories. Existing development installs can retain old copied files; remove
the former base-pack `provenance/` and README when refreshing such an install.

## Catalog authoring

The C++ catalog loader accepts plain messages as JSON strings or objects with
`text`. Object `format` defaults to `plain`; formatted messages retain explicit
`icu-mf1` and named `arguments`. Catalog entries and lookup results no longer
carry `context`. The [catalog contract](docs/CONTENT_PACKS.md#implemented-m4a-manifest-and-plain-catalogs)
defines validation and migration. This changes catalog authoring only; Lua,
gameplay selection and saved state retain their existing contracts.

## Debug diagnostics

The approved [debug logging design](docs/DEBUG_LOGGING.md) uses a small
standard-library core, fourteen registered components and numeric verbosity
1..5, off by default. C++ and a bounded Lua host share filtering/output. Runtime
v124/base 0.125.0 add host.debug under debug-log-v1; host-owned attribution,
validation and the existing invocation budgets preserve the sandbox. No saved
field or numeric semantic changes. Instrumentation stays separate from gameplay
policy. Logs go to stderr; there is no extra logging dependency or file manager.
C++ uses the typed registry
and lazy `HE_DEBUG` guard; Lua receives host-owned provider/behavior attribution.
Candidate evaluations and committed world outcomes are recorded separately.

## Development verification

The [test-selection policy](docs/TESTING.md) chooses checks by changed contract
and affected consumers. Routine slices build only required targets and stop
after their selected checks pass. Wider local acceptance remains available for
shared-contract changes and explicit checkpoints.

User decision, 2026-11-13: native local macOS testing is sufficient during
development, including migration/tutorial checkpoints. Run the focused build,
install, tests or interaction checks relevant to the change. Do not run Linux or
Windows tests, start test containers/VMs, discover remote hosts or trigger hosted
CI without a new explicit user request. Earlier platform-testing requests are
superseded. Missing other-OS, architecture or CI results do not block development
or retirement of the temporary plans.

Linux, Windows and macOS remain design targets; keep their build/CI configuration
and report actual coverage accurately. Historical cross-platform requirements
and pending-platform statements are superseded by this decision. Reading the
Linux reference binary in Ghidra and checking retail asset layouts on macOS are
still part of behavior recovery and local testing.

## Current save compatibility

Standalone profiles and sessions reopen with the selected content. Saved
gameplay fingerprints and release metadata are kept for diagnostics. The live
session binds its freshly prepared rules to the current gameplay selection
until that session ends. Opening a saved world leaves its files intact.

The existing formats still validate checksums, record versions, the agent and
gateway, and saved state references. Saved text must resolve through the active
catalogs with the required producer authority. The current storage format
supports stateless providers only. Version-1 through version-20 standalone records
decode structurally in memory without Lua or writes. Current records use body 21
and persist the canonical ordered generation/reset/expiry/interest queue when known.
The interest compatibility view derives from that queue; unprepared worlds retain
a nonzero interest deadline without a queue. Optional company/computer facts retain
raw ownership, mailbox, credentials and security independently of display text.
Older records leave that world unknown; the codec never generates companies.
Optional Contact terms and the raw player-conviction field distinguish unknown
from known facts. [Their record contract](docs/CONTENT_PACKS.md#contact-and-criminal-record-storage)
adds no codec-side inference. [Selected fact preparation](docs/CONTENT_PACKS.md#contact-fact-preparation)
now supplies missing terms and the registered-player record through Lua, preserving
known values and RNG. [Selected Contact rules](docs/CONTENT_PACKS.md#contact-eligibility-and-negotiation)
now prepare eligibility, replies and negotiated outcomes. C++ binds one transient
conversation to offer/access identity, publishes terms/RNG/assignment atomically
and distinguishes refusal from interruption. Desktop's
[MissionContactPage](src/app/mission_contact_page.h) owns the transcript, choices,
reveal and checked return to the board. Text/control/notification preflight
precedes game publication; retiring a page interrupts only its captured context.
No Lua navigation or presentation host is added.
Session preparation separately initializes missing remote files, mail facts, raw
senders, mission-board state, interest deadlines, company and Contact facts through
selected rules, without rewriting the inspected record. Known facts, including
the pending deadline, are preserved. A saved board,
including an empty one, is preserved. Its domain state is not a serialized Lua VM.
Original retail records remain unsupported.
See [the content pack contract](docs/CONTENT_PACKS.md#saves-and-compatibility).

## Criminal role and cypher storage

SessionState preserves an independent optional criminal-database role in body 21.
Unknown, prepared-absent and a canonical computer address are distinct. The role
owns no second bank or authentication state. SessionComputer stores optional
cypher difficulty separately from password difficulty; an absent value means
unknown setup. C++ validates the saved references, role separation and numeric
bounds. Lua will choose the role, accounts, records and challenge configuration
through selected world preparation in the next slice. Pure legacy decoding
infers none of these facts and runs no Lua or RNG. The existing playerConvictions
carrier remains unchanged until canonical history authority is connected.
This storage alone enables no criminal login, task, edit or mission offer.
See [the save contract](docs/CONTENT_PACKS.md#criminal-database-role-and-cypher-storage)
and [native evidence](docs/evidence/criminal-records.md#ms8e3a-role-and-cypher-storage).

## Initialized-computer preparation storage

SessionState retains an independent optional initialized-world role map under
body 20. Each role references one canonical SessionComputer; it duplicates no
records, security, physical files or finances. Unknown, prepared-empty and sparse
role facts survive pure inspection and explicit saves. A local canonical computer
requires the gateway role; the selected public role can identify the native TYPE-0
server without treating all TYPE-0 machines as public. C++ checks references and
role separation. Lua chooses names, initial fields and role declarations.
Selected world.initialized-computers now prepares missing metadata/accounts/roles
through Lua and checked C++ declarations. Known phases skip activation/resources;
existing computers/banks remain unchanged and restored Created stays unknown.
Base 0.158.0/runtime v152 add the provider without changing body 20 or catalogs.
Core authentication/security/reset owners now copy the initialized phase/roles,
suppress known-absent legacy adapters and retain fixed TYPE-0 permissions through
selected rules. Canonical credentials and route account observations share that
authority; role changes invalidate grants/work. Base 0.160.0/runtime v154 add the
singleton local security input. Session opening activates selected initialized
preparation after the other world phases. C++ binds service pages/domain guards
through saved roles, using fixed-address compatibility only for unknown phases.
Local canonical observation/flag publication creates no remote connection and
rejects nonquiescent trace/monitor outcomes. Default/custom local/public/test/
Internal Desktop work and exact saved recurring continuation are checked. Bank/
InterNIC tool work and remaining role UI acceptance now pass, closing the supported
initialized-target gate. [Opening/tool contract](docs/CONTENT_PACKS.md#initialized-opening-and-local-tool-routing)
and [saved continuation](docs/evidence/initialized-computers.md#ms8d3b2c3c-bank-and-internic-continuation).
[Schema](docs/CONTENT_PACKS.md#initialized-computer-role-storage)
and [native mapping](docs/evidence/initialized-computers.md#ms8d3b2b1-role-storage).

## Canonical computer records

SessionComputer owns one RecordBank for login and domain data. Account APIs
observe typed Name/Password/Security records from that bank; there is no second
mutable credential table. Authentication freezes the bank with its existing
world snapshot. Stable bank-local IDs, ordered values and checked mutation are
C++ mechanisms. Population, permissions and mission outcomes remain Lua policy.
Body 15 persists the bank once; older typed accounts convert without rules or
writes. [The storage contract](docs/CONTENT_PACKS.md#computer-record-banks) defines
limits and [the evidence](docs/evidence/academic-records.md) distinguishes native
semantics from stable-ID adaptations. Academic generation, editing and mission
evaluation are mapped below; later record families reuse this canonical bank.

## Social-security record candidates

[SocialSecurityRecordRule](src/game/social_security_record.h) prepares owned
ordinary/registered fields and RNG through selected records.social-security Lua.
The script owns date/status pools and five-draw order; C++ validates identity and
generic field bounds. It shares PersonRecordRule's fresh-VM/cancellation mechanism
with academic records while exposing only field/random hosts. Academic numeric
hosts remain unchanged. Base 0.153.0/runtime v147 add the provider with 31
behaviors/62 exports. The separate social role storage now uses body 18.
Selected world preparation now inserts these candidates. Proxy disabling,
editing and generated jobs follow separately. [API](docs/CONTENT_PACKS.md#selected-social-security-record-generation)
and [native evidence](docs/evidence/social-security.md#ms8d2a-selected-record-rules).

## Social-security preparation storage

SessionState owns optional SessionSocialSecurity independently of existing
population/academic facts. Unknown differs from a prepared absent role; a known
role references one canonical computer and cannot alias the academic role.
Records, accounts and security stay with that computer. Body 18 persists only
the preparation fact/reference, while bodies 1..17 decode it as unknown without
Lua, generation or writes. The storage-only change retained base/runtime identity.
Proxy work is implemented. Social screens and mission generation remain separate slices. [Schema](docs/CONTENT_PACKS.md#social-security-role-storage)
and [evidence](docs/evidence/social-security.md#ms8d2b1-social-role-storage).

Selected `world.population` v2 adds `social_security(registered_name)` alongside
its existing academic/population initializer. Base 0.154.0/runtime v148 retain 31
behaviors with 63 exports. Opening prepares companies, people/academic records,
then missing social facts before initial missions. Each known domain, including
known absence, skips activation and resource access independently. Lua owns the
social endpoint, owner, credentials/security, source paths, person selection,
record order and insertion keys. C++ scopes declarations to new computers and
captured existing people, calls selected record rules with staged RNG and
validates the whole opening before publication. Failures publish no partial
population or social state; restore never saves implicitly. Existing people and
academic banks are retained. No new record schema or catalog is needed.
This supported startup appends social data after academic preparation; full
native service ordering, interleaved person records and warm-up remain omitted.
[API](docs/CONTENT_PACKS.md#selected-social-world-preparation) and
[evidence](docs/evidence/social-security.md#ms8d2b2-selected-world-preparation).

The [Proxy Disable recovery](docs/evidence/proxy-disable.md) identifies two
publication prerequisites before a playable tool: selected partial disable work
must update canonical and derived security together; selected credential/reset
policy must cover exposed-account disconnects and the saved eight-hour breach
event. WorldAuthentication's copied authority must stay consistent with those
changes. The opening-only resource callback cannot be retained for runtime
password reads. Canonical flag publication, selected resets and saved recurrence
are implemented below.

[ProxyDisableRule](src/game/proxy_disable.h) now prepares owned work/outcome,
trace-request and captured-system-index candidates through selected
tasks.proxy-disable Lua. C++ checks types, bounds, invocation phase and index
scope without imposing native budgets or eligibility on replacements. Every
export uses a fresh VM; no live system or RNG changes here. Base 0.155.0/runtime
v149 added this provider for 32 behaviors/65 exports, with unchanged body 18 and
catalogs. [API](docs/CONTENT_PACKS.md#proxy-disable-work-candidates).

GameSession::prepareSystemDisable now stages selected indices and a trace request
in the existing SessionSecurityChange. Complete-world and lifetime guards precede
in-place enabled writes, derived-description/trace replacement and adoption of
prepared authentication facts. Record/FileBank addresses, credentials and valid
access/password targets are preserved; the security epoch retires older security/
login candidates. Runtime bypasses remain transient. Unmapped descriptions,
changed metadata, failures and cancellation publish no partial flags or RNG.
Base 0.156.0/runtime v150 require world-security-v6 for trace-request and
systems-changed events, retaining 32 providers/65 exports and body 18. Default
rules preserve native BeginTrace and later Monitor observation. A custom rule can
change those outcomes. Credential/reset recurrence and the playable task remain
pending. [Publication contract](docs/CONTENT_PACKS.md#checked-system-disable-publication).

## Social-security edit transaction

Social edit publication is implemented by the separate
[social transaction](docs/CONTENT_PACKS.md#social-security-edit-permissions-and-publication).
Selected records.social-security-access Lua owns Commit eligibility and Proxy
outcomes. C++ stages four raw fields in the current canonical bank, preserves
record identity/order and credentials, and publishes after complete-world,
session/access/live-security and cancellation checks. Social screens remain next.
Academic and social queries share recordEditAccess's fresh activation mechanism,
with independently replaceable targets. Both gates observe transient live bypass
state; canonical saved systems still cannot contain bypass flags. Base
0.162.0/runtime v155 add one provider/export without a save-body or catalog change.

## Shared person-record screens

[PersonRecordPage](src/app/person_record_page.h) now owns the academic and social
search, scan, photos, drafts and result preflight. Its kind supplies native field
IDs and geometry, catalog prefix and the corresponding selected edit kernel.
The bank/cursor, scan publication, input lifetime and modal transaction have one
owner. Desktop retains separate academic/social presentation ticks and resolves
the saved canonical roles before constructing a page. RemoteComputerPage owns
welcome/UserID/menu; LoginInput supplies multiline academic fields and bordered
single-line social fields. Lua decides admission and edit/Proxy outcomes through
the existing selected providers. This UI change adds no gameplay host, saved
state or runtime contract. [Social evidence](docs/evidence/social-security.md#ms8d4b-social-screens)
records the native differences and remaining unsupported destinations.

## Selected security reset candidates

[SecurityResetRule](src/game/security_reset.h) evaluates selected
world.security-reset in a fresh VM for sweep, disconnect and deadline queries.
Lua owns raw-name tree traversal, account selection, password resources/bytes/RNG,
exposed-route order and cadence. C++ validates captured identities, record-bound
passwords, actual enable changes, semantic lost-login indices and deadline bounds.
It stages owned results without touching live banks, security, access or queues.
There is no second C++ reset rule or native-pool fallback after a custom error.

The caller borrows facts and a synchronous resource source for one query.
This does not make the opening callback safe to retain at runtime; publication
must acquire an owned resource lifetime separately. Already-enabled read-only
adapter systems are confirmed no-ops; unsupported actual writes reject. Default
offline repair/news/Revelation behavior also rejects explicitly. Base 0.157.0/
runtime v151 add security-reset-v1, for 33 behaviors/68 exports with null schemas,
unchanged body 18 and English catalogs. Checked publication is implemented below;
saved breach recurrence and the playable task remain required next steps.
[API](docs/CONTENT_PACKS.md#selected-security-reset-candidates) and
[evidence](docs/evidence/proxy-disable.md#ms8d3a3a-selected-reset-candidates).

## Checked security reset publication

GameSession stages selected reset candidates in SessionSecurityChange alongside
record banks, enabled flags, derived descriptions, trace binding and copied
authentication authority. Frontend passes a retained mounted-data Reader through
session opening; the opening's borrowed resource callback is never retained.
Sweeps use canonical creation-order facts. Disconnect/redial and caught return
use captured authenticated route levels and the cursor before teardown. A redial
evaluates admission/accounts against post-reset authority. HUD logoff saves the
same reset candidate before session retirement, retaining the old world on failure.

The complete-world/epoch/cancellation guard precedes no-throw in-place bank/flag
publication. IDs, unrelated data and object addresses survive. Changes at the
current target retire its access/password scope when credentials actually differ;
other targets and flag-only changes preserve a valid grant. This target lifetime
guard is a standalone mechanism, not a native forced-logout UI claim. Remembered
codes remain and are revalidated against the new bank. Read-only initialized
adapters permit confirmed no-ops, including unknown raw names that are never
fabricated by name getters. Actual adapter mutation stays unsupported.

The publication integration retained base 0.157.0/runtime v151, body 18 and
catalogs. Saved breach scheduling now uses the same mechanism below. Lost-login
addresses remain semantic preview data for C++ presentation.
[API](docs/CONTENT_PACKS.md#checked-reset-publication) and
[evidence](docs/evidence/proxy-disable.md#ms8d3a3b2-checked-reset-integration).

## Saved breach recurrence

Body 19 adds security-reset to the ordered queue. Older bodies decode without it;
selected preparation supplies only a missing phase. Supported initial order is
generation/reset/expiry/interest. Known dates and insertion IDs survive provider
changes. Default missing restore uses current date plus eight hours through Lua,
without a sweep, password read or RNG draw.

SessionSecurity dispatches selected sweeps and prior-event successor dates under
the strict prefix/two-pass gate. Bank/flag/derived authentication, RNG and recipient/
queue effects share one guarded publication. Trace update precedes events.
Sweep/cadence/downstream errors leave the original world unpublished, with
sanitized callback diagnostics and no fallback. An existing complete-world guard
is reused. No VM host, numeric, catalog or pack/runtime identity changes accompany
this storage/event integration. [Contract](docs/CONTENT_PACKS.md#scheduled-security-resets)
and [evidence](docs/evidence/proxy-disable.md#ms8d3a3c-saved-breach-recurrence).

## Proxy Disable task and window

The installed Proxy_Disable tool uses selected work candidates and the checked
SessionSecurityChange transaction. ProxyDisableTask owns transient phases,
endpoint/view lifetime and the two-second terminal presentation deadline;
ProxyDisableWindow owns Go/Close, progress math and catalogue captions. Desktop
tracks, raises and retires the window through its existing task lifecycle. Tool
and window flow stays in C++. Saved canonical effects survive process
restart; task and timer state do not.

Canonical connected targets and the known local gateway are supported without
an authentication grant. Unknown-phase read-only initialized adapters still reject
mutation. Known local observation uses the real canonical computer and requires
matching authority, without creating a remote connection. Default/custom Desktop
checks now cover all six supported initialized targets, including bank/InterNIC
work, disconnect, saved recurrence and changed live rules. [Contract](docs/CONTENT_PACKS.md#playable-proxy-disable-on-canonical-targets)
and [evidence](docs/evidence/proxy-disable.md#ms8d3b1-canonical-task-and-window).

Initialized-computer recovery now establishes the missing facts. The local
Gateway is an ordinary zero-system Computer, distinct from the Player's Gateway
hardware/files. Internal Services has a generated admin record and a separate
security-5 registered member; the bank stores the account-number login at
security 3. These fixed TYPE-0/8 reset paths re-enable systems without rotating
those passwords. PasswordScreen secrets are separate from RecordBank accounts.
The independent role/preparation fact is now stored separately under body 20.
Selected preparation retains canonical computer/bank and existing world/financial
owners. Opening, authority/reset and role-routing integration now consume these
facts. Supported service UI and saved recurrence now pass default/custom checks.
PublicServicePage now owns bank public entry and the InterNIC welcome/menu;
Desktop publishes their map/link connection and prepared controls together.
Public entry grants no account access. Bank titles use the canonical company
name supplied by Lua. Financial/admin/search destinations remain explicitly
unavailable. Bank/InterNIC tool continuation now passes default/custom checks,
including exact recurring records and a reselected bank-only reset rule. Saved
unknown/empty roles retain their distinct opening and UI outcomes. Default Lua now
supplies native bank customer UserID difficulty 100 for missing banks, retaining
older/custom known metadata. Admin PasswordScreen difficulty/secrets stay separate.
[Native constraints and mapping](docs/evidence/initialized-computers.md).

## Generated-person identity storage

SessionState owns optional SessionPopulation separately from account/security
facts. It preserves generated human IDs, names, local/remote/phone references,
indices, targetability and optional agent facts, plus an optional academic-host
role. Null differs from a known empty population. The registered player and
employer-mail adapters retain their current owners. Body 16 adds these facts
without generating them during decode. Opening prepares missing facts through
Lua. Body 16 also permits personal-owner companies without fabricated public servers/mailboxes. The current Lua company
API still requires both services. Mail transport skips absent recipients, and
world/mail publication checks population with the rest of its captured world.
[The schema](docs/CONTENT_PACKS.md#generated-person-and-service-storage) and
[native findings](docs/evidence/academic-records.md#ms8c2b1-person-and-owner-storage)
record the storage limits. Selected population preparation is described below.

## Selected academic record rules

[AcademicRecordRule](src/game/academic_record.h) prepares one owned field/RNG
candidate through selected records.academic Lua. Qualification criteria, values,
numeric choices and registered-player defaults belong in the base script. C++
validates the captured name and generic field bounds, with no bank insertion or
second qualification generator. Each export uses a fresh VM. The binding
contract first shipped in base 0.146.0/runtime v141; current population preparation
uses it without changing qualification numeric semantics.
[The API](docs/CONTENT_PACKS.md#selected-academic-record-generation) and
[native evidence](docs/evidence/academic-records.md#ms8c2a-selected-record-rules)
cover this prerequisite. World population preparation stages host,
person, record and RNG candidates together during opening. Search/edit screens
and type-4 jobs remain unfinished.

## Academic edit transaction

Selected records.academic-access Lua owns edit eligibility and Proxy commit
outcomes. C++ binds one stable academic data record to current role, route and
accepted account, then stages College/University/Other in a complete world copy.
Presentation can inspect the preview before a checked, no-throw bank swap.
Name, IQ, extra fields, IDs/order, accounts, RNG and date remain unchanged.
A changed world/access or cancellation rejects the old preparation.

Authentication authority now compares metadata, security and projected accounts,
allowing noncredential data changes without revoking login or tracing. Complete
world snapshots still detect stale data edits and prepared effects. Base
0.148.0/runtime v143 add one game-permission provider/export, for 29 behaviors/59
exports, with unchanged body 16 and catalogs at that checkpoint. The C++
PersonRecordPage now supplies the timed search, photo/qualification view and atomic
edit/result preflight. RemoteComputerPage and Desktop own welcome, login, menu
and replacement. Multiline fields share LoginInput focus, grapheme editing and
IME mechanisms. Base 0.149.0 adds 34 English entries with unchanged runtime v143,
29 behaviors/59 exports and body 16. No UI cursor/draft/connection is saved; only
accepted record fields persist. Paid academic missions remain unfinished. [Contract](docs/CONTENT_PACKS.md#academic-edit-permissions-and-publication)
and [native mapping](docs/evidence/academic-records.md#ms8c3a-academic-edit-kernel).

Type-4 assignments/offers now retain an optional typed record-change objective
with raw record/field names and two fragments. File missions cannot carry that
objective; record missions cannot carry fabricated file identities. Body 17
stores the objective alongside its target computer, Contact terms and captured
claims. Older bodies remain limited to their prior mission types. The codec
does not resolve record names, inspect qualification fields or decide completion.
Selected Lua authoring/evaluation is described below; generated paid academic
jobs remain unfinished. [Storage contract](docs/CONTENT_PACKS.md#record-change-objective-storage)
and [native evidence](docs/evidence/academic-records.md#ms8c4a-record-objective-storage).

The selected missions.record-change Lua provider now evaluates a type-4 claim
against a captured computer bank and objective field. C++ provides scoped exact
reads and validates inputs/outcomes; Lua owns name correction, claim matching,
ASCII folding and the two-fragment predicate. Each query activates a fresh VM
through the public ContentSet API. It cannot edit records or publish rewards,
responses or assignment removal. Base 0.150.0/runtime v144 add this provider and
five read-only hosts for 30 behaviors/60 exports with null schemas. Body 17,
catalogs and numeric patches are unchanged. Authoring and deferred publication
now use the shared mail path below. [Public contract](docs/CONTENT_PACKS.md#selected-record-change-predicate)
and [native evidence](docs/evidence/academic-records.md#ms8c4b1-selected-record-predicate).

Lua can now author type-4 assignments/offers and their typed objectives, details
arguments and known Contact terms through the selected initializer/board APIs.
C++ captures canonical record banks at recipient-delivery preparation, once per
target, and the selected record predicate supplies the outcome. Selected world.mail
owns incomplete replies, shared payment, native -5 Neuromancer score, abandonment
and removal policy. Existing full-world/queue/session guards publish the compound
candidate without modifying records or implicitly saving. Edits after Send are
observed at delivery; edits after preparation reject a stale completion. Known
saved objectives/terms/claims restore without rerunning authoring. Base
0.151.0/runtime v145 require initializer v6, board v3 and mail v6; older API
requirements reject rather than receive hidden compatibility behavior. The 30
behaviors/60 exports and body 17 are unchanged. One English incomplete reply
brings the catalog to 1268 messages at that authoring checkpoint. MS8c5b adds
generation below; MS8c5c verifies its paid UI journey. [Authoring/delivery contract](docs/CONTENT_PACKS.md#authored-and-delivered-record-missions)
and [native evidence](docs/evidence/academic-records.md#ms8c4b2-authored-and-delivered-claims).

MS8c5b enables selected academic generation after population preparation.
missions.generate Lua owns the record-family/subtype draws, bank-order filters,
subject/qualification data, person exclusion, terms and backdating. C++ reads
canonical records/persons and the saved academic role, allocates typed offers,
validates references/text/terms and returns the complete candidate with its RNG.
No record or file bank is edited by academic generation. The role supports
custom computer names/addresses; company naming remains selected world.companies
policy. Unknown roles and unsupported record families produce no offer. Base
0.152.0/runtime v146 require generation v5; body 17 and behavior/export counts
are unchanged. MS8c5c verifies default/custom paid academic play in the existing
Desktop controllers. UI edits retain canonical record identity and credentials;
claims observe those edits at delivery. Saved world/RNG/queue consequences match
across three controlled due boundaries after process/catalog-only restart.
[Generation API](docs/CONTENT_PACKS.md#initial-ordinary-mission-generation) and
[evidence](docs/evidence/academic-records.md#ms8c5b-selected-academic-generation).

MS8d5a extends the same selected generator to the canonical social role.
Lua owns the two exact Personal Status filters, single-record selection without
player rerolls, payment/rating arithmetic, terms, text recipes and backdating.
The C++ social_security_computer observation exposes only the saved canonical
role; existing record_offer/offer_contact publish typed candidates with owned
IDs, text authority and RNG. Generation v6/runtime v156 retire v5, retain three
export signatures and add no save field or second completion path. Base 0.163.0
has 35 providers/70 exports, 37 runtime files and 1352 English messages. Known
worlds/boards/queues are preserved on restore. Paid/recurring social UI acceptance
remains MS8d5b. [Contract](docs/CONTENT_PACKS.md#initial-ordinary-mission-generation)
and [evidence](docs/evidence/social-security.md#ms8d5a-selected-social-generation).

Populated-world Desktop checks exposed complete save encoding on idle security
updates. C++ now encodes that guard when the selected dispatch cursor changes,
before recipients/events run. Actual dispatch retains complete-world validation;
idle publication uses the existing security scope and preserves unrelated state.
Desktop uses the dispatch marker to reserve world-view preflight/publication for
the complete guarded preview. Lua still owns the cursor and gameplay schedule.

## Mission mail prerequisites

The [current admission contract](docs/CONTENT_PACKS.md#automatic-admission)
extends the existing mission board with selected Lua eligibility/upfront payment.
C++ owns stable offer-to-assignment transfer, link grants and checked publication
after board/notification preflight. It retains the SessionState allocation and
publishes no partial payment or assignment. Contact and broader objectives
follow the [mission plan](docs/MISSIONS_PLAN.md).

Selected `world.population.initialize` appends the supported academic cohort after
company preparation, before social preparation and initial mission attempts.
Lua owns names, resource paths, cohort/device declarations and qualification calls.
C++ scopes new object writes,
allocates human IDs and inserts selected academic fields with the staged RNG in
one copied candidate. Known populations skip activation/resources, including
known empty ones. Restore fills missing facts without implicit save. Full native
population/draw order, further record families and NPC simulation remain unfinished.
[The contract](docs/CONTENT_PACKS.md#selected-academic-population) and
[evidence](docs/evidence/academic-records.md#ms8c2b-selected-population) bound this subset.

Selected `world.companies` now owns the supported ordinary company population,
including name resource paths/pools, reuse, numeric choices and credentials.
C++ stages/validates it in the opening candidate and persists raw facts in body
10. The application supplies lazy mounted-resource/mask access; known worlds
reopen without it. Tools without a dataset can leave company state unknown.
This adds no Lua UI host or ordinary target navigation. The
[generation contract](docs/CONTENT_PACKS.md#selected-company-generation) defines
the API and the deliberately incomplete native population.

Selected authentication/security now consume the canonical computer/account
facts, with the initialized-host adapter used only when no canonical record
exists. Authentication owns a copy for the opened session; security descriptions,
route account checks and Password Breaker share that authority. Changed facts
invalidate grants, pending security/login results and password targets rather
than retaining an earlier account table. There is no live account/security
editing API yet. [The contract](docs/CONTENT_PACKS.md#canonical-account-observations)
defines the readonly observations. C++ now maps canonical type-2 targets to
UserID, their four-entry menu and the shared File Server. Company titles use
raw Lua-owned identities through named catalog arguments. Other canonical types
do not inherit a type-2 screen. No new Lua UI host is involved.

Connection admission also runs through selected authentication policy. Lua reads
copied endpoint/company/running/open facts and returns allowed, offline or private.
C++ stages security and the final connection route, then preflights the gateway
error screen/header/map before publication. A rejected route returns to the local
gateway and retires transient security; it never publishes a target grant.
The [connection contract](docs/CONTENT_PACKS.md#connection-admission) records the
native order and the missing initialized-host raw ownership facts.

Selected mail routing now observes canonical company mailbox IDs per query.
C++ copies and bounds the IDs independently of assignments; Lua decides whether
a recipient exists. Removing a job leaves its employer available. The existing
deferred evaluator handles payment/completion once, with captured claims and
atomic queue/world publication. [The routing contract](docs/CONTENT_PACKS.md#canonical-employer-routing)
records the new observations and retained cross-recipient ordering adaptation.

Selected `missions.generate` now owns the supported new-world initial offers,
including actual target Data, terms, names, dates and placement choices. C++
stages and validates file/capacity/order changes, stable IDs, offers and RNG
together before opening publication. Restoring an existing world never replays
its initial generator. The default retains native type weights for 20 attempts
and exposes only executable unencrypted named-file theft; omitted families,
population and warm-up remain explicit differences in the
[evidence](docs/evidence/ordinary-missions.md#ms3-initial-supported-offers).

Scheduled generation, offer expiry and interest share a canonical ordered world-event queue.
Lua chooses attempt contents, cadence and event-aware clock steps; C++ validates
and persists dates/insertion IDs, detaches due prefixes and publishes the complete
world candidate. Target FileBank objects keep stable addresses, while open board
and file pages prepare their replacements before commit. Body 13 derives the
legacy interest view from its queue instead of saving two authorities. The
[pack contract](docs/CONTENT_PACKS.md#scheduled-world-events) and
[native evidence](docs/evidence/ordinary-missions.md#ms5a-scheduled-generation)
record the mutable-head fast-clock behavior, migration phase and omitted events.
Selected `missions.expire` owns offer age and weekly cadence. Its default retains
the strict 30-day boundary and native first-entry exception. C++ validates captured
offer removals, preserves Data/assigned missions/IDs and preflights the board before
publication. [Expiry evidence](docs/evidence/ordinary-missions.md#ms5b-offer-ageing)
separates this from NPC competition and old-log/news cleanup.

Assigned-mission failure now uses the same selected world.mail owner and checked
mail/lifecycle publication as completion. Lua owns rank guards, penalties and
ordered failure notices; C++ captures one assigned ID and canonical raw employer
facts, validates removals and preserves target Data/retired claims/monotonic IDs.
[The failure contract](docs/CONTENT_PACKS.md#assigned-mission-failure-preparation)
records current employer mapping and numeric/text bounds. MissionPane owns
confirmation and captured notification identity; Desktop preflights notifications
and the local close cue before publication, then retires the pane. Preparation
failure retains its controls for explicit retry. No Lua UX host is involved.

This section records T10's implementation sequence. Current Send/world dispatch
is implemented; see the [runtime inventory](docs/runtime-inventory.md#state-and-publication).
Pending-work statements below apply at the named checkpoints.

T10b1's [native recovery](docs/evidence/mission-mail.md) establishes deferred
recipient processing, body-description matching and the test mission's actual
effects. Sending is still unavailable. Body 6 has owned draft Data and displayed
ratings, but no outgoing queues, score totals or world-update cursor. T10b3a adds
those storage fields in body 7; live dispatch remains pending.

T10b2 through T10b4 must add selected Lua mail/mission policy around C++ owned
queues and checked publication. Recipient existence must survive mission removal.
The native claim uses an English description substring; the new claim contract
must preserve that behavior while allowing localized replies and saved drafts
after a locale change. Do not use active translated captions as game identities.

Dispatch must preserve the game's strict world-date update gate and ordered
consumption. Queued Data and the scheduling cursor need explicit standalone
save semantics because native serialization omits attachments and the next-update
date. Mission removal, account/logs, ratings and generated mail publish together.
The test pays zero but still writes a bank log and promotes a fresh agent.
UI navigation and success/new-mail cues stay with the C++ owners. No new API,
schema or behavior is implemented by that recovery checkpoint.

T10b2a now supplies [FileMissionRule](src/game/file_mission.h), the selected
`missions.file-copy` acceptance query and an owned
[MissionClaim](src/game/mission_claim.h). The claim pairs a stable mission ID
with the description captured when composing its body. C++ validates identity,
UTF-8 and metadata bounds; Lua performs exact matching and file acceptance.
Its sole host performs bounded literal-text search; it cannot publish mail,
rewards or world state. Outcome strings
are protocol values, not captions. The [API](docs/CONTENT_PACKS.md#file-mission-acceptance)
defines default and custom behavior and the remaining claim-capture/persistence
work. Base/runtime v112 adds this fourteenth provider; body 6 is unchanged.

T10b2b adds [MailRule](src/game/mail_rule.h) and selected world.mail under
base/runtime v113. It produces canonical mailbox IDs, initial scores and
payment/rating/log/narrative candidates around the selected file evaluator.
The owned input includes native payment status and targetable-link facts; C++
does not infer them from display text. Unsupported branches discard the whole
candidate, including earlier staged effects. Errors retire the owner without
publishing or selecting a default provider.

MailResponse retains its raw sender independently of its displayed From field.
MailText retains typed arguments and one level of producer-authorized references
for employer/rank text. C++ resolves these when presenting a candidate. They are
not yet fields in SessionMessage or the body-6 codec. The next storage slice
must persist these values and claim/score/payment facts before enabling dispatch.

Reuse SessionSecurity's existing shared next-update cursor and selected world
gate. Native computers update before people. New recipient processing must join
that prepared world update; adding an independent mail timer would duplicate its
policy. Retain one head-message attempt per recipient in the deterministic
dispatcher and Lua's live-list scan/removal order within that attempt. T10b3
must bind the candidate to current session/queue identities and publish all of
its effects once. C++ continues to own Send closure and success/new-mail cues.

T10b3a moves deferred references into SessionText so saved messages use the same
formatter as candidates. A reference has its own producer target and typed
arguments; nested references and argument-name collisions reject. Body 7 stores
these recipes, raw response sender, draft claims, optional score/queue state,
mission payment status and nullable host targetability. Queued drafts own their
Data and claim snapshots, independently of current draft edits or bank removal.
Queue/inbox allocation cursors are monotonic and checked against live IDs.

The shared world-update cursor now belongs to SessionState. SessionSecurity
prepares and publishes it with the existing security result, checks it for stale
preparations and restores it from the record. There is no second scheduler.
Transient connection/trace state still resets on restore. Saving queued Data and
the world cursor is a deliberate extension of native serialization.

Older bodies convert structurally without running Lua or writing files. Scores/
queues remain absent, targetability unknown, raw inbox sender empty, references/
claims empty and the cursor zero. Existing single-file missions retain unpaid
status zero. Selected rule preparation must initialize missing facts before live
dispatch; the codec never guesses scores from a rank or targetability from a
caption. T10b3b retains that preparation and checked publication; T10b4 retains
composer capture and Send. Base/runtime v113 and the fifteen rule APIs are unchanged.

T10b3b1 adds [SessionMail](src/game/session_mail.h), selected missing-fact
preparation and GameSession::prepareWorldUpdate. The combined candidate stages
computer/security effects first and one queued head per supported recipient next,
under the existing cursor. Commit binds the complete captured world, allowing
only transport-generation changes, then publishes mail/account/rating/mission/
display changes with security/RNG/cursor changes. The SessionState allocation
stays stable for existing borrowers. Repeated/stale commits reject; failed or
unsupported dispatch leaves the world intact and retires the mail owner.

World-mail-v2 adds the pure targetable(address) query to the existing three
exports. Saved known flags/scores remain authoritative facts across provider
changes; absent values initialize through selected rules without writes or RNG.
Default test-machine protection comes from Ghidra. Custom mailboxes have an
explicit raw-key ordering contract; the native subset currently has one recipient.
Hide effects preserve saved links and map to the shared host display mode.
Base/runtime v114 retains fifteen providers, body 7 and existing numeric patches.

T10b3b2 adopts the combined operation in Desktop before normal HUD/pane updates.
It prepares notification registrations, callbacks, tooltips, arrival cues and an
unpresented frame against the candidate. Existing buttons and callbacks remain
unchanged until acceptance; a dropped preparation restores the registrations.
Button callbacks can allocate before publication and move into place afterward.
This preserves row identity, native arrival/reflow timing and retained callbacks.

An open Finance view validates the candidate account without advancing its poll
clock or changing its visible page. Status validates prospective rating text but
keeps its native entry snapshot until reopened. Completion cues are staged at
quarter gain before commit; their publication precedes notification-arrival cues.
Existing cue-capacity limits reject the whole candidate, leaving it queued.
Sample loading/playback remains best effort in the audio owner, as in native.
A missing WAV does not undo a game result. A caught disconnect prepares its
destination under the same transaction before publishing security and mail.
No prepared frame is presented; the normal Desktop draw clears it first.

The [presentation evidence](docs/evidence/mission-mail.md#t10b3b2-desktop-publication)
records native timing and default/custom, late rollback and save/reload checks.
Queue admission and raw-sender/claim-aware Send remain T10b4. These checks use
authored queues, do not complete the tutorial, and do not satisfy recurring
gameplay acceptance L3. Base/runtime v114, fifteen providers and body 7 are unchanged.

T10b4a captures a mission reply's stable ID and the exact localized description
used in its body. MailPrefill transports this owned claim to MailComposer, which
retains it through visible-draft capture, edits, attachment changes, pane changes
and saved reopen. Clear and a new unrelated email reply remove the prior claims.
Failed prefill preparation leaves the preceding pane and retained draft intact.
SessionDraft::validate shares the existing field/claim/Data bounds between UI
capture and the saved-world validator; body 7 and Lua signatures are unchanged.

Claims do not establish completion. The selected missions.file-copy rule still
checks the actual body for the captured description, including after a locale or
catalog change. A partial reveal or a later edit can therefore remain unmatched.
The [claim evidence](docs/evidence/mission-mail.md#t10b4a-composed-mission-claims)
separates this C++ capture mechanism from Lua acceptance and the pending Send path.
Raw-sender facts/routing and checked admission remain T10b4b/T10b4c.

T10b4b adds a host-free message_sender query to the selected initializer under
session-initialize-v4, base 0.115.0/runtime v115. C++ queries only missing raw
sender fields on initializer-owned messages. Known saved identities survive
provider changes; unsupported references remain explicitly unknown. The query
uses stable message IDs and qualified From/Subject references, independently of
locale. It cannot regenerate the world, consume RNG or write storage. A failed
or invalid result discards the whole candidate.

MailReader now copies the raw sender into Reply's To field while keeping displayed
From and reply framing localizable. Unknown facts show existing failure feedback
and leave the reader/draft usable. The native welcome sender is Uplink public
access system, distinct from the test mission contact internal@Uplink.net.
Neither an unknown sender nor a translated caption supplies a guessed mailbox.
The [sender contract](docs/CONTENT_PACKS.md#raw-sender-facts) and
[evidence](docs/evidence/mission-mail.md#t10b4b-raw-sender-facts-and-reply-routing)
record the default/custom and restore checks. Fifteen providers and body 7 remain;
admission, bounce publication and actual Send are still T10b4c.

L3b3a extends the same selected data provider with host-free computer_name under
session-initialize-v5, base 0.124.0/runtime v123. queryComputerName accepts only an
initializer-owned static name reference, authorizes its catalog key, and queries
the selected provider with that key. Raw names are independent of display labels;
C++ validates the native 63-byte name capacity, UTF-8 and NUL exclusion. Empty
means unknown. No message is manufactured to reuse the narrower message_sender
API. The default knows the bank and Internal Services names. No saved schema or
provider is added. [The contract](docs/CONTENT_PACKS.md#canonical-computer-names)
records the failure/selection boundary; interest publication remains L3b3b.

T10b4c1 adds GameSession::prepareMailSend/commitMailSend around the existing
selected world.mail route/bounce API. A candidate owns its draft, captured
claims/Data and resulting world. Known recipients queue; player delivery and
unknown-recipient bounce are immediate. Commit rechecks the complete captured
world and session owner, allowing only a save-generation change. It publishes
once without replacing the SessionState allocation, advancing the shared cursor
or running recipient evaluation inline. Dropped/failed preparation leaves live
state and files untouched. Expected capacity/unsupported-input failures permit
retry; selected provider errors retain the existing no-fallback retirement.

Missing claim IDs capture the mission description in the composing locale once
at admission. Already captured text survives locale/catalog changes. Lua still
decides body/file acceptance during the later world update. Direct player text
uses the catalog's literal mail.authored wrapper, preserving its bytes as an
argument rather than interpreting user content as a format string. Incoming
player attachments remain unsupported and reject before publication. Body 7,
base/runtime v115 and the fifteen providers are unchanged. See
[the contract](docs/CONTENT_PACKS.md#send-admission) and
[evidence](docs/evidence/mission-mail.md#t10b4c1-checked-mail-admission).
T10b4c2 below connects composer capture, preflight and close.

T10b4c2 connects MailComposer's owned click snapshot to Desktop::sendMail. The
request contains the committed visible captions, claims and Data, including a
partially revealed reply; pending IME text and unrevealed targets are excluded.
C++ coalesces the request and discards it when its owner retires or fails.

Desktop temporarily detaches every composer/picker registration through a
rollback transaction. The shared prepareWorldPresentation path checks proposed
notifications, callbacks, tooltips and rendering before committing mail. Failure
restores the controls and draft, reports existing failure feedback once and
allows editing and explicit retry. A failed selected provider stays retired and
cannot fall back to default routing. Successful publication updates notifications,
destroys the composer without storing its old fields, clears selection and ends
input. Send itself emits no Close or mission-success cue. Immediate mail arrivals
use HUD cues; queued missions retain world-update success-before-arrival order.
Computer-only update commands also recheck pending mail at commit. A command
prepared before Send cannot later consume the shared gate while omitting the
newly admitted recipient; only the combined world operation may publish it.

The [Send evidence](docs/evidence/mission-mail.md#t10b4c2-composer-send)
and [pack contract](docs/CONTENT_PACKS.md#composer-send) record actual copy/Reply/
attachment/Send, default/custom, rejection, locale-change, rollback and restart
checks. Temporary Send-unavailable catalogs retire. Body 7, fifteen providers and
base/runtime v115 remain unchanged. Incoming player attachments, other mission
families and the remaining tutorial/platform/physical gates remain outside this
slice.

## Current C++ and Lua boundary

Lua owns game initialization/data, simulation rules, gameplay timing and
outcomes. C++ owns UI/UX flow and functional mechanisms, including navigation,
menus, focus, presentation timing, animation, UI audio and storage. Rules publish
semantic game consequences; C++ decides how to present them through catalogs.
This accepted decision supersedes the earlier use of replaceable Lua UI flows.

[The L0 ownership audit](docs/script-boundary.md) classifies the 43 baseline
behavior IDs and host surfaces, assigns C++ destinations and identifies two
mixed rules that must be split. L1a through L1d19 retire help, Exit, navigation,
profile UI, startup, public-server pages, registration, gateway selection,
explanation, connection, initial loading, boot and the Desktop header, toolbar,
notifications, both maps, Desktop dialler, gateway layout and Hardware/Memory/Status
panes, Software launcher, Mail reader/composer, Finance and bank menu under
base 0.114.0/runtime v114. All fifteen declared behaviors are game rules/data. Desktop
navigation, autosave, menu music and click feedback now also belong to C++. L2a separates loan terms from the account view; L2b
separates link-removal permission from filtering, scrolling and navigation.
Historical sections below describe their landed contracts, not permission to
extend the legacy UI scripting surface.

T6a2 adds session-owned WorldAuthentication. Selected Lua matches the actual
registered-agent credentials and decides security/operation permissions; C++
validates the connection and publishes a prepared grant once. The current
profile supplies the initialized account subset until remote record banks exist.
Known-code text is prefill data, never the account authority. T6a3's
[RemoteComputerPage](src/app/remote_computer.h) owns the form, keyboard,
caption reveal, native menu movement and permission-based controls in C++.
Desktop preflights the menu, textures, captions and sound queue before committing
the prepared grant. Permission preview accepts a current unpublished grant but
never authorizes an operation. Menu intents recheck the live session permission.
The menu's destination pages and their game operations remain unsupported.

Reference English uses the UserID/Proceed bitmaps. Localized presentation uses
catalog text and a wider panel without baked English, retaining field positions.
Known-code rows parse the stored protocol value, independently of their formatted
caption. Shared LoginInput provides grapheme editing, password masking and SDL
input ownership. All form/menu registrations and callbacks belong to the page;
teardown releases them without retiring the session's authentication rule.

T6b shares that controller as RemoteComputerPage across Internal Services and
the test machine. The latter adds the recovered two-second welcome, Start/Return
to UserID and three-option menu. C++ owns the host-specific page definitions;
selected world.authentication owns its fixed native administrator record and
operation permissions. This initialized-record adapter must be replaced by a
world account model before mutable remote credentials are supported. It does
not grant a second C++ credential authority.

Base 0.101.0/runtime v101 add the canonical operations files.list, logs.read and
console.open without new exports, hosts or saved fields. Nine game providers
remain. The three choices arrive at 333/666/999 ms using the existing movement
mechanism. Page publication remains transactional across welcome, form and menu
failures. Login logs and admin trace initiation/progression are explicit later
dependencies; authenticated menu entry does not establish those effects or
successful file/console/log operations. See [the evidence](docs/evidence/test-machine-entry.md).

Prepared connection changes carry the source route, connection state, session
revision and access epoch. All Desktop connection writers now commit through
GameSession before publishing their prepared views/header. Reconnect, disconnect
and host changes revoke authentication, including reconnect to the same route.
Failed preparation/publication preserves existing access. Grants are transient:
save keeps them live, while successful restore/logoff/reset retires them. Restore
retains the existing standalone policy of disconnecting. No saved fields or
provider state schema change. [The contract](docs/CONTENT_PACKS.md#remote-authentication-and-permissions)
and [evidence](docs/evidence/internal-services-entry.md#session-owned-authentication)
separate native behavior, the supported account adapter and remaining work.

Acceptance now also requires a native-backed recurring game rule whose custom
Lua replacement changes persisted game consequences deterministically across
save/reload, displayed by the existing C++ UI without modification. L3c now
[supplies that bounded proof](docs/evidence/recurring-interest.md) for loan interest
and a capped Lua replacement. It is separate from initialization/clock-only or
UI customization. [STATUS](docs/STATUS.md#open-acceptance-and-reported-defects)
retains the remaining local walkthrough, physical-input and listening checks.

L2b replaces the mixed Links VM with selected world.link-policy. A prepared
session owns WorldLinkPolicy; GameSession prepares and commits validated saved-link
removals independently of UI. Move-only candidates retain the original list and
session revision; stale, foreign, consumed or cancelled commits cannot mutate it.
Links preflights rows/text before commit and owns literal ASCII matching, separate
row/thumb offsets, display cycling and connection intents in C++. UI teardown does
not cancel the game rule. [Evidence](docs/evidence/world-link-policy.md) records
native guards/order, API choices and checks. No UX Lua provider remains.

L2a replaces the mixed account provider with selected bank.loan-terms. A prepared
session owns BankLoanTerms and transfers it only after checked publication.
GameSession::bankLoanRate evaluates whole-percent terms without a page, UI hosts,
clock or RNG. Failures latch that rule until session replacement. C++ BankAccountPage
owns fixed catalogs, immediate/strict polling, Close/Escape and atomic presentation.
Page cancellation does not cancel the session's rule. No interest is charged and
no durable provider state is added. [Evidence](docs/evidence/bank-loan-terms.md)
records the native thresholds, supported stateless API and preparation/restore limits.

L3b1's [BankLoanInterest](src/game/bank_loan_interest.h) activates a selected
bank.loan-interest provider and borrows the same selection's BankLoanTerms.
Lua owns eligibility, extended calculation, notice keys and successor selection;
C++ checks ranges and returns an owned loan/notice/deadline candidate. No game
state is published. Producer references retain localized bank names independently
of raw sender facts. Errors/cancellation latch the rule without fallback. Base
0.123.0/runtime v122 require bank-loan-interest-v2 and its host-free initializer.
Eighteen providers and numeric patches stay fixed. [The API](docs/CONTENT_PACKS.md#l3b1-loan-interest-candidates)
and [native evidence](docs/evidence/loan-interest.md) distinguish default and custom
contracts. Body 9 requires the canonical pending deadline; older records retain
unknown on inspection. Selected preparation seeds only missing state at the next
native monthly 24th at or after current time, with no guessed back-charges.
Known overdue/custom phases survive restart. SessionOpening retains the original
selected bytes for stale publication, avoiding re-encoding older unknown state.
[The persistence contract](docs/CONTENT_PACKS.md#l3b2-persisted-loan-interest-schedule)
distinguishes this standalone seed choice from unverified native registration timing.
L3b3b now retains BankLoanTerms and BankLoanInterest together in SessionSecurity,
the existing shared world owner. Retained world commands keep both alive, and
reset/replacement cancels both before retirement. GameSession::bankLoanRate uses
the same terms instance as interest. Preparation follows computer/recipient work,
then admits strictly overdue events with at most two passes; Lua selects charge,
notice keys and successor. Each pass sees the updated candidate loan. C++ adds
current-date inbox metadata with the canonical bank sender, validates capacity
and prepares the complete world without publication. Commit rechecks the captured
record, owner lifetime and active rules before no-throw loan/inbox/deadline swaps.
Desktop's existing notification/Finance/Status/cue/disconnect preflight accepts or
discards that whole candidate. Account pages retain their native cached poll
cadence. [The live contract](docs/CONTENT_PACKS.md#l3b3b-live-loan-interest) records
errors, order and UI boundaries. L3c now checks the default and capped rule through
four-boundary full-record comparisons with fresh session/VM restores, then two
separate-process resumes against uninterrupted snapshots. Catalog contributors
change displayed text without changing saved facts or gameplay identity. Existing
Desktop bank/account/mail controls show the retained loan and a live fifth charge,
then display it again after restore. The selected stateless rules use the canonical
loan and pending deadline. See
[recurring acceptance](docs/evidence/recurring-interest.md) for checks and limits;
L4 inventory and physical/platform/localization gates remain.
No provider counter is needed; required provider schemas remain unsupported.

L1d19 removes the click configuration VM/export/host/feature. ClickSound preloads
fixed sounds/mouseclick.wav at native quarter gain without ContentSet/VM inputs.
Unavailable samples stay unavailable until a fresh owner retries. ButtonManager
and Frontend retain press order, repeated feedback, passive/keyboard silence,
shared voice limits and accepted-close cancellation. No catalog or gameplay rule
is added. The audio-content CMake target no longer links the content runtime.
[Evidence](docs/evidence/cpp-click-sound.md) records native checks.

L1d18 removes the menu-music VM, command-policy class and two hosts. MenuMusic
owns pending request, enabled state, six-track index and native gain/repeat in
C++ without ContentSet/VM dependency. Resources and AudioOutput retain loading,
owned decoder input, repeat/refill and independent effect/master-gain mechanisms.
Real resource/decode failure closes the owner; cancellation remains scoped and
idempotent. The music probe now takes resource variant/directory only.
[Evidence](docs/evidence/cpp-menu-music.md) records current native reads and limits.

L1d17 removes the autosave VM/export/feature. SessionAutosave is a C++ timer
without a ContentSet or VM dependency. It retains strict whole-second >60 timing,
phase through tick wrap, post-publication start and one-shot cancellation.
Frontend still captures visible state, performs one checked save and rebases after
successful or failed I/O. Restore starts a fresh timer; persisted gameplay and
its selected rules keep their owners. [Evidence](docs/evidence/cpp-autosave.md)
records the native speed-independent boundary and storage adapters.

L1d16 removes the Desktop navigation VM, two exports, 28 hosts and thirteen
navigation/shared UI feature flags. Desktop stages fixed gateway, pane, map, connection,
public/bank and mail/composer routes in C++. Existing captured identities,
mode guards, scoped dialogs, sound publication and component lifetimes remain.
Gateway registrations prepare before replacing the current page. Setup Yes
starts the selected Tutorial task before publishing Links. Setup No opens
Links directly. Base-qualified catalogs preserve localization. [Evidence](docs/evidence/cpp-desktop-navigation.md)
records native routing and retained source adapters.

L1d15 removes the bank-menu VM and four presentation/action hosts. BankMenu owns
five fixed rows, movement and typed navigation intents in C++. Catalogs remain
translatable independently of the retired provider. Complete text/tooltip/image
preparation precedes remote publication; callbacks, modal blocking and scoped
cancellation preserve ownership. Loan terms and Desktop navigation remain
separate. [Evidence](docs/evidence/cpp-bank-menu.md) records the native contract
and supported-account adapter.

L1c8 removes the remaining LoadingSequence VM and presentation hosts. Fixed C++
phases share the digit mechanism while keeping Initial/Gateway timing and audio
differences explicit. Catalog text, staged failure handling, native timer order
and Frontend handoff retain their owners. Downstream tests drive the real
prelude without altering runtime clocks. [Evidence](docs/evidence/cpp-initial-loading.md)
records the recovery and compatibility boundary.

L1c9 removes the boot VM and its presentation/audio hosts. GatewayBoot owns the
fixed download/package/check sequence; Frontend keeps session publication,
completion saves and Desktop preparation. First download text/tooltips preflight
before candidate publication, while later captions remain transactional at their
phase. This preserves failure isolation without an unused script activation path.
[Evidence](docs/evidence/cpp-gateway-boot.md) records the native order and checks.

L1d1 removes the header VM and routing hosts. HudHeader owns speed-button,
pause/resume and logoff intent; simulation timing and checked session logoff
keep their separate owners. Catalog-only translations retain the fixed behavior.
Pause text prepares before speed zero commits, and weak callbacks keep shared
modal/control ownership scoped. [Evidence](docs/evidence/cpp-hud-header.md)
records native input/state contracts and the retained rendering boundary.

L1d2 removes the toolbar VM and hosts. HudToolbar owns fixed staggered movement
and same-button closing, with independent software intent. Catalog preparation,
modal blockers, pending requests and destination acknowledgement keep ownership
scoped. Desktop/pane rules retain their separate consumers. [Evidence](docs/evidence/cpp-hud-toolbar.md)
records native callbacks and movement, including the retained integer-clock limit.

L1d3 removes the notification VM and both UI/sound feature flags. HudNotifications
owns arrival/reflow durations, selected-icon toggle and fixed quarter-gain arrival
cues. Producer-scoped text, publication/identity guards, atomic refresh preflight
and shared playback retain their owners. Message delivery and mission rules remain
separate. [Evidence](docs/evidence/cpp-hud-notifications.md) records the recovered
contract and publication/failure boundary.

L1d4 removes the compact-map VM and hosts. CompactMap owns fixed strict 100-ms
stipple pacing and typed expand/disconnect intents. Frozen text, projection/drawing,
route/publication guards and Desktop's shared phase/boundary handoff retain their
owners. Route/connection mechanisms and world rules remain separate.
[Evidence](docs/evidence/cpp-compact-map.md) records native callbacks/timing and
the retained renderer/clock limits.

L1d5 removes the expanded-map VM and its presentation, snapshot and route-edit
hosts. ExpandedMap owns fixed visibility/color, strict 200-ms pacing, zoom and
map actions in C++. Candidate validation, text/control/audio preflight and atomic
publication remain; Desktop retains connection/mode consumers and shared camera/
phase handoff. Catalog translations preserve action identities and timing.
[Evidence](docs/evidence/cpp-expanded-map.md) records native recovery, snapshot
lifetime differences and retained projection/raster limits.

L1d6 removes the Desktop dialler VM and its ContentSet dependency. Fixed C++
scanning and strict >109-ms pacing publish through the shared PhoneDialler and
bounded cue queue. Preparation failure, pause, cancellation, registration guards
and completion-before-removal retain their boundaries. Desktop keeps connection
and destination consumers. [Evidence](docs/evidence/cpp-desktop-dialler.md) records
fresh native reads/disassembly and the retained integer-clock/audio adapters.

L1d7 removes the gateway-layout VM and presentation hosts. GatewayLayout owns
fixed title/tooltips, read-only hardware occupancy and Close intent in C++.
Frozen catalogs and glyph/image preparation precede registration. Geometry,
intrinsic drawing, ownership and cancellation retain their boundaries; Desktop
keeps map/sibling handoff and close audio. [Evidence](docs/evidence/cpp-gateway-layout.md)
records native UI recovery, displayed bandwidth cap and retained source adapters.

L1d8 removes the hardware VM and formatting/action hosts. HardwarePane owns
read-only totals/caps, ordered/empty list formatting, UI-clock reveal and fixed
Close/View Gateway intents in C++. Base-qualified catalogs, full-target preflight,
transactional caption publication and scoped cancellation retain their contracts.
Desktop keeps metadata, navigation and pane/map handoff; hardware/world rules stay
separate. [Evidence](docs/evidence/cpp-hardware-pane.md) records native recovery,
the retained source-model adapter and checks.

L1d9 removes the memory VM and query/presentation/action hosts. MemoryPane owns
slot/group lookup, first/last outlines, numeric/file captions, hover and Close in
C++. Full-page preparation and transactional snapshot/offset/thumb publication
retain failure isolation. Frozen catalogs, shared controls, paused scrolling and
retained Desktop view state keep their owners. The source model uses empty/program
palettes only; native task targeting and other file types stay unsupported.
[Evidence](docs/evidence/cpp-memory-pane.md) records native reads and adapter limits.

L1d10 removes the status VM and presentation/query/action hosts. StatusPane owns
stored-index label/grade presentation, legal None, 50-ms reveal and Close in C++.
The 28 native labels retain their catalog IDs and exact English; wider indices
fail before publication. Frozen catalogs, full-target preparation, prefix rollback
and scoped lifetime keep their mechanisms. Desktop retains navigation and sibling
handoff; conviction/award state and rating progression remain separate gaps.
[Evidence](docs/evidence/cpp-status-pane.md) records fresh table/function recovery.

L1d11 removes the software-launcher VM and its twelve hosts. SoftwareLauncher
owns grouping, category/version menus, strict hover deadline, motion and cues in
C++. The shared desktop-software-v1 flag still gates legacy Desktop toggling.
Shared staged publication, canonical selection, catalogs, ownership and
failure isolation retain their contracts. The three-title metadata adapter is
temporary; native catalogue recovery needs pack-owned data and a session-model
contract. Tutorial now launches through the Desktop callback described below.
Other task mechanisms and purchases remain separate. [Evidence](docs/evidence/cpp-software-launcher.md)
records native reads, empty-menu behavior and retained ordering/clock adapters.

L1d12 removes the Mail reader VM and its sixteen hosts. MailReader owns fixed
header/body framing, reveal, identity polling and Close/Delete/Reply in C++.
Producer-stamped SessionText, catalogs, staged local-pane publication and composer
handoff retain their owners. The shared desktop-mail-v1 flag still gates legacy
Desktop navigation. Fresh BTree reads show native root/left/right traversal;
byte-sorted codes remain a source adapter pending a native data-order contract.
[Evidence](docs/evidence/cpp-mail-reader.md) records that limit and checked identity,
pause, localization and failure boundaries. Delivery/world rules remain separate.

L1d13 removes the composer VM, five exports and 29 presentation/action hosts.
MailComposer owns fixed framing, Clear/Close/unavailable Send, reply deadlines
and contact/file menus in C++. Shared editing, IME, caption reveal, staged
publication and visible-draft capture retain their mechanisms. The shared
desktop-compose-v1 flag remains for three Desktop navigation hosts. Native
sparse file indices and copied Data remain separate from the retained source
slot/title metadata adapter. [Evidence](docs/evidence/cpp-mail-composer.md)
records native recovery, localization, ownership and failure boundaries.

L1d14 removes the Finance VM, three exports, five hosts and desktop-finance-v1.
FinancePane owns fixed framing, strict integral-second polling, sentinel/delta
presentation and Close/Account intents in C++. The native signed comparison and
32-bit subtraction remain, with unsigned C++ arithmetic avoiding signed overflow.
Frozen catalogs, prepared page publication, view geometry and scoped controls/
dialogs retain their contracts. Desktop keeps positive-speed gating, navigation,
account dial and sibling lifetime. [Evidence](docs/evidence/cpp-finance-pane.md)
records native recovery and the one-account/UI-clock/rendering adapters.

## File model migration

T7a2 replaces SessionSoftware with [FileBank](src/game/file_bank.h), using the
[recovered native contract](docs/evidence/file-banks.md). One gateway bank owns
file metadata, sparse entries, a separate memory map and Formatted history.
Memory reads slots; the launcher and composer scan sparse entry order. Type and
software category come from stored values, not a C++ starting-software rule.

FileData contains canonical title, type, size, encryption/compression levels,
binary32 version and software category. There is no retail payload buffer.
Bank-local monotonically increasing IDs survive save/restore and hole reuse;
references must also retain their owning bank/session revision. Lookup pointers
borrow entries only until the bank changes. Indices, memory
positions, translated captions and canonical titles are not instance handles.
Format retains capacity and the ID counter. Ordinary insertion uses first-fit
placement without growth. Randomized insertion/relayout remains unimplemented
until its callers and session-RNG policy are recovered.

T9a1 adds [fileServerRows](src/ui/file_server_rows.h), a C++ presentation
projection that scans validated memory order into file/free runs. Results carry
optional bank-local FileIds and memory ranges, without storing borrowed pointers
or sorting by title/file index. Unmapped zero-sized entries have no displayed
row. A future view must rebuild after bank changes and qualify targeting with
bank/session identity. [Native evidence](docs/evidence/file-server.md) covers
the page, scrollbar and mixed firewall/target/log path. The actual authorized
page, catalogs and target handoff remain T9a2; no Lua API or save change is added.

T9a2a extends the existing selected WorldSecurity with the read-only
fileTargetAllowed(SecurityComputer) query, exposed as file_target_allowed() in
world-security-v4. Lua owns the active type-2 firewall predicate. The invocation
borrows a validated computer snapshot; its getters are phase-checked, with no
RNG, account, route, numeric or publication hosts. Errors/cancellation retire the
provider without fallback. C++ target integrity and presentation remain T9a2b.
This changes base/runtime to 0.110.0/v110, including replacement declarations and
exact dependency pins, without changing twelve providers or body-6 records.
See [the contract](docs/CONTENT_PACKS.md#file-target-permission) and
[native mapping](docs/evidence/file-server.md#t9a2a-selected-file-target-permission).

T9a2b's [FileServerPage](src/app/file_server_page.h) opens the authorized test
bank, formats real file/free rows, manages fifteen-row scrolling and returns to
the remote menu on Close/Escape. Its callbacks bind a weak owner and display
generation; bank/offset changes replace row registrations. A grant epoch also
invalidates a stale page after reconnecting with identical account values.
[SessionFileTarget](src/game/session_file_target.h) separates permission and
presentation preflight from checked target publication. It captures the actual
bank, selected task and grant/security/session identities, then rechecks them
before ending a supported ignored target. No file is copied or fabricated.
The v4 Lua firewall query remains the sole eligibility rule; C++ owns target
integrity and the modal. Native access logs remain unsupported; the copier
integration is described below.
Sixteen remote.files catalog entries cover labels/templates and native filename
aliases. Runtime/base v110, twelve providers, gameplay identity and body 6 stay
unchanged. [The pack guide](docs/CONTENT_PACKS.md#authorized-remote-file-server)
records clipping, aliases and the deliberate typed-pointer adaptation.

T9b1 adds [FileCopierRule](src/game/file_copier.h), a selected pure candidate
rule for native copy phases, required/completed work and semantic source/store/
attach/reset/retire outcomes. Lua owns the bandwidth cap, work arithmetic and
state decisions. C++ validates bounded facts, scoped host use and effect
capabilities; the rule cannot publish a bank. Native copying retains a source
reference until destination targeting, when Data is cloned. A task must not
replace that with an early downloaded snapshot. T9b2 supplies the task/view
integration below; T9c publishes bank placement and T10 mail effects remain pending.
[The contract](docs/CONTENT_PACKS.md#file-copier-rule) and
[evidence](docs/evidence/file-copier.md) separate these responsibilities.
Base 0.111.0/runtime v111 add file-copier-v1, with thirteen providers and a fast
copy replacement example. Body 6 and transient save/load policy stay unchanged.
This transient work rule does not satisfy L3.

MS8a1 adds [FileDeleterRule](src/game/file_deleter.h) as a selected work-cost and
progress/delete-candidate owner. Lua owns the nine-unit default and completion
decision. C++ validates bounded results and provider lifetime; the rule cannot
write a bank or own task phases/UI. Each export uses a fresh VM. Base 0.139.0/
runtime v136 add one behavior and two exports, for 24/52 with null schemas.
Record body 13 and catalogs are unchanged. Task, view and deletion-mission
integration remain pending. [The contract](docs/CONTENT_PACKS.md#file-deleter-work-rule)
and [native evidence](docs/evidence/file-deleter.md) distinguish these prerequisites.

MS8a2 connects [FileDeleterTask](src/game/file_deleter_task.cpp) to installed
software, the shared [file-target command](src/game/session_file_target.h) and
[FileToolWindow](src/ui/file_tool_window.h). The C++ task owns phases, source
identity and checked removal; selected Lua retains cost/progress/delete policy.
Desktop preflights Memory/File Server and the next tool caption before bank
publication. Copier and Deleter share rendering/motion through separate adapters.
Input time anchors movement, including after idle gaps. No task state is saved;
the resulting bank persists under body 13. Base 0.140.0 adds six UI catalogs
without changing runtime v136 or its 24 behaviors/52 exports. Deletion-mission
generation/completion remain separate work. [Contract](docs/CONTENT_PACKS.md#file-deleter-task-and-window).

MS8a3a adds [FileDeleteMissionRule](src/game/file_delete_mission.h). C++ captures
named-file existence in the canonical target bank at deferred mail processing;
selected Lua owns the claim predicate and type-2 payment/rating/retry/failure
policy. The shared checked mail path publishes once after full-record revalidation,
so target replacement after preparation cannot inherit a completion. Unknown bank
data stays distinct from absence. Lua can author type-2 initial assignments and
board offers, while default generation remains gated for the next slice. Body 14
expands mission validation to types 1/2; bodies 1..13 remain type-1-only. Base
0.141.0/runtime v137 add the selected predicate and world-mail-v5, for 25 behaviors/
53 exports with null schemas. [Contract](docs/CONTENT_PACKS.md#named-file-deletion-missions)
and [evidence](docs/evidence/file-deleter.md#ms8a3a-named-file-claims).

MS8a3b extends the same [generation mechanism](src/game/mission_generation.cpp)
with an explicit Lua-chosen objective type. Selected missions.generate owns mixed
single-file theft/deletion attempts, numeric conversions, terms, placement and
cadence. C++ validates the supported type-1/2 payload and creates its Data/offer
atomically. mission-generation-v3 retires the implicit-type v2 host; base 0.142.0/
runtime v138 retain 25 behaviors/53 exports, null schemas and body 14. Known
saved worlds do not replay initialization. Five new English catalogs own native
deletion terms. [Contract](docs/CONTENT_PACKS.md#initial-ordinary-mission-generation)
and [numeric/native scope](docs/evidence/file-deleter.md#ms8a3b-generated-deletion-missions).

MS8b1 adds [DecrypterRule](src/game/decrypter.h) as a selected work/outcome
owner. Lua chooses required work, per-unit version arithmetic and level outcome;
C++ validates scoped bounded candidates without bank, phase or UI mutation.
Fresh VMs prevent hidden query state. Native crossing-unit overshoot and
fractional zero increments are retained. Base 0.143.0/runtime v139 add one
behavior/two exports, for 26/55 with null schemas; catalogs and body 14 remain.
Task/window and encrypted theft integration are separate work. [Contract](docs/CONTENT_PACKS.md#decrypter-work-rule)
and [evidence](docs/evidence/decrypter.md).

MS8b2 connects that rule to [DecrypterTask](src/game/decrypter_task.cpp) and the
shared file-tool window. C++ owns native phases, visibility, targeting, motion,
cancellation and checked encryption-field publication. Lua observes the current
same-ID encryption level on each work tick; a replacement cannot inherit work.
Captions and affected bank views prepare before publication. Canonical encryption
already persists under body 14; transient tasks do not. Base 0.144.0 adds seven
plain English messages, with unchanged runtime v139 and 26 behaviors/55 exports.
Local default/custom task/UI/restart and affected shared-window checks pass.
Encrypted theft generation remains gated until MS8b3. [Contract](docs/CONTENT_PACKS.md#decrypter-work-rule)
and [native mapping](docs/evidence/decrypter.md#ms8b2-task-and-window).

MS8b3 extends selected missions.generate through mission-generation-v4 with an
explicit encryption field in file_offer. Lua owns the native normal draw, cap
and brief selection; C++ validates and publishes the Data/offer/ID/RNG candidate
together. v3 is retired. The default no longer discards encrypted named-file
jobs. Base 0.145.0/runtime v140 add two ICU briefs, for 1,232 English messages;
26 behaviors/55 exports and body 14 remain unchanged. The deletion task now
checks FileId between ticks while retaining full metadata checks across
publication, so legitimate decryption no longer cancels deletion. Independent
generation, expiry, catalog and affected deletion-task checks pass. Paid default/
custom board/copy/decrypt/mail/UI outcomes and exact fresh-process restoration
are checked case-wise, including selected recurring continuation. [Contract](docs/CONTENT_PACKS.md#initial-ordinary-mission-generation)
and [native mapping](docs/evidence/decrypter.md#ms8b3-generated-encrypted-theft).

T9b2b connects the rule to the session-owned
[FileCopierTask](src/game/file_copier_task.cpp) and
[FileToolWindow](src/ui/file_tool_window.h). Software admission copies the
resolved gateway definition catalog; each source target uses the current gateway
name/modem. The task retains the remote bank's host identity and memory slot,
not an early cloned file or a UI pointer. Target preparation uses a fresh
selected rule and publishes it only after scope/presentation checks. CPU dispatch
passes visibility and connection facts to Lua, including hidden tasks. C++ owns
captions, one current movement, conditional pickup and signed progress rendering.
Progress uses the recovered binary80 order, including the masked x87 signed
integer-indefinite result for zero required work. Drawing normalizes/clips a
negative width without overflowing native-sized coordinates. Localized captions
retain their shaped frame while a new caption is prepared; reveal advances whole
graphemes. Neither decision introduces a Lua presentation host.
Recreation preserves game counters but resets caption/width as native does.
T9c adds checked bank publication below; mail attachments remain T10.
Seven file-copier.ui catalog entries add no VM host or saved state. Base/runtime
v114, fifteen providers and body 7 remain current; this does not satisfy L3.

T9c1 extends [SessionFileTarget](src/game/session_file_target.h) to gateway slots
and remote banks, with one commit path and a read-only proposed bank for view
preflight. Remote targets retain grant/security/route/firewall checks. Local
memory targets do not borrow a remote grant; any occupied block can select its
file. A ready copier resolves its retained source slot and clones the current
metadata into a candidate destination. Lua decides whether to store; C++ checks
placement, new bank-scoped identity and whole-session integrity. Commit rechecks
the task, source, destination and view before no-throw bank/state publication.
Full/occupied/outside placements retain readiness; stale commands cannot insert
or consume a different file. A subsequent visible Tick resets the stored phase.

Memory preflights the proposed labels/glyphs, then publishes its cached page
with the accepted bank. FileServerPage preflights proposed rows and any newly
needed scrollbar assets; normal bank-change detection rebuilds its controls.
These UI owners never choose a game outcome or clone a downloaded buffer. Store
failure preserves the bank and source; native rejected-clone leaks are replaced
with RAII. Copied metadata persists through existing body-6 storage; reload drops
the transient copier. There is no new Lua host, catalog or save field. Chapter-two
tutorial observation/acceptance remains with T11; this does not satisfy L3.

T10a verifies Mission Reply and the existing C++ file picker against a file
actually stored by File Copier. T7a2 already supplies sparse-index traversal,
first-current-title matching and owned FileData attachments; no parallel owner
is added. Attachment publication captures committed fields and preflights its
label. Deleting the gateway source does not invalidate the draft copy, and body-6
storage preserves it. Native Message persistence omits Data; standalone saved
draft copies remain the documented extension. Sending/evaluation remains T10b.

Selected session.initialize now requires session-initialize-v3 and declares full
initial values through gateway_file. C++ owns checked storage/publication; Lua
owns definitions and categories. The three known software captions retain their
catalog IDs. Additional titles display their canonical value; a general
catalog-backed file-label mapping remains future content work. No UX Lua rule
is introduced. Base 0.103.0/runtime v103 add the separate remote-file phase below.

HESESS01 now writes body version 5. Its gateway.files stores entries including
trailing holes, the memory map, Formatted and next_id. Draft attachments store
an owned FileData copy or null. This draft persistence is a standalone extension:
native Message serialization omits attached Data. Source deletion cannot change
an already composed attachment. Missing-title selection retains its prior copy.

Version-1 records convert without writes, rule activation, RNG draws or delivery.
Valid title/version/occupied slots survive. Missing fields become type 2,
encryption/compression 0 and category 1 for File_Copier/File_Deleter, 10 for
Tutorial, otherwise explicitly unknown category 0. Historical native indices
cannot be recovered: indices and IDs follow ascending old memory-slot order.
IDs begin at 1 and Formatted starts false because version 1 stored no history.
An occupied legacy attachment slot becomes a value copy; an unused in-range
slot becomes null, matching its old display. Malformed old fields still reject.
Normal checked save writes the new version using the existing generation/two-slot
publication mechanism. Older engines cannot read version 4.

Storage bounds remain deliberate engine limits: 256 sparse entries, 65,536 memory
slots, UTF-8 titles of 1..63 bytes, nonnegative int32 metadata, size 0..65,536,
and finite positive versions through 1000. Checked restoration requires each
nonempty file to occupy a contiguous run of its declared size. Zero-size values
have an entry and no mapped slot; explicit nonnegative placement is valid even
outside capacity, while automatic placement needs a candidate start. No file,
map or ID mutation occurs on placement/capacity failure.

T7a3 adds an optional owned bank per remote SessionHost and an engine-owned
remoteFilesInitialized marker. Null means unmodeled data; an initialized empty
bank is a real persisted bank. Localhost cannot own another bank. Host/session
identity qualifies bank-local file IDs. The marker preserves deliberate custom
null/empty choices across content changes and restore.

[prepareRemoteFiles](src/game/session_files.h) activates the existing selected
initializer's initialize_files() -> nil in a fresh context with only has_host,
remote_bank and remote_file. Lua declares definitions; C++ checks ownership,
bounds and placement in a copied candidate. Existing banks cannot be overwritten
or resized through this phase. Gateway mutation, general world generation and RNG are unavailable.
The default declares native test-machine metadata when that host exists; it does
not generate an absent computer in an older custom world.

New sessions run the file phase after world/date/delivery initialization. Older
version-1/2 records decode with the marker false and remote banks null, without
running rules. Session preparation then performs only the file phase, retaining
the pre-upgrade snapshot for stale-storage checks. No initialization/delivery
replay, RNG draw, generation advance or forced save occurs. A failed phase leaves
stored files and live owners unchanged. A false marker can coexist with an
existing bank during upgrade; even then a present empty/deleted bank stays intact.
Normal save persists version 5 with the resulting banks and marker. Future file-
content changes need an explicit migration, not automatic refill on selection.
See [the public contract](docs/CONTENT_PACKS.md#remote-banks-and-one-time-file-initialization).

Remote file-server presentation, live file operations and randomized placement
are still later slices. This initialized world data does not satisfy
the recurring-gameplay/save/restart acceptance gate.

## Software market boundary

T7b2 implements [SoftwareMarket](src/game/software_market.h) as a session-owned
selected Lua rule. It freezes the full native catalogue during preparation and
owns prices, prerequisites and semantic outcomes. The
[public API](docs/CONTENT_PACKS.md#software-market-contract) defines replacement
contracts, declaration bounds and failure retirement. No UI hosts are added.

GameSession prepares a move-only purchase with item/HUD, debit and saved log in
candidate state. Commit rechecks current software.purchase authorization,
content/session/access identity, date and unchanged account/gateway, validates
the resulting live world, then swaps only the purchased fields. Presentation
must preflight before commit. Save generation and unrelated world state remain
live. A failed or stale purchase cannot publish any of its effects.

Canonical gateway.upgrades strings are the single HUD authority; repeated
purchases charge again without duplicate ownership. FileBank supplies first-fit
placement and durable instance IDs. The immutable catalogue refreshes on session
preparation, never by refilling inventory. Offer IDs, numeric versions, canonical
titles, captions and file handles remain distinct.

Record version 4 adds immutable account purchase logs with native date/source/
owner/type/suspicious/description fields. Description is a producer-stamped
SessionText; the native record has no amount. Versions 1/2/3 convert with an empty
log, preserving unrelated state without rules or writes. The current one-account
adapter rejects unsupported negative-balance effects. Native aggregate/current-
account charging, overdraft fines and mutable/original log tools remain queued.
[Evidence](docs/evidence/software-market.md) distinguishes that supported subset
from full banking.

T7b3 adds [SoftwareMarketPage](src/app/software_market_page.h), embedded in Desktop
through the authenticated Software upgrades menu. C++ owns selection, version and
scroll controls, descriptions, feedback, audio and return to the current host menu.
It preflights the proposed feedback and balance-dependent rows before committing
a purchase. Failed entry retains the accepted menu; failed purchase retains the
page and world and permits Exit. Weak callbacks and scoped registrations prevent
retired pages from purchasing. No new Lua host or provider is introduced.

The launcher resolves installed titles through the selected catalogue's authorized
name IDs. Canonical titles still identify files/tasks. Localized program rows
expand to measured text within the logical screen; oversized text rejects before
publication. Reference English geometry stays native. Market paragraphs wrap and
clip inside the details panel; single-line market labels retain complete UTF-8
captions and clip horizontal overflow. Translated action buttons use a wider field.
Memory refreshes from the bank and Finance retains its existing polling cadence.
Base 0.104.0/runtime v104, gameplay identity and record version 4 stay unchanged.
Purchased tools remain unrunnable until their task slices; this does not finish
chapter two or the recurring-gameplay acceptance.

## Tutorial gameplay

All three native tutorial chapters and the supported test hack are implemented.
[STATUS](docs/STATUS.md) records verified scope and remaining acceptance.
Lua owns the lesson graph, observations that satisfy objectives, retries,
instructional catalog IDs and the underlying task/security/mission game rules.
C++ owns the daemon view, semantic hint presentation, input/navigation, checked
task/file/session operations and deterministic dispatch. This does not add
general UI scripting hosts or move native game policy into a tutorial C++ class.

T1a records every native step, string, flag and predicate in the
[transition ledger](docs/evidence/tutorial-transitions.md). Each tutorial owns its
lesson hints, including cleanup when Close removes the task. [T1b](docs/evidence/tutorial-task-lifecycle.md) establishes
paused, ordered 100-ms CPU scheduling and transient native task lifetime.

T2b implements the selected tutorial.progression rule for chapter 1 in
[TutorialProgression](src/game/tutorial_progression.h) and
[base Lua](packs/org.hackerelite.base/scripts/tutorial.lua). Lua owns the lesson
graph, predicates, inherited eligibility/latch state, entry redirects and narrative
IDs. C++ supplies typed pane/map observations and the first actual mail/mission
semantic references. It owns bounded staging, provider/catalog authority,
session identity and failure/cancellation integrity, with no presentation hosts.
The [pack contract](docs/CONTENT_PACKS.md#tutorial-progression-chapter-1) defines
the primitive signature, two semantic outcome hosts and opaque transient token.

The game-owned context borrows the ContentSet and GameSession. Saving preserves
it; reset/republication retires it, and fresh construction/recreation restarts
at 1.1. Tutorial state never enters records. T3a3a below now supplies registry
ownership, headless CPU dispatch, launch admission and drop-on-load destruction.
T3b1 below supplies Desktop clock/observations and a visible replay daemon.
T3a3b1 adds CPU rows and priority controls. T3a3b restores missing task views.
Gateway Yes uses the same direct launch as `--run-tutorial`. The Software menu
passes a canonical installed title/version through its C++ owner callback.
Desktop calls GameSession::runInstalledSoftware, attaches the task window and
CPU row, then publishes the launch cue. The selected Lua providers own the
resulting tutorial lesson and CPU allocation.
Base 0.96.0/runtime v96 version the new provider/API, while save fields/formats
remain fixed. v95 saves reject unchanged. Catalog-only contributions preserve
gameplay identity. [Evidence](docs/evidence/tutorial-progression.md) records the
native mapping and headless checks, including the custom objective/narrative.
Durable provider/world state, software catalogue, authentication, tracing, file
transfer and mission dispatch remain dependencies. Enhanced task resume requires
an explicitly versioned extension. This slice does not satisfy L3 or tutorial
interactive/platform acceptance.

T5a checks chapter one through real Desktop panes from restored entry and
Gateway Yes, plus a separately selected custom Tutorial through Software.
Optional retail replay reads external resources while keeping profiles in a
temporary directory. The default replay uses authored fixtures and checks
missing/deleted mail and mission branches. [Acceptance evidence](docs/evidence/tutorial-chapter-one.md)
records the native Links-row occlusion of map Close and the retained T5b
physical walkthrough gate. Setter recovery corrected the first-mail argument
from subject.key to from.key under tutorial-progression-v3/base 0.99.0/runtime
v99. Default Lua compares the sender reference; C++ supplies the actual value.
Independent sender, subject and translated-sender checks cover that distinction.
The primitive signature and saved world format remain fixed. v1/v2 manifest
requirements retire; supported older worlds reopen with fresh selected rules.

## Tutorial replay and daemon

`--run-tutorial` is a one-shot Frontend request, consumed after a valid restored
or newly booted Desktop is published. It uses GameSession::startTutorial, the
direct Script43-style path without an installed-file check. It never rewrites
the agent or persists the request. A failed launch reports an error and cleans
up its new task when the selected CPU registry permits removal; it does not
silently retry or call a default provider. The entire launch is not a rollback
transaction for earlier task-allocation callbacks.

[TutorialDaemon](src/ui/tutorial_daemon.h) borrows the session/content and owns
only controls, caption reveal, chapter-menu presentation and pointer following.
Weak callbacks check revision, active registry and task identity. Next latches
Continue without ticking; Skip and all three chapter selections use the selected
rule. Close removes the task. Retiring
a view removes its controls and cancels reveal. Desktop retires these views
before destroying their borrowed UI services.

Desktop supplies actual local-pane/map observations and samples SDL_GetTicks
through TaskClock. It consumes intents before the shared dispatch and displays
outcomes afterward. There is no tutorial timer or presentation Lua host.
Dragging uses logical pointer coordinates even over blank canvas; leaving the
viewport clears them. Selected views are drawn and hit-tested last, with modal
dialogs above them. Positive game speed gates pointer following/right-release
selection clearing, while caption reveal uses the presentation clock.

`TaskWindowMovement` provides C++ gesture state
for movable task views. Tutorial keeps native title-click pickup/right-release
drop and also supports held title drag with a preserved grab point. Desktop
captures that gesture's motion/left release through ButtonManager's TrackOnly
routing, so dropping over another control cannot activate it. The view moves its
whole control/text group and cancels held drag on pause, focus loss or a modal.
MessageBox retains fixed native placement and title-to-dismiss behavior. This
is a C++ UI extension with transient position state. See
[the movement evidence](docs/evidence/task-window-movement.md).

Reference English retains native five-control geometry, disabled-Next feedback,
gradient and recovered reveal durations. Localized narrative panels can grow
from 50 to 200 pixels using measured line metrics; Next follows the bottom.
Single-line controls clip expansion. Text beyond the bounded panel fails with
visible feedback. This adapter and the pending CPU controls,
normal launch routing and mission pane are explicit in
[the evidence](docs/evidence/tutorial-replay.md).
Catalog-only additions preserve base 0.97.0/runtime v97, all eight providers,
script/binding bytes, gameplay identity and existing save formats.

## Mission board

T12a1b implements the data boundary recovered in
[the mission-board evidence](docs/evidence/mission-board.md). SessionState owns an
optional available bank, separate from assigned missions. Offers retain creation
date, public details, minimum viewing rank and automatic-accept rank beside the
supported type-1 mission payload. Lua emission order is retained. Public and
assigned instructions use separate producer-authorized SessionText recipes.

The selected `org.hackerelite.base:missions.board` provider supplies missing data
and a pure visibility decision under mission-board-v1. C++ allocates stable IDs,
validates candidates and serializes the bank in body 8. A saved cursor reserves
assigned, offered and draft/queued claim identities, including retired IDs. Bodies
1..7 decode with unknown board state. Selected session preparation fills it in
memory; inspection never invokes Lua or writes files. Known banks never rerun the
initializer, even after provider changes.

The default explicitly declares an empty bank for the supported world subset and
uses the native inclusive rank comparison. That empty subset does not reproduce
native NewGame mission generation. The public replacement example supplies two
authored offers and a different threshold through the same activation API. See
[the implemented API](docs/CONTENT_PACKS.md#mission-board-data-and-visibility).
Base 0.118.0/runtime v118 has sixteen game providers; session-initialize-v4 is
unchanged. No RNG, filesystem or UI capability is exposed by the new hosts.

T12a1c binds one MissionBoardRule to each prepared GameSession and adds the
[authenticated C++ page](src/app/mission_board_page.h). Entry requires the current
Internal Services connection, principal and ListMissions permission. Each offer
query uses its live stable ID and current Uplink rank. The page owns 26 row slots,
native dates/colors, the separate 12-item scrollbar window, two-second public
caption reveal and Exit/Escape return. Prepared controls/text/rendering precede
Desktop replacement; failures retain the prior menu or selected page. Stale
session/access epochs disable callbacks. Rank/bank changes refresh the view;
removing an offer clears its selection rather than selecting its replacement.
Accept/Contact with no selection do nothing; with a selection they report the
unsupported operation without changing world state.

SessionText formatting now also returns its CatalogSelection so the view can
shape the actual resolved language/provider while retaining typed arguments and
leaf references. This preserves the string-only helper's existing validation.
New UI catalogs do not change the Lua surface, base/runtime v118, sixteen-provider
selection, numeric contract or body 8. T12b supplies chapter-three observations/
progression; acceptance transfer and native startup/recurring generation remain
separate work.

## Tutorial button hints

T11a's [chapter-two boundary](docs/evidence/tutorial-chapter-two.md) maps the
remaining native observations to the current session/task/view owners. T11b adds
bounded read-only snapshot queries under tutorial-progression-v4 and base/runtime
v116. C++ captures accepted connection, route, file/task metadata and published
page/launcher/live-attachment facts once per invocation. Lua chooses identities,
thresholds, first matches and objectives. No credentials, mutation or live handles
are exposed; index/query errors retire without publishing. The default still
runs chapter one at that checkpoint. T11c extends the same selected Lua provider
and C++ daemon to chapter two under v5/base/runtime v117. Lua owns its 75 entry/
predicate branches, inherited flags and retries; C++ dispatches select-hack and
owns reveal durations and six new semantic hint bindings. Its native third-row
hint stays index-based. Send narration observes composer closure, while selected
mail/mission rules retain the actual result. No new provider/host/save field is
added. [The contract](docs/CONTENT_PACKS.md#chapter-two-progression) keeps T11d's
whole-hack acceptance separate from policy/daemon checks.
Committed file possession, live composer attachment and deferred mission success
are separate observations/results. No second tutorial scheduler or UI Lua host
is introduced. T11d's [whole-hack driver](tests/tutorial_hack.cpp) now checks these
boundaries through actual C++ controls and the selected session clock. It performs
both purchases, direct caught disconnection, the prescribed bounced intrusion,
copier/Memory placement and composer Send before independently observing the
deferred mission result. Default/pseudo/custom-market runs retain committed
consequences across save/restore while Tutorial restarts at chapter one.
No engine API, provider, catalog or saved field changes in that acceptance slice.
Physical input/listening and native raster/platform parity remain separate.

The selected Lua lesson can emit `hint(target)` through `tutorial-progression-v6`.
TutorialDaemon binds the result to the current controls. Weak registrations let
the halo follow movement and expire on retirement, even when a later control
reuses a name. Desktop draws the shared two-second, three-pixel halo behind its
controls. Rendering owns its clock and the layer accepts no input. A lesson
transition or task teardown clears that owner's hints. Hints landed in v98 and
retain their mechanisms in the corrected v99 sender binding.
See [native evidence](docs/evidence/tutorial-hints.md).

## Shared transient tasks

T3a3a adds [TaskRegistry](src/game/task_registry.h), prepared alongside the other
session rules before storage/publication. Successful publication cancels the old
registry and transfers the empty new owner. Failed preparation/publication keeps
live tasks. Save preserves them; reset, successful restore/logoff and destruction
cancel all payloads. No task, clock, handle or Tutorial cursor enters save records.

Each handle carries a process-unique registry identity and increasing instance
number. Names may repeat; first-name lookup retains list order. Removal clears
that selected handle, and a new registry can never accept an old one. Payloads
have unique ownership inside entries. The registry and active dispatch share
the current entry only while a callback might remove it. GameSession similarly
retains its registry during update, allowing a callback to reset the session
without destroying its own stack. The caller keeps GameSession alive throughout.

T9b2a preserves native last-target ownership in this C++ registry. A successful
typed target calls completeTarget with the selected live handle. This records
the origin and clears selection. isLastTarget is true only while that origin
is live, its registry is active and no task has been selected since completion.
Explicit selection clears completion eligibility. Explicit deselection records
the previous selection, so dropping an already empty selection also cancels
pending pickup. Removal/cancellation invalidates retained handles. Remote bank
targets and surviving Password Breaker targets now use completion instead of
manual deselection. This transient UI state is neither saved nor exposed to Lua.
[Native evidence](docs/evidence/file-copier.md#t9b2a-last-target-ownership)
records the contract. File Copier uses it in T9b2b's C++ view above.

The selected Lua CPU policy supplies all allocation, cadence and work candidates.
The C++ dispatcher visits a live list by increasing index. Callback removal may
therefore skip a shifted entry, as native does; appended entries may run later
in the same cycle. The 256-entry bound also bounds traversal. Each task sees its
stored accumulated work before one Tick; only the same surviving handle receives
the remainder. A later task sees current priorities after earlier callbacks.
No batch precomputation, per-unit Tutorial loop or second scheduler is added.

TaskClock supplies monotonic uint32 samples before evaluation and after a due
dispatch, including an empty list. The clock adapter preserves wrap and paused
elapsed time, saturates the uint32 interval and rebases ambiguous backward/half-
range jumps without granting work. Lua chooses due/budget; C++ consumes the
timestamp once after dispatch. A callback failure removes that task and reports
once; surviving tasks resume at the next due boundary. CPU-provider failure
freezes dispatch without fallback. Post-dispatch clock failure also freezes it,
preventing already committed callbacks from replaying. Reentrant update rejects.
Frozen registries reject Tutorial intents and new launches before rule execution.

GameSession starts a selected Tutorial context through either the direct native
Script43 path or live installed-title/finite exact-float-version admission.
Unsupported tools return unavailable. Task construction is a C++ capability;
software catalogue/pricing remain later Lua work. Each task has an independent
transient TutorialProgression. C++ UI intents cannot inject Tick. Shared dispatch
supplies typed observations and ignores units for Tutorial's one-transition rule.
Selected content and GameSession outlive launched Tutorial contexts.

Base 0.97.0/runtime v97, all eight scripts/providers, bindings and saved formats
remain fixed; existing v97 saves still load unchanged. Default/custom registry
and session contracts run headlessly. [Evidence](docs/evidence/task-registry.md)
records native order, safety adapters and checks. T3b1 supplies Desktop clock/
observation wiring and daemon selection/movement. T3a3b1 presents the ordered
registry in [HudCpu](src/ui/hud_cpu.h). Rows retain their controls while a task
stays at the same index. Priority arrows issue handle-based requests to
Desktop, which delegates allocation to the session's selected policy. C++ owns
the 500 ms resize and the first-row hint target. Desktop uses the same handles
to reopen a missing view on row click and attach views when rebuilt around a
live session. Tutorial recreation invokes the selected rule with `recreate`
after preparing controls. A visible daemon retains its current lesson and
position. See [CPU row evidence](docs/evidence/hud-cpu.md#running-task-rows)
and [task view evidence](docs/evidence/tutorial-task-lifecycle.md#standalone-task-view-recreation).
This does not establish L3's durable recurring-rule/restart acceptance.

## Trace Tracker observer

T8b3 adds [TraceTrackerState](src/game/trace_tracker.h) and a session-owned C++
task for purchased Trace_Tracker versions 1..4. It reads accepted SessionSecurity
after world updates and never drives tracing or game RNG. The shared selected
CPU policy still decides cadence/work. A hidden view, pause or zero allocation
stops observer Tick; closing removes only that task. Save keeps live tasks;
restore drops them and tracing while retaining purchased inventory.

GameSession borrows the caller's TaskClock only during updateTasks, under a
scoped reset/reentrancy guard. The observer uses separate reads at recovered
prediction/beep/caption sites. Its value state extends uint32 clock rollover,
rejects ambiguous backwards/large gaps and rejects predictions outside native
signed-32 millisecond range. These bounds prevent integer overflow without
changing Lua's game-date trace schedule. Failed presentation candidates do not
publish observer state or sound. Registry failure handling retires the payload.

[TraceTrackerWindow](src/ui/trace_tracker_window.h) borrows the Desktop services
and owns weak callbacks, bitmap/glyph caches and prepared caption/audio commits.
The task retains mute/prediction across window destruction and recreation;
Desktop's CPU-row Show reattaches its missing view. The passive display cannot
select a target or drag. Movement uses the 1024x768 logical canvas and native
500-ms entrance; the audio icon ignores hover and reflects mute. Native English
and localized ICU captions share the trace-tracker.ui catalog family. Whole
translated lines are centered/clipped to the native display, with possible
overflow clipping. No Lua UX provider, host, dependency, runtime/base version,
gameplay digest or save schema changes. See [native evidence](docs/evidence/trace-tracker.md)
and [content contract](docs/CONTENT_PACKS.md#trace-tracker-presentation).

## Selected task CPU policy

T3a2 activates `org.hackerelite.base:tasks.cpu-policy` through
[TaskCpuPolicy](src/game/task_cpu_policy.h). Lua owns allocation, +/-0.2 priority
changes, native redistribution/compensation, cycle eligibility/budget and per-task
work counts. The default requires positive game speed and 100 ms elapsed, with
integer CPU-speed/10 budget. Positive speeds share that rate; there is no catch-up.
C++ supplies bounded ordered snapshots and per-task inputs, stages complete
outcomes and rejects invalid values/cancellation without changing caller state.
It neither normalizes priority totals nor reimplements the default formulas.
The [public contract](docs/CONTENT_PACKS.md#task-cpu-policy) specifies three exports,
four read/outcome hosts and ten numeric hosts, with one-based Lua indices.

[ScriptExtendedMath](src/scripts/extended_math.h) retains finite binary80 scratch
values for each invocation. Positive integer references expire after the call
and are never reused by the owner. Arithmetic/store/truncation use ExtendedFloat,
not host long double or ordinary Lua number intermediates. The arena has an
independent 16384-value bound. Task lists are capped at 256 entries; fractions
are individually [0,1] while native over-allocation remains legal. Work state
and counts have explicit finite/signed-32 bounds. These are documented engine
resource/integrity constraints, not claims about a native task-count cap.

Work evaluates one current task per invocation, retaining accumulated and
post-Tick remainder separately. T3a3a now supplies stable handles, admission,
ordered publication/callbacks, monotonic clock transport/shared timestamp
publication and save/load destruction. T3b1 connects Desktop scheduling and a
visible replay daemon. T3a3b1 and T3a3b supply CPU rows and view recreation.
Selected failures discard candidates/arena and latch without default fallback.
Activation owns the selected program, independent of the ContentSet afterward.

Base 0.97.0/runtime v97 version the rule and numeric bindings. All eight providers
are game rules/data; catalogs, API 1 and saved fields/formats stay fixed. v96
saves reject unchanged. A custom pack changes cadence/rate/allocation/work
through this same API; it does not satisfy L3 without actual recurring consequences and restart
proof. [Evidence](docs/evidence/task-cpu-policy.md) records native mapping,
precision limits, default/custom checks and the unmeasured retail FPU mode.

## Portable task arithmetic

T3a1 adds [ExtendedFloat](src/math/extended_float.h) with pinned Berkeley
SoftFloat 3e to preserve recovered x87 intermediate precision independently
of host long double formats. Values are finite binary80, with a 64-bit
significand and nearest-even rounding after each operation. Binary32/64 storage
and signed-32 truncation are explicit. Per-thread software modes and flags
never change hardware FPU state. Invalid/nonfinite results and out-of-range
conversions throw; inexact and gradual-underflow results remain supported.
The public value contains no task constants, allocation, timing or registry
policy. Its bits are numeric fields, not a serialized task or save schema.

The C11 dependency uses the 8086 specialization and standard 64-bit integer
implementation, without compiler int128/intrinsic optimizations. CMake derives
target byte order, builds only the required operations/support and installs
the unmodified upstream license in shared and macOS bundle paths. Existing
compiler floors remain unchanged. [Official source guidance](https://www.jhauser.us/arithmetic/SoftFloat-3/doc/SoftFloat-source.html)
explains the platform header and specialization contract. The chosen archive
URL/SHA-256 and adapter are in [SoftFloat.cmake](cmake/SoftFloat.cmake).

[Evidence](docs/evidence/task-arithmetic.md) identifies native rounding/store
sites and the decompiler's hidden multiplication order. Exact-rational tests
and an x87 hardware oracle validate this numeric profile locally; no running
retail FPU mode, Windows/macOS binary equivalence or live task behavior is
established. T3a1 introduced no VM or save change. T3a2 now exposes its operations
through the selected CPU context above. T3a3a supplies task ownership/dispatch;
T3b1 connects Desktop wiring. T3a3b1 and T3a3b supply CPU controls and task views.

T8a1 adds direct binary80-to-binary32 storage through ExtendedFloat::toFloat.
Password Breaker's native random distribution reloads binary32 partial sums but
uses the live twelfth sum. The existing binary64 store cannot model those explicit
binary32 boundaries.
The same pinned SoftFloat archive supplies four additional unmodified C sources,
bringing the subset to 47. Exact rational and x87 tests cover ties, signed zero,
subnormals, overflow and double-rounding boundaries without changing host modes.
T8a1 did not expose the primitive to Lua. T8a2 adds ext_store_float only to the
selected cracking context under base 0.105.0/runtime v105; CPU keeps its existing
ten hosts. Save fields and formats stay unchanged.

[Password Breaker recovery](docs/evidence/password-breaker.md) specifies account
targeting, character work/RNG order, retargeting, visibility, field completion and
known-code insertion. T8a2 implements the selected work rule and the shared v2 account query.
T8a3 now connects registry admission and checked discovery publication. C++
tool/target/launcher integration remains T8a4. PasswordBreakerRule returns checked
candidates using copied RNG and 128-unit quanta with fresh numeric scratch.
It has no UI or world-mutation host.
The credential query shares login definitions without granting access.
[The public contracts](docs/CONTENT_PACKS.md#password-breaker-rule) specify byte
progress, budgets, cancellation, custom replacements and failure ownership. Completion reveals
and remembers a code; it does not authenticate. Extend the existing selected
account authority rather than adding a second credential table. Shared tracing
and its native test-machine exception remain T8b. General account banks and the
remembered-code scope and legacy protocol limits remain explicit. No runnable tool is
claimed by this numeric prerequisite.

## Remembered codes

T8a3a replaces the one-code-per-host limit with native parsed-key replacement
and multiple values per host. C++ owns quote parsing, bounded UTF-8 protocol
storage and record validation; Lua still decides discovery outcomes. The existing
UserID controller shares the parser and presents independent remembered rows.
See [the contract](docs/CONTENT_PACKS.md#remembered-code-storage) and
[native mapping](docs/evidence/access-codes.md).

HESESS01 body version 5 retains address/value fields but permits the expanded
collection. Older versions retain their original validation and convert without
writes. New insertion stages storage before publication, consumes no RNG and
grants no access. Base 0.106.0/runtime v106 record the broadened initialization
output validity; no Lua signature/source or provider-count change occurs. T8a3b
uses this storage contract for accepted task discovery.

## Password Breaker task ownership

T8a3b adds the session-owned PasswordTask behind actual installed title/version
admission and the shared TaskRegistry. Launch creates an independent selected
rule and selects its stable task handle. No target means no work. Hidden or
expired weak task views consume no cracking RNG; reattachment resumes accepted
progress. C++ transports the selected CPU allocation and work unchanged to Lua.

A C++ UserID form owns a move-only target token. It records the session's registry,
connection/access epoch, full route, profile registration and original field
presentation. Closing/replacing the form, reconnecting even to the same host,
authenticating, changing registration, restoring or resetting invalidates it.
A reused button name cannot revive it. The task captures the queried account
and secret at targeting; later field edits do not change the discovery.

[Presentation interfaces](src/game/password_task.h) prepare owned, no-throw
publication commands. Task progress and copied RNG stay private until the window,
optional admin-name fallback and completion field/code-bank updates prepare and
all lifetimes are checked again. Completion/retirement first removes the task
through the selected CPU policy; only then do no-throw moves/swaps publish world
and view values. CPU cleanup failure cancels the registry and preserves the
original failure. Cracking-rule and presentation failures retire only the
offending task when allocation remains healthy. No partial RNG/code outcome is
accepted.

The selected provider may complete or retire in target as well as advance.
Completion reveals the captured full secret, remembers its account/code and never
grants access or invokes Proceed. Save preserves live work; restore/logoff/reset
drop transient tasks while durable codes/RNG follow the normal save contract.
No VM surface, base/runtime identity or record format changes in this slice.
T8a4 supplies the C++ window, UserID click routing, cues and launcher capability.
Tracing remains T8b. These transient tasks do not satisfy L3 persistence.

PasswordBreakerWindow implements the native waiting/body/title/Close presentation
and cell spacing. Body clicks select a task without dragging or raising it; CPU
rows recreate hidden views without resetting accepted work. Desktop retains one
order for task drawing and control stacking, including movable Tutorial views.
A target resizes the tool but retains its caption until the first work tick.
Character-lock outcomes enqueue quarter-gain done.wav commands in C++; prepared
commands reserve audio capacity before progress/RNG publication.

RemoteComputerPage owns the target token and original field registrations. All
three native UserID controls target the selected tool. LoginInput prepares field
changes and complete reveal-prefix layouts/glyphs before a no-throw publication.
Completion starts the native 50-ms-per-secret-byte Code reveal without changing
Name, focus or access. Unrelated Name composition and animation continue; an
older prefill guard cannot cancel the newer Code reveal. CaptionReveal presents
only complete graphemes. The page closes its token on teardown even if an
in-flight preparation retains its shared state. English ASCII cells retain native geometry; long secrets wrap
within the logical viewport and Unicode byte work projects whole graphemes.
These documented presentation adapters do not change Lua work or RNG.

## Shared security evaluator and planned session integration

[T8b1 native recovery](docs/evidence/connection-tracing.md) separates the
connection's game-date trace from Trace Tracker's wall-clock estimate and UI.
T8b2a's selected world.security provider owns host security data, start conditions,
monitor/trace schedules, account-delay arithmetic, RNG order and caught outcomes.
WorldSecurity validates context/state and returns one state/RNG candidate without
mutating its caller. Descriptions resolve fixed native hosts and the supplied
generated bank address. Inputs contain validated per-relay account security,
not credential strings or a duplicate account table. Accepted state belongs to
the caller, never VM locals. The compact monitor state retains its single
flagged index instead of a boolean array. Rules and replacements use the same API.

GameSession integration, scoped publication and durable consequences remain
T8b2b/c. The planned tracker is a C++ task/view of accepted state and needs no
Lua UX behavior. Evaluator ownership/API details are in
[the pack guide](docs/CONTENT_PACKS.md#security-rule).

Do not put trace progression in Tutorial or a tracker task. A direct connection
reaches the caught branch on its first eligible hop; bounced connections add
waiting steps. Test-machine action 1 disconnects without the legal branches,
while still updating recent-hack counters. Native saves omit the trace deadline;
the current standalone restore disconnects. T8b2b must define its state/restore
and durable-counter contract explicitly. Base/runtime v107 expose the candidate
API with null state_schema; record version 5 is unchanged. This does not
establish L3 recurring-gameplay acceptance or enable live tracing yet.

## Default game launch

No arguments select the live game with `./game-data` relative to the working
directory. The repository's `hacker-elite` helper runs the current dev build.
Built and installed applications resolve their ICU/base-pack pair from supported
build, bin or macOS bundle layouts, without embedding checkout paths. CMake
refreshes a build-local runtime copy when building the app; install retains the
shared runtime layout. No retail files are copied or modified.

Any patch archive selects Windows/Linux resource precedence and the DEFCON map;
a six-archive dataset uses the macOS layout and original map. Partial patch sets
still fail through the normal loader. Explicit `--login`/preview paths retain
their controls. `--play` accepts the existing optional login settings, and
`--smoke-test --play` exercises default discovery. `--smoke-test` alone retains
the asset-free shell for lifecycle checks.

Default saves/retirement use profiles/retired-profiles beneath SDL_GetPrefPath;
settings use that application directory. Explicit profile/preferences paths keep
their existing behavior. Missing game-data rejects before creating user storage.
Bootstrap failures use SDL's blocking native error dialog with one OK action,
then exit with status 1. Its English title/message/button are a bootstrap-text
exception: retail fonts and catalogs may be unavailable. SDL display failures
also report to stderr. This application startup change does not alter Lua APIs,
pack identity, native game rules or save formats.

## Implementation history

This file records Hacker Elite's design decisions. M1 implements the application
shell; M2 adds dataset mounts; M3 adds images, themes, fonts and a static login preview.
M4a adds pack-owned plain catalogs through an independent probe.
M4b resolves explicit catalog selections and translation providers.
M4c1 adds the ICU formatter; M4c2 integrates typed catalog formatting.
M4c3a adds grapheme-safe text editing/reveal through a separate probe.
M4c3b1 adds measured OpenType runs and indexed glyph masks.
M4c3b2 adds paragraph bidi/script itemization and contextual shaping.
M4c3b3 adds measured wrapping and line-specific bidi/reshaping.
M4c3b4 adds explicit ordered fallback fonts to paragraph and line layout.
M4c3b5 draws positioned Unicode glyphs and adds an asset-free window preview.
M4c3c checks an authored pseudo-locale through the complete text pipeline.
M4d1 adds native-backed login/dialog catalogs and their string inventory.
M4d2 connects them to reference English and localized static login rendering.
M5a adds isolated bounded Lua contexts and an independent script probe.
M5b1 adds declared gameplay/source candidates and per-pack SHA-256 records.
M5b2 resolves providers, fingerprints gameplay selections and activates typed instances.
M5c1 recovers the help trigger and adds timed grapheme-safe caption reveal.
M5c2 runs and replaces that rule through the real login window.
[UPLINK-ARCHITECTURE.md](UPLINK-ARCHITECTURE.md) contains imported
native findings and ScummVM implementation mappings; those are separate from
the decisions here. Change a decision when a working slice provides a reason,
and record the reason beside it.

## Initial decisions

| Decision | Status | Reason and next check |
| --- | --- | --- |
| Standalone C++20 application, GPL-3.0-or-later | Accepted | Keep ownership explicit and use standard library facilities. Preserve the source license/notices during imports. |
| Linux, Windows and macOS are first-class targets | Accepted | Platform differences belong in adapters and packaging. Validate each claimed target with its own build and runtime evidence. |
| CMake 3.28+, presets schema 6 and CTest | Implemented in M1 | One target graph with target-scoped flags. CI pins CMake 3.28.4; the lifecycle test needs no retail data. |
| Ninja 1.11+ and a Visual Studio 2022 preset | Implemented in M1 | Shared dev/release/sanitizer paths plus a Windows multi-config build. CI pins Ninja 1.13.2. |
| SDL 3.4.18 | Shell implemented in M1 | Hash-pinned source archive, static linkage, SDL main entry point, window, renderer and events. Audio remains later work. |
| libmikmod 3.3.16 with two local fixes | Device-free UN05 decoding implemented in M10a | Hash-pinned static C11, UNI loader/no-sound driver, owned input and exclusive backend. Exact restart and signed sample conversion fixes are hash-checked; SDL playback remains later work. |
| miniz 3.1.2 | Implemented in M2a | Hash-pinned amalgamated release, static C target, ZIP reading without archive-writing APIs. Independent synthetic fixtures and retail byte/CRC comparisons validate the reader. |
| libtiff 4.7.2 | Implemented in M3a | Hash-pinned static C library, raw/LZW/PackBits only. Native Image::LoadTIF uses the RGBA reader boundary. The wrapper selects supported layouts and retains associated samples. |
| HarfBuzz 15.0.0 | Shaping/layout/drawing implemented through M4c3b5, pseudo-locale checked in M4c3c | Hash-pinned static build with existing FreeType; explicit OpenType backend, script/language/direction and caller-supplied fonts. Native catalog preview integration is implemented in M4d2. |
| nlohmann/json 3.12.0 | Implemented in M4a | Hash-pinned header-only parser for the catalog manifest/probe. Strict UTF-8, duplicate-key/depth checks and explicit schema validation. |
| ICU4C 79.1, stable MessageFormat 1 | Formatter implemented in M4c1 | Typed named arguments, CLDR plurals and explicit locale/data ownership. Catalog formatting, grapheme editing/reveal, bidi/line analysis and the static catalog preview are implemented through M4d2. |
| Explicit retail dataset variants | Implemented in M2b | Nine Windows/Linux or six macOS archives, independent of host OS; loose files precede ordered archives. Failed loads clear the dataset. |
| Standard types instead of ScummVM Common/OSystem | Accepted | Port the required contracts without bringing over an engine framework. |
| Berkeley SoftFloat 3e | Numeric prerequisite implemented in T3a1 | Official hash-pinned C11 subset, 8086 specialization, standard integer operations and per-thread modes. Finite binary80 support preserves explicit precision/storage boundaries; selected Lua allocation remains T3a2. |
| PicoSHA2 v1.0.1, commit 161cb3fc | Implemented in M5b1 | Hash-pinned header-only SHA-256 for retained code/canonical gameplay records. No system crypto or extra toolchain. |
| Lua 5.5.1 with two upstream numeric fixes | Context/probe implemented in M5a | Hash-pinned static C11; independent VMs, protected C bridge, typed primitive host calls and resource limits. M5b2 resolves/activates providers; M5c2 connects live base/custom help. |
| External UTF-8 catalogs addressed by semantic IDs | Plain JSON catalogs implemented in M4a | Translations are editable without rebuilding C++. Typed formatting/plurals and static login integration are implemented through M4d2. |
| Incremental extraction of game rules; C++ owns UI flow | Accepted; L0 inventories the correction | Recover bounded native contracts, split game decisions from presentation, and retire legacy UX Lua APIs without duplicate active rules. |
| Default game rules and custom content use the same pack contract | Dispatch implemented; legacy UI replacements scheduled for retirement | Explicit replacements select game providers. The required acceptance is a recurring custom gameplay consequence across save/reload, not custom help or navigation. |
| Explicit replacements and reproducible pack selection | Resolution/fingerprints implemented in M5b2 | Reject conflicts and freeze gameplay providers per session. Keep retail archive precedence independent of pack selection. |
| Standalone save compatibility | Engine-created checkpoints and session records | Gameplay fingerprints are diagnostic metadata. Restore validates supported formats, versions, state schemas and saved references against the current installation. |

Official references for the build and embedding choices: [CMake presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html),
[SDL3 CMake support](https://wiki.libsdl.org/SDL3/README-cmake),
[Lua embedding API](https://www.lua.org/manual/5.5/manual.html).
M1 followed the pinned release's [CMake guidance](https://github.com/libsdl-org/SDL/blob/release-3.4.18/docs/README-cmake.md)
and [entry-point guidance](https://github.com/libsdl-org/SDL/blob/release-3.4.18/docs/README-main-functions.md).
SDL, miniz, libtiff, FreeType, HarfBuzz, nlohmann/json, ICU, Lua, PicoSHA2 and MikMod are selected.
Other library choices remain to be demonstrated by their named slices.

## Dependency choices still to prove

| Need | Starting point | Acceptance evidence |
| --- | --- | --- |
| Fonts | FreeType 2.15.0, implemented in M3c/M3d | Hash-pinned static source, owned bytes/glyph masks and explicit legacy bounds/kerning. SDL text drawing and the startup font set are checked in the static login preview. |
| Shaping and international layout | HarfBuzz/FreeType/ICU analysis, SDL drawing and pseudo-locale checks complete locally through M4c3c | M4d2 integrates native base catalogs with the preview. Synthetic shaping/pixel tests do not prove whole-language UI support. |
| Audio | UN05/WAV ownership and SDL dummy-device mixing complete locally through M10c | Owned streams, bounded source queues with independent refill, drained completion and validated independent gain inputs are checked. Selected main music policy/execution is implemented in M10d1. Frontend menu music is integrated through M10d2. Shared-control click policy/playback is integrated through M10d3. Initial connection and gateway/boot cues are integrated through M10d4a/b. Saved audio controls are implemented through M10d5. Other UI consumers and physical/audible/platform acceptance remain M10 work. |
| Catalogs | JSON plain/ICU catalogs with typed signatures | M4c2 validates translated signatures against owner defaults and formats with the selected entry's locale. Unicode static login integration is implemented in M4d2. |
| Dependencies | CMake FetchContent with release URL/SHA-256, implemented for SDL, miniz, libtiff, FreeType, HarfBuzz, JSON, ICU, Lua, PicoSHA2, MikMod and SoftFloat | Earlier dependencies have macOS/Linux setup records. SoftFloat is checked only on Intel macOS in T3a1. Hosted CI and Windows remain pending; the Linux record notes a verified Lua download-cache exception. |
| Tests | CTest; Python 3.10+ fixtures and a small C++ lifecycle executable | Independent ZIP/deflate expectations exercise the real probe. The C++ executable checks reload/lifetime contracts in one process, without a third-party framework. |

[HarfBuzz's manual](https://harfbuzz.github.io/what-does-harfbuzz-do.html) describes
its shaping role and FreeType integration. Shaping alone does not define the
engine's bidi, line-breaking, editing or font-fallback policy. M4 must record
the supported language scope and remaining limits rather than claim universal
localization from UTF-8 storage alone.

## Layout and dependency direction

Create directories when their first implementation lands. This is the intended
layout, not a set of empty modules to generate now.

| Path | Responsibility |
| --- | --- |
| `src/app/` | Startup, settings, paths, error presentation and composition of runtime owners. |
| `src/platform/` | SDL devices/events, OS paths, monotonic time and native packaging integration. |
| `src/resources/` | Resource identity, archive mounting, stream ownership and format decoding. |
| `src/ui/` | Rendering, text layout, controls, focus, screen lifetime and input dispatch. |
| `src/game/` | Session state, validated game operations, serialization and deterministic time/RNG. |
| `src/math/` | Portable finite numeric operations needed by recovered native contracts. No game policy or storage ownership. |
| `src/scripts/` | Lua runtime, narrow C++ bindings, script error/cancellation handling. |
| `src/content/` | Pack manifests, dependency/replacement resolution and the immutable active gameplay selection. |
| `src/i18n/` | Catalog lookup, formatting and locale selection. |
| `packs/org.hackerelite.base/` | Default pack manifest, recovered Lua policy and owned catalogs under `scripts/` and `locales/`. |
| `tests/` | Contract tests and small synthetic fixtures. |
| `tools/` | Extraction and validation tools with documented inputs and outputs. |
| `docs/` | Durable evidence, provenance and decision details too large for this file. |

`app` composes the modules. Platform, resource and i18n code do not depend on
game rules. The game model does not depend on SDL, screens or Lua. The script
host calls validated game operations and translates Lua values at that boundary.
UI obtains text through i18n, dispatches player intent through C++ controllers and
presents game state/outcomes. Current v58 UI command hosts are legacy surfaces
scheduled for removal. Introduce a shared interface only when a caller needs it.

Content resolution selects behavior and catalog providers before a session
starts. The script host dispatches through that selection. Discovery must not
mutate a live session. Create the content module when its first caller exists;
do not scaffold a general plugin framework. The maintained contract is
[docs/CONTENT_PACKS.md](docs/CONTENT_PACKS.md).

Build targets should follow demonstrated dependency boundaries, not require one
library per directory. Keep headers private unless another target uses them.
Avoid a global service locator or an engine-wide `Context` passed everywhere.

## M1 application shell

[main.cpp](src/app/main.cpp) owns SDL initialization, one window and one renderer.
Scoped ownership destroys the renderer before its window and calls `SDL_Quit`
last, including on startup/presentation errors. The shell presents a plain
frame, waits for events and redraws after event batches. A matching window-close
request or global quit ends the loop. It does not poll continuously while idle.

The `--smoke-test` mode queues a close request after the first successful frame.
CTest uses dummy video/software rendering with a timeout. Native window checks
and headless lifecycle checks establish different things; record them separately.

[CMakeLists.txt](CMakeLists.txt) creates the application target and enforces
C++20 without extensions. Compiler floors are GCC 12, Clang/AppleClang 15 and
MSVC 19.36. The default macOS deployment target is 13.0. These are selected build
requirements, not claims that every minimum OS/compiler combination was tested.
[historical slice log](docs/STATUS.md#historical-checks) records actual toolchains and execution results.

[SDL.cmake](cmake/SDL.cmake) downloads the official 3.4.18 archive with a fixed
SHA-256 and builds its static target. Dependency sources are build artifacts;
there is no system-SDL fallback. A populated build directory supports
`FETCHCONTENT_FULLY_DISCONNECTED=ON` for offline reconfiguration. The app and
SDL use the static MSVC runtime. Sanitizers instrument the application, resource
library, probe, miniz and libtiff.
Downloaded SDL sources remain uninstrumented.

Install rules produce a macOS bundle or a `bin/` executable, with COPYING,
NOTICE and SDL3-LICENSE.txt. Static SDL linkage avoids an SDL runtime-library
search path. Installed runs must work outside the source/build directories.
The [CI workflow](.github/workflows/build.yml) has Linux/GCC, Windows/MSVC and
macOS/AppleClang jobs, including installed-binary lifecycle and archive-probe
checks. Runner images
and platform SDKs remain external inputs; pinning SDL/tools does not imply
byte-identical builds across machines. Release signing/packaging is deferred.

## M2a archive reader and probe

[ResourceArchive](src/resources/archive.h) is a C++ resource mechanism, independent
of SDL and the future pack resolver. It snapshots one archive, decodes the
nine-byte `REDSHIRT\0` wrapper in memory, indexes ZIP entries and returns an
owned byte vector. Returned bytes survive destruction of the reader. A private
implementation keeps miniz types out of the public API. M2b composes it into
ordered mount sets. Streaming remains deferred until a caller needs it.

[Miniz.cmake](cmake/Miniz.cmake) pins the official
[miniz 3.1.2 release](https://github.com/richgel999/miniz/releases/tag/3.1.2)
amalgamation by URL and SHA-256. Its two C source/header files form a static
target; writing APIs and zlib-compatible aliases are disabled. This avoids
introducing a second build system or a system-library fallback. The MIT notice
is installed with the console probe's project notices under
`share/licenses/hacker-elite/`.

Member lookup folds only ASCII uppercase and backslashes. For normalized
duplicates, the lowest physical local-header offset wins even if the central
directory is reordered. Reads check CRC and support stored and deflated entries.
miniz's complete-central-directory requirement, CRC checks and deflate support
are deliberate differences from the native stored-entry scanner. `REDSHRT2`
and ZIP encryption are rejected. File/member limits are 256/64 MiB project
memory policies, not native constants. Errors identify the archive and operation;
missing members and corrupt first duplicates do not fall through to alternatives.

The standalone [probe](tools/asset_probe.cpp) prints byte count and computed
CRC-32 without initializing SDL or writing extracted assets. Python 3.10+ is a
build-time test requirement when `BUILD_TESTING=ON`, not a runtime dependency.
The [evidence record](docs/evidence/archive-reader.md) contains native identity,
anchors, the C++/pack boundary and validation limits. Retail archive path rules
must not become pack-ID or replacement rules.

## M2b dataset mounts

[Resources](src/resources/resources.h) owns one explicitly selected retail
dataset, its ordered archive readers and a depth-four loose-file index. Asset
variant is separate from the host OS. `WindowsLinux` requires nine archives in
native Linux order; `MacOS` uses the source's six-base-archive manifest. No
extra archive is discovered automatically. In particular, `world.dat` is not
mounted. These are built-in retail manifests, separate from pack manifests.

A load clears old mounts, constructs the replacement privately, then activates
it after every required archive opens. Failure leaves no dataset. Reads return
owned vectors, trying loose files before archives and earlier archives before
later ones. `contains()` distinguishes an absent member from a corrupt selected
member; errors do not fall through. The resource library and probe share file
reading and name normalization internally, without exposing a compatibility
layer for ScummVM streams.

Resources::reader returns a value retaining that mount's archive owners, canonical
root and loose-file index. It survives Resources destruction, successful reload
and failed reload without changing its selected dataset. Resource bytes retain
their existing semantics: archived bytes stay in memory; indexed loose contents
are read on demand and can change or fail. Readers release their shared mount
when the final owner goes away. No global mount or copy of archive bytes is added.
This C++ ownership mechanism supports runtime script resource callbacks without
retaining session-opening stack captures. Reset integration must bind a reader
by value; neither the callback nor a dataset is serialized.

The canonical absolute root and indexed native paths survive working-directory
changes. Loose contents are read on demand; new paths require reload. The index
covers root files and three nested directory levels with ASCII/slash keys.
Ambiguous normalized file/directory names fail loading. Links below the root
are skipped, and directory enumeration failures are reported. These are explicit
filesystem choices; the source's collision warning/first-entry rule and native
Linux's direct loose-path case behavior are not reproduced. See
[resource-mount evidence](docs/evidence/resource-mounts.md) for the exact boundary.

The probe's `--dataset windows-linux|macos DIRECTORY MEMBER` mode exercises this
API without changing the SDL application. Python-generated fixtures check the
lookup results; a small C++ test checks reload/lifetime contracts that require
one process. No external C++ test framework is needed for those checks. Tests
and resource code receive the same warnings, C++20 and sanitizer settings.

## M12a1a gateway definition catalog

[GatewayDefinitions](src/resources/gateway_definitions.h) owns the bounded retail
metadata needed by hardware inspection and later layout rendering. It loads
`data/gatewaydefs.txt` through the selected Resources dataset or accepts borrowed
bytes for the duration of parsing. A complete candidate replaces the old catalog
only on success. Failed reads and parses retain previous entries and borrowed
entry pointers. Successful reloads invalidate those pointers.

Names retain exact legacy bytes and padding; lookup is case-sensitive. File order
supplies the diagram index. Values own their slot vectors and retain bandwidth,
width and height. Parsing preserves the source adapter's limits and same-line
coordinate pairs, with continuation between pairs. Input also has the shared
64 MiB resource limit and rejects embedded NUL bytes. LF, CRLF and CR lines work.
Cost, upgrade capacity and the remaining description line were initially consumed
without presentation. [T12a3b1](#gateway-catalogue-recovery) now retains them.
Dynamic gateway files and signed metadata remain unsupported.

The existing asset probe adds `--gateways` JSON output with hexadecimal legacy
names. Its JSON dependency stays in the executable; the resource library has no
new dependency. [Evidence and adapters](docs/evidence/gateway-definitions.md)
separate native behavior from validation choices. No application/desktop load,
Lua host, localized catalog, persisted field or gameplay identity changes here.
M12a1b below now integrates this owner lazily. Hardware inspection requires its
selected definition; missing metadata never substitutes a hardcoded limit.

## M3a CPU images

[Image](src/resources/image.h) is an owned top-left RGBA8 value. `decodeTiff()`
borrows input only for the call and returns a complete value or an exception.
The [libtiff wrapper](src/resources/tiff.cpp) preserves associated samples,
expands gray/palette channels and gives opaque inputs alpha 255. It accepts
classic TIFF strips in either byte order, raw/LZW/PackBits, gray8/RGB8/RGBA8,
eight-bit palettes and the observed one-bit mask format. Other layouts are
explicitly rejected. It has no SDL or game-policy dependency.

[TIFF.cmake](cmake/TIFF.cmake) selects the official 4.7.2 source archive with a
fixed hash, builds its static C target and disables external codecs/tools/tests.
This replaces a custom strip/compression implementation at the same boundary
used by the native executable. Palette and bilevel support closes a source
limitation found by the retail corpus check. The libtiff copyright notice ships
with the probe. No minimum toolchain changes were needed.

Per-handle callbacks confine reads to the byte span, capture errors/warnings
without throwing through C, and avoid global handler state. Unknown metadata
is ignored; other warnings and partial decodes fail. Input, RGBA output and
libtiff allocations have explicit limits, described with native/source evidence
in [tiff-images.md](docs/evidence/tiff-images.md). A separate temporary raster
means the 64 MiB output limit is not a total-memory limit.

The probe's `--image` mode reports dimensions and decoded RGBA CRC, through
single-archive or dataset lookup. Synthetic fixtures require only Python's
standard library. An optional tifffile/imagecodecs corpus checker stays separate
from the build/runtime dependencies. M3b adds GPU presentation and CPU image
preparation below. M3c adds font metrics, M3d1 draws text, and M3d2 adds theme/login composition.

## M3b1 image presentation

[ImageTexture](src/ui/image_texture.h) is an SDL owner in `src/ui/`. It copies
an RGBA image at construction and borrows the renderer for its lifetime.
Opaque draws ignore source alpha; blended RGB uses the native source-alpha
factors, including for associated samples. The adapter respects the caller's
clip and checks all SDL errors. Texture state belongs to that image, rather
than a global rendering mode.

The application composes resources, decoding and this UI target through an
explicit `--preview` mode. CPU pixels are released after upload. The texture
is destroyed before the renderer/window. The explicit smoke shell remains asset
independent. Preview uses a fixed 1024x768 logical canvas with letterboxing;
final login layout/scaling belongs to its own slice.

The [presentation evidence](docs/evidence/image-presentation.md) separates RGB
fidelity from SDL destination-alpha and OpenGL raster-position differences.
Software readback tests and an optional native-renderer run check pixels,
clipping and copied ownership. A separate synthetic application check exercises
upload/present/close, including preparation flags added in M3b2.

## M3b2 image preparation

`Image::setAlpha(float)` overwrites every alpha byte, truncating the wide
product of the supplied float and 255. RGB is untouched. Reject nonfinite or
out-of-range opacity before mutation. `Image::scaled(width, height)` returns
an owned value; assigning it back replaces the old pixels only after success.
Both operations validate the RGBA payload. Dimensions must be positive, no
larger than 32767 per axis, with at most 64 MiB of RGBA data per image.

[scale.cpp](src/resources/scale.cpp) adapts the RGBA filter from SGI/Mesa GLU
9.0.3 under SGI-B-2.0. It preserves area reduction, periodic edge sampling,
independent channels and the special two-axis halving path. Explicit numeric
intermediates retain the observed Linux x87 rounding boundaries. Disable FP
contraction for this file (`/fp:strict` on MSVC, `-ffp-contract=off` elsewhere).
The copied algorithm and license are tracked locally; there is no GLU/OpenGL
runtime or download dependency. Installation carries the SGI notice.

Prepare CPU pixels before constructing `ImageTexture`; existing textures are
copies and do not update when an image changes. Developer flags shared by the
app/probe apply scaling first, then alpha overwrite, regardless of flag order.
`--blend` selects source-alpha presentation in the preview. Opaque presentation
continues to ignore alpha. These are image mechanisms, with no game policy,
content-pack provider, catalog or save state. Future layout/rule owners choose
sizes and opacity at the recovered call sites.

[Transform evidence](docs/evidence/image-transforms.md) records source identity,
the native comparison method, numeric limits and deliberate differences. Public
tests use synthetic inputs and recorded pixel expectations; optional emulation
checks remain outside the build and default test dependencies.

## M3c font loading and metrics

[Font](src/ui/font.h) owns an immutable byte buffer, a FreeType library/face and
cached monochrome glyphs. Its cache uses glyph indices, so missing scalars share
`.notdef` and Unicode aliases share one bitmap. Copied mask rows outlive slot
reuse; references remain valid until the Font is destroyed. Confine a Font to
one thread. Constructor failure unwinds the face before the library and bytes.
The class has no SDL, Resources, game-rule or script dependency; the font probe
composes resource lookup and font creation.

[FreeType.cmake](cmake/FreeType.cmake) pins 2.15.0 from the official release
archive with SHA-256. It builds static C code and disables external zlib, bzip2,
PNG, HarfBuzz, Brotli and Apple HVF discovery. This keeps the selected build
independent of host packages. FreeType's bundled gzip/LZW helpers remain.
FTL and the release's third-party notices ship with the installed font probe.
A missing source in an offline cache fails configuration instead of silently
linking a system FreeType. No minimum toolchain changes were needed.

The constructor accepts integer points/DPI; the native Dungeon profiles are
7/8/12 points at 96 DPI. Glyph lookup accepts Unicode scalar values, loads
horizontal outlines with `FT_LOAD_TARGET_MONO`, reads outline control bounds
before `FT_RENDER_MODE_MONO`, and retains the hinted advance and bitmap bearing.
Kerning is unfitted. Size, coordinate, input and cache limits are explicit in
[font evidence](docs/evidence/fonts.md). Unsupported formats fail explicitly.

`layoutLegacy()` is the recovered unsigned-byte, NUL-terminated layout contract.
It rounds the outline bounding width rather than summing advances, and provides
bitmap positions relative to a baseline with the native 0.375/one-pixel offsets.
The method does not decode UTF-8. It is a compatibility/reference path; M4 must
supply Unicode layout for catalogs, including shaping/fallback decisions. Unicode
glyph lookup alone does not implement localized text layout.

The generic font instance does not select Dungeon, a locale or a game screen.
The developer probe selects the resource and point size explicitly. M3d composes
the startup font set and login; M4 owns catalog and locale/fallback decisions.
No gameplay behavior ID, script API, pack provider or persisted state changes.

## M3d1 text drawing

[TextRenderer](src/ui/text_renderer.h) borrows one Font and SDL renderer; both
outlive its cache. On the SDL main thread it resolves a legacy layout and copies
white glyph masks into retained ImageTextures, keyed by glyph index. Textures
use nearest sampling. Binary alpha writes the selected RGB at ink pixels and
leaves holes untouched; native FTGL disables blending for bitmap fonts, so this
API accepts RGB without a text-opacity parameter. Destination-alpha parity is
outside the window RGB contract, as in image presentation.

`ImageTexture::draw` accepts an optional RGB tint and restores white by default
on every call. This lets glyphs share the existing upload/lifetime implementation
while queued draws retain independent colors. Text drawing preserves the caller's
draw color, draw blend mode, viewport, scale and clip. It culls with wide integer
coordinates against the current logical viewport/clip before passing visible
glyph positions to SDL; partial glyphs use SDL clipping. Initial invalid OpenGL
raster positions are not emulated: negative baselines clip like source surfaces.

The application supports an explicit `--text-preview` developer mode on the
1024x768 letterboxed canvas. It loads an owned font before SDL, draws supplied
legacy bytes at baseline (20,40), and destroys glyph textures before renderer,
SDL and font teardown. The normal shell needs no assets. The GUI now links
FreeType, so its standalone macOS bundle carries FreeType notices too.

[Text evidence](docs/evidence/text-rendering.md) records native anchors and pixel
checks. Public fixtures exercise asymmetric holes, kerning/baselines, clipping,
state preservation, scaling and a 1024x768 canvas. This renderer has no gameplay
rule, string catalog, script API or pack provider. M4 still needs Unicode catalog
layout; M3d2 adds theme selection and login composition below.

## M3d2 theme and static login

[Theme](src/ui/theme.h) parses native metadata and named float colors without
an SDL dependency. Loads stage a merged value and commit only on success.
Names are case-sensitive, missing names yield black, and RGB8 conversion clamps
and rounds finite channels using the source's float arithmetic. Parsing uses
the classic number locale and rejects nonfinite channels, NUL and oversized
input. No custom-theme directory selection is implemented.

[FontSet](src/ui/font_set.h) constructs the native small/medium/large profiles
at 7/8/12 points, 96 DPI. It owns independent faces/bytes for its entire lifetime.
Construction failure publishes no partial set. There is no live reload API.
Locale changes must replace a complete owner and retire borrowed renderers first.

[LoginAssets](src/ui/login_preview.h) loads theme, fonts and the seven normal
login images before SDL initialization. LoginPreview borrows this owner and the
SDL renderer; it owns copied textures. It composes one static 1024x768 frame,
including image/control clips, title baselines, help lines and empty field fills.
The preview owns frame draw/clip state and has no input, profiles or transitions.
[Login evidence](docs/evidence/login-preview.md) records native anchors, source
checks, exact synthetic frames and deliberate differences.

M3d2 originally accepted a temporary nine-line developer file. M4d2 removes that
input and supplies catalog lookup, wrapping and locale layout below. M5 owns
scripted help; M6 adds interactive controls. The reference renderer retains
English raster art; localized presentation replaces the panel/button images.

M3 is complete locally for image/theme/font mechanisms and static composition.
Software and Metal checks do not prove original framebuffer/rasterizer parity
or execution on untested platforms. Those limits remain recorded for M14.

## M4a catalog packs

M4a's [ContentPack](src/content/content_pack.h) loads one explicit directory into
an owned, immutable text snapshot. The manifest/catalog format and portable path
rules live in [CONTENT_PACKS.md](docs/CONTENT_PACKS.md#implemented-m4a-manifest-and-plain-catalogs).
`hacker-elite-content` contains the mechanism; the installed catalog probe is its
first caller. It uses bounded file utilities, independently of retail archive
precedence. It has no SDL, Lua or game-state dependency. JSON types stay private
to the implementation and probe.

Lookup requires the owning pack's qualified ID. It tries the exact requested
locale/key and then the owner's declared default. It does not search parent
locales. The result owns its UTF-8 text/context and reports the chosen
locale/fallback. Empty translations are valid; missing/wrong-owner keys fail.
All catalogs validate before publication; lookup reads no files. A failed
replacement leaves an existing snapshot unchanged.

M4a implements `plain` text with literal braces/percent signs. M4b adds
translation-pack resolution below; M4c2 adds typed formatting. Unicode layout,
base-string extraction and GUI catalog integration remain later M4 slices.
The broader pack/script API remains unfrozen until M5. No gameplay fingerprint or save
identity is introduced by this catalog reader.

[Catalog evidence](docs/evidence/catalogs.md) records the JSON choice, pin,
parser/diagnostic checks and ownership limits.

## M4b catalog selection

[CatalogSet](src/content/catalog_set.h) owns one explicitly enabled selection.
ContentPack parses candidate identity, owned text and contributed catalogs;
CatalogSet is its narrow friend for dependency/provider resolution. A candidate
needing dependencies/contributions rejects direct lookup. JSON stays private
and neither class depends on SDL, Lua or game state.

Resolution validates duplicate IDs, direct dependencies and exact versions,
then orders by dependency with lexical IDs breaking ready-node ties. It checks
all contributions against original owner catalogs before applying any. Existing
owner-locale entries need explicit replacement; two external suppliers of the
same namespace/locale/key conflict. Replacement chains and automatic dependency
discovery are unsupported. These rules belong to the new content API, not native
Uplink behavior.

The staged set owns merged messages, identities and provider IDs. It discards
redundant contribution payloads after application and reuses the owned-locale
lookup for exact/requested then owner-default fallback. Results report the actual
text supplier; a translator's default locale cannot change another owner's
fallback. No file or script is consulted at lookup time. Failed selection load
cannot mutate a caller's existing snapshot.

[The pack guide](docs/CONTENT_PACKS.md#implemented-m4b-translation-selection)
defines feature/schema extension, limits and probe syntax.
[Selection evidence](docs/evidence/catalog-selection.md) records checks and
remaining boundaries. M5 still owns behavior resolution; M9 must keep catalog
selection out of gameplay save fingerprints.

## M4c1 message formatting

[Message](src/i18n/message.h) compiles stable ICU MessageFormat 1 patterns against
an explicit language tag and typed named signature. It validates all branches,
including unselected ones, before publication. Calls require the exact names and
types. UTF-8 strings remain literal argument values; ICU supplies cardinal and
ordinal plural rules, select branches and locale-aware numbers. Date/time,
currency, choice and custom formats remain outside this initial contract.

[IcuData](src/i18n/icu_data.h) owns an aligned snapshot of the release's data.
Messages/copies retain it, so cached ICU services are cleaned up before the last
buffer is released. A second independent runtime is rejected while any owner or
message remains alive. Share the owner instead. Shared messages serialize ICU
formatting through their own mutex; public headers expose only standard types.
No SDL, Lua, retail data, host default locale or pack-controlled data path is used.

[ICU.cmake](cmake/ICU.cmake) pins ICU4C 79.1 and verifies its included little-endian
data package. Our static CMake adapter consumes upstream common/i18n source lists
and stub data. This differs from ICU's documented Autoconf/MSBuild builds, avoids
an extra platform build toolchain and keeps the existing MSVC static CRT. It is
project-maintained and must be checked on dependency upgrades and each target OS.
ICU file access and dynamic loading are disabled. The wrapper loads only the
explicit engine data file and checks size/CRC before giving ICU its pointer.
The archive/data SHA-256 pins establish build inputs; runtime CRC detects damage
and is not authentication for data supplied by an untrusted party.

The installed formatter probe and data resource work outside the checkout.
M4c3b5 also links ICU into the application for explicit Unicode preview input;
the explicit smoke shell needs no data file. Full ICU notices install in the
shared license directory and inside the macOS bundle. The data package remains
an explicit shared installation resource. No compiler,
CMake or macOS floor changes. [Formatting evidence](docs/evidence/message-formatting.md)
records API/build sources, supported syntax, tests and limits.

M4c2 connects this mechanism to immutable catalog selections below.
M4c3a adds grapheme-safe editing/reveal below; measured layout remains M4c3b.
Formatting UTF-8 does not supply shaping, bidi, glyph fallback or UI coverage.

## M4c2 formatted catalogs

Catalog entries now support `icu-mf1` under the explicit `messageformat-v1`
capability. Entries compile eagerly with their declared locale and an explicit
IcuData owner, including unused locales/contributions. Both owned translations
and external contributions must match the original owner default's format and
complete argument signature. Validation precedes provider application. There is
no silent plain/formatted conversion, argument coercion or syntax-error fallback.

CatalogSet uses the same resolver for `lookup()` and `format()`. Lookup returns
plain text and rejects formatted entries; format accepts typed arguments and
can return plain text only with an empty argument set. Both preserve the same
owner/provider/exact-then-default locale result. Formatting uses the compiled
entry's locale, so falling back from French to English uses English plural and
number rules. Runtime argument failures report the owner/key/selected locale.

Catalog entries retain compiled Message values, signatures and translator context.
Copies/failed replacements preserve the active snapshot and ICU lifetime after
the original data owner is destroyed. Raw patterns are discarded after compilation;
lookup performs no file I/O or compilation. The optional data pointer is borrowed
only during loading. Plain-only selections need no ICU initialization or data file.
The separate catalog probe now links the static formatter, with `--format` taking
explicit engine data and a strict JSON argument file. The application is unchanged.

[The pack guide](docs/CONTENT_PACKS.md#implemented-m4c2-formatted-catalogs) defines
schema, authoring examples, limits and probe syntax. The catalog reader and probe
share an internal strict JSON parser; JSON/ICU types stay out of public APIs.
[Catalog-format evidence](docs/evidence/catalog-formatting.md) records checks
and remaining UI/native boundaries. No new dependency or toolchain floor.

## M4c3a grapheme text buffer

[TextBuffer](src/i18n/text_buffer.h) owns strict UTF-8, extended grapheme boundary
byte offsets and a logical caret. All edit/caret/reveal positions are grapheme
indices. It uses the pinned ICU 79.1/Unicode 18 root character BreakIterator,
with UText supplying native UTF-8 byte positions. ICU UText replaces malformed
bytes, so the adapter validates UTF-8 first. It rejects NUL and text above 1 MiB,
matching the engine's text policy and maximum formatted output. It preserves
original bytes and performs no normalization.

Replace builds and segments the complete candidate before swapping text/boundaries
and caret. Failure preserves the old value; input may alias the old text. Full
resegmentation handles contextual joins, including flags and combining marks.
The new caret is the first resulting boundary at or after the inserted bytes.
If deletion joins adjacent clusters across the old caret, it advances to the
joined cluster's end. Prefix reveal clamps to a whole-grapheme boundary and
returns owned text without moving the caret. Previous/next movement is logical;
visual arrow movement needs the later bidi/layout mapping.

TextBuffer retains a shared IcuData value. ICU views/iterators are local to one
segmentation call and die before its input bytes change. Copies have independent
text/caret/boundaries; concurrent mutation of one buffer is not supported. The
ICU data owner now has its own header/source because formatting and text are
separate callers. [The text probe](tools/text_probe.cpp) exercises edits/reveal
from explicit UTF-8 files, with no SDL, retail data or new pack capability.

[Unicode-text evidence](docs/evidence/unicode-text.md) records primary API/spec
sources, pinned conformance vectors, editing/lifetime checks and limitations.
This implements a new localization mechanism, not native control dispatch or
caption timing. M4c3b still needs measured layout, line breaking, shaping/bidi,
font coverage and pseudo-locale checks. M4d integrates native catalogs with the
preview; M6 integrates SDL text input, IME, selection/visual caret and field policy.
Credential/profile/file encodings require their own native contract then.

## M4c3b1 measured shaping runs

[Font](src/ui/font.h) now supplies `shapeRun()` and `glyphByIndex()`. The former
accepts one horizontal run with explicit direction, canonical script-tag syntax
and lowercase language tag. It rejects mixed strong scripts, line separators,
tabs and bidi controls, which belong to paragraph itemization/layout. It validates
UTF-8 with a HarfBuzz replacement sentinel before shaping; valid replacement
characters remain distinct from malformed bytes. No host-language guess occurs.

HarfBuzz returns owned glyph IDs, UTF-8 byte cluster offsets, advances/offsets
in 1/64 pixel units and break-safety flags. Run advances use 64-bit sums. Glyph
zero or an index outside the face fails the run; default ignorables use HarfBuzz's
removal policy. There is no silent missing-glyph box or system-font fallback.
Shaping clusters may span multiple graphemes or contain multiple glyphs; they
are not TextBuffer cursor indices. GlyphByIndex retrieves the existing copied
monochrome masks, including ligatures that have no Unicode character mapping.

The Font implementation lazily owns an `hb_font_t` referencing its FreeType face.
It destroys that shaper before the face/library/input bytes. Shape advances use
the same `FT_LOAD_TARGET_MONO` flags as the bitmap cache. Both paths retain Font's
single-thread contract. Returned positions borrow neither buffers nor Font; mask
references still require the Font owner. Legacy byte layout/drawing remains active
in the preview. OpenType substitutions/positioning are a new localization path,
not evidence of native FTGL/OpenGL parity.

[HarfBuzz.cmake](cmake/HarfBuzz.cmake) pins 15.0.0. Upstream recommends Meson and
labels its bundled CMake integration community-maintained; we use that integration
to retain one build graph and static CRT. Only the pinned FreeType adapter and
built-in Unicode tables are enabled. Platform shapers, Graphite2, ICU integration,
GLib/Cairo, utilities, subset/raster/vector/GPU libraries are disabled. Calls
explicitly select the OpenType backend. FreeType's HarfBuzz integration remains
disabled to avoid a dependency cycle. No compiler/build-tool floor changed.

The font library now links HarfBuzz, so the macOS app bundle and console installs
include its root and Unicode/Microsoft shaping-data notices. No ICU data-file
requirement is added to Font. The installed shape probe reads an explicit font
and UTF-8 file without SDL or retail data. [Run-shaping evidence](docs/evidence/run-shaping.md)
records pins, options, original fixture/generator, checks and limits.

M4c3b2 adds the paragraph/context boundary below. Wrapping still needs line-specific
bidi, reshaping and positioned drawing. Font fallback must choose explicit fonts
with coverage rather than hide missing glyphs. Visual caret placement remains UI
work.

## M4c3b2 paragraph runs and shaping context

[TextParagraph](src/ui/text_paragraph.h) owns a validated UTF-8 ShapingText and a
shared IcuData value. It analyzes one block without tabs or line/paragraph
separators. Callers choose forced LTR/RTL or first-strong direction with an explicit
LTR/RTL fallback for neutral text. It preserves input bytes and normalizes no text.
ICU 79.1 resolves bidi, including isolates, embeddings, overrides and paired
brackets. A temporary UTF-16 view is mapped back to scalar-aligned UTF-8 ranges;
neither ICU pointers nor UTF-16 positions escape the constructor.

Script itemization uses ICU Script_Extensions. Combining sequences use the base
script through TextBuffer's grapheme boundaries, including marks with another
Script property. Leading common characters follow compatible context; later
common characters follow the active script. Matching Bidi_Paired_Bracket closers
recover the opener's script. An unresolved extension set chooses its first ICU
script code deterministically; fully neutral text uses Zyyy. Language-specific
quotation pairs are not inferred. Intersect those spans with resolved bidi levels;
the stored runs remain in logical byte order, and a separate index vector gives
left-to-right visual order for the entire unwrapped paragraph.

Font::shapeRange accepts a scalar-aligned byte range in a ShapingText. Validating
the complete context once avoids rescanning the paragraph for every run. Supply
all text plus the selected range to HarfBuzz, preserving cross-run joining and
absolute byte clusters. The caller supplies the resolved script/direction; unlike
the standalone shapeRun entry point, shapeRange permits base-assigned marks and
resolved bidi controls. HarfBuzz removes default ignorables from visible output.
TextParagraph::shape returns owned run/glyph results in visual order, using one
explicit Font and language. Failure returns no partial paragraph. Coverage errors
remain explicit; there is no host-font fallback.

The new `hacker-elite-layout` target joins fonts and i18n. Font itself still needs
no ICU data file, and the application still uses legacy drawing. The shape probe's
`--paragraph` mode uses explicit installed ICU data. Input/context is capped at
1 MiB; an individual shaped range remains limited to 65,536 bytes and a shaped
paragraph to 262,144 glyphs. Long runs need splitting during later line layout.
No dependency pin, toolchain floor, pack schema or script API changed.

[Paragraph evidence](docs/evidence/paragraph-runs.md) records Unicode/API sources,
ordering vectors, script rules and original shaping checks. M4c3b3 supplies the
line boundary below. Explicit fallback fonts, positioned drawing, pseudo-locales,
visual carets and IME remain later work.

## M4c3b3 measured wrapping

TextParagraph::lineBreaks uses an ICU line BreakIterator for the supplied catalog
language, with the same pinned-data language validation as Message. A private
[locale helper](src/i18n/detail/locale.h) now holds that unchanged validation.
If ICU reports using the process default, retry with root rules instead. No host
locale is selected implicitly. Intersect break opportunities with grapheme
boundaries and omit discretionary soft-hyphen breaks because hyphen insertion
is not enabled. The returned UTF-8 byte offsets include zero and the block end.

TextParagraph::wrap accepts a positive width in 1/64 pixel units. Paragraph glyph
advances predict a candidate end; prefer the last ICU opportunity there, then
use whole-grapheme emergency breaks for an otherwise unbreakable word. Reshape
each candidate, back off if it no longer fits and refine an emergency break when
partial ligatures leave room. This is a greedy metric-based policy, not global
line balancing. An over-wide atomic grapheme remains whole and reports overflow.
Width uses horizontal advances, not ink bounds; bearings can extend beyond it.

Each TextLine owns source first/last/contentLast byte offsets, measured advance,
overflow and visual-order run/glyph results. The source ranges partition the
original block. Trailing graphemes made only of U+0020 spaces or bidi controls
remain in the source/line metadata but are not painted or counted in width.
Their runs can have no glyphs. Leading spaces remain measurable; nothing is
collapsed in the stored text. An empty block produces one empty line.

Wrap reconstructs full paragraph bidi with the original resolved base. ICU
ubidi_setLine derives each line and resets trailing whitespace levels before
visual reordering. It does not rebase a substring or slice unwrapped visual order.
Temporary line objects die before their parent and UTF-16 storage. Script spans
remain paragraph-derived. Font's bounded-context overload clips shaping context
at ICU-resolved paragraph level-run boundaries; adjacent script runs within that
context can still join. Soft breaks retain Arabic joining context, while selected
glyph ranges reshape ligatures/kerning at each line boundary. Plain paragraph
shaping now uses those same level bounds.

Input remains one strict UTF-8 block without NUL, tabs or hard separators, at most
1 MiB. Lines are capped at 65,536 source bytes; a larger single grapheme fails.
Metrics/results each allow 262,144 glyphs. Wrapping permits 65,536 candidate line
measurements and 64 MiB of processed text, then fails without partial output.
These bounds cap repeated reshaping work. No fallback font or hyphen is
invented when input cannot be represented.

The shape probe's `--wrap` mode takes an integer pixel width and explicit ICU data.
No dependency pin, toolchain floor, pack schema, saved state or Lua API changed.
[Wrapping evidence](docs/evidence/text-wrapping.md) records sources, algorithm,
checks and limits. Explicit fallback selection is implemented below; positioned
drawing, pseudo-locale and native catalog/preview integration still follow.

## M4c3b4 explicit fallback fonts

[FontCascade](src/ui/font_cascade.h) owns an ordered list of 1..16 faces at one
requested point size/DPI, with at most 64 MiB of combined source font bytes.
Every face is validated before construction succeeds, including unused fallbacks.
The caller supplies bytes and order; there is no system-font discovery, implicit
file lookup or live reload. This is separate from M3's legacy FontSet roles.
No dependency pin or minimum toolchain version changed.

TextParagraph shape/wrap overloads accept either one Font or a FontCascade.
The private resolver tries faces in order for each complete TextBuffer grapheme,
including all its script/level parts. It then coalesces adjacent selections before
shaping, preserving ligatures and kerning. FontCoverageError carries the missing
shaping cluster's source byte range. Only that error permits trying another face;
malformed fonts, invalid properties, allocation and work-limit failures propagate.
No face covering the whole grapheme is an explicit failure, even if separate
fonts could supply its base and mark.

A substitution can expose a missing glyph only after graphemes coalesce. Move
that whole shaping cluster, expanded to grapheme boundaries, to a later face
that covers it. Recompute paragraph/line results until choices stop changing.
Choices only advance through the ordered list and stay fixed across the resulting
lines; narrowing a line does not demote a repaired cluster to the primary font.
Wrap forecasts and final widths use the selected faces' actual advances. Arabic
context remains bounded by paragraph level runs and can cross font boundaries.
Visual ordering reverses font spans inside an RTL run as well as its glyph order.

Each ShapedParagraphRun owns a font slot, numeric glyph positions and original
UTF-8 byte ranges. Numeric results can outlive fonts, but glyph IDs/slots must be
interpreted with the exact same cascade when loading masks. Font references and
cached masks borrow that cascade; retain it through drawing. Each face retains
its own cache and thread confinement. Unpainted trailing-space/control metadata
can use slot zero with no glyphs. Equal point sizes do not imply equal ascents or
ink bounds; positioned drawing must account for those separately.

One shape/wrap operation permits 262,144 shaping attempts and 64 MiB of active
text across font trials/retries. Existing input, glyph and wrapping limits still
apply; failures publish no partial result. These bound repeated shaping, not all
peak allocations. Coverage here means no required shaped glyph ID zero, under
the existing default-ignorable policy. It does not prove every variation, color
emoji presentation or language-specific typographic convention is supported.

The shape probe accepts repeated `--fallback FONT_FILE` arguments after the input
file in paragraph/wrap modes. JSON reports font count and each run's selected
slot. [Fallback evidence](docs/evidence/font-fallback.md) records sources, original
fixtures, checks and limits. Pack font declarations remain future work; neither
catalog/provider fallback nor gameplay identity changed. M4c3b5 adds positioned
Unicode drawing below before pseudo-locales and native catalog/preview integration.

## M4c3b5 positioned Unicode drawing

TextRenderer now borrows either one Font or a FontCascade. Its texture caches
are keyed by face slot and glyph ID, so identical numeric glyph IDs in different
faces cannot collide. Renderer/font owners must outlive the cache; textures die
before the SDL renderer. The legacy byte path and native baseline offset remain
unchanged. The new drawShaped path takes visual-order paragraph/line runs from
that exact retained face list and a left-edge integer baseline.

Accumulate signed 26.6 advances across all visual runs, add each glyph's offsets,
then place its indexed bitmap using FreeType bearings. Positive shaping Y is up;
SDL Y is down. Floor the final X/Y bitmap origins to integer pixels, preserving
fractions until that step. This is the new monochrome Unicode policy; it adds
neither the legacy one-pixel baseline offset nor its native projection bias.
RTL runs already contain visual-order glyphs and need no second reversal.
Run advance summaries/source byte counts do not determine bitmap positions.

Each draw accepts at most 262,144 glyphs. Validate slots and load indexed masks
before painting, bounding signed pen sums and avoiding partial painting on invalid
indices. SDL/upload/allocation failures remain explicit and are not transactional
frame updates. Existing viewport/clip culling uses wide coordinates before float
conversion; binary masks preserve untouched holes and apply the requested RGB.
The caller's viewport, clip, scale and draw state remain unchanged. Texture caches
remain per face without an atlas/eviction policy; CPU mask bounds still apply.

The application's `--unicode-preview` mode takes explicit engine ICU data, ordered
font files, point size, base direction, language, wrap width and a strict UTF-8
file. Prepare layout before video starts; retain the fonts through cache teardown.
The same asset-free window/present/close loop displays wrapped lines on a 1024x768
letterboxed canvas, clipped at (20,20) with a 728-pixel height. The first baseline
uses the greatest face ascent. Baseline steps use the greater of all face heights
or the combined greatest ascent/descent, rounded upward. This metric policy is
not automatic ink fitting; unusual marks can extend beyond declared metrics.
The preview is left-aligned and shows the first visible lines without scrolling.

No dependency pin/floor, pack schema, Lua API or native rule changed. ICU now
links into the app and its notices also install in the macOS bundle; data remains
an explicit shared installation input. The explicit smoke shell needs no assets
or ICU file. [Drawing evidence](docs/evidence/unicode-drawing.md) records pixel/
lifecycle checks and limits. M4d adds native base
strings and catalog preview integration; visual carets/IME remain later work.

## M4d1 base login catalogs

`packs/org.hackerelite.base` now supplies 23 native-backed English messages and
authored `en-xa` entries through the existing catalog schema/reader. This is the
first text-only subset of the default pack, release `0.1.0`; it has no scripts or
behavior registration. M4d2 connects the preview below.
Custom packs use the same reader/namespace/selection rules. No manifest version,
host API, dependency pin, toolchain floor or saved-state contract changed.

[The inventory](docs/evidence/login-strings.json) maps semantic IDs to verified
Linux literals/functions and records exclusions. Captions/tooltips are separate
from control IDs, paths, profile names, masked placeholders and reference version
data. The two retirement prompts use typed string `{agent}` with ICU quoting that
preserves native apostrophes around arbitrary literal values. The initial help
remains one message with two explicit English LF breaks. Whole-message ownership
allows translators to reorder text without changing controls or game identities.

Installation places the pack under `share/hacker-elite/packs/org.hackerelite.base`,
with project license/notices in `licenses/`. Its native inventory now stays
repository-only under docs/evidence instead of the original provenance directory.
The probe uses explicit installed ICU data even for plain lookups because the
pack validates its formatted entries before publication. Default English and
authored pseudo selection use the same public CatalogSet API.

[Evidence](docs/evidence/login-strings.md) records live Ghidra identity, raw bytes,
use sites, source hashes, formatter checks and optional ELF verification. The
catalog adaptation preserves provenance; it does not re-license native material.
The help trigger maps to planned `org.hackerelite.base:login.help` in M5, while
UI labels/tooltips and profile policy remain for M6/M7. No duplicate C++ rule or
Lua stub was introduced. M4d2 below connects catalogs to the preview, composes
hard lines and replaces English panel/Proceed images in localized layout.

## M4d2 catalog-driven login preview

[CatalogLogin](src/ui/catalog_login.h) resolves ten visible qualified IDs through
CatalogSet and prepares an immutable, fully revealed scene before SDL starts.
The app owner retains ICU data, the catalog snapshot, assets/font cascades and
scene; the SDL texture cache borrows them and dies before the renderer. No rule,
provider registration, clock or profile state is introduced. M5 still owns the
`login.help` behavior; the preview supplies no competing implementation.

Base-owned ASCII `en` uses LoginPreview's existing art, geometry and legacy glyph
placement. Other requested locales, selected custom providers and `--localized`
use the Unicode renderer. Directly edited base English needs `--localized` for
adapted layout, including its raster-label replacements. This preserves a useful
reference path without presenting it as a general translation layout.

Localized layout keeps the brand image and four wordless icons, and draws a
neutral themed panel, empty fields and Proceed button. It omits both English
panel/Proceed images. Base release `0.1.1` adds `login.panel.heading`,
`login.username.label` and `login.password.label`, transcribed from the pinned
retail image; Proceed already has a native-backed ID. Raster evidence is separate
from executable string addresses. No font, image or capture is bundled.

FontSet now owns a primary-first FontCascade for each 7/8/12pt role at 96 DPI.
Explicit fallback files are shared in order across roles, independently owned
at each size. There are at most 16 faces and 64 MiB of source bytes per role;
SFNT/shaping validation covers every face. There is no host font discovery.
Missing coverage fails with the caption ID and does not alter catalog selection.
The reference renderer continues using each role's primary face.

The compositor preserves CRLF/CR/LF/VT/FF/NEL/LS/PS hard breaks, including blank
and final lines, then uses TextParagraph's measured wrapping inside each region.
Shaped ranges/clusters retain offsets in the selected whole message. Tabs remain
unsupported. The selected entry's actual locale drives shaping/line breaking.
Used-face metrics and glyph ink, including offsets/negative bearings, determine
fit; labels can step from 12 to 8 to 7pt, never below 7pt. Help stays at 7pt.
Unfittable text fails before video initialization rather than being truncated.
Bounds are 128 hard parts, 4096 wrapped lines and 262144 glyphs per caption,
within existing catalog/layout limits. No aggregate GPU allocation promise.

[Evidence](docs/evidence/catalog-login-preview.md) records allocations, checks
and deliberate visual differences. Default English is compared against the
reference renderer separately from pseudo/custom layout. Hard-line composition,
fallback, actual drawing, teardown and malformed/unfittable input are checked.
The CLI requires explicit retail root, ICU data and base pack, with optional
locale/contributors/fonts. No dependency pin, toolchain floor, manifest schema,
Lua API or persistence contract changed. RTL line shaping exists, but whole-panel
mirroring, input/IME, native timing and full language coverage remain unverified.

## M5a Lua execution contexts

[ScriptProgram](src/scripts/program.h) owns a thread-confined independent VM per
execution owner. Source-only modules return an exports table. Initialization
cannot call the host; invocation resolves a raw named function and exchanges
bounded primitive values through declared host signatures. Bindings never see
Lua's C API. [The C bridge](src/scripts/detail/context.c) protects initialization,
conversion and execution so Lua long jumps cannot skip C++ callback destructors.

The pinned static C11 build uses 64-bit integers/doubles and two reviewed upstream
numeric fixes, with pre/post patch hashes checked during configuration. License/
patch notices install with the probe and macOS bundle. No toolchain floor changed.
[Evidence](docs/evidence/lua-runtime.md) records official sources, numeric checks,
limits, exposed libraries and teardown. Host errors, quota failures and cancellation
close the VM; reentry is rejected. There is no transaction or default fallback.
Source/heap limits cover compilation; instruction hooks cover VM execution and
host-call boundaries, with no hard deadline for C library/host work.

This implements a per-context owner, not the future pack/session orchestrator.
The standalone probe loads explicit files without retail inputs; the application
still uses its static preview. No pack manifest feature, script provider, game
rule, UI callback or persisted state was added. M5b must fingerprint the Lua
release/patch contract with resolved content; M5c supplies the native help/UI use
case. New host operations must validate domain data and stage compound mutations.

## M5b1 declared gameplay candidates

[ContentPack](src/content/content_pack.h), formerly CatalogPack, now owns immutable
catalog data, behavior declarations and retained source bytes. `behaviors-v1`
extends the existing manifest without activating Lua. Definitions carry export
signatures, source paths, limits and state-schema metadata; replacements reference
an owned provider and a direct dependency. Source spelling/containment and input
budgets extend the existing catalog rules. Oversized declared totals reject
before hashing; actual reads enforce the budget again.

[The pack probe](tools/pack_probe.cpp) reports canonical local records and SHA-256
using the pinned header-only PicoSHA2 dependency. The local digest excludes
catalogs, locales, release/display metadata and filesystem roots, while retaining
code, contracts, state schemas, limits and replacements. No system dependency or
toolchain floor changed. Shared ScriptProgram contract/limit validation prevents
drift between declaration loading and VM construction.

[Evidence](docs/evidence/gameplay-pack-candidates.md) defines the encoding and
checks. This digest is not a resolved session/save identity. Discovery does not
compile/execute scripts or validate their actual exports. M5b2 must resolve
providers/dependencies/conflicts, enforce activation/call contracts and include
the selected gameplay graph in a fingerprint. M5c still owns native help/UI
recovery. No native rule, base script, UI callback or persistence was added.

## M5b2 resolved behavior instances

[ContentSet](src/content/content_set.h) composes the validated CatalogSet snapshot
with an immutable qualified behavior/provider registry. Exact public signatures,
known targets, explicit dependencies, single providers and no replacement chains
are checked before publication. The gameplay record includes all enabled code
pack digests, direct gameplay dependency edges and selected providers. Catalog-only
packs/edges, text, locales, metadata and release strings do not enter that hash.
Exact release requirements still validate. M9 owns persisted compatibility checks.

Activation is explicit per execution owner. BehaviorInstance builds its independent
VM from retained source, checks every declared Lua function without invoking it,
and enforces public primitive argument/result contracts. Failed activation returns
no instance; callers retain their previous owner until success. Runtime failures,
cancellation and wrong result kinds close that instance without default fallback.
Other instances retain their own state. No filesystem reads occur after discovery.

The `hacker-elite-content-runtime` target joins content and scripts; catalog-only
callers retain their existing link boundary. The pack probe now has explicit
selection/invoke modes using the same path for default/custom providers. Typed
JSON probe values are shared with the script probe. [Evidence](docs/evidence/behavior-selection.md)
defines record encoding, ownership, activation/failure checks and limits.
The app still uses its static preview. No native rule, host command, UI timing or
save contract migrated; M5c must prove recovered default/custom help through UI.

## M5c1 caption reveal mechanism

[CaptionReveal](src/ui/caption_reveal.h) owns visible text and one replaceable
request. It segments the complete target through TextBuffer, retains ICU data,
and advances whole grapheme prefixes with the recovered float-clock/rate and
truncation arithmetic. Durations are explicit; the future base Lua flow owns the
reading pace. Empty targets preserve text, replacement/cancel is silent, and
completion removes pending work before returning to its caller. No callback is
stored or invoked by this mechanism.

It lives in the existing UI target, with an explicit private i18n dependency.
[Evidence](docs/evidence/login-help.md) records native addresses, source provenance,
clock adaptations and tested boundaries. M5c2 must connect the base/custom Lua
help provider to this caption owner in the real window; M5c3 supplies the separate
message-box mechanism required before M6. The current preview stays fully revealed.
No host API, base Lua, string schema or persisted-state contract changed here.

## M5c2 live scripted help

[LoginHelp](src/ui/login_help.h) adapts the resolved `login.help` behavior to the
caption/rendering mechanism. Base `0.2.0` supplies `start() -> nil`, its qualified
string ID and reading pace in [Lua, retired in L1a](docs/evidence/scripted-login-help.md).
`login-help-v1` requires behavior declarations and binds one scoped plain-text
`reveal_caption` request. C++ validates provider feature/signature, namespace,
pace/duration, complete typography and primitive results before publishing an
owner. An errored or empty custom rule never invokes base policy.

The application owns the selection at a stable const address. Help owns its VM,
caption and prepared scene, borrowing fonts/selection until teardown. Host callback
owners cannot move. Failed construction discards staged UI; caller assignment
preserves a live owner. Close cancels VM and caption without completion. There is
no live content reload or persisted help state. The runtime-contract tag advances
to v2 for this host surface; Lua release/patch bytes and toolchain floors stay fixed.

CatalogLogin reshapes only changed visible prefixes using complete-target font
selection and a fixed baseline. English retains reference rendering. The event
loop wakes for pending captions and otherwise blocks; smoke mode presents the
completed live caption before close. Preview remains fully revealed. L1a retains
catalog-only customization through the C++ controller.
[Evidence](docs/evidence/scripted-login-help.md) records host contracts, frame/clock checks and limitations. M5c3 below supplies
message boxes; M6 below supplies controls/action requests. Save compatibility
remains M9.

## M5c3 message-box mechanism

[MessageBox](src/ui/message_box.h) owns one caption/state and copied catalog
selections. It borrows the startup fonts; its view borrows renderer/fonts and
snapshots theme colors. Open is staged, another visible box rejects replacement,
and Close/destruction cancel pending reveal. Default responses dismiss; supplied
callbacks own their outcome and can replace or destroy the box. Dispatch retains
the callable and makes no owner access after invoking it.

The box paints over the screen without dimming. Logical mouse input routes to it
before older controls, with inclusive edges and release-position activation.
Passive hits preserve highlight/tooltip; keyboard remains with the screen.
M6 must integrate this owner with general controls and SDL input. No artificial
login-help modal or retirement policy is introduced to exercise the mechanism.

Reference English retains native geometry, byte wrapping and clipped baselines.
Localized/custom messages share measured [TextBox](src/ui/text_box.h) preparation
with CatalogLogin, including fallback and bidi; full text must fit before open.
Revealed prefixes keep the complete target's baseline/line height. These helpers
stay in the existing login UI target, leaving paragraph/probe code independent
of SDL. The renderer caches the recovered gradient sampling in small textures.
Toolchains, dependencies, Lua surface and pack versions do not change.

[Evidence](docs/evidence/message-boxes.md) records exact native functions,
localization extensions, source provenance and response/lifetime checks. The
mechanism is exercised in a real SDL window contract; application action wiring,
tooltip animation, click sound and profile rules remain later slices. This does
not establish native interactive or arbitrary-language rendering parity.

## M6a shared pointer dispatch

[ButtonManager](src/ui/button_manager.h) now owns uniquely named controls,
retained callbacks, weak pressed/highlighted selections and tooltip requests.
Newest controls win inclusive hits; drawing snapshots preserve oldest-first order
and omit negative origins. Release clears press before lookup. Null callbacks
block older controls and preserve hover. Both button and callable survive a
callback that removes controls, changes itself or destroys the manager.

[LoginControls](src/ui/login_controls.h) owns one manager and the MessageBox
that borrows it. Identity-checked registrations prevent stale teardown from
removing newer controls. The same dispatcher handles underlying controls and
message-box blockers/responses; M5c3's separate pointer selection state is gone.
The application routes mouse events through SDL's coordinate conversion for its
1024x768 letterbox canvas. Drag motion still updates hover. Fonts/content remain
startup snapshots; views borrow them and are destroyed before SDL devices.

Live login registers the native 17 controls and loads hover/click image families.
State-image loading is staged; failures report the missing/corrupt resource.
Static previews need only normal images. Native English gains state images and
field outlines; localized hit regions follow the existing measured presentation.
Labels and tooltips use existing qualified IDs, independently of control names.
No game-action callback, keyboard editor, tooltip animation or Lua API is added.

[Evidence](docs/evidence/login-pointer.md) records the reachable native event loop,
callback/draw order, SDL guidance, deliberate localization extensions and tests.
M6 remains in progress. M6b adds editing/focus; later M6 work supplies tooltip and
action contracts. M7 still owns profiles/retirement. Toolchains/dependencies and
content fingerprints do not change in this mechanism slice.

## M6b1 committed login editing

[LoginInput](src/ui/login_input.h) is a scoped window input session, declared after
SDL devices and destroyed before them. It borrows the screen manager/fonts, owns
validated TextBuffers and prepared field presentation, and pairs SDL text start/
stop. A callback may destroy the session; pointer dispatch checks a retained
lifetime flag before synchronizing again. Return dispatch performs no owner access
after calling out.

Focus follows highlighted editable controls. Name registers before Code; Tab
advances even with Shift, while press is independent of focus. Printable key-down
does not insert bytes. SDL committed text edits at the logical end; Backspace
removes a whole grapheme and Code masks by grapheme count while retaining UTF-8.
These are explicit extensions to native byte editing. Escape and Return retain
native routing, including keyboard access behind mouse-only message boxes.

Edits stage coverage/layout before publishing value and caption. Rejection preserves
the previous frame and exposes a technical controller diagnostic without logging
entered text. Use replace() for programmatic updates; direct caption mutation would
bypass preparation. There is no pixel-width input limit. The existing 65,536-byte
rendering ceiling remains, and oversized/missing Unicode glyphs reject the edit.
Reference ASCII reuses legacy wrapping/baselines; Unicode/localized input uses
measured single-line bidi/fallback drawing with clipping.

No library/toolchain, script API, runtime tag, pack version or saved schema changes.
[Evidence](docs/evidence/login-input.md) records native key/focus rules, SDL guidance,
registration/callback lifetimes, deliberate differences and tests. M6b2 supplies
composition presentation, caret/IME positioning and localized rejection feedback
as recorded below. Game-action policy remains later M6/M7 work.

## M6b2 composition and caret

LoginInput retains an independent preedit presentation; only committed SDL text
changes the field value. Composition uses measured bidi/fallback drawing, cluster
underlines/selection marks and a caret. Scalar offsets convert through byte and
grapheme boundaries to shaped cluster edges. Code masks preedit too. Focus changes,
Tab, Escape and validated replacement cancel through SDL_ClearComposition.
SDL receives the same caret position in converted window coordinates. Live login
advertises composition rendering before SDL initialization; the OS owns candidates.

ButtonManager retains the native whole-second cursor deadline across controls.
Reference Name draws a wrapped temporary underscore; localized Name uses a shaped
vertical caret. Code does not blink. The app uses timed waits while Name is eligible.
Rejected edits request a catalog-owned Close box through a borrowed MessageBox;
entered values and technical diagnostics never become dialog text. No rule/API,
dependency, runtime tag, pack version or persistence contract changes.
[Evidence](docs/evidence/login-composition.md) records the native clock/disassembly,
IME extensions, authored string provenance and queued-event validation limits.

## M6c1 shared tooltips

ButtonManager optionally owns a CPU Tooltip service with retained ICU data and
borrowed fonts. Live login configures it; the passive back control is lazy.
Default hover requests synchronously, preserving replacement order within an
event batch. Equal strings do not restart; one space clears immediately and an
empty target preserves visible text. Source removal leaves copied work alive;
target removal/clear cancels by identity while retaining service configuration.

TooltipView owns renderer textures. Scene renderers draw it after clearing and
before controls, so even a tall localized bar stays behind foreground content.
English keeps the native 500x15 strip and legacy wrapping. Localized text uses
measured bidi/fallback wrapping and grows upward with stable full-target metrics.
Coverage/layout prepare before replacement; unsupported targets fail explicitly.
TextBox preparation and legacy wrapping now live in the UI library alongside
their three consumers. UI depends on paragraph layout; layout does not depend
on UI. Existing rendering/link checks validate that dependency direction.

The shared caption mechanism owns the default tooltip pace of 50 ms per grapheme.
Catalog IDs and selected `login.help` remain unchanged. No action rule, Lua API,
runtime tag, dependency version or saved schema changes.
[Evidence](docs/evidence/tooltips.md) records native triggers, geometry, cache and
lifetime rules, localization extensions and executed-check limitations.

## M6c2a selected login Exit

Base `0.3.0` adds `org.hackerelite.base:login.exit`, with `activate() -> nil` and
required feature `login-exit-v1`. LoginExit activates that selected instance before
binding both icon and label. Its VM owns transient Lua state; control/host callbacks
hold weak references, so cancellation or an old owner's destruction cannot remove
a replacement binding. Content selection and the shared MessageBox outlive it.

Host `request_close()` and `show_message(title_id, body_id)` stage at most one
effect per call. Only a successful nil return publishes it. No request suppresses
Exit; failures cancel the context, show fixed catalog-owned feedback and keep
login open without invoking the default provider. Strings use the selected
provider/dependency scope. The default rule requests immediate
close; the installed reminder example replaces it with custom Lua and catalogs.

The event loop observes close after dispatch, stops before the next queued event
and unwinds through RAII. Platform quit remains a separate lifecycle path. Live
smoke mode exercises the selected Exit route and a second queued release; a custom
rule that keeps the window open gets ordinary window close after UI presentation.
The new host surface advances the runtime tag to `org.hackerelite.lua-5.5.1.v3`.
Lua/numeric patches and script API version 1 are unchanged; gameplay fingerprints
change. [Evidence](docs/evidence/login-exit.md) records staging, lifetime, version
and validation contracts. Navigation requests follow below; profiles and
onboarding remain later work.

## M6c2b navigation requests

M6c2b adds [LoginActions](src/ui/login_actions.h), which owns separate selected
Proceed/New User/Options VMs. Base `0.4.0` declares `login-navigation-v1` and
runtime contract v4. Proceed receives an owned UTF-8 Name snapshot; Code is never
exposed. Rules stage one destination request or scoped message, publish only on
successful nil return and disable only the failed provider. All modules initialize
before any callback binding changes. Weak callbacks preserve replacement owners.

The application consumes the owned single pending slot after dispatch. Until
destination migration, a catalog-owned unavailable box leaves login usable.
New User clears the tooltip only on committed navigation. Profile I/O,
onboarding flags/timers, Options and music remain later work. Automatic error logs
contain provider identity, since script diagnostics can echo Name.
[Navigation evidence](docs/evidence/login-navigation.md) records native ordering,
the typed host contract and the temporary destination consumer.

## M7a1 profile discovery

[ProfileDirectory](src/profiles/profile_directory.h) owns an explicitly selected
active directory and returns a fresh owned filename/name snapshot in host order.
It follows native first-lowercase-`.usr` matching without opening contents,
sorting, deduplicating or filtering file types. Failed scans return an error and
no partial roster. This is filename-format and filesystem mechanism in C++;
selection/retirement policy will use the content-pack path in subsequent slices.

The directory is independent of retail resources. No implicit HOME path,
directory creation, ScummVM target-prefix import or write operation is added.
Keep original files opaque. POSIX filename bytes remain bytes; Windows console
arguments/paths are wide and filename conversion uses UTF-8. The installed
profile probe emits readable UTF-8 or null plus complete hex bytes, so invalid
legacy text is not silently replaced. UI text conversion remains a separate
explicit boundary. The library has no SDL/ICU/JSON dependency; only its probe
adapter uses the existing pinned JSON library. No dependency, pack/runtime
contract or toolchain floor changes.

[Evidence](docs/evidence/profile-discovery.md) records native/source differences,
error behavior, installed tooling and host-specific verification limits.

## M7a2a field caption ownership

LoginInput now prepares pending Name/Code reveals through the existing
CaptionReveal clock/grapheme mechanism. The caller retains a unique FieldCaptions
guard; input observes its shared state weakly. Cancellation, owner destruction,
replacement and removed control identities stop work without following stale
names or cancelling a newer request. Use the guard on the input's owner thread.

Both full targets validate before publication. Queued input finishes before
caption updates, so Proceed snapshots current prefixes and typing can be
overwritten by the next pending update. Empty targets preserve live values.
Changed prefixes prepare together before publishing; layout rejection preserves
the previous values and uses existing input feedback. IME preedit is discarded
when a new request or prefix replaces it, while focus stays with the manager.

The mechanism takes an explicit pace and contains no default Name/PASSWORD rule.
The roster binding below supplies the selected Lua rule/host request. M7a2a
itself changed no Lua API, pack/runtime version, catalog, dependency or saved schema.
[Evidence](docs/evidence/field-captions.md) records native edit/reveal ordering,
numeric boundaries and validation limits.

## M7a2b roster and selected fields

[LoginRoster](src/ui/login_roster.h) owns an ordered ProfileListing snapshot,
numeric row controls, one selected behavior instance and its accepted field guard.
Filenames stay separate from displayed names. Weak state/control identities keep
old callbacks from following refreshed rows or removing newer registrations.
Refresh preserves VM state and accepted animation; owner cancellation stops its
own guard and removes its rows. Fonts, content, controls, messages and input
outlive the roster. Its SDL view draws before boxes and restores clipping.

Live login accepts one explicit `--profiles` directory, independent of assets.
Without it, rows are empty; no directory is inferred or created. Discovery opens
no contents. UI preparation requires valid UTF-8 and font coverage before binding
all rows. Failure clears the snapshot and uses authored catalog feedback without
changing fields. A later valid refresh can recover. Legacy byte transcoding is
pending; the filename probe still preserves those bytes.

Native row order, duplicates, empty names, geometry and reference ASCII wrapping
are preserved. Unicode uses existing measured shaping with RTL start alignment
and explicit fallback fonts. Fixed row height can reject taller glyphs. Converted
SDL events outside an enabled logical canvas clear pointer state without hitting
off-canvas controls, preventing letterbox-bar selection of long rosters. This
uses the application's default viewport/scale; it is not custom viewport clipping.

Base `0.5.0` adds `login.select-agent` with `login-roster-v1`, exactly
`select(string) -> nil` and null state schema. ContentSet selects/activates it
before row binding. Lua receives the current row caption, never paths or Code.
The default requests Name/PASSWORD/50-ms animation; custom providers share
`animate_fields(name, code, pace)` and scoped plain `show_message(title_id, body_id)`.
Zero or one request stages until successful explicit nil return. Suppression,
rollback or a failed later call leaves earlier accepted work intact; failures
disable that context with generic feedback and never invoke the default. Logs
contain provider identity only because Lua diagnostics can echo Name.

The runtime tag advances to `org.hackerelite.lua-5.5.1.v5`; Lua release, numeric
patches, script API and dependency/toolchain pins are unchanged. The installed
English/French roster example demonstrates message/field replacement with transient
VM state. No save schema, loading or retirement is added. The
[evidence](docs/evidence/login-roster.md) records native/source mappings, lifecycle,
privacy and check limits; [pack documentation](docs/CONTENT_PACKS.md#implemented-m7a2b-roster-selection)
defines the extension contract.

## M7b1 checked retirement storage

[ProfileRetirement](src/profiles/profile_retirement.h) owns absolute active/retired
directory selections. Each attempt resolves existing directory identities and
validates flat names and file aliases before writing. It creates no directory,
infers no HOME/retail path and keeps profile bytes opaque. Discovery remains
read-only and independent. Nested retired directories are allowed.

The fixed storage bundle preserves existing session slots before optional `.tmp`
and required `.usr` copies. Checked source reads, writes and close precede active
deletion. Profile removal gates session removal. Stage/error results contain no
entered text; optional companion errors do not decide success. Multi-file failure
can leave retired copies/partial destinations and active orphans; there is no
rollback or crash-durability claim. The standard streams use bounded memory and
native Windows paths without adding a dependency or codec.

Portable write names reject control/separator/reserved-device forms. File entries
must be regular; aliases to active files and multiply-linked destinations reject.
These safeguards require quiescent storage and do not protect against concurrent
path replacement. They are stricter than native unsafe copying and read-only
discovery, with explicit failure instead of filename conversion.

Bundle layout and verified-copy deletion gates are C++ state integrity. The M7b2
binding below supplies selected policy without filesystem paths or bypassing
those gates. M7b1 itself introduced no application callback, Lua surface,
pack/runtime version, string, saved schema or toolchain change. The
[evidence](docs/evidence/profile-retirement.md) separates native ordering,
ScummVM session protection, standalone validation and real-file checks.

## M7b2 selected retirement

[LoginRetirement](src/ui/login_retirement.h) owns one selected base/custom VM,
icon/label callbacks and weak dialog/Name identities. All selected modules
activate before bindings publish. Cancellation closes only its own box, and
stale owners cannot follow new controls or cancel newer bindings. Content,
controls, messages, roster and explicit directory services outlive the adapter.
Field animation belongs to input/roster and survives retirement refresh.

Default Lua owns the prompt byte budget, fresh exact membership decision,
qualified catalog IDs, empty Yes skip and retire-before-refresh sequence. Yes
closes the box before rereading full current Name. Unicode prefixes clamp to
whole graphemes; reference ASCII preserves the native 255-byte bound. Code never
enters this VM. The shared box preserves mouse-only blocking and keyboard editing.

Queries execute during exported calls; dialog or retirement/refresh requests stage
until successful explicit nil return. A call permits one dialog, one retirement,
one refresh or retirement followed by refresh. Failed scripts discard staged work,
disable that context and show common feedback without fallback. Checked storage
failure is a separate result, adds no dialog and does not disable the VM; the
default still refreshes. Committed synchronous storage has no rollback/cancellation
guarantee. Automatic logs omit Name and script diagnostic detail.

ContentSet::format now shares plain lookup's provider/direct-dependency scope.
Formatted bodies take named string `agent`; titles stay plain. Base `0.6.0`
adds `login.retire-agent`, `login-retirement-v1`, activate/confirm string-to-nil
exports and two authored missing-configuration strings. Runtime contract is v6;
Lua/numeric patches, API 1, dependency/toolchain pins and saved schemas are unchanged.

Live `--retired-profiles` requires explicit `--profiles`; neither creates a
directory. No storage selection yields explicit default unavailable feedback for
a matching Name. Smoke never retires files. The English/French dry-run example
replaces confirmation/text without file work. The
[evidence](docs/evidence/login-retirement.md) records policy/API mapping,
default/custom behavior, checked storage and current verification limits.

## M7c1 read-only onboarding records

[OnboardingProfiles](src/profiles/onboarding_profile.h) reads the source engine's
116-byte `UPLKONBD` v1 record into owned registration, gateway and stage values.
These are legacy bytes and storage fields, independent of menus and Lua. This
format was created by the ScummVM engine; it is not a native Uplink world save.
The reader also accepts one gzip or zlib stream using already-pinned miniz 3.1.2.
Recognized compressed input is limited to 64 KiB; decompression uses a fixed
117-byte output buffer. Size, compression integrity, payload CRC/version/fields
and filename identity must pass before publication. The bounds are standalone
resource limits, not recovered game rules.

The reader captures an absolute explicit directory and resolves its root afresh
on each load. It creates nothing and reads only regular `.usr`/`.tmp` entries.
An existing completion must independently decode, match credentials and gateway
exactly and have connected stage 2; failure never falls back to the primary.
All errors preserve caller state and file bytes. Paths must stay quiescent during
the operation. The existing retirement flat-name guard is shared unchanged;
the codec additionally applies the source schema's 63-byte name limit and syntax.
ASCII filename/name comparison ignores case; other bytes compare exactly.

The installed profile probe adds `--read ACTIVE_DIRECTORY NAME`, with structured
record/error output and no password output. Raw legacy name bytes remain available
as hex; no encoding or source filename namespace is guessed. The record has no
gameplay identity. Decoder success does not authorize restoration or a default
provider fallback. M7c2 owns load-error presentation/routing; M8/M9 must decide
legacy migration and validate persisted content identity before a playable restore.
M7c1 introduced no writer, host operation, Lua API, pack/runtime version, dependency
or toolchain change. [Evidence](docs/evidence/onboarding-reader.md) records
the schema, source/native distinction and validation limits.

## M7c2 selected load feedback

Live `--profiles` now supplies discovery and an independent read-only
[OnboardingProfiles](src/profiles/onboarding_profile.h) service for the same
explicit directory. After dispatch, the app consumes the selected Proceed's owned
Name through [LoginLoading](src/ui/login_loading.h). Each attempt reads fresh
temporary state. Code, live fields, roster and files are untouched; no record is
restored or retained as a playable session.

The selected `org.hackerelite.base:login.load-feedback` provider receives only
`report(status: string, stage: integer) -> nil`. C++ owns validation; Lua owns the
response. `ready` means the legacy record decoded, with stage 1 or 2. All failures
use stable codec codes and stage 0; no storage selection reports `unavailable`.
The probe shares the codec's code names. Credentials, paths and legacy bytes never
cross this feedback API. Default Lua chooses authored catalog messages for missing
configuration, bad names, I/O, unsupported/corrupt/future records and unavailable
selected/connected destinations. Custom feedback may change or suppress messages;
it cannot bypass validation or restore a session through this contract.

One scoped plain message stages until successful explicit nil return. Failed
type/scope/budget/script calls discard it, disable that VM and use common action
failure feedback without default fallback. Cancellation publishes nothing. The
consumer replaces/closes only its own dialog identity and preserves unrelated
boxes. Runtime diagnostics stay separate from storage results; automatic logs
identify the provider without user-entered data. Repeated healthy attempts retain
VM state and can retry corrected files.

Base `0.7.0` adds `login-load-feedback-v1`; the runtime contract advances to v7
for this host/invocation contract. Lua 5.5.1, numeric fixes, script API 1 and all
dependency/toolchain pins are unchanged. Current examples/fixtures pin base
`0.7.0`. The old blanket Load-unavailable consumer and its catalog body are
removed; New User/Options remain explicit temporary destinations.

This is immediate bounded reading after dispatch, before a loading screen/timer
has migrated. Native Proceed's 1 ms Script91 scheduling and world restoration
remain distinct. M7c3 restoration depends on M8/M9 destinations and an explicit
legacy/content-identity transition. [Evidence](docs/evidence/login-loading.md)
records recovered ordering, authored feedback and local checks.

## M8a1 concrete login screen lifetime

[LoginScreen](src/app/login_screen.h) is the app's concrete live-login owner. It
contains controls/input, selected help/action/Exit/roster/retirement/load VMs,
message state and renderer caches. Member order destroys caches and callback
adapters before input, controls and help. Removing it stops SDL text input,
cancels field/help work and drops pending requests/dialogs. Creating another screen
against the same shared startup data creates fresh controls and VMs and lists
profiles again. Existing on-disk files and frozen content remain outside that
lifetime.

`CatalogLoginData` now contains shared ICU/content/assets/storage plus the static
preview scene; live UI state has one owner. The `hacker-elite-frontend` CMake target
holds startup composition and LoginScreen, allowing lifetime checks to exercise
the same composition as the application. It depends on existing login mechanisms;
UI modules do not depend on app startup types. There is no screen hierarchy or
general engine compatibility layer.

Draw order remains login, roster, input, messages. Update order remains help,
field captions, messages, tooltips, now with one caller-supplied millisecond value
for the pass. Cursor drawing retains its separate whole-second wall clock.
At M8a1, event/request dispatch and temporary feedback remained in the app loop;
M8a2 below moves live routing into its concrete frontend controller.
A failed replacement constructor does not publish its controls or alter another
screen's input session. Shared startup services, window and renderer must outlive
every screen; ICU is shared through its existing owner, never reinitialized for a
replacement.

This is the prerequisite for M8a2 New User screen replacement. It introduces no
game policy, Lua host operation, string, pack/runtime version, dependency or
toolchain change. Base remains `0.7.0` and runtime v7. Native remove/delete/create
ordering and the initial-loading timing recovered for the next slice are recorded
in [evidence](docs/evidence/frontend-screen-lifetime.md). M8 onboarding remains
unimplemented after this ownership slice.

## M8a2 New User and initial loading

[Frontend](src/app/frontend.h) owns the active LoginScreen or LoadingSequence plus
its view. The app delegates live input, drawing and updates to that controller;
the shell still owns SDL quit/window-close handling and presentation. A selected
New User request prepares its replacement before dropping login. Constructor or
start failures keep login usable with common action feedback. Return prepares a
fresh login before tearing down loading. UI instances and pending work cannot
follow the replacement; shared content/assets/storage persist.

[LoadingSequence](src/ui/loading_sequence.h) supplies the native blank status at
654,738, size 370x20, on the existing 1024x768 logical canvas. It owns one scoped
timer and CaptionReveal. Selected `onboarding.initial-loading` exports `start`
and `advance`; staged `wait`/`reveal_status` requests commit after explicit nil
return. Default Lua waits strictly more than 2000 ms, then reveals the catalog
caption over 1500 ms. Late frames start from actual dispatch time. At most one
timer fires per update; unsigned elapsed checks support wrap with observation
gaps below 2^31 ms. There is no global timer registry or retained screen pointer.

Failed exported calls discard staged commands, disable that context and retain
prior visible state with common failure feedback. Module/init failures never
publish the candidate screen. Return is an engine-owned source extension, with
catalog-owned label/tooltip; it stays usable after a custom loading failure.
It is independent of initial-loading policy, like a shared dialog's Close control.
No provider error calls the default loading rule.

Reference English preserves native text wrapping, baseline, clip and geometry.
Localized/custom text uses measured Unicode layout and may use the full footer
width, 10,738,1004x20, without splitting graphemes. Unusable glyphs/layout reject
explicitly. The source-derived themed background cache now lives in
[ButtonBackgrounds](src/ui/button_background.h), shared by message boxes and
Return without changing gradient sampling. The loading view clears the themed
background and draws no login art, fields or logo.

Base `0.8.0` adds `initial-loading-v1` and three catalog IDs; runtime advances to
v8 for the new host/invocation semantics. Lua/numeric fixes, API 1, dependency and
toolchain pins are unchanged. Current examples/fixtures pin base `0.8.0`.
The old New User unavailable consumer/body is removed; Options remains explicit.

This slice stops after the first connection-status caption and permits Return.
Diagram/movement, dialling/acknowledgement, public-server pages, first-time
preferences, audio, world/session state and saves remain later work. No flags or
profile bytes are written. [Evidence](docs/evidence/initial-loading.md) records
native anchors, the pack contract, checks and deliberate differences.

## M8a3 connection diagrams and movement

The selected initial-loading rule now advances through the local computer/key
and arriving public server/lock. Lua owns phase order, waits, element identities,
asset names, rectangles and movement destinations/durations. The current view
holds after movement completes; dialling, audio and the public-server handoff
remain later work.

[LoadingScene](src/ui/loading_scene.h) owns a bounded candidate scene. Its new
`initial-loading-scene-v1` host operations stage image/link creation and movement
alongside existing caption/wait commands. Only successful nil return publishes
controls. Script/type/range/resource failures discard the candidate, cancel
accepted movement at its last visible position and preserve engine-owned Return.
Older custom initial-loading-v1 rules need not request scene capabilities.

CatalogLoginData now retains its resource mount and asset variant for lazy scene
reads. Login/preview startup does not require onboarding art. Symbolic image names
map to four known retail resources; macOS assets select localhost_mac, while the
Windows/Linux set selects localhost_linux regardless of host OS. Decoded images
retain native 0.85 alpha preparation and opaque RGB drawing. No arbitrary paths,
image scaling, custom image imports or persisted scene state are added.

Scene controls preserve registration order and ordinary image pointer defaults;
horizontal links are passive. Return is raised after publication, retaining its
identity and input priority even when custom art overlaps it. Drawing clips images
to their authored rectangles and links to two covered rows. The adopted source
connection color is 77,128,255; this does not claim native OpenGL quantization parity.

Movement stores float rates and truncates each signed displacement before adding
its origin, then snaps at duration equality. Updates run after one eligible Lua
timer dispatch. Late frames start new movement at actual dispatch without catch-up.
Cancellation/Return destroys pending work with the scene. Resources/fonts/content
outlive screens; view textures retain their decoded images. No global animation
registry or generic screen hierarchy is introduced.

Base `0.9.0`/runtime v9 record the expanded host contract. Lua/numeric patches,
script API 1 and dependency/toolchain pins stay fixed. [The pack guide](docs/CONTENT_PACKS.md#implemented-m8a3-loading-scene)
specifies bounds and signatures. [Evidence](docs/evidence/loading-scene.md)
separates verified native phases from source rendering and deliberate extensions.

## M8a4 dialling and acknowledgement

The selected loading Lua now owns the public-server number, byte scan, digit
pace, completion and acknowledgement. It waits strictly more than 800 ms after
server arrival, shows the dialler and consumes at most one eligible digit per
invocation. Zeroes/punctuation stay in displayed prefixes but do not select keys.
A following eligible pass completes the number. Acknowledgement creates the
square diagonal link, reveals the catalog caption over 800 ms and schedules a
strict 900-ms timer. The current continuation then holds until Return/window close;
public-server navigation and world generation are not implied.

One [PhoneDialler](src/ui/phone_dialler.h) per loading screen holds copyable
candidate presentation without digit clock, parsing or completion rules. It borrows
the retained resource mount
and font, lazily decodes eighteen key images and stages widget show/display/hide.
Its fixed composite geometry is a C++ UI mechanism like a message box. Candidate
commands share the loading invocation's successful-nil publication boundary.
Rejected commands retain accepted controls/prefix and cancel selected pending work.
Accepted scene/caption/timer effects publish before dialler removal. Teardown
removes only retained widget control identities, then the screen's remaining work.

Keys and the number control retain ordinary pointer defaults; clicks never edit
the scripted prefix. Programmatic highlighting does not request a tooltip. Normal
and highlighted TIFFs use opaque RGB drawing; pressed shares highlighted art.
Visible redial retains geometry/caption. Hide/show recreates controls; stale
identities cannot remove a replacement. The view owns textures and retained image
handles and renders the panel/number with existing theme/text services. Return
keeps drawing and pointer priority above widget/scene content.

`initial-loading-dialler-v1` extends the existing behavior with show/set/hide,
a square down-right connection primitive and caller-supplied uint32 uptime.
The clock is readable only during an exported invocation. Lua uses it to preserve
native's first interval from zero; later waits start at actual dispatch without
catch-up. A prefix is protocol text, limited to 63 printable ASCII bytes matching
the supported native buffer, not a catalog message. The acknowledgement is a new
qualified base catalog ID. Runtime v10/base `0.10.0` record the expanded contract;
Lua/numeric patches, API 1, dependencies and toolchain pins are unchanged.

[The pack guide](docs/CONTENT_PACKS.md#implemented-m8a4-dialler-presentation)
specifies hosts, bounds and staging. [Evidence](docs/evidence/loading-dialler.md)
records native phone/Script92 control flow, exact strings and deliberate limits.
Audio, first-time preferences, world/session creation and persistent onboarding
remain later work. There is no fake public-server handoff after the timer.

## M8b1 public-server About page and handoff

Selected initial-loading Lua now requests the public-server page after its strict
acknowledgement timer. Frontend consumes that owned intent after the active-screen
update, prepares PublicServerAbout and its view, then replaces loading. Constructor,
metadata, script-start or view preparation failures retain loading and common
feedback. Return creates fresh login. There is one concrete active screen, with no
shared callback registry or generic screen hierarchy. No world/session is created.

[PublicServerAbout](src/ui/public_server_about.h) owns its controls, caption,
dialogs/tooltips and selected `onboarding.public-server-about` VM. Its start/activate
exports use staged present, menu-request or message effects, at most one per
successful explicit nil call. C++ owns the fixed message-page layout and rendering;
Lua owns catalog selection, reveal duration and OK/Return policy. Failed exported
calls discard staged effects, stop that VM/caption and preserve accepted visible
state with common feedback. Custom suppression and errors never run the base rule.

Default About uses native title/subtitle fonts, colors, rectangles and baselines,
text-button wrapping and 2000-ms body reveal. Reference English keeps native byte
layout; custom/localized text uses measured Unicode with whole-grapheme reveal,
retained catalog locale/provider and a stable body baseline. Unusable labels/body/
tooltips reject before publication; tooltip preflight registers no controls and
starts no animation. The page draws no login/loading art and requires no new
retail images. Menu art moves to its actual consumer in M8b2, rather than inheriting
the source controller's early preload.

Mouse-up, Return and keypad Enter invoke selected activate, including during body
reveal; Escape has no action. The engine-owned Return control remains separate.
The next menu page is not implemented in this slice, so accepted menu intents get
explicit unavailable feedback while About stays usable. This is a temporary
destination boundary, not native menu behavior. Callback dispatch returns before
any screen replacement; queued input is not replayed into a newly prepared page.

Base `0.11.0` adds `initial-loading-handoff-v1`, `public-server-about-v1`, the About
behavior/script and six catalog IDs. Runtime v11 records the new host semantics;
Lua/numeric patches, script API 1 and dependency/toolchain pins stay fixed. New
catalogs include the native heading, subtitle, exact body, OK/tooltip and authored
pending-menu feedback. There is no persistent schema or first-time/profile write.
[Pack contracts](docs/CONTENT_PACKS.md#implemented-m8b1-public-server-about) define
the APIs. [Evidence](docs/evidence/public-server-about.md) separates native
world-generating Script32 from the source-owned UI handoff and rendering limits.

## M8b2 public-server menu

About's accepted menu request now prepares a PublicServerMenu and its renderer
before replacing About. The menu owns its controls, animated rows, tooltip/dialog
state and selected `onboarding.public-server-menu` VM. Its three image states load
at presentation and upload before initial replacement. Failure keeps About and
Return usable. Both icon and label dispatch their row's semantic action after
normal release-position hit testing. About navigation creates a fresh caption;
menu reentry restarts both movements. Enter/keypad Enter/Escape have no menu action.

Default Lua chooses native catalog IDs, 500/1000-ms durations and About/membership
policy. C++ supplies the recovered fixed two-row layout, shared bitmap states,
float-rate interpolation, clipping and negative-origin draw suppression. This
presentation API is deliberately specific to this page; arbitrary menu widgets,
security filtering and other computer menus remain future work. The reference
labels keep unclipped MenuText/font-7 drawing at y+20; custom/localized labels use
measured Unicode regions translated with the control. Both pages share RemoteText
preparation/drawing without a screen base class or callback registry.

Start and activate stage at most one page, destination or scoped message until
successful nil return. Failed calls cancel that VM and its movement, retaining
accepted controls with common feedback. Module execution remains lazy. Frontend
consumes selected start intents on a later event/update pass, preventing
recursive redirects during construction; input callbacks finish before replacement.
Membership requests currently show explicit unavailable feedback on the menu.
M8b3 supplies that page before the registration form. No world, preference,
profile/session, audio or saved-state operation is added.

Base `0.12.0` and runtime v12 add `public-server-menu-v1`, its behavior/script and
five native catalog IDs plus membership feedback. The prior temporary menu
feedback is removed. Lua/numeric patches, script API 1 and dependency/toolchain
pins are unchanged. Current examples pin base `0.12.0`. The
[pack guide](docs/CONTENT_PACKS.md#implemented-m8b2-public-server-menu) defines the
API; [evidence](docs/evidence/public-server-menu.md) records native/source boundaries.

## M8b3 public-server membership

PublicServerMembership is the next concrete screen owner. It presents the native
package description immediately, reusing RemoteText, themed buttons and scoped
message/tooltip services. Default Lua chooses native catalog IDs and maps Cancel
to the menu and Continue to registration. C++ owns the fixed dialog geometry,
validated text/layout and owned intent delivery. Enter/keypad Enter activates the
registered Continue mouse-up callback without a synthetic pointer-down; Escape
has no action. Engine Return creates fresh login state. No assets are required
beyond the shared fonts/theme.

Frontend prepares the selected model/view before replacing the menu. Failure
keeps the menu with common feedback and Return. Exported calls stage one page,
destination or scoped message until successful nil return. Failed actions stop
that VM and retain accepted text/controls without default fallback. A custom
provider can suppress presentation, change action policy or replace text; it uses
the same activation and scoped lookup path. Start redirects wait for a later
event/update pass. Registration still reports its pending destination until M8b4.

Frontend retains the first accepted menu CPU image bundle across About/menu/
membership navigation. Each screen keeps its own controls, movement and renderer
textures. Cancel therefore restarts movement with fresh control identities and
requires no new retail reads. Failed candidates cannot publish a replacement
bundle. Successful Return to login releases this onboarding bundle; reentry can
load a fresh one. This follows source page-to-page sharing while retaining M8b2's
deliberate first-load boundary at the actual menu consumer.

Base `0.13.0`/runtime v13 add `public-server-membership-v1`, its behavior/script,
six native catalog IDs and registration feedback. The temporary membership
feedback entry is removed. Current examples pin base `0.13.0`. Lua/numeric patches,
API 1 and dependency/toolchain pins stay fixed. The description retains the native
fixed 3000-credit wording but performs no financial state change. No world,
profile/session, preferences, audio or saved schema is added. The
[pack guide](docs/CONTENT_PACKS.md#implemented-m8b3-membership) defines the API;
[evidence](docs/evidence/public-server-membership.md) records the native/source map.

## M8b4a configured input fields

LoginInput now accepts an InputConfiguration containing field IDs/styles and the
Enter target. Its existing constructor delegates to the Name/Code/Proceed setup.
Field values, shaping and composition retain their own style rather than deriving
masking from login IDs. The caller still owns controls and editable registration
order; construction assigns no initial focus. Duplicate/missing field IDs and
unknown styles reject before changing another owner's platform input state.

Four presentation roles cover the actual callers. LoginName/LoginCode retain
PasswordBoxBackground, DefaultText and reference right-column coverage. Text uses
Background, DefaultText and TextBorder, with native wrapping/blinking. Password
uses full-width Background and opaque white mask/border, without wrapping or
blinking. Both hidden styles mask whole graphemes, including IME preview; original
secret bytes never become preview glyphs. This preserves the existing Unicode
extension to native byte masking. Composition and SDL input hints use each role.
Enter invokes the configured mouse-up callback after IME confirmation; callbacks
may destroy the input owner. The existing two-field caption API rejects other
field counts before editing or indexing its two-target state.

This is the input mechanism required for registration's three fields. The live
form, its initial/localized text, selected validation, storage preflight and owned
draft remain M8b4b. There is no registration success, profile write or new script
host. Base 0.13.0/runtime v13, catalogs, dependencies and toolchains remain fixed.
[Evidence](docs/evidence/configured-input.md) records native rendering and source
mapping. The configured-input contract checks three fields, independent values,
Tab/removal, masked IME, exact palette pixels and callback teardown on real SDL.

## M8b4b registration and owned draft

Membership Continue now prepares a concrete RegistrationScreen before replacing
its page. The screen combines the selected scoped VM, a fixed native form,
LoginInput and drawing owners. Start must provide one complete page and all three
fields, or suppress the form entirely. Later presentation is rejected so scripts
cannot replace controls behind the editor. Engine Return remains available.

The default Lua provider owns 63/32-byte prefix selection, native validation
order, placeholder comparison and catalog feedback. C++ hosts provide whole
UTF-8 grapheme prefixes, scoped lookup, read-only filename preflight and checked
draft acceptance. Each submit stages one message or draft and commits only after
explicit nil. Errors cancel that provider without clearing the fields or calling
a default rule. Input/VM cancellation discards pending acceptance.

ProfileDirectory::checkNewAgent examines only the explicit active directory and
reserves ASCII-insensitive .usr prefixes plus .tmp/.state0/.state1 entries.
Portable flat-name/device checks and trailing-space rejection protect future
storage. A scan is advisory, not a reservation. Missing directory configuration
is an error; no path is inferred or created. Future profile writes must repeat
these checks and define the UTF-8/legacy-record boundary explicitly.

Frontend takes ownership of an accepted AgentRegistration. The screen retains
its one-accept guard even after transfer; successful Return to login discards the
draft. Gateway selection still shows pending feedback. No world, profile/session,
financial, preference or audio state is created. Native ASCII behavior is retained;
whole-grapheme truncation and comparing a translated placeholder are deliberate
Unicode extensions. No submitted text or password is logged.

Base 0.14.0/runtime v14 add registration-v1 and onboarding.registration through
the same public selection/host path as custom packs. Current example dependency
pins advance together. Lua 5.5.1, numeric patches, script API 1, dependencies and
toolchain pins remain unchanged. The prior temporary registration feedback is
removed. [The pack guide](docs/CONTENT_PACKS.md#implemented-m8b4b-registration)
defines authoring; [evidence](docs/evidence/registration.md) separates native rules,
source storage extensions and deferred Script33 world mutations.

## M8b5a gateway map and selection intents

Registration acceptance now prepares NearestGateway and its uploaded texture
before discarding the form. Frontend retains the owned registration draft.
Resource/provider failure retains that form and draft; closing the error box
retries the destination. Return creates fresh login and releases both the map
and draft. Diagnostics identify a provider without entered text or credentials.

The selected onboarding.gateway-selection provider owns city order, both native
coordinate tables, title/help/tooltip IDs, help duration and click policy. C++
owns the fixed 1024 canvas, validated rational projection, image decoding,
rendering, controls and staged request integrity. All 16 projected native points
match without platform-dependent long-double arithmetic. A start-only page may
have a custom subset of location slots, or be suppressed without map assets.
Each successful activate commits at most one request/message after explicit nil;
a failed call cancels its VM without changing accepted controls or calling a
default rule. Cancellation drops pending requests and caption work.

Live --world-map defcon|original selects the source map variant, default DEFCON.
It changes no preferences. The map keeps its decoded image and uses linear SDL
texture sampling at its native display rectangle. ImageTexture now supports
explicit sampling and positive scaled draw dimensions; existing callers retain
nearest sampling. Native textured-quad GL_LINEAR was rechecked. The source's
ManagedSurface pre-scaling is not imported. Native texture-edge addressing,
projection offset and raster parity remain unverified.

Native marker/label RGB is white in every pointer state. Labels draw beyond the
7x7 hit region; localized labels fit a validated region within the canvas. Help
uses the shared whole-grapheme caption owner for the native 2000-ms reveal.
Release-position routing, inclusive edges, passive map/help and unbound map keys
use the existing ButtonManager. Audio remains M10.

M8b5a completes presentation and selected requests. M8b5b below adds checked
publication and one-time choice. World mutation and connection handoff remain
later work. Base 0.15.0/runtime v15 add gateway-selection-v1
through the same public API as custom packs; Lua/numeric patches, API 1 and all
dependency/toolchain pins remain fixed. Current examples/fixtures advance their
exact base pins. [Evidence](docs/evidence/gateway-map.md) records native/source
mapping; [the pack guide](docs/CONTENT_PACKS.md#implemented-m8b5a-gateway-map)
defines the implemented hosts and persistence limit.

## M8b5b checked gateway publication

Frontend prepares an owned checkpoint and frozen content identity after a selected
map request. OnboardingProfiles::create rechecks the name, writes/closes a staged
record and publishes it without replacing an existing file. Only success commits
the frontend checkpoint and locks further marker activations, including after the
request is consumed. Failure retains registration/map and permits retry; Return
clears in-memory ownership but leaves a published checkpoint intact. Feedback is
catalog-owned. A feedback error cannot undo an already published record.

New writes use `HEONBD01`, a separate standalone format with UTF-8 registration,
canonical gateway slot/map, checkpoint stage, resolved ContentSet canonical record
and SHA-256, selected-provider schema versions and diagnostic release versions.
Catalogs/locales remain outside gameplay identity. Schema versions describe declared
state contracts, not captured Lua VM state. The decoder accepts matching completion
records but no standalone completion writer or destination restoration exists yet.

The writer uses a private staging directory under the explicit existing root,
checks stream write/flush/close, then creates a hard link to the final `.usr`.
Unsupported links fail without fallback. It removes only its staging data; failed
cleanup after publication preserves success and produces a diagnostic. POSIX
staging/files have owner-only permissions. This is complete-file publication,
not a power-loss durability guarantee. Portable case-folded reservations require
a quiescent namespace; concurrent exact-path publication has one winner. Hostile
directory replacement and storage changes during a transaction are unsupported.

The old `UPLKONBD` reader stays byte-preserving and carries no identity. New saves
never use that format or infer a legacy provider. onboardingCompatibility requires
a decoded record and an active snapshot: canonical identity/digest/schema versions
must match; release diagnostics do not participate. Legacy records require explicit
import. M7c3/M9 must apply that check before live restoration and define supported
legacy conversion and persisted rule-state transport. Current Proceed still only
decodes and reports the pending destination; it does not restore either format.

No Lua host, feature, script, runtime tag, base version, dependency or toolchain
changes. The existing request host remains a staged intent; C++ supplies file/state
integrity through the same consumer for default and custom providers.
[Publication evidence](docs/evidence/gateway-publication.md) records the format,
native/source boundary, checks and storage limits.

## M8b6 gateway explanation and saved-choice handoff

Successful publication now prepares GatewayExplanation and its uploaded server
image before replacing the locked map. Frontend retains the checkpoint/draft across
that replacement. Failure preserves the map and record, with a scoped Yes/No box:
Yes retries the destination without another write; No returns to fresh login. No
automatic error-dialog loop is introduced. Return preserves the file and clears
live onboarding owners only after login is ready.

The selected onboarding.gateway-explanation provider owns native text IDs, whether
to display server art and Done's connection intent. C++ supplies fixed geometry,
checked start-only presentation, passive text, the retained Done keyboard callback,
scoped dialogs and image lifetime. The view uploads requested art before replacement.
A custom provider can omit the art or suppress the page without retail resources.
The existing native-style opaque image and RemoteText paths are reused.

The source preloads the entire connection bundle here. Standalone loads only the
server image used by this page; connection assets remain at their future consumer.
Restoring the server at 490,320 follows the source explanation. Earlier standalone
public-server pages still omit the native persistent art. Full native raster
parity is not established by this resource/geometry mapping.

Base 0.16.0/runtime v16 add gateway-explanation-v1 through the same public selected
API as custom providers. Lua/numeric patches, API 1 and dependency/toolchain pins
stay fixed. HEONBD01's format is unchanged; new gameplay identity differs from v15
and no checkpoint converter or playable restore is supplied. M7c3/M9 must validate
identity and define supported migrations. M8b7a below consumes Done with the
connection scene while preserving the selected checkpoint.
[Evidence](docs/evidence/gateway-explanation.md) records native/source contracts,
text identity, host boundaries, checks and limits.

## M8b7a shared loading sequences and gateway movement

Done now prepares a gateway LoadingSequence before replacing GatewayExplanation.
FirstLoading is renamed to [LoadingSequence](src/ui/loading_sequence.h) so both
initial and gateway flows share timer order, caption reveal, staged scene effects,
Return, errors and view ownership. An explicit Initial/Gateway kind selects one
behavior ID and its feature-gated host set. This shares mechanisms while keeping
the two selected rules and their replacement contracts independent.

Base Lua owns disconnect/departure/arrival geometry, deadlines, position branches,
caption catalog ID and the terminal dialler intent. LoadingScene supplies bounded cache,
removal, bounds reads and ordering alongside its existing interpolation and pen.
Scene changes remain invocation-local until successful nil. Removed/recreated IDs
get new controls; reordering preserves controls and keeps art behind engine UI.
The gateway is sent behind the lock link. Native late updates can repeat departure
using the lock's current position; the default script preserves that dynamic offset
rather than the source engine's fixed 682. x=640 schedules no follow-up.

Candidate startup retains every default image, including the future gateway, and
the view uploads cached textures before releasing explanation. Missing future art
therefore leaves explanation/checkpoint retryable. Custom providers load only
their requested allowlisted images. Later custom-created textures still prepare
at drawing, under the existing application error boundary.

The frontend consumes requests after the active call/update. M8b7b below replaces
the temporary dialler request with the live widget; the selected checkpoint is
neither rewritten nor completed. Return prepares login first, then releases sequence/view
and live onboarding owners. No key route, world mutation or audio is added.

Base 0.17.0/runtime v17 version gateway-connection-v1 and its hosts. HEONBD01's
format, Lua/numeric patches, API 1 and dependency/toolchain pins stay fixed. v16
records receive no automatic identity conversion or playable restoration. The
[pack contract](docs/CONTENT_PACKS.md#implemented-m8b7a-gateway-connection-movement)
and [evidence](docs/evidence/gateway-connection.md) define the API, source difference,
default/custom checks and deferred dialling/completion boundary.

## M8b7b gateway dialling and acknowledgement

The selected gateway Lua rule now dials 127.0.0.1, restores the diagonal link and
reveals acknowledgement over 700 ms before its strict 3500-ms completion delay.
Address scanning, digit pacing, geometry reads and final intent stay in Lua.
LoadingSequence exposes the existing uptime/show/set/hide presentation hosts to
gateway providers declaring gateway-connection-dialler-v1. It requires the scene
feature and adds cache_dialler/request_completion. The temporary request_dialler
host is removed; initial-loading hosts and behavior selection remain independent.

PhoneDialler gains explicit image prefetch and view preparation. Default start
caches all eighteen keypad images; the candidate view uploads them before releasing
explanation. A missing future keypad image therefore keeps Done retryable. Custom
providers still load only requested images and may suppress presentation without
resources. The renderer, decoder, control lifetime and widget geometry are reused.
Initial loading retains its existing API/lazy creation behavior.

Successful publication preserves callback-before-removal order by committing scene,
caption and timer before hiding the dialler. Completion intent follows those effects.
Failure discards staged changes and retains the accepted widget/control identities;
cancelled work cannot emit a later completion request. The frontend now consumes that intent through
the checked completion boundary below. Native
Script36 connection reset, remote location/startup and source completion persistence
are not implemented by this intent.

Base 0.18.0/runtime v18 record the new feature and changed hosts. HEONBD01, Lua/numeric
patches, API 1 and dependency/toolchain pins stay fixed; v17 records receive no automatic
identity conversion or playable restoration. [Evidence](docs/evidence/gateway-dialling.md)
and the [pack API](docs/CONTENT_PACKS.md#implemented-m8b7b-gateway-dialling) separate
native policy, shared mechanisms, custom checks and deferred completion/audio work.

## M8b7c checked connection completion

The existing selected completion intent now reaches OnboardingProfiles::complete.
It rereads the saved agent and checks registration, slot/map and frozen gameplay/
schema identity before writing. It accepts matching connected state idempotently.
Legacy or incompatible records require an explicit import/migration; they cannot
be relabeled. The complete stage-2 HEONBD01 record is copied from validated storage
and published to .tmp through the existing closed-file/hard-link mechanism. .usr
and existing companions are never replaced. This shares initial-publication code
without introducing a save-backend abstraction or multi-file transaction guarantee.

Frontend prepares its live connected candidate before storage and swaps only after
success. LoadingSequence then cancels selected work and removes scoped scene/status/
dialler/retry controls. Until the real session destination exists, saved feedback
and engine Return remain. Failure keeps selected state and accepted art, stops
remaining VM/timer work and exposes Retry at 270,380,100x20. Enter/keypad Enter uses
the retained callback; it stages one post-event storage attempt. Closing feedback
leaves Retry; no update retries writes or replays the connection automatically.
Cancellation suppresses queued retries. Retry label/layout and tooltip are prepared
with the screen; feedback stays in catalogs. A rendering/allocation failure after
publication does not undo a saved checkpoint.

This is the source engine's integrity/recovery boundary, separate from native
Script36 world/connection actions. Lua still chooses when to request completion;
custom providers use the same writer and cannot bypass identity checks. No Lua,
host signature, API, runtime tag, schema or dependency pin changes. Base 0.18.1
identifies the required UI catalog update; runtime v18 gameplay remains compatible,
with catalog-only edits and diagnostic release versions excluded from
selection identity. [The pack guide](docs/CONTENT_PACKS.md#implemented-m8b7c-checked-completion)
and [evidence](docs/evidence/gateway-completion.md) record failure/idempotency checks
and publication limits.

The source controller opens/restores or creates/persists GameSession before choosing
boot or desktop. That is an M9 prerequisite for the remaining M8 startup handoff.
Completion therefore keeps an explicit pending destination here. M9 must establish
real state/RNG/clock ownership and compatible persistence before this scene is
replaced by boot; M7c3 restoration also depends on that work.

## M9a1 game calendar and date presentation

[GameDate](src/game/game_date.h) is an immutable uint32 serial value with checked
field construction. It uses the source engine's logical 1970 epoch and the native
12-month, 30-day calendar. This is neither Unix time nor an original save layout.
Full-year, one-based fields replace TimeDate; no Common compatibility layer is
introduced. All serial values are valid calendar values; field construction rejects
overflow beyond 2108-02-01 06:28:15. Clock advancement, speed, RNG, world/session
creation and session validity remain separate M9a work.

The calendar value has only standard-library dependencies. A separate
[catalog adapter](src/game/game_date_text.h) formats numeric fields and a selected
month name, retaining provider/locale metadata for each result. Both build in
`hacker-elite-calendar`, which links the existing content services; the model has
no SDL or Lua dependency. The installed `hacker-elite-date-probe` exercises raw
conversion without assets and catalog formatting with explicit ICU/pack inputs.

Patterns, month forms, field order and number padding live in base catalogs and
are replaceable through the existing translation contract. Two exact ICU number
skeletons extend presentation validation: ungrouped integers, and ungrouped integers
with a minimum two-digit width. Other skeletons/custom/date/time formats remain
unsupported. ICU formats numbers only; host calendars/timezones cannot alter a date.
Fallback remains per key, including the month; incomplete translations can mix
languages and the probe reports that selection. This does not establish rendered
language coverage or live-session behavior.

Base 0.18.2 identifies the catalog addition; current examples/fixtures pin it.
API 1, runtime v18, host bindings, save format and dependency/toolchain pins stay
fixed. This adds no VM operation or gameplay rule. Catalog bytes and diagnostic
release versions remain excluded from gameplay identity. The
[pack contract](docs/CONTENT_PACKS.md#implemented-m9a1-game-calendar) and
[evidence](docs/evidence/game-calendar.md) record exact signatures, native anchors,
source provenance and validation limits.

## M9a2 owned randomness and selected starting date

[SessionRandom](src/game/session_random.h) adapts the source engine's portable
32-bit generator, not native libc rand. It owns one scrambled state and accepts
inclusive int32 ranges with checked 64-bit width. Invalid ranges consume no draw;
singleton intervals consume one. Zero construction seeds normalize to one. Future
save validation must reject invalid zero state before constructing a generator.
No host time, global random stream or implementation-dependent distribution is used.

[chooseSessionStartDate](src/game/session_start_date.h) operates on a copy. The
selected `org.hackerelite.base:session.start-date` rule owns the initial date,
hour/minute draws and warmup termination. C++ supplies only checked random/calendar
operations and validates the returned nonzero uint32 date. A transient VM cannot
escape the synchronous call; host use outside choose is rejected. Failure or
cancellation returns no candidate and cannot advance the caller's RNG. Future
complete session creation passes the generator after prior host/account draws and
publishes date and final RNG state together with its complete candidate.

`hacker-elite-session` links the existing calendar/content runtime services and has
no SDL dependency. The installed session probe exposes this starting-date boundary
without retail files. No world/session owner, live clock, seed acquisition,
session serialization or boot consumer is introduced. The source subset omits
native world updates/mission creation and their intervening draws, so this does
not reproduce the native RNG stream or exact starting timestamp.

Base 0.19.0 and runtime v19 identify the new behavior, portable draw semantics and
typed hosts. API 1, Lua/numeric patches, HEONBD01 and dependency/toolchain pins stay
fixed. Gameplay identity changes; previous v18 checkpoints require explicit
compatibility/migration work, not relabeling. Catalog-only edits remain independent
of date/RNG outcomes. See the
[pack contract](docs/CONTENT_PACKS.md#implemented-m9a2-session-starting-date) and
[evidence](docs/evidence/session-start-date.md) for native/source boundaries,
host signatures, rejection behavior and verification limits.

## M9a3 complete starting-state candidates

[SessionState](src/game/session_state.h) owns the supported starting profile,
statistics, date/RNG, gateway inventory, account, six default hosts, links/codes,
routes, initial mail/mission and draft. It contains values, not SDL or Lua owners.
Initial display fields retain the producing behavior, qualified catalog keys and
typed arguments; protocol identities, resource identifiers and player-authored
text remain values. Text is authorized through each reference's frozen
producer/provider. Creation stamps
session.initialize; future mission producers retain their own authority. No English
result is materialized into the model during validation or inspection.

[createSession](src/game/session_creation.h) validates a connected standalone
checkpoint against the frozen selection, prepares nonzero-red mask locations and
returns a complete candidate. Its generator is copied. The selected initializer
builds values, the selected date rule consumes that same generator, and selected
delivery adds mail/mission values stamped with that date. Final checks cover
inventory overlap/bounds, references, IDs, profile identity and text authority.
Failure/cancellation returns no candidate and cannot mutate caller inputs or files.

The engine owns boot-incomplete, generation-zero and disconnected localhost startup
state. Lua owns starting rules, including placement retries, amounts, inventory,
ordered links and deliveries. This is the source's supported world subset, with
portable RNG/precomputed land sampling, not a native World or exact RNG-stream
reconstruction. A std::random_device seed may be acquired for new creation; retain
the resulting generator/candidate across later persistence retries. The mask loader
uses the explicit retail resource set and checkpoint map variant, without another
vertical flip. Hardware definition/layout parsing remains its later UI consumer.

The map and session now share
[one selected coordinate behavior](src/game/gateway_locations.h). Its two arrays
move out of the map script into world.gateway-locations. Both consumers validate
that query's schema/results; a custom physical mapping replaces it explicitly.
The map's existing presentation/pointer behavior remains separate. Shared
[checkpoint identity capture](src/profiles/onboarding_identity.h) replaces the
frontend's duplicate assembly and supplies in-memory validation for creation.

Base 0.20.0/runtime v20 identify gateway-locations-v1, session-initialize-v1 and
their scoped hosts. API 1, Lua/numeric patches, HEONBD01 and dependency/toolchain
pins stay fixed; prior gameplay identities need explicit migration. The installed
session probe inspects complete candidates, redacting credentials, using synthetic
or explicit retail masks and selected catalogs. Its JSON is not a save schema.
See the [pack API](docs/CONTENT_PACKS.md#implemented-m9a3-session-creation) and
[native/source evidence](docs/evidence/session-creation.md). Live ownership,
persistence, clock advancement and boot handoff remain subsequent slices.

## M9b1 compatible session records

[Session records](src/game/session_record.h) encode a complete supported state or
return one checked owned value on restore. HESESS01 is a version-1 strict UTF-8 JSON
payload with CRC32 and a 4-MiB bound. The nested profile reuses HEONBD01 validation;
state retains every supported field, nonzero generation/RNG and typed text origins.
Numeric conversions are checked, including exact binary32 software values and
explicit argument types. No rules execute, files change or live state is replaced.

Restore requires an expected connected checkpoint, exact agent/gateway identity
and matching frozen gameplay/schema metadata. Catalog-only/diagnostic release
changes preserve identity; referenced catalog keys/signatures must remain valid.
Required persistent provider state is explicitly unsupported until an export/import
API exists. Metadata is not a saved VM. Base 0.20.0/runtime v20 remain unchanged.

The installed probe restores an explicit record read-only and prints redacted JSON.
The codec preserves saved connection fields; later live-open policy applies the
native disconnect/reset boundary. Two-slot selection, generation checks, private
file publication and retry are M9b2. See the [wire contract](docs/CONTENT_PACKS.md#implemented-m9b1-session-records)
and [evidence](docs/evidence/session-record.md). Native/ScummVM save import remains
unsupported; this format is standalone.

## M9b2 generation-checked session storage

[SessionStorage](src/game/session_storage.h) reads NAME.state0/state1 in an explicit
existing directory. It rechecks the connected agent and frozen content, chooses
the greatest valid generation and reports recognized-frame recovery. Equal
generations conflict; incompatible content, semantic/text failures, unknown formats,
nonregular files and I/O failures remain explicit errors. Only absent slots mean
no session. Loading never repairs files, creates state or executes rules.

Save encodes a copy, writes, flushes and closes a private staging file below the root,
rechecks the checkpoint and slot snapshot, then renames to the other slot. The
selected record stays untouched. Caller generation advances only after publication;
its remaining fields and RNG/date stay fixed. Cleanup warnings do not undo success.
The caller must retain its prepared candidate across failure/retry.

Storage is quiescent and thread-confined. Snapshot checks are not a multiwriter
lock/CAS. POSIX files use 0600 and staging directories 0700; Windows inherits the
selected directory ACL, with no ACL-management claim. No fsync or power-loss
recovery guarantee is added. See the [evidence](docs/evidence/session-storage.md)
for standard/MSVC guidance and exact failure limits. The installed storage probe
exercises explicit create/load/save-current; the application still needs a live
owner and boot handoff. Base 0.20.0/runtime v20 and both wire formats stay fixed.

## M9c1 prepared session ownership

[SessionOpening and GameSession](src/game/game_session.h) separate a pending model
from live ownership. prepareSession reads checked storage first; existing state
never invokes the synchronous creation factory, mask loader, seed source or Lua.
Only absence creates a complete generation-zero, boot-incomplete candidate for the
requested agent/gateway/stage with compatible identity. The move-only preparation
owns it and a value copy of its selected store. It retains no factory, resources, script contexts or UI objects.

Preparation applies disconnected/localhost-route open state while preserving the
saved route, boot status and all other saved fields. Destination construction can
inspect the const candidate without writes. It remains available across destination
or save failure; abandoning it changes no files or active owner.

GameSession has a stable address. Publication revalidates a restored canonical
snapshot, or saves the retained new candidate, before moving it into live ownership.
Failure preserves both preparation and active state. Success consumes preparation
once, with no allocation after storage commits. Reset frees only active memory.
Cancellation is checked before commit; successful storage is not later cancelled.

The installed storage probe adds --open for creation/restoration through this owner.
This is the ownership foundation; frontend boot/startup routing is M9c2. No game
rule/text, host, base/runtime tag, persisted provider state or wire version changes.
The [pack guide](docs/CONTENT_PACKS.md#implemented-m9c1-session-opening) and
[evidence](docs/evidence/session-opening.md) record lifetime/order, source differences,
checks and the remaining native Disconnect/world side effects.

## M9c2a selected gateway boot

[GatewayBoot](src/ui/gateway_boot.h) is a transient main-thread screen; it borrows
frozen content/fonts and owns one selected VM, timers, presentation, controls and
error feedback. [GatewayBootView](src/ui/gateway_boot.cpp) owns renderer caches.
No session pointer or storage capability is exposed to the screen or script.
The frontend integration remains the next slice.

Base 0.21.0/runtime v21 add session.boot and gateway-boot-v1. Lua chooses delays,
thresholds/check ordering and catalog keys through the same public replacement
contract as custom providers. C++ supplies fixed native geometry, bounded commands,
selected catalog preparation and float32-velocity resize. Each update samples
one strictly due timer before resizing; elapsed time does not cause catch-up.
Successful completion emits an intent once and keeps check rows available until
the caller persists bootComplete. This slice performs no such save or desktop
handoff. done.wav is still an M10 dependency.

Provider effects are staged until a valid exported return. Invalid text/layout,
arguments, results or script execution preserve the preceding frame and stop
pending work. Return remains usable; cancellation revokes callbacks and intents.
The screen uses structural blank captions only, with recovered display strings
in selected boot.* catalogs. The percent formatter has a named integer argument.
The added Text style shares native small-font baseline and DefaultText colour
without the map Location style's white override. No new font or renderer exists.

Both save wire versions remain fixed. Added selected gameplay/runtime content
changes the fingerprint; old v20 checkpoints require explicit migration or fail
compatibility checks. No Lua-state transport is added. Earlier version statements
record their slice's contract; current examples/fixtures require base 0.21.0.
See [pack API](docs/CONTENT_PACKS.md#implemented-m9c2a-gateway-boot) and
[native evidence](docs/evidence/gateway-boot.md). Presentation, persistence retry
and frontend publication are separate reviewable boundaries within M9c2.

## M9c2b frontend session publication

[Frontend](src/app/frontend.h) now owns GameSession at a stable address, a pending
SessionOpening and the boot screen/view. Screens are destroyed before the session
owner. [CatalogLoginData](src/app/catalog_login_options.h) binds optional SessionStorage
to the same explicit --profiles directory as onboarding; it creates no directory
and infers no HOME location. No new configuration path or general service layer exists.

After checked connection completion, the connection VM/timers freeze while its
accepted scene and Return remain available. Frontend prepares a session once,
then constructs the selected boot screen/view and draws its first frame into the
unpresented buffer. Only then does GameSession publish. Successful publication
consumes the preparation and transfers prebuilt owners without allocation or Lua
calls. Elapsed connection preparation, checkpoint writes and session work are
accounted for when rebasing boot timers/resizes at entry.

A failed preparation, destination or save keeps the connection with explicit
Retry/Enter. Once a candidate exists, retries reuse it; a connected checkpoint is
not rewritten and acknowledgement is not replayed. Restore remains read-before-
factory, with no mask/seed/startup rules for existing records. Unsupported saved
provider state and incompatible/changed records receive distinct feedback.
M7c3b now prepares Desktop directly for saved bootComplete sessions, as described
below; they bypass the unfinished boot screen.

Return first prepares login, then releases boot, pending/active state and onboarding
owners; failed login preparation retains them. Closing the frontend releases these
owners without extra writes. At check completion the frontend consumes one intent.
M9c2b retained unfinished rows at the absent destination. M11a3c/M9c2c now
prepare and save real desktop entry as described below. M7c3b adds booted login
restoration; autosave and audio remain subsequent work.

This implements lifecycle/storage integrity in C++; the actual boot rule remains
selected base/custom Lua through gateway-boot-v1. New session rules/text retain their
existing selected providers. New authored session.open.* and session.boot.* feedback
is catalog-owned, including the LTR pseudo-locale. Base 0.21.0/runtime v21, API 1,
wire versions and dependency/toolchain pins stay fixed. Catalog-only additions do
not change gameplay identity. See [evidence](docs/evidence/session-startup.md) and
[pack guide](docs/CONTENT_PACKS.md#implemented-m9c2b-frontend-session-startup).

## M7c3a login restoration

Proceed can now resume compatible standalone selected/connected checkpoints. The
selected `login.load-feedback` provider opts into `login-restore-v1`; default Lua
requests restoration on `ready`, while custom Lua can defer, suppress or request
it through the same guarded host. C++ owns validation and destination preparation.
Code is not authentication, matching native Proceed. Credentials never enter Lua.

LoginLoading reads each attempt afresh, validates canonical resolved gameplay,
SHA-256 and schema identity, and rejects identity-less legacy records or required
saved script state. It stages either one message or an owned restore intent, then
publishes only after successful explicit nil. No custom provider can bypass those
checks. Providers declaring only login-load-feedback-v1 retain their decode-only
status semantics and have no restore host. See the
[pack contract](docs/CONTENT_PACKS.md#implemented-m7c3a-login-restoration).

Frontend keeps a pending restored profile separate from active onboarding state.
Selected checkpoints prepare the explanation, its view and first frame, then
reread the checkpoint before replacing login. Connected checkpoints reuse the
M9c prepared-session path. Existing sessions restore without mask, seed or creation
rules; absent sessions save once before entry. A complete candidate survives
explicit Proceed retries after destination or save failure. A changed candidate
invalidates that preparation. New User and Return release pending ownership only
after their destination prepares successfully.

Failures retain login and its fields, leave saved bytes unchanged and replace only
the restore consumer's own dialog. Successful publication transfers prebuilt owners
without another Lua call. M7c3b below extends this path to booted records. There is
no native save import, converter, login loading animation, native 1-ms scheduling or music in this slice.

Base 0.22.0/runtime v22 record the new host and default rule. API 1, wire versions,
Lua numeric patches and library/toolchain pins remain fixed. v21 gameplay records
fail compatibility explicitly; there is no automatic identity rewrite. Catalog-only
changes remain compatible. [Evidence](docs/evidence/login-restore.md) separates
native loading, source-engine routing and standalone compatibility decisions.

## M9d selected session clock

[SessionClock](src/game/session_clock.h) owns one selected session.clock VM and an
unsigned millisecond boundary starting at zero. SessionOpening prepares it before
publication; GameSession adopts it only after checked restore/save succeeds and
releases it on reset. Failed preparation/publication preserves the old live owner.
The transient boundary and Lua locals are never serialized. Restoring keeps saved
date/speed but starts a fresh clock instance without initialization or delivery.

Frontend updates the session before screen updates. GameSession gates calls until
bootComplete. Default Lua implements pause, strict 1000/150-ms thresholds and one
1/303/3903/86583-second step per invocation, with no catch-up. Pause/speed changes
do not reset the boundary. A positive result consumes now even at UINT32_MAX;
C++ saturates the serial date and uses wrapping uint32 SDL elapsed time. These are
standalone storage/tick conventions, distinct from native signed time conversion.

The replaceable behavior exports advance(speed, elapsed) -> integer and has no
hosts. Custom policy uses the same validation/ownership path and may change pace
or suppress time. Invalid results, budgets, cancellation and script errors preserve
date, stop that instance and throw once; no fallback or per-frame retry occurs.
Frontend records failure without logging script details. Desktop failure feedback,
speed controls and pause UI belong to M11. Clock updates never save, consume RNG,
deliver content or run a world/event scheduler.

This implements the verified no-next-event native branch. Native accelerated time
also clamps to scheduled events and forces world updates; those require the future
scheduler and are explicitly absent. Base 0.23.0/runtime v23 declare the added
behavior contract. v22 records fail gameplay compatibility unchanged. API 1, wire
versions, Lua/numeric patches and dependency/toolchain pins stay fixed. See
[clock evidence](docs/evidence/session-clock.md) and the
[pack contract](docs/CONTENT_PACKS.md#implemented-m9d-session-clock).

## M11a1 prepared HUD header

[HudHeader](src/ui/hud_header.h) supplies the native date/location, logoff and four
speed controls as a component for the future desktop. It borrows the stable
GameSession plus desktop-wide controls/dialogs. Initial labels and fifteen icon
images prepare from a candidate before session publication. The constructor rejects
existing header IDs and removes only its own registrations on failure/cancellation.
Callbacks retain weak state; teardown preserves unrelated controls and dialogs.

The selected desktop.header behavior owns select/resume/logoff policy. C++ validates
one staged effect after successful explicit nil: a supported speed, a pause modal,
a scoped message or an owned logoff intent. Pause atomically opens the dialog and
sets speed zero. Both Close and title invoke selected resume; default chooses one.
Return leaves the modal open. Silent/custom/error providers never run a default
fallback. Errors preserve speed and disable the instance with existing catalog
feedback. Logoff is an intent, with no save/disconnect or screen replacement here.

Date formatting uses existing calendar catalogs. Reference English keeps native
small-font centering/baseline and clipped geometry. Other text uses an unwrapped
shaped line in the same clipped field; the complete caption remains available to
owners, but long localized dates can still clip. Location uses the current route
endpoint or disconnected origin. Selected speed forces the pressed icon without
changing physical pointer state. Header updates do not advance time or service
shared tooltip/dialog animation; the desktop must do each once in frame order.

The component stays in the existing shared UI library. Its view draws only header
controls and restores the caller's clip; the desktop draws shared overlays last.
Later component sections and M11a3c below compose this header into Desktop with
checked logoff. Remaining destination consumers belong to later M11/M12 work.
Base 0.24.0/runtime v24 declare the new host contract and reject v23 gameplay records
unchanged. API 1, wire versions and library/toolchain pins stay fixed. See the
[pack contract](docs/CONTENT_PACKS.md#implemented-m11a1-hud-header) and
[evidence](docs/evidence/hud-header.md).

## M11a2a prepared HUD toolbar

`HudToolbar` prepares the six native image controls alongside `HudHeader` in the
future desktop's shared ButtonManager/MessageBox. It borrows selected content, reads
resources during preparation, owns decoded images and one selected desktop.toolbar VM, and registers
only after durations, catalogs and all eighteen images validate. HudToolbarView
prepares copied textures. Cancellation removes owned identities and its own modal;
replacement controls and unrelated dialogs survive.

Default Lua owns five staggered durations and same-button close policy. C++ owns
fixed geometry, wrapping UI milliseconds, binary32 motion rates, truncated
movement, pointer handling and opaque image selection. Animation is independent
of session speed and modals. The desktop may rebase the start before first update,
without Lua/allocation after publication, and must route shared input/overlays once.
The selected state uses the native normal/highlight/click swap; it changes only
when the destination owner acknowledges successful navigation. Software requests
an independent menu toggle and cannot become the selected local pane.

Scripts stage at most one validated navigation intent or provider-scoped message
per activation. Successful nil publishes it; suppression publishes nothing.
Failures discard effects, disable the instance and report existing action feedback
without fallback. One pending intent cannot be overwritten. No session/profile,
RNG, clock, persistence or screen replacement is available to these hosts.

Base 0.25.0/runtime v25 add desktop-toolbar-v1. Preceding v24 gameplay records fail
compatibility unchanged; API 1, wire formats, Lua/numeric patches and toolchain pins
remain fixed. M11a3c below composes this prepared component into Desktop.
Remaining navigation consumers are separate work. See the
[pack contract](docs/CONTENT_PACKS.md#implemented-m11a2a-hud-toolbar) and
[evidence](docs/evidence/hud-toolbar.md).

## M11a2b prepared notification rows

HudNotifications shares controls/dialogs with the future desktop and borrows the
stable GameSession owner. It prepares mail and mission icons from a candidate,
then reads live lists through that owner. No vector-element pointer survives an
operation. Actions carry kind/index/persisted ID; activation, acknowledgement and
request consumption validate that identity. After candidate preflight and successful
publication, start() binds the owner's transient publication revision. RNG draws
and save generations do not change that revision; reset or successful publication
does. Canceled/failed publication preserves it. Prepared callbacks remain inactive
until start; a retired view cannot fall back to its candidate snapshot. The desktop
cancels components before replacement and validates requests before opening a pane.

Default desktop.notifications Lua owns arrival/reflow durations and selected-click
close policy. C++ preserves native fixed geometry, mail slot retention, delayed
mission reflow, pointer handling, scoped text formatting and image selection.
Refresh runs only at positive speed; already queued UI movement continues while
paused. All new-row text/durations and registration conflicts preflight before
refresh publishes controls. Missing lower slots are recreated; compaction rebinds
callbacks without moving retained mail controls. Stale callbacks remove only their
own control and expose one explicit diagnostic; stale pending requests are dropped.

The selected rule stages one open/close intent for the clicked identity or a scoped
message. Suppression and failures never call a default fallback. A failed instance
is disabled with existing action feedback and discards outstanding intents; prior
prepared movement may finish.
The owner acknowledges selection after destination preparation and coordinates it
with toolbar selection. Nothing here opens panes, writes profiles, changes clocks,
consumes RNG or marks messages read.

Six textures draw opaquely with the native selected-state swap and restore caller
clip state. Hover formats persisted SessionText through its producer's selected
catalog authority and the localized subject/sender pattern. Resolved hover text
is never written into session records. Base 0.26.0/runtime v26 add desktop-notifications-v1; preceding
v25 gameplay records reject unchanged. API 1, wire formats, Lua/numeric patches
and toolchain/dependency pins remain fixed. M11a3c composes these rows into Desktop;
audio and detail-pane consumers remain later work. See the
[pack contract](docs/CONTENT_PACKS.md#implemented-m11a2b-hud-notifications) and
[evidence](docs/evidence/hud-notifications.md).

## M11a2c passive CPU display

HudCpu prepares the native mask, title and scale in the desktop's shared control
manager. All labels validate before registration; callbacks are empty, and scoped
teardown preserves replacements and unrelated controls. HudCpuView borrows the same
fonts, prepares a copied fixed-blue gradient texture, and draws small-font white
text at the recovered baselines. Title/mask backgrounds remain untouched, with no
scale border. English glyphs retain native unclipped drawing. Localized labels
shape one complete line, clip horizontally to the fixed control width and retain
full vertical ink, including above the five-pixel scale. Long translations may
clip; the complete caption remains available. Caller clip state is restored.

The existing opposed-corner background generator is shared with themed controls;
its palette/clamping, float interpolation and pixel conversion remain unchanged.
This is rendering and catalog text, with no task scheduling/utilization policy,
Lua API, session access or persistence. Base 0.26.0/runtime v26, gameplay identity,
API 1, wire formats and pins remain unchanged. Catalog contributions can translate
hud.cpu.title and hud.cpu.scale without invalidating sessions. The desktop must
preflight its first frame and owns overlay/input order. CPU preparation completes
the current persistent HUD components; compact-map/Links and real entry composition
are still required before publishing boot completion. See
[evidence](docs/evidence/hud-cpu.md) and the
[catalog contract](docs/CONTENT_PACKS.md#implemented-m11a2c-cpu-labels).

## M11a3a prepared compact map

[CompactMap](src/ui/compact_map.h) prepares the saved ordinary/DEFCON small bitmap,
three shared controls, catalog text and one selected desktop.compact-map instance.
Only the selected bitmap is required. It reuses Resources, TIFF/scaling, fonts,
themed buttons and dialogs. Candidate drawing reads a copied projection; start()
binds the live GameSession publication revision after preflight/publication, without
Lua or allocation. Live frames project current route values without retaining model
pointers. Agent/gateway/revision checks prevent a retired view borrowing a replacement
session. The revision is transient and independent of RNG state and save generations;
M11a3a applies the same correction to notifications.

C++ owns recovered geometry, image selection, projection, stipple rasterization,
pointer mechanics and integrity checks. Selected Lua decides whether elapsed time
advances one phase and whether expansion/disconnection produces an intent. Default
advance is strictly greater than 100ms while unpaused, once per update, without
catch-up; pause retains the boundary. Catalogs own tooltip/Disconnect text. Hosts
stage at most one intent or provider-scoped message per successful activation.
Suppression/errors never call a default fallback; a failed instance drops pending
intents and freezes script animation with existing action feedback.

Requests capture route/connection state and recheck it plus the publication revision
at consumption. They do not expand a map, disconnect, mutate the session or save.
The future desktop owns those consumers and shared input/overlay order. A local
integer line walker approximates the native two-pixel stippled GL strip; native
OpenGL raster parity is unverified. Clip and blend state are restored. No trace,
revelation/upgrades, expanded mode or audio is implemented. Future mode changes must
explicitly preserve or transfer the map's transient phase/VM ownership.

Base 0.27.0/runtime v27 add desktop-compact-map-v1. Preceding v26 gameplay records
reject unchanged; API 1, save wire versions, Lua/numeric patches and dependency/
toolchain pins remain fixed. M11a3b supplies initial Links; M11a3c/M9c2c below
supply real desktop composition and boot completion. See [evidence](docs/evidence/compact-map.md) and
[pack contract](docs/CONTENT_PACKS.md#implemented-m11a3a-compact-map).

## M11a3b prepared initial Links

Historical mixed API; [L2b](docs/evidence/world-link-policy.md) replaces its VM
with session-owned permission and C++ view behavior.

[Links/LinksView](src/ui/links.h) prepare the gateway's native type-2 saved-links
page below the filter/scroll threshold. All row slots register up front; the initial
five addresses follow SessionState.links order. It shares controls, fonts, gradients,
images and dialogs with the future desktop. Titles/tooltips live in catalogs;
host names retain producer-scoped SessionText and resolve in the selected locale.
Reference English names cap at 63 ASCII bytes; localized names retain complete
UTF-8 and clip horizontally at the native baseline. Reserved slots clear to the
theme background; blank display icons remain clickable. Native press takes priority
over hover, so pressed rows omit PanelHighlightBorder.

Preparation reads a candidate, without mutation. start() binds the GameSession
publication revision after preflight/publication. Input resolves the saved index/
address through that owner, and stale rows cannot target a shifted address. Updates
preflight row text before replacing presentation. RNG/storage generations do not
retire ownership; reset/successful publication do. A retired view stays hidden.
Expanded-map presence blocks actions, and the shared modal blocks input.

Selected desktop.links Lua receives action/address/display and stages at most one
connection request, clicked-link removal, display assignment or provider-scoped
message. Default removal protects InterNIC; C++ does not duplicate that policy.
Deletion changes only the saved address list, and display changes only the clicked
host's 0..2 flag. These mutations occur after a successful nil result and required
presentation preflight; there is no implicit save. Existing session schema carries
them on an explicit checked save. Custom failures discard effects, disable the
instance and drop pending requests without fallback. The desktop must consume
quick-connect requests through a prepared real dialler or explicit unavailable
feedback; this component never disconnects or navigates on its own.

At M11a3b, counts >= trunc((height-265)/15) rejected before registration.
M11b4b2 below supplies filtering/scrolling; all-host/store-link pages and expired
hosts remain separate work. Base 0.28.0/runtime v28 added desktop-links-v1; preceding v27 gameplay records reject
unchanged. API 1, wire versions and pins remain fixed. M11a3c/M9c2c below supply
composition and completion persistence; M7c3b adds booted restoration. See
[evidence](docs/evidence/links.md) and
[pack contract](docs/CONTENT_PACKS.md#implemented-m11a3b-initial-links).

## M11a3c desktop entry and M9c2c completion

[Desktop](src/app/desktop.h) composes the prepared compact map, toolbar, header,
CPU and notification rows with a gateway/Links remote page. It owns one shared
ButtonManager, MessageBox and overlay views. CatalogLoginData, the renderer and
the stable GameSession outlive it. Preparation registers controls in native HUD
order and renders a first frame before publication. Each destination prepares
its own resources; Links images are loaded when that page is requested. A later
page failure preserves the current page rather than claiming all destinations
were preflighted at entry.

Selected `desktop.navigation` owns remote transitions and unavailable-action
feedback. The default enters native page 6 Started, then page 7 Setup, then page
0 Links. Yes requests the unsupported tutorial and opens Links with explicit
feedback; No opens Links. M7c3b uses the login acknowledgement for booted restore.
C++ supplies typed page geometry, controls and validated catalog lookup. One staged
page/message effect commits only after a successful nil result. A failed request
cancels navigation, preserves its last page and reports the error once; header
logoff remains available. Custom silence and custom initial pages have no default
fallback. See the [pack API](docs/CONTENT_PACKS.md#implemented-m11a3c-desktop-navigation).

Frontend consumes the completed boot intent after dispatch. SessionCompletion owns
a completed copy plus the original encoded state and publication revision. The
frontend prepares Desktop and its first frame against that copy, then saves it
through SessionStorage. Only successful save transfers the state, increments the
revision and starts the prebuilt Desktop. These post-save steps allocate nothing
and invoke no Lua. Failure retains boot rows, unfinished live state, the candidate
and any fully prepared Desktop. Explicit Yes/No retry reuses them without replaying
checks, initialization, RNG draws or delivery. Return first prepares login and
then discards transient ownership, preserving saved files. Stale completion rejects
if the original revision or semantic live state changed. M9e1 below permits local
transport-generation advances. No wire field is added.

Desktop supplies scalar event times to its children, then dispatches the shared
manager once. Frontend advances the session clock once before Desktop updates.
Toolbar/notification motion and overlays continue while paused; world-dependent
map/Links work respects speed. A positive speed keeps the SDL timeout loop awake;
a quiescent paused desktop can wait for input. Immediate custom boot completion
also keeps the loop awake until the frontend consumes its intent. Retired session
revisions disable the aggregate. Drawing restores caller clip/blend and places
tooltips and modal messages last.

Selected header logoff first prepares and draws fresh login. GameSession then
saves a disconnected copy with a home-only active route, preserving saved route,
date, speed and supported world fields. Success retires the session and Desktop;
failure leaves them live and reports a catalog-owned error. Retry requires another
logoff action. This checked save-before-retire order deliberately strengthens
native CloseGame's unchecked save. Clock failures freeze the selected clock and
queue one visible message without substituting a default rule.

Base 0.29.0/runtime v29 add desktop-navigation-v1. The base now declares 33 required
features; the manifest permits at most 64, retaining its known-feature whitelist,
duplicate rejection and 32-byte feature-name limit. API 1, HEONBD01/HESESS01 wire
versions, Lua/numeric patches and toolchain/dependency pins remain unchanged.
Preceding v28 gameplay records reject unchanged; catalog-only changes remain
compatible. [Evidence](docs/evidence/desktop.md) separates native observations,
source references and standalone storage decisions. This closes composition and
completion handoff. M7c3b adds booted restoration; full navigation, tutorial execution,
world simulation, audio, autosave and quit-time saving remain pending.

## M7c3b booted session restoration

Frontend now routes a compatible bootComplete SessionOpening to Desktop with
Entry::Restored. The selected desktop.navigation VM receives start("login"); the
existing default provider opens native page 3 Log on complete, then Links. Fresh
boot still uses Started/Setup. The selected login.load-feedback provider retains
its existing opt-in restore/suppress/defer authority. No new Lua export, host or
fallback path is added.

Preparation reads supported saved state before any mask, seed, initialization or
delivery work. The opening normalizes only active connection/route to disconnected
localhost, preserving savedRoute and other supported fields. Desktop and its first
frame prepare against that candidate while login or connection remains active.
Publication rechecks the canonical saved snapshot, then transfers prebuilt owners
and binds Desktop's revision with no Lua/allocation. Restoring writes no session
or checkpoint and leaves generation unchanged. The selected clock keeps the saved
date/speed and existing zero transient boundary; future updates remain stepped.

Missing resources, failed selected start or a stale record keep login/fields and
the pending candidate, with engine-owned session.open.desktop-failed or existing
changed-record feedback. Proceed explicitly retries; no per-frame retry or default
provider runs. A different agent or successful New User entry releases pending
ownership. Logoff uses the existing checked disconnected-copy save; another Proceed
restores that completed record without boot or initial delivery.

Base 0.29.0/runtime v29, API/wire versions and pins remain fixed. The new error
caption is catalog-only; preceding v29 saves remain compatible. This implements
ordinary supported source restoration, not native world-save import, special native
gateway-upgrade/dead-agent branches or persistent Lua locals. See
[evidence](docs/evidence/booted-restore.md) and the
[pack contract](docs/CONTENT_PACKS.md#implemented-m7c3b-booted-restoration).

## M9e1 selected autosave

[SessionAutosave](src/game/session_autosave.h) prepares one selected session.autosave
VM alongside the clock in SessionOpening. It starts after publication, with fresh
transient state on restore. Lua owns the default strict >60 whole-second decision;
C++ owns elapsed-time conversion, checked storage and lifetime. There are no Lua
filesystem or save hosts. Both unfinished boot and completed sessions participate,
independently of game speed and dialogs.

Frontend checks autosave after UI updates. One due result saves the active state
through GameSession::save/SessionStorage. It keeps route, connection, speed, date,
RNG and supported world fields intact; successful storage advances generation only.
The publication revision does not change, so live views remain bound. Current controls
mutate the live model directly. Future view-local drafts must flush before save,
matching source Desktop::storeState. Both successful
and failed attempts reset the interval after measured I/O time. Failure preserves
live/selected state and queues visible feedback without replacing an existing modal.
A later successful save clears obsolete queued write feedback.
A failed rule disables automatic saving until another session publication, with a
distinct message and no default fallback. Reset/logoff/replacement retires its VM,
timer and notices. No autosave runs while an opening remains unpublished.

SessionCompletion now separates semantic freshness from transport generation. A
local in-session save may advance generation while a completed destination waits.
Completion still compares its captured revision and canonical state after normalizing
only generation, then rebases the candidate to the active generation before save.
Other mutations or stale external storage continue to reject. This preserves retained
boot retry without another world, destination or delivery preparation.

The SDL event loop asks Frontend::waitTimeout. UI motion keeps the existing 16ms
poll; an otherwise idle session polls at whole-second boundaries while autosave is
running. Paused sessions can therefore save without being labeled as animating.
The timer retains floor-second phase through uint32 tick wrap and ignores timestamps
before a rebased publication/attempt. Observations must stay within half a tick cycle.
Native uses time() and an unchecked SaveGame; source uses monotonic milliseconds and
checked storage. These clock/error conventions are deliberate standalone choices.

Base 0.30.0/runtime v30 add session-autosave-v1 and two authored error strings.
Prior v29 gameplay records reject unchanged. API 1, wire versions and pins stay fixed;
catalog-only changes remain compatible. Manual/quit-time saving remains M9e2. See
[evidence](docs/evidence/session-autosave.md) and the
[pack contract](docs/CONTENT_PACKS.md#implemented-m9e1-session-autosave).

## M9e2 checked save-and-quit

Frontend now owns the application's close decision. The SDL loop forwards live
quit/window events to it; only the asset-free shell closes directly. Matching-window
F12 key-down is the native/source save-and-quit shortcut. Releases, repeats and
foreign-window shortcuts do nothing. OS quit, matching window close, F12 and the
existing selected login.exit request share Frontend::requestClose.

If a live session exists, checked GameSession::save must succeed before closeRequested
becomes true. Save preserves current route/connection and supported world state,
advancing generation only. This differs from logoff's disconnected-copy save.
Published unfinished boot is saved as unfinished. An unpublished opening is never
saved merely because the application closes. With no active session, close succeeds
without profile I/O. Owners remain alive until frontend destruction; accepted close
blocks later input/updates and further saves in the queued event batch.

Failure keeps the application, session, screen and controls live. The authored
session.exit.failed notice waits for an existing modal instead of replacing it.
The failed close request is canceled, so closing feedback or fixing storage does
not close automatically; another explicit quit retries. Pending exit feedback has
priority over autosave notices and retires with the session or accepted close.
Native F12 closes after unchecked SaveGame; this stronger boundary follows the
source controller's prepareExit contract.

F12/OS close are platform lifecycle requests, not gameplay rule providers. They
cannot bypass the engine's required storage check. The login Exit button still
uses the selected login.exit rule and its existing staged request_close host.
There is no new save-only key, Lua host/export or VM binding change. Base 0.30.0,
runtime v30, API/wire versions and all pins stay fixed; preceding v30 saves remain
compatible. See [evidence](docs/evidence/session-exit.md) and the
[pack contract](docs/CONTENT_PACKS.md#implemented-m9e2-checked-shutdown).

## M8c1 application preference transport

Preferences owns one standalone application record in an explicitly supplied,
existing directory. It is separate from agent/session records, pack data and
retail options. The asset-free installed preferences probe is its first consumer;
M8c2 below connects live startup selection and transition writes.
No platform default path, environment override or implicit working-directory write
is introduced here.

preferences.json has exactly format=hacker-elite.preferences.v1 and boolean
game_firsttime. Missing is an unset optional, distinct from false. Reads are
bounded to 4096 bytes and use the existing strict JSON parser. Unknown formats,
extra/duplicate keys, invalid UTF-8/types, symlinks and hard-linked files reject;
errors never become defaults and invalid files are never overwritten.

setFirstTime rereads the current file. An unchanged flag returns without writing.
Changes use a uniquely owned sibling staging directory, checked write/flush/close,
a bytes/mtime freshness recheck and same-filesystem rename. Failure before
publication preserves selected bytes; cleanup after success is reported separately.
Staging cleanup after failure is best effort. This is a single-writer contract,
not cross-process locking, compare-and-swap or power-loss durability. No fsync or
native options-file import is claimed.

Native default-option creation seeds the absent flag from the roster. Run_MainMenu
then uses that saved flag plus version. The source controller retains that
bootstrap and adds explicit Return/resume writes. Those routing rules and their
selected Lua mapping remain M8c2; this slice implements only checked C++ transport.
No gameplay provider, host, base/runtime version or save identity changes. See
[evidence](docs/evidence/firsttime-preferences.md).

## M8c2 selected startup and preference writes

Configured live launches with --profiles now select startup automatically. Main
uses SDL_GetPrefPath("HackerElite", "HackerElite") when no --preferences directory
is supplied. SDL creates this user/application directory and returns UTF-8; main
frees that result with SDL_free. An explicit preferences directory must exist.
--startup login bypasses automatic selection and default-path discovery. With an
explicit preferences directory, later transitions still update that record.
Asset-free/static previews and live developer login without profiles use no
preference directory. Use explicit separate directories for isolated datasets.
See [SDL's path contract](https://wiki.libsdl.org/SDL3/SDL_GetPrefPath).

Frontend retains a prepared login while it reads preferences and, only for an
unset flag, discovers the active roster for startup. Login preparation separately
loads its visible roster. Selected onboarding.startup Lua owns choose(saved,count)
and after(event); both are host-free, boolean-returning calls in fresh transient
contexts. Default choice preserves native absent-option bootstrap and saved-flag
selection, assuming the supported current game version. Patch/options-file import
remains unsupported. New User writes true; return/resume/connected/booted/logoff
write false, including the source's deliberate extra return/resume boundaries.

Preference updates follow successful destination/session publication. A preference
failure retains that destination and world, queues an authored Yes/No retry and
keeps the failed desired value. Settings and world files are separate publications;
there is no claimed cross-file transaction. Explicit Yes retries settings only,
without replaying initialization, boot or logoff. No continues with the older disk
flag. A later transition supersedes pending intent. Policy failure retains its
event for explicit reevaluation; neither policy nor I/O failure runs a default
rule. Startup read/scan/rule failures retain login and offer separate explicit
retry. Notices wait behind existing dialogs and never retry on dismissal/update.
A feedback-layout error is contained after publication, reports a fixed diagnostic
and keeps the destination usable without repeating notification every frame.

Base 0.31.0/runtime v31 add onboarding-startup-v1 with no new host grants. Earlier
v30 gameplay records reject unchanged; existing preference format v1 and session/
checkpoint wire formats remain fixed. Catalog-only changes remain compatible.
See [evidence](docs/evidence/startup-routing.md) and the
[authoring contract](docs/CONTENT_PACKS.md#implemented-m8c2-startup-routing).

## M8/M9 local migration acceptance

The [requirement audit](docs/evidence/onboarding-session-audit.md) accepts the
supported source onboarding/session model locally. It maps every M8/M9 plan
requirement to implementation and checks, including a second frontend process
restoring UI-generated checkpoints and completed sessions without a world mask
or profile/session writes. Engine-created saves satisfy the selected format
alternative; no native/legacy converter is delivered. Schema metadata is preserved
and checked, while nonempty required Lua state remains unsupported. Audio,
other-platform execution and the remaining navigation/mail work retain their
own gates. No dependency, runtime or save-format decision changes in this audit.

## M10a UN05 decoder

`src/audio/un05_decoder.*` owns retained module input and the one process-wide
MikMod backend. Replacement halts/frees before decoding, including on failure.
Rewind reloads retained bytes and resets mixer state. Only the UNI loader and
no-sound software driver are registered; no audio device or frontend owner exists
yet. Whole stereo blocks use signed-16 samples, caller-selected 8,000..65,535 Hz
and at most 16,384 frames. Input is capped at 32 MiB; this is not a decoded-memory
budget. Calls are serialized externally, and a second owner rejects explicitly.
The mechanism decodes one pass. Native infinite repeat, playlists and gain/mute
belong to later playback/policy slices.

[The MikMod recipe](cmake/MikMod.cmake) pins 3.3.16 by archive SHA-256 and disables
hardware/file drivers, depackers, threads, SIMD and the high-quality mixer. Static
Windows consumers use `MIKMOD_STATIC`. Two source edits have before/after hashes:
reset noise-reduction history at play start, and replace negative sample promotion
by a defined multiplication. Both arose from failing regression checks. The library
is instrumented in the sanitizer preset. Minimum toolchains stay CMake 3.28,
C11/C++20 and the existing compiler floors; local checks use AppleClang 21 only.

`hacker-elite-music-probe` installs under bin and exports bounded portable s16le
PCM with metadata/checksum. It does not open an SDL audio device. Upstream install
rules are excluded; authors/license/local patch notices install in shared and
macOS bundle license directories. Public fixtures author original tones. Optional
retail prefix checks stay separate from native sample or audible parity.
See [decoder evidence](docs/evidence/un05-decoder.md) for native identity/order,
source provenance, pinned upstream guidance, fixes and verification limits.
No rules, catalogs, host calls or save schemas change; base/runtime identity stays
fixed. Later playback must expose narrow host operations and selected pack policy,
without duplicating rules in this decoder.

## M10b WAV samples and effect voices

`decodeWave` admits bounded complete RIFF PCM, then uses the existing pinned
SDL loader and whole-sample conversion to own signed-16 PCM at its original rate
and channel count. A small container/format admission check rejects truncation,
unsupported compression and oversized geometry before SDL allocation, without
changing global WAV hints. SDL owns decoding/conversion; no waveform decoder or
resampler is duplicated. The initial contract accepts 8/16-bit mono/stereo,
8,000..96,000 Hz, at most 8 MiB encoded and 16 MiB decoded. Other WAV forms reject.

`EffectVoices` caches immutable decoded PCM with shared references for independent
one-shot cursors. It retains the source's shared 15-voice budget and first-free,
no-steal allocation as a C++ resource mechanism. It does not select which effect
a game action requests. Preparation failure preserves the old cache/voices;
successful replacement stops only voices using the replaced key. Cache limits
are 256 keys and 64 MiB retained PCM, with up to 1,024-byte internal keys. Temporary
decode/replacement allocations are additional. Generational handles prevent stale
reads/stops from affecting reused slots. Callers serialize access. Whole-frame
reads return available frames and zero their unused tail; natural end frees the
slot. No callback/device or wall-clock scheduling exists yet.

The installed `hacker-elite-sound-probe` exports portable s16le and geometry/hash.
It uses no device. No dependency/toolchain or gameplay identity changes. Public
fixtures establish format, ownership, cache/pool bounds and replacement outcomes;
optional Linux retail decoding compares all 48 WAVs with independent PCM bytes.
[Evidence](docs/evidence/wav-effects.md) records native initialize/play/shutdown,
source provenance, official SDL contracts and acceptance limits. The application
remains silent. M10c must own SDL playback/mixing and stream/device lifetime;
selected sound requests, quarter gain, mute/volume and UI integration remain later
policy slices. Per-block rate conversion must use SDL_AudioStream, not repeated
SDL_ConvertAudioSamples calls.

## M10c SDL audio output

`AudioOutput` composes the M10a/b mechanisms with one owned SDL logical playback
device, fifteen bound effect streams and one music stream. SDL owns resampling
and mixing. Public commands stay on the control thread. A private worker refills
PCM queues independently of UI work; one mutex serializes all decoder, cache,
voice and stream access between commands and the worker. No game/VM state or
decoder runs on SDL's audio thread. Constructor
setup retains its own audio subsystem reference and starts paused. A live output
reserves the process-wide MikMod owner; a second AudioOutput rejects. Separate
unowned SDL logical devices remain valid. Default s16 stereo at 22,050 Hz follows
the native request; SDL can negotiate another physical
format. No native 512-frame device-buffer guarantee is claimed.

Refill targets 100 ms of source input per stream, with at most 32 fills of up to
512 frames each. Source format/rate remains fixed within each stream; SDL binding
adjusts its output to the device. Initial input is prepared before binding. These
are bounded scheduling/resource choices, not native latency or total-heap claims.
While playback runs, the worker services these queues every 10 ms. It sleeps
while paused and joins before stream/device/decoder destruction. These intervals
are scheduling targets, not real-time guarantees. `update()` also services queues
and rethrows a latched worker failure on the control thread; a failed worker
stops refilling and requires a new output owner. No exception escapes its thread.
This replaces the original UI-thread-only refill, which could underrun during
intro rendering/loading. [The regression record](docs/evidence/audio-refill.md)
separates the reproduced underrun from physical listening acceptance.

`EffectEnd::retainUntilDrained` keeps a logical effect slot after decoded EOF.
The slot releases only when queued input and flushed output are empty. Device-free reads
keep their immediate-release default. Music completion also waits for queued
output and currently supports one pass. Cache replacement clears only affected
streams; corrupt sample replacement preserves them. Music stops before attempted
replacement. Stream creation, binding, queue and flush failures throw and stop
the affected playback.

Effects/music have independent validated 0..1 gain inputs, including zero mute
without pausing cursor advancement. These are mechanism inputs; selected policy
must supply native quarter gain, player-volume mapping and enabled/playlist rules.
Stop/destroy removes queued input streams. Already-submitted device buffers cannot
be recalled. Teardown detaches observers, drops streams, closes only its logical
device and releases only its audio subsystem reference. Borrowed device IDs allow
platform observation with explicit observer lifetime/thread restrictions.

The installed audio probe previews WAV/UN05 inputs for at most three seconds,
with optional silent gain. Dummy-device tests observe actual SDL postmix samples,
not a mock mixer. They cover resampling/overlap, active gain/mute, queued lifetime,
replacement, independent music/effects and observer/subsystem/device teardown.
[Evidence](docs/evidence/audio-output.md) records exact native/source anchors,
official SDL ownership guidance and limits. No dependency, Lua/content or save
identity changes. The normal frontend remains silent pending selected policy and
live integration. Physical audio, listening and native mix/latency parity remain
separate acceptance gates.

## M10d1 selected menu music

org.hackerelite.base:menu.music owns main request/enabled state, track order/index
and native 85/128 infinite-current-track choices. MenuMusicPolicy activates the
selected transient VM and stages at most one validated music_start/music_stop
command per invocation. Only a successful nil-result export/cancellation check
publishes it. There is no device/resource I/O during Lua execution and no default
fallback after custom errors. MenuMusic executes completed commands through
Resources/AudioOutput. A failure stops/cancels music once; effects remain separate.
Retry requires a fresh owner. Resources/output outlive this controller, and the
caller pumps AudioOutput independently.

MusicRepeat::forever rewinds retained input in the same SDL stream at decoder EOF;
it never selects another track or opens resources again. Other C++ callers retain
one-pass default behavior. Natural repeat preserves selection; an inactive/stopped
track advances on the next selected update. Same-main requests/enabled sync do not
restart. Disable resets index but retains source intent; re-enable starts first.
Different-playlist fades and native retry behavior are not implemented.

Base 0.32.0/runtime v32 add menu-music-v1 and its host contract. API 1 and save wire
versions stay fixed; older gameplay records reject unchanged. Catalog-only changes
remain independent. No display text or persistent Lua state API is added. Native
order, x87 gain constants, source-model differences, custom contract and checks are
in [music evidence](docs/evidence/menu-music.md). The installed selected-music probe
executes base/custom policy on a real dummy SDL device with synthetic resources.
M10d2 connects normal frontend music; effects and settings remain later M10d slices.

## M10d2 live frontend music

Frontend owns AudioOutput before MenuMusic; both outlive its screens and borrow
shared content/resources. Startup services one selected request before first draw
and resumes the prepared logical device. Login/loading entry and Load navigation
set pending intent; the next service pass coalesces it. Each frontend update checks
audio after its screen work, independently of session speed, before autosave and
preferences. An active provider limits event waits to 16 ms, including an idle
or silent custom rule. PCM refill runs independently in AudioOutput's worker;
the UI wake target no longer determines playback continuity.

Accepted close cancels music after the required save succeeds. Rejected close
retains playback. Initialization/runtime music errors end the run and unwind the
owners without fallback. Shell/static previews construct no audio device. The
same v32 contract serves probes and live screens; base content/runtime/save
identity are unchanged. [Frontend evidence](docs/evidence/frontend-music.md)
records native/source order, ownership, custom checks and remaining acceptance.
Effects, saved audio settings and physical/audible checks remain later work.

## M10d3 shared-control click

Historical selected API; [L1d19](docs/evidence/cpp-click-sound.md) replaces its VM
with fixed C++ ownership.

The hacker-elite-audio-content CMake target owns selected music/click bridges;
hacker-elite-audio remains the device/decoder mechanism.

ClickSound activates org.hackerelite.base:ui.click once, validates one staged
resource/gain configuration and releases its VM. Default Lua chooses mouseclick
at native quarter gain; C++ preloads the completed selection and uses the shared
fifteen effect voices. Silence and unavailable resources are distinct; unavailable
samples stay disabled without repeated I/O, while invalid providers reject startup.

ButtonManager runs borrowed feedback after a valid press, including repeats.
Frontend binds the active manager before event dispatch, preserving passive and
custom down handlers across screens, Desktop and dialogs. Accepted close stops
effects after saving and blocks late feedback. Each effect stream retains its
sample gain, multiplied by the independent effects master on initial and later
gain changes. Music stays separate. Existing callers default to unity sample gain.

Base 0.33.0/runtime v33 add ui-click-v1; preceding gameplay records reject unchanged.
No dependency, toolchain, catalog, wire or state-schema change is introduced.
[Click evidence](docs/evidence/click-sound.md) records native/source mapping,
replacement and failure contracts. Onboarding effects/settings and audible/platform
acceptance remain M10 work.

## M10d4a initial connection sound commands

The initial-loading Lua provider owns cue keys, quarter gains and phase/digit
triggers. Its new feature grants cache_sound/play_sound commands, staged with the
same successful invocation as its UI changes. The transport bounds each batch to
16 and undrained commands to 64. Failure/cancellation discards queued requests;
there is no audio I/O inside these hosts.

Frontend drains entry/update commands before handoff through EffectPlayback.
That control-thread executor borrows Resources/AudioOutput, reuses shared samples
without replacing active voices, and attempts unavailable keys once. Pool-full
is distinct from unavailable input and never steals. One-shots survive screen
replacement; accepted close stops them after saving. Default initial entry
preloads twelve samples, while custom rules may prepare lazily. Gateway/boot
sound rules remain separate slices.

Base 0.34.0/runtime v34 add initial-loading-sounds-v1. API/wire versions and
catalog compatibility remain fixed; prior gameplay records reject unchanged.
No dependency/toolchain or persisted provider-state change. [Sound evidence](docs/evidence/loading-sounds.md)
records native/source timing, deliberate preload/world-creation differences,
replacement and queue/failure checks. Physical/audible acceptance remains open.

## M10d4b gateway and boot sound commands

The existing gateway-connection and session.boot providers now receive sound
hosts through separate context features. Lua owns reverse/arrival, accepted-digit
and fourteen done cues at quarter gain. Gateway acknowledgement, boot download
and completion stay silent. SoundCommandQueue shares invocation/pending bounds,
prepublication reservation and postpublication delivery with initial loading.

Frontend checks Return before draining the installed connection/boot, then
consumes completion/save intents. Prepared boot screens retain commands through
preflight draw and session publication; only an installed boot's service pass
executes them. Failed candidates discard commands. Connection completion/failure
clears pending requests and completed boot Lua stays frozen during desktop/save
retry. One-shots retain shared output ownership across screen destruction.

Base 0.35.0/runtime v35 add gateway-connection-sounds-v1 and gateway-boot-sounds-v1.
API/wire versions and catalog compatibility remain fixed; earlier gameplay
records reject read-only. No dependency/toolchain, persisted queue or provider
state change. [Evidence](docs/evidence/gateway-sounds.md) records recovered silent
branches, source differences, publication/retry checks and acceptance limits.
Other UI sounds, saved settings and physical/audible acceptance remain M10 work.

## M10d5 application audio preferences

Preferences now reads v1 unchanged and supports v2 with independent audio fields
and nullable first-time state. Explicit audio writes upgrade valid v1 records;
first-time-only writes preserve the existing format and other fields. Both use
the checked single-writer transport. Source master defaults are 192/256 for
music/effects, global mute off and music enabled. This replaces the temporary
unity frontend masters; direct AudioOutput callers still default to unity.

Frontend reads one snapshot before routing/music. A login override skips routing
while still applying audio. Invalid initial reads retain login and silence until
explicit retry. Public setAudioPreferences saves first; failed writes retain
playback and can retry without replaying UI/session initialization. Options UI
and live file watching remain unsupported. Probe --audio reads/writes settings.

AudioOutput retains track gain separately from music master, as effects already
retain sample gain. Selected Lua owns track selection/gain/repeat and disable/reset;
C++ owns user master constraints. Global mute and zero volume leave active playback
running silently.
Music disable also zeros its master, so a custom provider cannot play above the
user setting even when it ignores the enabled notification.

Base/runtime v35, script API and gameplay/session identity stay fixed; only the
application preference format and an authored catalog caption evolve. Native
music enable and source global-volume controls are distinguished in
[evidence](docs/evidence/audio-settings.md). Physical/audible and other-platform
acceptance remain open.

## M11b1a prepared expanded-map viewport

[WorldMapViewport](src/ui/world_map_viewport.h) is a copyable camera value with
the recovered large rectangle, zoom/scroll, point projection and edge-pan clock.
The map owner must retain it across mode changes and skip pan while hidden or
paused. It owns no session, game RNG, control callbacks or script instance.
Preparing a copied camera allows UI allocation before publishing a live change.

WorldMapViewportView loads only the selected ordinary/DEFCON large image through
existing Resources/TIFF support. Owned pixels survive resource-owner teardown.
It reuses Image.scaled and ImageTexture; prepare replaces the cache only after a
new texture exists, and drawing rejects an unprepared size. Pan reuses that cache.
Drawing intersects the caller clip with map bounds and restores clip, blend and
floating draw colour. Encoded RGB is opaque; the native blue border is included.
Maximum zoom must fit the existing image budget; there is no new allocator limit.

Projection preserves the native float intermediate and truncation stages. Pan
thresholds preserve truncation of the wider product of stored double constants,
including on platforms where long double is double. CPU bilinear scaling and an
integer crop follow the ScummVM adaptation; they do not establish native GL
sampling/raster parity. Other cross-platform floating-point edges remain unverified.

This is a prepared component, not an expanded Desktop screen. Location labels,
markers, shared controls, selected requests and expansion/return ownership remain
the next slices. C++ owns viewport mechanics; selected Lua will own actions through
an explicitly documented API. No host, string ID, persisted state or content bytes
change. Base 0.35.0/runtime v35 and gameplay identity remain fixed. See
[evidence](docs/evidence/expanded-viewport.md) and
[pack boundary](docs/CONTENT_PACKS.md#m11b1a-expanded-viewport-boundary).

## M11b1b1 map label placement

[WorldMapLayout](src/ui/world_map_layout.h) owns measured label rectangles and
per-pixel overlap counts for one unzoomed map. Callers supply stable identities,
base coordinates, widths and temporary-route classification. The solver owns no
session, captions, fonts, controls or content instance. Its eight candidates use
the native 13-pixel height; rendering/localized measurement remain with the next
consumer. A missing candidate omits the label while retaining its location.

Layout updates propose at most 20 changes. Initial finish uses an injected
wrapping UI clock and checks a 1500ms budget between batches; timeout retains work.
Known additions restart placement. Temporary additions/removals maintain occupancy
without restarting a completed layout or moving its known labels. The occupancy
grid uses the existing 64MiB image budget, 32-bit counts and a 64-bit cost to avoid
the source adapter's 16-bit cell and signed-cost overflow. It allocates during
construction; updates do not allocate.

An explicitly supplied UI seed initializes an owned mt19937. Modulo index choice
and a 31-bit uniform sample give a local repeatable sequence without touching
session randomness. This intentionally differs from native libc rand and the
source Common::RandomSource; exact native placements are not claimed. C++ owns
this layout mechanism; selected Lua and catalogs will supply visible locations,
presentation policy and text through the future map consumer. Base/runtime v35,
Lua surface and gameplay/save identity stay fixed. See
[evidence](docs/evidence/map-label-layout.md).

## M11b1b2 prepared expanded-map locations and controls

[ExpandedMap](src/ui/expanded_map.h) composes the viewport, label solver, small
font rendering, hover panels and shared controls. It owns textures and one
selected transient desktop.expanded-map instance. Shared renderer, fonts, content,
manager, dialogs and GameSession outlive it. Construction prepares a drawable
candidate; start binds its publication revision. Cancellation removes only owned
controls and callbacks hold weak owners. Same-agent reloads also retire the view.

Lua chooses visible markers/colors, stipple cadence and action intents. C++ owns
camera/projection, measured text/layout, input dispatch, rendering and state
integrity. Pending requests recheck route/connection; Load also rechecks savedRoute
and Edit its clicked inputs. No request changes session state or writes storage.
Script effects publish only after a successful nil result and fresh context.
Errors cancel once, discard staged effects and use existing failure feedback.
There is no default fallback or automatic retry.

The presentation query is cached until structural inputs change. Temporary-only
changes preserve known label placement through a copied solver. The solver now
accepts measured height while its existing width-only API retains native 13px.
English base ASCII names/owners keep the source's 63-byte payload limit; localized
text uses full UTF-8 with shaping/fallback and clipping. Hover templates have named
arguments. Status uses grapheme-safe CaptionReveal and continues while paused;
layout, pan and phase updates pause. Tooltip/modal updates remain the caller's work.

ButtonManager now retains the last converted logical pointer and clears it outside
the logical viewport/on window leave. Both slider and pan consume that value.
The shared integer route walker retains compact factor one and uses expanded
factor two. Draw restores clip, blend and floating color. Zoom prepares its new
texture before publishing camera/control coordinates. No allocation-failure
fault injection or exact native GL raster result is claimed.

Base 0.36.0/runtime org.hackerelite.lua-5.5.1.v36 add desktop-expanded-map-v1.
API 1, Lua/numeric patches and save wire formats stay fixed; previous gameplay
identities reject read-only. This remains a prepared component. M11b1c must define
prepared control replacement, retain camera/phase across modes and retain or
suspend each selected VM explicitly. Compact and expanded share control IDs and
cannot coexist in one manager. Route mutation/snapshots, dialling and map audio
remain subsequent work. See [evidence](docs/evidence/expanded-map.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m11b1b2-expanded-map).

## M11b1c Desktop map mode handoff

Desktop now consumes selected compact expansion and expanded return requests.
One selected desktop.navigation instance stages set_map and a bounded cue through
opt-in desktop-map-v1. Default Lua chooses expanded/compact and close.wav at quarter
gain. No default decision is duplicated in C++. M11b2a/b below add route/snapshot
consumers; M11b3a adds disconnection. Connect/dialling still receives the selected
unavailable response.

Desktop retains both selected map VMs, creating ExpandedMap lazily on first use.
Only the visible owner updates or accepts actions; hidden registrations are absent.
Transient MapAnimation transfers phase and the accepted boundary between cadence
rules. Expanded camera/layout/textures remain owned across switches. Reentry
refreshes current inputs/localhost geometry and clears status. UI event time seeds
layout independently of gameplay RNG. All this state ends with the Desktop.

ButtonManager::Replacement detaches outgoing controls during preparation. Since
M11b4b1 it also detaches their editable roles and restores both registration and
Tab order on failure. Candidate assets/text/layout/drawing complete before commit.
Commit clears pointer/hover/press/tooltip interaction while retaining manager
identity and press feedback.
Expanded registration order is captured before suspension and restored on reentry.
Maps are destroyed before their borrowed manager/dialogs. No general ScummVM
interface layer is introduced.

Expansion clears local selection and draws the large map over the retained remote
page. Shared input/dialogs still dispatch once; Links callbacks remain blocked by
large-map presence. Successful remote page replacement collapses the map without
an implicit cue. Failed script/page preparation retains the old view. Navigation
failure cancels once, discards staged mode/cues and requires a new Desktop; it
neither retries automatically nor selects a default provider.

Desktop flushes queued preflight rendering before its full-frame clear. The pinned
SDL Metal backend restarts its encoder on CLEAR without invalidating cached
sampler metadata; otherwise the composite can draw black textured quads. Exact
Cocoa/Metal pixels reproduce the failure and verify this batch-boundary correction.
No SDL patch/pin or color tolerance changes. Recheck it when upgrading SDL.

SoundCommandQueue reserves before publication. Frontend drains only accepted live
Desktop commands through existing EffectPlayback/AudioOutput, preserving sample
and user master gains. Missing samples remain unavailable once per key. Default
expansion's close cue is delayed until publication, unlike native cue-before-create.
New code ships no sample, catalog key or persisted state. Base 0.37.0/runtime v37
record the added host contract; API 1, Lua/numeric patches, toolchain/dependency
pins and save wire formats stay fixed. Earlier gameplay identities reject read-only.

See [evidence](docs/evidence/map-handoff.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m11b1c-desktop-map-handoff).
Route mutation/snapshots and disconnection are mapped below. Dialling, later
local-pane collapse exceptions and native raster/audio acceptance remain pending.

## Owners and execution

These roles describe ownership across migration stages. Resources, content
execution, frontend screens and prepared session ownership are implemented.
Desktop entry is implemented below the navigation/inspection boundary. Audio
mechanisms are implemented separately; live audio integration remains M10 work.
Retain source class names when their responsibility still fits.

- The application owns platform services, resources, the script runtime and the
  current session. Shutdown releases views and script callbacks before their
  resources and devices.
- `Resources` now owns its mounts and returns owned byte vectors. Loose-file
  priority, ordered archive lookup and first-entry behavior are implemented. Keep
  host filesystem paths separate from the native resource-name rules. Introduce
  owned streams only when a caller needs seeking or bounded incremental reads.
- `GameSession` owns active SessionState, including RNG state. `SessionOpening`
  owns a pending candidate across destination/save failure; `SessionStorage` owns
  checked filesystem publication. Views borrow the stable owner across handoff.
- The active menu or desktop owns its screens and controls. A callback can
  remove a control or replace a screen; dispatch retains only what it needs and
  stops using removed state. Cancel scheduled script work when its owner closes.
- `ScriptRuntime` owns pack execution contexts. Scripts use stable IDs or checked
  handles, never raw C++ object addresses. `StringCatalog` owns locale data, while text
  layout owns measured glyph runs.
- An audio owner controls voices and decoded-buffer lifetime. Game flows request
  sounds and playlist changes without owning device callbacks.

Game/UI/VM work stays on the main thread. AudioOutput's serialized PCM worker and
library/device internals run independently without accessing that state. A frame
collects input, dispatches actions, advances due work and renders. This outline
does not replace native ordering: verify whether a screen observes input,
timers or drawing first before wiring it. Separate monotonic UI time from the
stepped game clock, pause/speed policy and saved session date. Make clocks and
RNG inputs replaceable where deterministic checks need them.

## Scripts and state

C++ owns decoding, rendering, input dispatch, persistence and state integrity.
Scripts should eventually own recovered onboarding, mission/progression rules,
mail generation and other game policy. Static button drawing and binary file
parsers stay in C++. Existing verified policy may remain in C++ until its script
slice lands; record that debt rather than maintain two selectable copies.

Recover one behavior's inputs, branches, mutations, timing, strings and error
paths before translating it. Preserve native integer widths, truncation,
floating-point behavior and random draw order where they affect results. A
modernization or intentional localization difference needs an explicit record.
Never infer executable rules from `.dat` contents or symbol names alone.

Expose commands such as selecting a destination or adding a message, not a
writable pointer to all session state. Use a protected call boundary and report
script filename/function and failure context. A failed command must leave a
defined state; stage compound mutations where partial effects would corrupt it.
Avoid standard `io`, `os`, debug and dynamic-module access in gameplay scripts;
resource access, time and randomness come through the host.

Save explicit state and script/content version identifiers, not Lua stacks,
closures or C++ pointers. Reconstruct active flows from stable state on load.
Define migrations before changing a persisted schema or script state contract.

## Content packs and extension points

The default pack `org.hackerelite.base` and custom packs share a versioned host
API. Register namespaced behaviors/missions and explicit replacement targets;
reject competing providers unless the player makes an explicit selection.
Keep globals/modules isolated and freeze gameplay selection for the session.
Pack lookup always selects the active provider, including for default rules.
Do not fall back to a native C++ rule or default script after a provider error.

Separate game-policy replacement from engine mechanisms and integrity checks.
Mission APIs grow from real eligibility, progress, completion and reward
mechanics; custom Lua can combine only what the host exposes. Source-only
loading, resource limits and bounded host operations are part of the
downloaded-code contract. Native-parity checks select the default pack;
extension tests select explicit custom packs.

Saves identify gameplay providers, fingerprints and state schemas. Catalogs and
translation-only contributions have separate compatibility tracking so locale
changes do not change game state. Pack namespaces also qualify string IDs.
See [CONTENT_PACKS.md](docs/CONTENT_PACKS.md) for manifests, resolution, text
ownership, Ghidra mappings and implementation checkpoints. These are selected
contracts; M4a through M4c2 implement catalogs, translation resolution and formatting.
Script behavior resolution and persistence remain planned capabilities.

## M11b2a selected route snapshot

ExpandedMap now consumes Save through its selected desktop.expanded-map provider.
Opt-in desktop-route-snapshot-v1 adds save_route() -> nil and permits one optional
status after the staged copy. C++ captures ordered hops, rechecks publication/
route/connection and validates a candidate SessionState. Caption preparation
precedes a vector swap and nonthrowing reveal/selection moves, so rejected calls
publish neither state nor success feedback. No control replacement or image
refresh is needed for this snapshot-only mutation.

Default Lua copies the route even while connected and reveals the catalog-owned
"Connection saved" at 50 ms/grapheme. Custom providers use the same host and
catalog grants; no default fallback exists. Only savedRoute changes; live route,
connection, clock/RNG and storage remain owned by their existing consumers.
The source's persisted snapshot boundary is retained, although native owns its
saved list in WorldMapInterface. Existing checked save triggers persist this field.

Base 0.38.0/runtime org.hackerelite.lua-5.5.1.v38 record the host contract change.
API 1, dependency/toolchain pins, Lua/numeric patches and save wire versions stay
fixed. Prior gameplay identities reject read-only; translation-only changes stay
compatible. Route edit/reset/load, addlink audio and connection/dialling remain
separate slices. See [evidence](docs/evidence/route-snapshot.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m11b2a-route-snapshot).

## M11b2b selected route edits and prepared controls

ExpandedMap now stages disconnected route append/remove/reset/load through
selected Lua. Membership of the captured clicked address lets default Lua choose
the native toggle. C++ grants narrow operations, validates candidate state and
rechecks revision/route/connection plus savedRoute for Load. Existing save_route
retains its separate snapshot target. No session field or save trigger is added.

Route publication prepares selected marker text/style, copied layout, temporary
controls, optional caption and bounded audio first. Retained address/ID controls
keep callbacks and interaction. Reversible replacement detaches outgoing controls;
new controls and deferred bounds are complete before model/UI publication. The
new Retain commit option preserves pointer/tooltip and clears removed targets.
Mode changes keep their existing interaction reset. Selected present calls cannot
use activate hosts while a candidate is being prepared.

Default Lua preserves hop order and localhost, loads silently and plays quarter-
gain addlink after an edit. ExpandedMap uses the standard 16/64 sound queue;
Desktop combines navigation/map queues, at most 128, and Frontend drains after
each event/update through the existing shared output. Bad script/host/preparation
calls discard the transaction and cancel once without fallback. Missing samples
skip after accepted mutation; no default rule or second audio owner is added.

Base 0.39.0/runtime v39 add desktop-route-edit-v1; API 1, Lua/numeric patches,
dependency/toolchain pins and wire formats stay fixed. Old identities reject
read-only; catalog-only changes remain compatible. Remote-specific Cancel/Reset
state and connection/dialling remain M11b3. See [evidence](docs/evidence/route-edits.md)
and [pack API](docs/CONTENT_PACKS.md#implemented-m11b2b-route-edits-and-loading).

## M11b3a selected map disconnection

Desktop consumes the selected navigation provider's checked disconnect effect.
Default Lua owns notice text IDs, duration and acknowledgement; C++ owns connected
state integrity, remote/control lifetime and prepared publication. The new opt-in
host requires a live connected request. A validated candidate resets only the live
route to localhost, retaining savedRoute. Header location is prepared independently
of clock advancement, so a paused HUD changes immediately.

The remote notice and selected expanded-map presentation/layout prepare through
reversible registrations before state/header publication. Conflicts or provider/
layout failures preserve the old connected page and map. Expanded mode retains
camera/phase/VM across disconnection; normal acknowledgement collapses it silently
and opens Links. Caption reveal uses UI time while paused, whole graphemes and the
existing float-rate contract. Return/keypad Enter requires unpaused simulation;
mouse acknowledgement does not. Retired/failed reveals cancel without retry.

No new persistent field/schema or immediate save is added. Base 0.40.0/runtime
v40 add desktop-disconnect-v1; API 1, Lua/numeric patches and wire versions stay
fixed. The supported route/remote transition excludes native access-log/trace/LAN/
account-revocation effects and metadata without a world model. Tests seed a valid
connected state; M11b3b2 below implements normal map Connect. See
[evidence](docs/evidence/desktop-disconnect.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m11b3a-map-disconnection).

## M11b3b1 prepared gameplay dialler

DesktopDialler owns one selected transient desktop.dialler VM and the existing
PhoneDialler presentation. Default Lua owns index, zero time boundary, >109-ms
cadence, byte scan, digit cues and completion. C++ supplies validated presentation,
caller-provided pause gating and staged commands; it never selects a default rule.
Construction prepares images/textures and reversible registrations. Accepted digit
updates retain controls and allocate their caption before mutation. Foreign IDs
reject before publication, including through the shared onboarding presentation.

Completion is a one-shot intent while controls remain registered, allowing the
caller to route before retirement. Failure cancels once and retains the accepted
keypad; cancellation removes only its controls. Both discard undrained commands
and suppress completion. Renderer failures propagate; allocation failure is not
fault-injected. Shared services outlive this thread-confined owner.

This component is integrated by M11b3b2 below, which composes Desktop events,
supported remote pages, singleton replacement, route publication and audio delivery.
That component added no persistent field or catalog key. Base 0.41.0/runtime v41 add the behavior
and hosts; API 1, Lua/numeric patches and wire versions stay fixed. See
[evidence](docs/evidence/desktop-dialler.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m11b3b1-gameplay-dialler).

## M11b3b2 live map connection

Desktop composes the selected gameplay dialler and public pages. Navigation Lua
owns dial/page choice and unsupported-boundary feedback. C++ exposes destination
capabilities, validates the live route and publishes prepared state/UI together.
Only a valid dialler completion permits connection publication; it uses the current
route rather than the displayed dialled number. No native world effects are guessed.

The old remote survives pending dialling. Silent map collapse and replacement prepare
through reversible registrations. Navigation/preparation errors retain old state/
page and cancel navigation/pending dialling once. Completion routes before keypad
retirement, including under a Desktop-owned dialog. Custom redial retains its new
owner. The frontend drains navigation, map and keypad queues, at most 192 commands,
through existing playback. Pause gates digit progression/completion and Return;
public reveal/movement continues on UI time. Teardown and checked logoff cancel
pending work; failed logoff retains the same keypad.

PublicServerControls owns standalone services or borrows Desktop's single manager/
dialogs. Existing selected public providers, catalogs, geometry and image cache are
shared. Embedded initial presentation is strict, transient and feature-gated; views
paint without canvas clear/overlays and omit onboarding Return. Scoped controls and
page-owned dialogs retire together while unrelated Desktop errors survive. Accepted
menu CPU images are cached lazily for the Desktop lifetime.

Base 0.42.0/runtime v42 record new hosts and embedded bindings. API 1, Lua/numeric
patches, dependencies and wire versions remain; no field, persisted dial state or
immediate save is added. Agent, revision/generation, clock/RNG and savedRoute keep
their owners. Quick-link and account routing are implemented below. Native
world effects and remote metadata remain unsupported. See [evidence](docs/evidence/desktop-connection.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m11b3b2-live-map-connection).

## M11b3c quick-link connection

Desktop delivers one retained LinkRequest while invoking selected links/connect.
The opt-in quick-link hosts expose its address/capability and stage a validated dial.
C++ prepares the reset route, disconnected HUD/caption and keypad before publication;
unsupported rows leave the old route/page/keypad intact. The remote page survives
accepted dialling. Link deletion or live route edits do not retarget that keypad.

Quick completion resets again to localhost plus the retained target and uses the
existing prepared destination transaction. Map completion continues to use live
hops; the two completion hosts reject the other mode. Every replacement sets its
mode/target, including custom redial. Failure, pause, modal, logoff and teardown
retain the preceding ownership contracts. The target is transient C++ identity,
not another active rule or a new save field. Lua chooses dial/root/feedback policy.

Base 0.43.0/runtime v43 add desktop-quick-link-v1. Export shapes, API 1, Lua/numeric
patches, dependencies, wire formats and catalogs remain. Existing frontend playback
consumes both dial modes. Account routing is implemented below; native world
effects remain pending. See [evidence](docs/evidence/quick-link.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m11b3c-quick-link-connection).

## M11b3d1 financial local pane

Finance is the first concrete local pane, independent of remote pages and the
pending keypad. Desktop owns FinancePane/View and retires them before shared
controls/dialogs, fonts, content and session. It dispatches input/overlays once
and polls finance before remote at positive speed. Each call captures the current
account; it does not expose mutable session references to Lua.

Selected navigation stages set_local(finance/none). Opening prepares the selected
finance provider, fonts, controls and view using reversible registrations before
replacing an accepted pane. Failure restores registrations and discards queued
sound. Map expansion retires finance after successful preparation; opening finance
preserves expanded mode. Ordinary remote replacement retains local state, and
closing finance keeps pending dialling. No general local-screen framework or
ScummVM compatibility layer is introduced for this single consumer.

The transient desktop.finance provider owns poll cadence, previous-balance and
delta rules, presentation IDs and action intents. C++ owns snapshot integrity,
geometry, formatting, rendering and registration/dialog lifetimes. Runtime errors
retain the last accepted view and cancel without fallback. Independent toolbar
navigation can still close a failed pane. Default account activation reports the
remaining bank-connection boundary rather than inventing success.

Base 0.44.0/runtime v44 add desktop-finance-v1 and desktop-local-v1, extending the
existing navigation sound grant to staged local changes. API 1, dependencies,
Lua/numeric patches, session fields and wire formats stay fixed. Current authoring
and host contracts are in [the pack guide](docs/CONTENT_PACKS.md#implemented-m11b3d1-financial-local-pane).
[Evidence](docs/evidence/finance.md) records native geometry, strict poll timing,
signed 32-bit delta, source differences and localized column limits. The finance
prerequisite is brought forward from M12 so M11 account dialling has a real trigger;
other inspection panes and bank pages remain separate slices.

## M11b3d2 account dial and bank menu

Desktop now names Map/Link/Account dial modes explicitly and retains the account
agent/bank/number independently of the finance pane. Lua chooses dial/menu policy;
C++ validates identity, owns reset/header/keypad candidates and prepares remote
publication before changing connected state. Account completion resets again,
ignoring intervening route edits. It cannot use map/quick completion operations.

A transient one-account grant models the supported source boundary. It requires
accepted account completion, the same identity and a connected bank route. Accepted
dial, disconnection and remote replacement revoke it. It is not a general native
security/RecordBank implementation and is not persisted or inferred from a save.
No credential setter or arbitrary bank-login operation is exposed to scripts.

BankMenu/View borrows shared services, reuses scoped PublicServerControls and
RemoteTextPainter, and shares the accepted three CPU menu images with public
pages. The view paints only its remote region; Desktop clears/presents and services
input/overlays once. Every remote-replacement branch retires bank controls and its
grant. The local pane remains independent. Account dial keeps expanded mode and
prepares reset feedback there; accepted bank publication collapses that overlay.

The selected transient desktop.bank-menu rule owns IDs, five row actions/order,
movement durations and emitted requests. C++ owns bounded geometry, typed dynamic
company-title formatting and control/texture lifetime. Start stages one complete
page; errors cannot publish partial controls/state or fall back to base policy.
Overview is the next slice; all five default destinations currently report the
explicit unsupported-page boundary without claiming an account operation succeeded.

Base 0.45.0/runtime v45 add desktop-account-v1 and desktop-bank-menu-v1. API 1,
Lua/numeric patches, dependencies and save fields/wire versions stay fixed.
[Pack API](docs/CONTENT_PACKS.md#implemented-m11b3d2-account-dial-and-bank-menu) defines
host phases, row shape and authoring. [Evidence](docs/evidence/bank-menu.md) separates
native callback/security/menu contracts from the one-account adapter and source
mode lifetime. No generic remote-screen framework or ScummVM layer is introduced.

## M11b3d3 account overview

Historical mixed API; [L2a](docs/evidence/bank-loan-terms.md) separates the selected
loan-terms rule from the C++ account view.

BankAccountPage/View composes the read-only account page behind Desktop's existing
current-account grant. Selected navigation show_bank(account/menu) prepares the
replacement, its scoped controls and first frame before publication. Accepted
page changes preserve access and local finance; unrelated remote replacements
retire both bank page kinds and revoke access. Saved connected state is insufficient.

The transient desktop.bank-account rule owns first/strict whole-second polling,
APR thresholds, presentation IDs and OK/Escape return intent. C++ owns one snapshot
per call, typed formatting, source geometry and remote drawing. It has no account
mutation or storage API. Failed initial polling rejects preparation; runtime
failure retains accepted text, cancels once and never calls a default provider.
Page-owned messages retire with it. Desktop alone services shared input/overlays,
gates polling on positive speed and retains the existing Metal pre-clear flush.

Base 0.46.0/runtime v46 add desktop-bank-pages-v1 and desktop-bank-account-v1.
API 1, Lua/numeric patches, dependencies and persisted fields/wire formats stay
fixed. [Pack guide](docs/CONTENT_PACKS.md#implemented-m11b3d3-account-overview)
defines authoring, phases and typed arguments. [Native/source evidence](docs/evidence/bank-account.md)
separates human owner from authenticated numeric identity and names the uptime
adaptation to native wall-clock polling. No generic remote-screen framework is added.

## M11b4a shared scrollbar

ScrollBar owns a transient index/count/window and three registrations in the
caller's ButtonManager. It retains shared CPU arrow images and weak callbacks;
retirement preserves foreign controls and newer registrations with reused names.
Callbacks can retire the widget, including during shared press feedback. This is
a UI viewport mechanism, with no Lua, session, storage or second input owner.

ScrollBarView copies arrow textures, reuses the existing track/thumb gradients,
paints its column and restores clip/blend/draw-color state. The caller supplies
selected tooltip strings. Observe pointer events before shared button dispatch to
preserve native ungrab-before-release routing; the observer converts a copy and
never dispatches controls. Source bounded setter notifications, empty-list handling
and focus-loss cancellation are explicit adapters in [evidence](docs/evidence/scroll-bar.md).
Long-double geometry disables contraction per file, following existing UI numeric
conventions; non-x86/native boundary parity remains unverified.

This component prepared the live Links consumer implemented in M11b4b2 below.
M11b4a kept pack APIs, base 0.46.0/runtime v46, gameplay identity and save formats
fixed. The live consumer keeps list/filter policy and catalog IDs in its selected
provider.

## M11b4b1 editable control replacement

The next Links consumer adds a configured text editor to a replaceable remote
page. ButtonManager::Replacement now permits editable outgoing controls. It
snapshots both ordered registries before detaching anything and validates every
outgoing identity first. Candidate fields register their own editable roles.
Rollback restores both registries; successful commit keeps the candidate roles.
Retiring an old owner cannot remove a newer field with the same ID.

Default commit clears interaction. Retain preserves surviving controls' state;
neither mode changes the prepared Tab order. attach restores control identities
only, so a caller reattaching an editable field must call makeEditable explicitly.
The transaction owns no text buffers, IME composition or SDL input session. Keep
the old editor alive through candidate preflight, dispatch no input to candidates,
then commit and retire the old editor before the replacement acquires focus.

Existing input contracts check failed editor preflight, resumed editing, successful
publication, Unicode input, one submit dispatch and platform-input retirement.
That C++ ownership slice changed no rule, catalog or VM API. It kept base
0.46.0/runtime v46 and save identity fixed. Live filtering and its selected
predicate are implemented in M11b4b2 below; [native findings](docs/evidence/links-filter.md)
record its filter and deletion ordering.

## M11b4b2 live Links filtering and scrolling

Historical mixed API; [L2b](docs/evidence/world-link-policy.md) replaces its VM
with session-owned permission and C++ view behavior.

Gateway Links now accepts lists at and above its native row capacity. It borrows
the window renderer, theme, resources and shared services for its lifetime. At the
threshold it prepares headers, a filter button, the configured LoginInput editor
and ScrollBar/View. Registrations join the existing Desktop replacement
transaction, including editable roles. Controls persist after deletion reduces
the count; leaving the remote page retires them and the SDL text-input owner.

The selected desktop.links instance adds filter(pattern) and matches(name,pattern).
Default Lua folds only ASCII A-Z and searches literal substrings in the full,
producer-localized name before its reference display cap. Byte/sub operations
keep the matcher within the existing instruction budget; Lua pattern routines
remain unavailable. Empty matches preserve full-list order. Catalogs own the
seven new header/filter captions and tooltips. No rule is duplicated in C++.

C++ retains full and filtered addresses, applied versus typed patterns, a row
offset and a separate thumb index. Prepared visible rows retain their saved
index/address pair. Requests and deletion recheck that pair against the live
session, and display changes target its host. Selected calls, text and captions
prepare before row publication. Scroll notifications retain a prepared shared
callable, avoiding copy allocation at commit and preserving mutable callback state.
The final owner/cancellation check precedes row/list swaps. User filter requests
can be suppressed; failed providers disable once with shared feedback and no
default fallback.

Applying a filter resets the row offset while retaining a valid thumb index;
count clamping can replace the offset. Deletion first matches the new full list
with empty text, then the current typed caption, and restores the old offset if
the field exists. This intentionally permits an offset distinct from the thumb,
including a partially empty last page. Ordinary updates retain the filter/offset;
external saved-list changes rebuild through the applied pattern. No implicit save
or persistent filter state is introduced.

Desktop delegates shared input once through Links. Scroll observation precedes
button dispatch and ends grabs on release/focus loss, including outside the
viewport. The editor receives window lifecycle events while modal/expanded input
is blocked. Return applies without field focus, after IME confirmation, and is
blocked while paused. Pointer filtering/scrolling retains the source's independent
path. Cursor animation keeps a focused editor redrawable while game time pauses.

Base 0.47.0/runtime v47 version the new exports and apply_filter host. Older
selections require explicit migration; wire fields/schemas, API 1, Lua/numeric
patches and dependencies stay fixed. Catalog-only changes preserve gameplay
identity. [Pack API](docs/CONTENT_PACKS.md#implemented-m11b4b2-links-filtering-and-scrolling)
and [evidence](docs/evidence/links-filter.md) describe phases, native/source
adapters and checks. Other list types, expired hosts, wheel/repeat policy and
native/other-platform parity remain outside this implementation.

## M12a1b hardware inspection

Desktop now owns a lazily loaded GatewayDefinitions catalog and HardwarePane/View.
The catalog remains unchanged for that Desktop; panes borrow the exact selected
entry. Missing/malformed metadata fails before replacing a live local pane. Both
hardware and finance use reversible control replacement, preserving siblings and
restoring the old pane when construction/drawing fails. Map expansion retires both
local pane types. The pane/view retire before their shared services and catalog.

The selected desktop.hardware provider owns aggregation, bandwidth cap, ordered
list/empty rules and reveal rates. C++ exposes an entry snapshot and prepares
formatted targets, grapheme-safe reveals and scoped controls. It publishes all
changed animation prefixes together. Runtime failure freezes the accepted view,
cancels the provider once and discards pending requests. Caption animation uses
UI time during pause; numeric fields remain snapshots until reopening.

RemoteTextPainter adds local clipped text and large TitleText mini-titles with
native English offsets. Translated/custom text follows existing shaped layout and
fit checks. Default title/toolbar close uses selected navigation and post-commit
quarter-gain close audio. View Gateway now opens the separate M12a2 overlay below.

Base 0.48.0/runtime v48 add desktop-hardware-v1 and set_local(hardware). The new
provider uses null state schema; no saved fields/wire formats, library versions or
toolchain minimums change. That slice advanced fixture/example pins to 0.48.0. See
[native/adapters](docs/evidence/hardware-pane.md) and the
[pack API](docs/CONTENT_PACKS.md#implemented-m12a1b-hardware-inspection). Native HUD
bitfield conversion, purchases and memory remain separate.

## M12a2 gateway layout overlay

Desktop owns GatewayLayout independently of local and remote panes. Entry uses
reversible registrations and prepares all images/text before retiring the local
pane and hiding the active map. Both map owners survive; hidden compact updates,
requests and rendering suspend. Close restores compact controls, preserving newer
local/remote siblings and retained expanded camera state. Teardown cancels without
restoring controls or producing close audio. After navigation, input order raises
the overlay above siblings and below the dialler, matching drawing order.

The selected desktop.gateway-layout provider uses a hardware snapshot and the
existing immutable definition catalog. Lua owns occupancy, memory division,
bandwidth cap, tooltip selection/arguments and close intent. C++ owns definition
coordinates, checked reads, transactional control lifetime, formatting and SDL
textures. Required selected diagram, occupied icon types and close images load
lazily before publication. Images draw intrinsically within native control clips;
the diagram is centered using separate integer halves. The geometry helper
preserves stored-float screen scaling and truncation; Desktop stays logically
1024x768. Missing unused diagrams are harmless, required-image errors roll back.

RemoteText adds white, large overlay titles with native English baseline and no
input-bound clipping. Localized/custom text uses shaped layout and fit checks.
Start/close failures cancel without fallback or publishing pending effects/audio.
The new desktop-layout-v1 navigation extension supplies layout_open/set_layout;
default repeated View Gateway returns without another cue or local retirement.

Base 0.49.0/runtime v49 version the new VM hosts. Exact current example/fixture
pins follow 0.49.0. No dependencies, toolchain minimums, saved fields, state schemas
or wire formats change. v48 records require their previous execution/content;
catalog-only changes preserve gameplay identity. See
[native/source boundaries](docs/evidence/gateway-layout.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m12a2-gateway-layout). Memory,
purchases/tasks and native/other-platform parity remain later work.

## M12a3 memory inspection

Desktop owns MemoryPane through the same reversible local selection boundary as
hardware/finance. It retains the pane's offset and hover group between views,
clearing them with Desktop; they are not saved. Remote pages, an expanded map,
gateway layout and pending diallers remain independent. Expansion/layout entry
retires the pane, and input observation reaches its scrollbar before shared
dispatch, including during pause. Selected close uses the existing sound boundary.

The selected desktop.memory provider owns interval/group lookup, style selection,
actual first/last boundaries, captions and highlight/close intents. C++ owns
bounded snapshot reads, geometry, shared scrollbar/input, formatting and textures.
Running polls compare capacity/all software fields before refreshing. Scroll also
refreshes the live model. This retains the source adapter's capacity clamping;
native dirty tracking used file count. Refresh stages a complete page and rolls
back offset/thumb on failure, then cancels once without fallback. Hover uses the
accepted snapshot. No frame timer or file/task action API is introduced.

Cached gradients use source interpolation and byte alpha 217. Shared texture/text
renderers add per-draw opacity and reset modulation on every draw. Memory text
styles preserve white slot/caption baselines and source clipping; shaped text
retains measured fit checks. Two exact numeric skeletons add non-truncating
three-digit slot padding and half-even one-decimal versions to the existing
formatter allowlist. New policy/text lives in the base pack.

Base 0.50.0/runtime v50 version these hosts/formatter semantics. No dependency,
toolchain, saved-field, schema or wire changes are made. v49 sessions require
their previous execution/content; translations retain gameplay identity. See
[native/source adapters](docs/evidence/memory-pane.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m12a3-memory-inspection). Native
file types/catalog identities, task targeting and visual/audio/platform parity
remain separate.

## M12b status inspection

Desktop owns StatusPane/View through the existing reversible local selection
boundary. Entry captures the two saved rating indices once. The selected
desktop.status provider owns default label tables/ranges, grade, initial legal
caption and reveal rates. C++ owns checked snapshot reads, formatting, shared
caption/text mechanisms and scoped controls. Native Update is a no-op; changing
ratings takes effect when reopening. Caption animation continues on UI time
during pause, using stored-float arithmetic and complete Unicode graphemes.

Every target/font/layout prepares before publication. Animation batches changed
prefixes before assigning controls. Provider failure cancels once, preserves
accepted captions and discards close intent without default fallback. Invalid
default rating indices leave the previous pane intact; custom providers may
define presentation within the existing model's wider integer range.

Remote pages, expanded maps, gateway layout and pending diallers remain
independent. Expansion/layout entry retires status; selected title/repeated
toolbar close uses local none and the existing post-publication cue. Teardown
removes only owned controls and produces no cue. No transient state is saved.

Base 0.51.0/runtime v51 version the new hosts and selected rule. Thirty-five
catalog IDs extract new text and all 28 native labels. Dependencies, toolchains,
Lua numeric patches and saved fields/schema/wire versions stay fixed. v50 sessions
need their previous content/runtime; translations retain gameplay identity. See
[native/source adapters](docs/evidence/status-pane.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m12b-status-inspection). Convictions,
awards, rating progression and native/other-platform parity remain outside the
source adapter; its legal caption remains the initial None.

## M12c1 launcher input prerequisite

ButtonManager now separates visible highlight from the last native hover name.
Default move and validated map/link/notification hover use hover(button, now),
which records the name, highlights the control and requests its tooltip. Direct
highlight, press and keyboard feedback do not change the name. Blank motion
clears visible hover and tooltip; passive motion leaves them alone. Both retain
the name. getCurrentButton resolves the current registration by that name, so
removal returns null and a later registration with the same name resolves anew.

findAt exposes the dispatcher's existing frontmost inclusive hit query without
dispatching callbacks or changing interaction. This includes passive controls,
zero-size bounds and the existing negative-origin hit behavior. A future launcher
can use it for blank-release dismissal without a second hit-test implementation.
Replacement rollback/Retain preserve the name. Explicit screen reset and clear
discard it, following the source adapter's lifecycle contract. No platform input
cache, Lua host, pack/catalog change or runtime version bump is needed. Native
anchors and adapter limits are in [the evidence record](docs/evidence/launcher-input.md).
Software menus, their policy/timing and task-launch handling remain M12c2.

## M12c2 software launcher

Desktop owns SoftwareLauncher as a separate HUD overlay. Selected navigation
opens/retires it without changing local, remote, map, layout or dialler ownership.
Menus draw and hit-test above local/layout controls and below the dialler/modal.
MessageBox can raise only its own registrations, preserving interaction.

The selected desktop.software provider owns category availability, first-slot/
highest-version grouping, duplicate-preserving versions, hover deadline, motion
durations, cues and launch intent. C++ supplies bounded slot-ordered snapshots,
scoped controls, stored-float motion and shared gradient/text rendering. The source
HUD pause gate applies to policy updates; UI motion still advances while paused.
Every invocation stages changes until successful typed return and live ownership.
Failure cancels once, freezes accepted rows and discards intent/cues without a
fallback. Explicit selected navigation can retire a failed overlay.

Display labels and version suffixes use separate catalogs. Native one-decimal
float selection is an engine protocol: fixed-English ICU half-even formatting
followed by ASCII-tenths normalization. It never parses translated captions.
This retains the macOS 13 deployment target without floating-point charconv's
newer availability. Reference English keeps native baseline/overflow; shaped
translations must fit each title/version region. Existing EffectPlayback loads
and caches menu WAVs on demand.

Default metadata covers only File_Copier/File_Deleter/Tutorial because the source
model lacks an arbitrary category catalog. Unknown titles produce a notice before
controls publish. Custom providers may map additional saved identities. A live
exact title/version match closes and reports task execution unavailable; no task,
run cue, save or inventory mutation is invented.

Base 0.52.0/runtime v52 version the hosts and rule. Dependencies, toolchains, Lua
numeric patches and save fields/schemas/wire versions stay fixed. v51 records
need their previous runtime/content; translations retain gameplay identity. See
[native/source evidence](docs/evidence/software-launcher.md) and
[authoring API](docs/CONTENT_PACKS.md#implemented-m12c2-software-launcher).

## Mission details

T4 adds [MissionPane](src/ui/mission_pane.h) as another C++ local view. It uses
CaptionReveal, ScrollText, producer-scoped SessionText and the shared composer
prefill contract. Desktop validates the captured mission ID before replacing
the pane with MailComposer. It also supplies the Mission observation to the
selected tutorial and binds its Close hint. The recovered rendering order
covers that hint with the opaque panel. Abandon confirmation reports its
unsupported gameplay operation. [Evidence](docs/evidence/mission-details.md)
records geometry, timing, text and ownership.

## M13a mail reader

Desktop prepares MailReader and its first draw before replacing the current local
pane and acknowledging notification selection. The reader owns copied message/
host values, its selected desktop.mail instance, scoped controls, header reveals
and a read-only ScrollText. Software, remote pages and dialler stay separate.
Existing local/map/layout ownership transitions retire it.

Lua owns body composition, code order, reveal durations, identity-poll interval
and action intent. C++ resolves SessionText through its stamped producer, exposes
bounded snapshots, preserves shared input/rendering and validates deletion against
the live slot/ID after typed return. Failure retains accepted presentation and
discards staged effects. Close preserves mail; Delete changes only the captured
entry. The existing record schema persists that list without an unsolicited save.

Native pointer equality becomes stable index/ID comparison; UI seconds replace
host time() under the source pause gate. Header animation continues while paused.
Reference English keeps native scroll range/wrapping/baselines. Unicode uses
measured shaped lines and an actual wrapped range; headers clip overflow. No
editable text widget or composer is introduced by the read-only body mechanism.

Base 0.53.0/runtime v53 version the new hosts/rule without dependency, toolchain,
Lua numeric patch or saved field/schema/wire changes. Reply remains an explicit
pending-composer result until M13b. See [evidence](docs/evidence/mail-reader.md)
and [pack API](docs/CONTENT_PACKS.md#implemented-m13a-mail-reader).

## Localizable text

Use qualified IDs such as `org.hackerelite.base:login.error.missing_name`.
IDs do not contain source addresses or English wording. Map them to native
functions, addresses, context and original encoding. Extract strings by their use, not by
dumping every printable byte in the executable.

Recover rules and their text together, but store text in catalogs. Scripts pass
IDs and typed named arguments, not concatenated English sentences. Record
placeholder types and translator context; validate key/argument consistency.
Declare the behavior for missing entries and malformed catalogs. Any English
fallback must be explicit and diagnostic rather than hide incomplete extraction.

Persist game identities and parameters independently of locale where possible.
Keep player-authored text as text. Existing saved mail may need materialized
strings for compatibility; choose that conversion explicitly in its slice.
Changing locale must not change addresses, resource names, task identities or
rule execution. Validate dates/numbers and plural variants through the catalog
formatter, while keeping protocol/save formatting locale-independent.

Catalog lookup follows the selected content owner and its declared fallback
locale. Translation packs declare target namespaces and replacements. A missing
custom string must not silently select unrelated default mission text. The pack
contract defines conflict and save-compatibility rules; M4 selects catalog
format and locale fallback details.

Match English rendering against the known native layout, then test expansion
and non-ASCII text with a separate pseudo-locale. Use Unicode-aware editing,
caption reveal and wrapping; UTF-8 bytes are not cursor positions. Document
font coverage/fallback and constraints on credential/file encodings separately.
Full RTL and complex-script support needs layout and input checks, not just a
successful catalog lookup. Translations and recovered content require their own
provenance and distribution review before publication.

## Toolchains and delivery

M1 must establish an out-of-tree CMake build, install rules, developer presets
and CI jobs for Linux/GCC, Windows/MSVC and macOS/AppleClang. Use C++20 without
compiler extensions, target-scoped warnings and a documented minimum compiler
set. Add sanitizers for supported development configurations when executable
code exists. Select pinned stable dependency versions and hashes in the same
slice that first uses them; do not rely on `latest`, a moving branch or a local
Homebrew path. Explain initial downloads and support an offline rebuild after
dependencies are available.

Use `std::filesystem` paths and explicit UTF-8/native-path conversion at OS
boundaries. Keep bundled scripts/catalogs read-only and user saves/config in
per-user writable locations. Support a separate data directory for original
game assets. Do not write beside retail files or use the working directory as
an installation contract. Keep reference-save checks isolated from personal saves.

Choose minimum OS versions, CPU architectures and packaging in their delivery
slices. Aim first for x86-64 Linux/Windows and arm64/x86-64 macOS, but claim only
combinations actually checked. Test an installed build independently of the
source tree. Runtime packages must include their libraries, scripts, catalogs
and notices while excluding original Uplink assets and the Ghidra environment.

## Changing decisions

For each material change, update the relevant entry with its status, reason,
affected slice and validation. Add a short dated note only when the old choice
explains a current tradeoff. Keep source/native contracts in the Uplink file,
current scope/open acceptance in [STATUS](docs/STATUS.md), and per-change results
in Git. The architecture files and focused evidence should be enough to continue
development without restoring the retired migration plans.

## M13b1 retained mail draft

MailComposer owns a transient selected desktop.compose provider, scoped controls,
editable ScrollText and prepared header layouts. Desktop prepares the next pane
and its first draw before retiring the old local owner. Retirement captures
committed captions in SessionDraft. Frontend captures them before autosave,
logoff and exit; a failed save leaves the composer available for correction and
retry. Destruction alone never saves. Existing draft fields and record schemas
remain unchanged.

Lua owns labels, action intent and the native Clear values of one space in each
field. C++ validates UTF-8/byte bounds, prepares replacement text and applies it
with attachment metadata only after typed return. User text stays raw UTF-8,
separate from catalog authority. The file caption resolves an occupied gateway
slot without transferring data. Send shows an explicit unavailable notice.
Address/file selection and Reply use the extensions below.

WrappedText shares reference-English wrapping and measured Unicode layout between
reader and editor. ScrollText accepts committed or preview text; it retains the
committed layout/range while an IME preview is visible. Cancel restores that value
without relayout. Ordinary input appends, Backspace removes one grapheme, Escape
clears and Return inserts LF after any bound remote Return action. Header fields
are clipped, body lines scroll, and Tab follows the shared editable order.

TextInputOwner records the active editor in an SDL window property. Start takes
over the window's input session; stop/destruction/composition clearing act only
for the current owner. This prevents an old local editor from stopping a newly
prepared editor or the Links filter. Editors and this guard borrow a window that
outlives them, on the main thread.

Base 0.54.0/runtime v54 version the hosts and default rule. Dependencies,
toolchains, Lua numeric patches and saved schema/wire versions stay fixed.
Catalog-only contributions preserve gameplay identity; v53 records need their
previous content/runtime. [Evidence](docs/evidence/mail-composer.md) and the
[pack API](docs/CONTENT_PACKS.md#implemented-m13b1-retained-composer) describe the
native/source adapters and unsupported work.

## M13b2 reply handoff and prefill

MailReader stages copied reply fields after selected policy returns successfully.
Desktop carries the captured index/ID through selected navigation, validates it
again, and prepares the selected MailComposer start/prefill exports and first
draw before retiring the reader. Failed phases retain the reader/draft without
default fallback. MailPrefill contains raw text, with no attachment or recipient
routing authority.

Default reader Lua/catalogs own reply framing. Default composer Lua owns To's
1 ms reveal, Subject's bounded byte count times 50 ms and Body's 1000 ms reveal. C++
truncates at grapheme boundaries within existing editor byte limits, validates
target layouts, and stages CaptionReveal work until typed return. A custom
composer can suppress or replace prefill independently of custom reader policy.

Prefix updates use shared prepared text and preserve native overwrite semantics.
Typing does not cancel a pending reveal; completion, Clear/explicit replacement,
failure and retirement stop it. Empty targets never assign captions. Updates
continue while the session is paused. Overwrites cancel affected IME preedit.
Storage captures visible committed prefixes without finishing their targets;
reopening restores the partial draft. Existing attachment metadata is retained.

Base 0.55.0/runtime v55 version the extended hosts/exports and rules. Dependencies,
Lua numeric patches, saved fields/schema and wire versions stay fixed. Prior
v54 records need prior runtime/content; catalog-only changes preserve gameplay
identity. Raw editable drafts do not retranslate on locale changes. See
[evidence](docs/evidence/mail-reply.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m13b2-reply-prefill).

## M13c1 composer address picker

Selected desktop.compose Lua owns contact order, empty/toggle behavior, movement
intervals and recipient intent. C++ captures source-model mission contact values
at the action boundary. Published rows retain that snapshot; reopening refreshes
it. Row keys are transient snapshot indices, independent of display position,
translated labels and persistent mission IDs.

MailPicker owns prepared labels, controls and linear motion, borrowing the
owner thread's renderer/fonts/theme and manager. MailComposer prepares replacement
rows and the first draw before retiring the old picker. Callbacks use weak owner
references; teardown removes owned identities and preserves foreign registrations.
The view owns no session or script context.

Default rows preserve mission order and duplicate values. At the existing logical
layout they start at 578,210 and move down in 20-pixel steps over
index*floor(500/count) ms. Labels use provider-authorized MessageFormat framing;
selection uses the captured raw contact rather than the caption. The empty row
has no selection callback or tooltip. Long lists keep native positions without
new scrolling/clamping; engine-created state is bounded to 256 contacts.

choose_contact stages a To-only reveal and picker closure until typed return.
Per-field reveal clocks preserve pending Subject/Body deadlines. Clear cancels
text work while keeping the list open; pane retirement stores visible committed
fields and destroys it. Failures preserve accepted fields/rows, stop provider and
motion work, and report the existing failure notice without fallback. No new
saved fields, attachment operation or unsolicited save is added.

Base 0.56.0/runtime v56 version hosts/exports and policy. Dependencies, toolchains,
Lua numeric patches and saved schema/wire versions stay fixed. v55 records need
prior runtime/content; catalog-only changes retain gameplay identity. See
[evidence](docs/evidence/mail-address-book.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m13c1-address-picker).

## M13c2 composer file picker

Selected desktop.compose Lua owns ascending-slot source-model rows, duplicate
preservation, toggle/empty presentation, movement deadlines and lowest-current-slot
title selection. MailComposer copies inventory at each action and retains the
opening snapshot for row keys. Raw titles and current start slots are independent
of display framing. Custom providers may choose different order or current files
through the same API.

MailPicker serves address and file lists through their layout geometry, sharing
scoped registrations, prepared text and motion. Both lists may coexist; the
latest opened list draws last, matching control order. File rows start at 598,683,
120x15, with -17 spacing. Their durations follow position*floor(500/count) ms.
Empty rows are passive and have no tooltip. Long lists retain native unclamped
positions under the existing 256-item limit.

Rows, closure and attachment changes stage until typed return. C++ rejects mixed
menu effects, invalid/repeated indices and non-start attachment slots. Successful
selection captures visible committed fields and changes retained slot/caption
together, preserving pending reply deadlines. Clear leaves both lists open;
retirement stores committed text and removes both. Failure preserves accepted
state/controls and stops provider/edit/motion work. No data copy or save occurs.

Fresh DataBank recovery distinguishes sparse file indices from memory placement.
SessionSoftware has only placement metadata. Its slot ordering and missing-title
reset preserve the source adapter; native orders by file index, copies Data and
retains the old copy on a missing match. Native file identity/holes and copied
attachments require later model work. This also limits earlier launcher order
claims; no launcher code changes in this slice.

Base 0.57.0/runtime v57 version the new hosts/export. Dependencies, toolchains,
Lua numeric patches and saved fields/schema/wire versions stay fixed. v56 records
need prior content/runtime; translation-only changes retain gameplay identity.
Sending and attached-data transfer remain unsupported. See
[evidence](docs/evidence/mail-files.md) and
[pack API](docs/CONTENT_PACKS.md#implemented-m13c2-file-picker).

## M10d6 notification arrival cues

Selected desktop.notifications owns a new arrive(kind,index,id) export and may
stage one play_sound request for each missing control. Default Lua chooses
newmail.wav at exact quarter sample gain for both mail and missions. C++ owns
canonical-key/gain validation, row preparation and cue lifetime; there is no
second default cue in the host. Duration and activation remain separate phases.

Notification refresh preflights all rows and exported calls before publishing
controls and commands. A bounded 512-command outbox accommodates both 256-entry
lists without changing the shared scene queue's 16/64 limits. Prepared commands
wait for session publication/start. Frontend drains initial/restored Desktop
cues before the next draw, using the existing shared executor/cache/voice pool.
Boot-save failure retains prepared cues for retry; no arrival rerun occurs.
Ordinary refresh, compaction/rebinding and mission reflow remain silent. Fresh
Desktop restoration registers new controls and requests their cues again.
Failure, cancellation and retirement discard undrained commands.

The base now declares 65 required features. The manifest drops the independent
64-entry count limit; its finite known-feature whitelist, uniqueness, 32-byte
feature names and 1 MiB file limit still bound input. Base 0.58.0/runtime v58 and
desktop-notifications-sounds-v1 version the new public contract. Dependencies,
toolchains, Lua numeric patches and saved fields/schema/wire stay fixed. Catalogs
are unchanged. v57 records need prior runtime/content; catalog-only changes retain
gameplay identity. [Evidence](docs/evidence/notification-sounds.md) records native
triggers, source/cache adapters and focused verification; the
[pack guide](docs/CONTENT_PACKS.md#implemented-m10d6-notification-arrival-sounds)
defines authoring contracts.

## M14b1 Linux build requirements

The Linux MikMod target privately defines `_DEFAULT_SOURCE`. Its CMake probes find
`srandom`, but strict C11 hides glibc's `random` declaration used by that branch of
the player. GCC 12 rejects the implicit declaration. Requesting the declarations
keeps C11, upstream source, the two reviewed patches and warning checks intact.
This is a dependency build adjustment, not a script or save contract change.
See glibc's [feature-test macro guidance](https://sourceware.org/glibc/manual/latest/html_node/Feature-Test-Macros.html).

Linux setup includes ALSA and PulseAudio development packages alongside the
display headers. Without them, SDL can configure with only disk/dummy audio.
The CI job allows 60 minutes for the full build, contract suite and installed
drivers; per-test timeouts still apply. Its additional Linux step uses Xvfb to
check the installed X11 window and default/custom/localized help paths through
the software renderer and dummy audio. This exercises a display server without
claiming physical display, GPU, input-method or audio acceptance.
The [Linux execution record](docs/evidence/linux-build.md) records toolchain,
dependency acquisition, unprivileged tests, installed isolation and save exchange.

## M14b2 retail login validation

[Retail login checks](docs/evidence/retail-login.md) now exercise installed
X11/software and Cocoa/Metal builds with both dataset layouts, reference English
and en-xa using an explicit readable fallback font. Native Linux 1.55 also runs
in isolation. Its settled English frame matches outside the two credential fills;
their green level differs by one under the existing source-derived RGBA8 packing.
The native passes float theme colors to OpenGL. Keep that packing decision
separate from a particular driver's framebuffer result. No runtime/pack contract
changes follow from this check. Full retail onboarding/Desktop, physical input/
audio and Windows/MSVC/hosted jobs retain their own acceptance work. Native
macOS/Windows parity is not claimed.

## M14b3 installed onboarding validation

[Retail onboarding checks](docs/evidence/retail-onboarding.md) exercise the real
installed Linux event loop with default providers and separate Linux/DEFCON and
macOS/ordinary datasets. New User reaches boot-complete Desktop and Links; a new
process restores each session without rewriting records before an explicit save.
F12 saves and exits with status 0, advancing the generation once. The inspected
world fields remain equal apart from generation, clock and storage metadata.
This validates existing ownership and persistence boundaries without changing
them. The macOS dataset result is on Linux, not Cocoa. Full Desktop navigation,
localized journeys, native full-flow comparison and audible/platform acceptance
remain separate checks.

## M14b4 installed Desktop validation

[Retail Desktop checks](docs/evidence/retail-desktop.md) exercise supported
navigation on Linux/X11 with both resource layouts: hardware/layout, memory,
status, software browsing, map zoom/routes, public-server/account connections,
unavailable actions and mail reader/reply/pickers/draft/deletion. Fresh-process
restoration and logoff/login retain the draft and attachment; independent record
comparisons preserve the remaining world state except clock/storage and the
intentional saved-route/mail changes. Existing default ownership, script and save
contracts remain unchanged. This is reference-English acceptance for the named
paths, with localized/Cocoa full-flow and physical/audible/platform gates open.

## L1a C++ login help

LoginHelp now takes CatalogSet and fonts without a script selection. It builds
CatalogLogin and CaptionReveal as values, looks up the fixed qualified UI string ID and applies
the existing 50-ms-per-grapheme adapter to native byte timing. Cancellation stops
pending reveal; a failed catalog/layout preparation cannot replace a live owner.
An explicitly empty translation has no pending animation.

The login.help behavior, Lua module and login-help-v1 host capability are removed.
UI text contributions use normal catalog selection, so they preserve gameplay
identity and cannot change the controller's pace or flow. The help example is
now translation-only. Base 0.59.0/runtime v59 version the reduced VM surface and
canonical selection; v58 records reject unchanged without a converter. Other UX
providers remain pending. [Evidence](docs/evidence/cpp-login-help.md) records the
native checks, meaningful contracts, installation and remaining platform limits.

## L1b1 C++ login Exit

LoginExit now takes only ButtonManager during construction. It validates both
control registrations, binds their mouse-up callbacks to a shared close flag and
keeps the native repeated-close guard. Weak callbacks become inert after cancel
or destruction; an old owner never removes a replacement owner's binding.
Frontend observes close after dispatch. Main stops before the next queued event
and RAII releases the screen and pending caption. Existing session save-before-
exit and audio teardown remain with their C++ owners.

The login.exit behavior, login-exit-v1 hosts, reminder example and script-error
branch are removed. C++ does not read a provider or build a confirmation. The
label/tooltip catalog IDs remain. Base 0.60.0/runtime v60 version the removal;
v59 checkpoints/sessions reject unchanged without conversion. There are 41
remaining behaviors. [Evidence](docs/evidence/cpp-login-exit.md) records native
anchors, callback/lifecycle checks, distribution and compatibility scope.

## L1b2 C++ login navigation

LoginActions now takes CatalogSet rather than ContentSet. It copies base UI
feedback, binds existing controls and owns one pending LoginRequest. Proceed
snapshots full validated UTF-8 Name and ignores Code; Return uses the same bound
control even with a message open. New User clears the tooltip; Options reads no
fields and remains explicitly unavailable. Existing loading, onboarding/music
and checked state publication retain their owners and timing.

Validation failure preserves an earlier request, disables only that action and
uses fixed catalog feedback. Its one-shot technical detail stays out of logs/UI.
Constructor text preparation precedes callback publication; weak callbacks and
cancel/destruction retain their lifetime contract. Three Lua behaviors and the
login-navigation-v1 host are removed, including suppression/Name rewriting and
message interception. Catalog IDs remain independent of behavior selection.
Base 0.61.0/runtime v61 version the removal; v60 records reject unchanged without
a converter or schema change. [Evidence](docs/evidence/cpp-login-navigation.md)
records native mappings, changed fixtures and checks.

## L1b3 C++ roster selection

LoginRoster now takes CatalogSet and selects the live row caption directly in
C++. It uses the existing guarded two-field animation with a 50-ms-per-grapheme
adapter and native PASSWORD filler. The Code field masks that fixed eight-byte
value; it is neither displayed prose nor authentication. Labels, tooltip and
failure feedback remain in catalogs.

Row order/geometry, rendering, owned filename/display-name separation, refresh,
validation and weak callback identity are unchanged. A failed selection retains
an earlier accepted animation, disables later selection and shows fixed feedback.
Refresh retains accepted animation; cancellation/destruction stops it and removes
only owned controls. The Lua behavior/host, provider diagnostic and custom roster
example are removed. Base 0.62.0/runtime v62 record 37 remaining behaviors; v61
identities reject unchanged, without a converter or schema change.
[Evidence](docs/evidence/cpp-login-roster.md) records native anchors and checks.


## L1b4 C++ agent retirement

LoginRetirement now takes CatalogSet without a ContentSet or VM. C++ owns the
255-byte whole-grapheme prompt, fresh exact membership and translated Yes/No or
rejection. Yes closes first and rereads full current Name, skips empty Name and
otherwise attempts checked storage then refreshes rows regardless of its result.
Code, focus and accepted field animation stay unchanged. Catalogs keep all text.

Owned-dialog identity and weak callbacks prevent stale owners from closing a
newer box or following a replacement Name control. Cancel/destruction closes
only the owned box. Invalid text, scan or presentation failure disables the
owner and shows fixed feedback; storage-stage failures retain their result and
add no dialog. Automatic logs contain no Name or technical detail beyond storage
stage/error codes. Storage integrity and session-slot protection remain unchanged.

The behavior, login-retirement-v1 hosts, dry-run example and install-only license
rule are retired. Base 0.63.0/runtime v63 record 36 remaining behaviors/modules;
v62 identities reject unchanged without a converter or schema/wire change.
[Evidence](docs/evidence/cpp-login-retirement.md) records native/source mapping,
translation-only checks and the remaining acceptance limits.


## L1b5 C++ load feedback and restore intent

LoginLoading takes CatalogSet and an owned OnboardingIdentity captured from the
active selection. C++ maps typed read errors and compatibility outcomes to fixed
catalog IDs. Only a compatible standalone selected/connected checkpoint without
required provider state produces a one-shot owned restore candidate. Code and
credentials do not influence this choice. An unrelated modal prevents publication;
repeated loads replace only this owner's dialog and clear earlier pending intent.

Cancel/destruction clears pending state and closes only the owned dialog.
Presentation failure disables further reads and shows fixed action feedback.
Ordinary validation/compatibility failures remain retryable. Frontend retains
checked destination preparation, state publication, stored-session preservation
and explicit retry. Synchronous loading remains a source-engine adapter; native
world import, Loading/timer parity and saved Lua-provider state are unsupported.

The feedback behavior, show_message/request_restore hosts, login-load-feedback-v1
and login-restore-v1 are retired. Base 0.64.0/runtime v64 record 35 remaining
behaviors/modules; v63 identities reject unchanged without conversion or a saved
schema/wire change. [Evidence](docs/evidence/cpp-login-loading.md) records native
anchors, retained regressions, catalog-only behavior and compatibility checks.


## L1b6 C++ startup routing

Startup choice and transition flags now use pure C++ startup_policy functions
without ContentSet or a VM. A saved flag wins; only its absence needs a fresh
roster count. Supplying both or neither is invalid. Roster emptiness uses size_t,
without the former Lua integer conversion. New User sets first-time; explicit
return, resume, gateway connection/boot and logoff clear it. The extra source-
engine clear points remain documented adapters to the native Script42 boundary.

Frontend still prepares destinations before publication and writes settings
after success. A failed settings write retains the destination and computed bool
for explicit settings-only retry. The pending script-event slot and policy-error
reevaluation path are removed. Read/roster failure retains login and explicit
Yes/No retry; destination failure leaves settings unchanged. Preferences v1,
audio settings, storage ownership and quit/session-save guards are unchanged.
Startup failure text now names settings/roster rather than a selected rule.

The startup behavior/capability and custom inversion/error fixtures are retired;
there were no host grants or distribution example. Catalog IDs remain stable.
Base 0.65.0/runtime v65 record 34 remaining behaviors/modules; v64 identities
reject unchanged without conversion or a saved schema/wire change.
[Evidence](docs/evidence/cpp-startup-routing.md) records native/source mapping,
retained restart/write-failure checks and remaining acceptance limits.


## L1c1 C++ public-server About page

PublicServerAbout takes CatalogSet without a ContentSet, provider or VM. C++
selects the existing five qualified catalog IDs, native geometry, 2000-ms reveal
and menu intent. OK, Return and keypad Enter navigate during reveal. Reference
English and localized Unicode layout keep their existing rendering adapters.
Standalone Return remains a source extension; embedded About uses Desktop's
controls/dialogs without adding Return or clearing the Desktop canvas.

PublicServerControls now takes catalogs; menu/membership/bank callers only adapt
that argument and keep their selected providers. Its show operation claims dialog
ownership only after successful opening, preventing teardown from closing an
unrelated modal. Page-owned controls still retire by registration identity.
About text/tooltip preparation failures retain standalone Return/fixed feedback;
embedded construction throws so checked Desktop preparation cannot publish an
empty page. Frontend retains loading/menu until About prepares successfully.

The About behavior, public-server-about-v1 and present/request_menu/show_message
hosts are retired. Catalog contributions translate text without replacing timing
or navigation. Base 0.66.0/runtime v66 leave 33 behaviors/modules; v65 identities
reject unchanged without conversion or saved schema/wire changes.
[Evidence](docs/evidence/cpp-public-server-about.md) records native/source mapping,
shared-modal ownership, retained contracts and acceptance limits.

## L1c2 C++ public-server menu

PublicServerMenu takes CatalogSet, fonts and retail resources or accepted shared
CPU images, without ContentSet or a VM. C++ selects six fixed base-qualified
catalog IDs and the two About/Membership destinations. Both icon/label pairs
start together, arriving at 500/1000 ms with the existing float-rate truncation
and wrap-safe clock. Geometry, negative-origin draw suppression, state bitmaps
and reference/Unicode rendering retain their owners. Keyboard Enter/keypad Enter/
Escape have no menu action. The standalone Return button remains an extension.

Candidate text, tooltips and all three images prepare before controls publish;
Frontend/Desktop also prepare textures/draw before replacing the old page.
Standalone failure retains Return and common feedback; embedded failure throws
for destination rollback. Cached CPU images survive page replacement and can
serve reentry without a resource mount. Cancel clears requests, stops movement
and removes owned registrations while preserving shared Desktop overlays.

The menu behavior, public-server-menu-v1 and present/request_about/
request_membership/show_message hosts are retired. Catalog contributions retain
translation without changing timing/navigation. Base 0.67.0/runtime v67 leave
32 behaviors/modules; v66 identities reject unchanged without conversion or saved
schema/wire changes. [Evidence](docs/evidence/cpp-public-server-menu.md) records
fresh native/source checks, retained contracts and acceptance limits.

## L1c3 C++ public-server membership

PublicServerMembership uses CatalogSet without ContentSet, a provider or VM.
C++ selects seven base-qualified catalog IDs, displays the full body immediately
and maps Cancel to Menu and Continue to Registration. Return/keypad Enter still
activate Continue's retained callback without pointer-down; Escape and
foreign-window keys do nothing. The standalone Return button remains a source
extension.
The same controller serves onboarding and Desktop; no financial rule is added.

Text/tooltips prepare before controls publish. Standalone preparation failure
keeps Return/common feedback; embedded failure throws for checked destination
rollback. Frontend keeps its menu/image bundle until membership prepares, Cancel
reuses cached images with fresh movement, and Continue hands off after dispatch.
Desktop retains its explicit unavailable-registration feedback. Cancel/destruction
clears intents and removes owned controls while preserving foreign overlays.
The obsolete public-page script timestamp path is gone from Desktop.

The membership behavior, public-server-membership-v1 and present/request_menu/
request_registration/show_message hosts are retired. Catalog contributions retain
translation without replacing UI actions or presentation. Base 0.68.0/runtime v68
leave 31 behaviors/modules; v67 identities reject unchanged without conversion
or saved schema/wire changes. [Evidence](docs/evidence/cpp-public-server-membership.md)
records fresh native/source checks, retained keyboard/lifetime contracts and limits.

## L1c4 C++ registration form and draft

RegistrationScreen now owns fixed catalog lookup, form preparation and submission
without a VM. It borrows catalogs/fonts/ICU and the explicit profile directory
through CatalogLoginData. Page/field/tooltip preparation completes before form
controls publish; configured LoginInput retains editing, masking, IME, keyboard
Done, field drawing and cancellation. Frontend retains membership until the
complete screen/editor prepares.

C++ snapshots fields and applies 63/32/32-byte whole-grapheme prefixes without
rewriting displayed values. First-error order stays registered, localized
placeholder, forbidden characters, exact-case reserved names, empty password,
mismatch, then portable/read-only directory preflight. Strict UTF-8, fresh
integrity preflight and one acceptance per visit also guard literal NEWAGENT.
Acceptance publishes an owned draft, not a profile or native world mutation.
Frontend retains checked gateway preparation/retry and later profile publication.
Return/shutdown discard drafts; unexpected preparation/feedback failure keeps
common feedback/Return and accepted fields without diagnostic input logging.

The registration behavior, registration-v1 and text/present/field/prefix/
already_registered/check_name/accept/show_message hosts are retired. Catalog
contributions retain translation and localized placeholder comparison without
replacing validation or acceptance. Base 0.69.0/runtime v69 leave 30 modules;
v68 identities reject unchanged without conversion or saved schema/wire changes.
[Evidence](docs/evidence/cpp-registration.md) records fresh native/source checks,
extensions, retained contracts and acceptance limits.

## L1c5 C++ gateway selection

NearestGateway owns fixed gateway.* catalogs, eight markers and 2000-ms help
reveal without a UI behavior/VM. It resolves world.gateway-locations through the
existing shared game-data API, preserving both variants and validation. Text,
formatted tooltips, decoded map and all coordinates prepare before controls
publish. The view retains the accepted CPU image and linear texture sampling.
Weak callbacks publish canonical slot/variant requests; selected/cancelled/failed
owners cannot publish further requests.

Frontend still prepares model and texture before replacing registration. Failure
keeps the form/draft for retry or Return. The checked profile write precedes
committing selection; write failure leaves markers usable, while explanation
failure preserves the published checkpoint and retry/Return path. No world
mutation or storage moves into the view. Coordinates remain replaceable Lua
game data shared with initialization; catalogs translate fixed C++ presentation.

The UI behavior, gateway-selection-v1 and coordinate/defcon_map/present/location/
request_gateway/show_message hosts are retired. Base 0.70.0/runtime v70 leave
29 behaviors/modules. v69 identities reject unchanged without conversion or
schema/wire changes. [Evidence](docs/evidence/cpp-gateway-selection.md) records
native/source checks, coordinate-provider errors and verification limits.


## L1c6 C++ gateway explanation

GatewayExplanation prepares five fixed base-qualified gateway.explanation.*
catalogs, immediate body text and required public-server art before publishing
controls. Its view uploads the accepted image before Frontend replaces the locked
map. Existing geometry, opaque drawing, 0.85 alpha and Unicode layout remain.
There is no UI behavior/VM, caption timer or optional/suppressed presentation.

Done and matching-window Enter/keypad Enter invoke the retained control callback;
Escape stays unbound. Weak callbacks publish connection/Return intent. Cancellation
drops pending intent and controls. Preparation failure leaves common feedback and
Return; Frontend retains the map/checkpoint for Yes retry or No return. Failed
connection preparation retains the accepted explanation and saved choice for retry.
Only the connection consumer owns later assets, timers, audio and completion.
The 300-credit description creates no financial operation or game-state change.

The explanation behavior, gateway-explanation-v1 and present/request_connection/
show_message hosts are retired. Catalog contributions translate the fixed page
without changing art, actions or gameplay identity. Base 0.71.0/runtime v71 leave
28 modules; v70 identities reject unchanged without conversion or schema/wire
changes. [Evidence](docs/evidence/cpp-gateway-explanation.md) records fresh native/
source checks, text identity, ownership and verification limits.


## L1c7 C++ gateway connection

LoadingSequence's Gateway kind runs fixed named phases in C++ without a UI VM.
It reuses copy-before-publication scene/dialler/caption/cue mechanisms and the
strict timer-before-movement update. Initial loading keeps its independent legacy
Lua API until its own retirement. The controller preserves blank entry, 800/600-ms
disconnect waits, previous-sample x<640/x>640/equality branches, dynamic repeated
lock-link destinations and 500-ms movements with 1000-ms continuations.

The fixed 127.0.0.1 dialler advances one accepted digit after >109 ms, preserving
skipped bytes in prefixes. Normal creation uptime consumes its first digit;
low/wrapped uptime waits. Acknowledgement restores the diagonal and starts its
700-ms caption/3500-ms wait before removing the widget. Existing quarter-gain
preloads/cues and completion intent retain their publication order.

Entry caches future gateway/keypad art; the candidate view uploads before
replacing explanation. Catalog-only translation changes retain gameplay identity.
Late caption preparation rejects staged changes and cues while retaining accepted
controls, common feedback and Return. Cancellation and completion/failure freeze
work without replay. Frontend still owns sound execution and checked completion/
session/save retry; game initialization and native Script36 world actions do not
move into the UI controller.

The gateway behavior/module and three gateway feature flags are retired, including
its presentation/dialler/sound hosts. Base 0.72.0/runtime v72 leave 27 modules;
v71 identities reject unchanged without conversion or schema/wire changes.
[Evidence](docs/evidence/cpp-gateway-connection.md) records fresh native/source
checks and the separate uninterrupted-flow/destination-fixture test boundaries.

## Session security and caught state

T8b2b adds [SessionSecurity](src/game/session_security.h), prepared alongside the
session's authentication/market rules. It caches selected host descriptions and
owns transient trace/monitor state, connection binding and next-update cursor.
GameSession prepares security candidates from captured route/account facts, then
commits after owner/input checks. Account facts reuse selected authentication
without granting access. C++ owns scope, integrity and publication; selected Lua
owns timing, RNG decisions, caught counters and semantic outcomes.

The [v2 security contract](docs/CONTENT_PACKS.md#security-rule) adds a caught
export under base 0.108.0/runtime v108 and retires world-security-v1. Action 1
prepares a disconnect/home route and revokes accepted access on commit. Other
legal effects reject explicitly. No candidate publishes state or saves before
commit; a checked save can advance generation without invalidating otherwise
current work. Failed opening preserves the old owner; reconnect/reset/restore
invalidate its pending connection work.

HESESS01 body 6 persists per-host recent/current-period/previous-period counters.
Versions 1..5 gain zeros during pure decoding. Normal saves retain transient
security state in memory, but restore disconnects and drops deadlines/scan state,
matching the existing standalone restore policy. Period rollover is not added.
This state conversion is separate from one-time file initialization.

Actual Desktop target/login/calendar events and disconnect presentation remain
T8b2c. The headless session API is not live tracing or the required recurring
provider-state/save/reload proof. Trace Tracker follows as a C++ observer.

## Live security dispatch

T8b2c connects the prepared security owner to actual connection, authentication
and Password Breaker publication. Preparing an operation may invoke Lua; no
trigger is published before its destination, grant, field or task checks pass.
Rejected credentials, missing targets, retired setup and failed presentation
cannot start tracing. Same-route reconnects replace target state while keeping
the world's sweep cursor. Known codes remain facts, never access grants.

Desktop services security after Frontend advances the calendar and before UI
and task updates, matching native world-before-interface order. Positive speed
admits dispatch and pause stops it. Selected Lua retains strict sweep/scan/hop
cadence, one-hop behavior and RNG decisions. World-security-v3 adds idle(now,
next_update) for disconnected sweeps under base/runtime v109. It returns a
bounded date and has no hosts; no placeholder computer or route is fabricated.
The four-export contract replaces v2; body 6 is unchanged.

On a supported caught outcome C++ preflights the disconnected page,
header and map against the prepared state, then commits route, RNG, counters and
access revocation together. Native gateway page 2 owns the remote-host notice,
with its own catalog ID; manual termination retains page 1. The caught path
collapses an expanded map and acknowledges to Links. Failure preserves the old page and accepted state,
reports once and allows later preparation to retry. No task or tracker owns
trace timing. Unsupported legal/account/log consequences remain explicit.
This transient cadence and saved counters do not satisfy L3 provider-state
persistence. Tracker presentation and installed tutorial-route acceptance follow.

## Internal Services Help

T12a2a [recovers five menus and 24 documents](docs/evidence/internal-services-help.md),
including exact native text/edges and six Mail this to me controls. Help navigation,
menu movement, body reveal, input and layout belong to C++ and catalogs. There is
no Help Lua UX behavior. The existing selected ReadHelp permission gates the tree.
T12a2b implements this tree in `HelpPage`, embedded in Desktop's existing checked
remote-page replacement. Frame ownership covers registrations, prepared text,
caption and motion. Each navigation prepares the complete destination before
retiring the prior frame. Weak callbacks and frame generations reject retired
controls; session revision, agent, route, principal and access epoch reject stale
connections. Selected permission is checked again on navigation.

Reference English retains native geometry, menu cadence and the 2000-ms document
reveal. Document Return accepts early navigation; menus ignore Return and all
Help pages ignore Escape. Keyboard Return requires positive game speed. C++
measures translated headings/footer and body reflow before publication, retaining
full-body baseline metrics while revealing graphemes. Unrenderable or oversized
translations preserve the prior page and report a failure. Catalog-only overrides
do not change gameplay identity. Help/ remains the exact root predicate for the
future chapter-three observation; the current tutorial reports Help as Other.

T12a2c uses `GameSession::prepareDocumentMail` for the six native receipt controls.
The current Help grant authorizes an incoming document candidate. C++ retains the
source host's From recipe, stamps Subject/Body catalog references with that same
initializer producer and queries its existing host-free message_sender export
for canonical raw identity. This preserves selected namespace authority without
giving Lua document navigation or text-rendering operations. Unknown/invalid
identity fails instead of formatting a translated host caption into a sender.

Selected world.mail must route PLAYER to the inbox; another recipient is explicitly
unsupported for this direct receipt. The candidate appends the current date and
next inbox ID, preserving the draft, world cursor, RNG, mission/economic state and
the existing page/reveal. Repeated clicks create distinct messages. The existing
mail publication validates the original world and, for remote receipts, the
principal/access epoch. Desktop preflights notifications before committing and
publishes the normal arrival cue only with the accepted change. Saved references
resolve in the current locale; known raw sender facts survive provider changes.

Base 0.119.0 versions the added canonical world data and advances exact example/
fixture dependencies. The Lua signatures, bindings, numeric patches and VM surface
are unchanged, so runtime v118 and sixteen providers remain. Existing body-8
fields already store these references/identities; no schema or save migration is
needed. Chapter-three observations/progression and the remaining plans stay open.

## Gateway catalogue recovery

T12a3a [recovers the catalogue](docs/evidence/gateway-catalogue.md) and its
[ten-definition metadata](docs/evidence/gateway-catalogue.json). T12a3b1 now retains
cost, upgrade capacity and raw legacy descriptions in GatewayDefinition. The
description is the remainder of the numeric line after leading ASCII whitespace,
with internal/trailing bytes preserved. It may be empty; it never consumes a slot
line. Inputs above the native buffer's 255-byte capacity reject the whole reload,
preserving old entries and borrowed pointers. Existing unsigned numeric bounds
and resource precedence remain unchanged.

The probe exposes cost/max_upgrades and description_hex alongside existing fields.
It does not rewrite descriptions, sort definitions or compute quotes. Padded
legacy names and source image indices remain identities. Native world admission
checks usable capacity, then sorts by cost/name; sorted rows must not change image
identity. T12a3b2 supplies the selected rule around this resource boundary.

The selected base catalogue rule owns availability, ordering and trade-in quotes.
[GatewayCatalogue](src/game/gateway_catalogue.h) copies the resource values and
activates one stateless selected provider. Query hosts expose frozen raw names,
descriptions and integer metadata only during exports; offer declarations bind
source identities to authorized text IDs. C++ rejects unusable/duplicate offers,
invalid references, declaration-phase violations and out-of-range credit results.
Provider failure/cancellation retires the owner without a default retry. Reloading
the original resource catalogue cannot change this snapshot or its image indices.

The [gateway-catalogue-v1 contract](docs/CONTENT_PACKS.md#gateway-catalogue-contract)
keeps name/description catalogs independent of raw resource overrides. Default
names match exact legacy keys; unknown usable names need an explicit selected
mapping. Twenty English/pseudo entries preserve native padding and corrected
descriptions, including VIRTUANET. No C++ semantic text rewrite is introduced.
Default Lua sorts cost then unsigned name bytes, avoiding locale collation, and
uses integer three-quarters arithmetic for the recovered x87 credit. Negative and
current-model quotes remain valid. The public replacement changes order, credit
and one description through that same API.

T12a3c adds [GatewayCataloguePage](src/app/gateway_catalogue_page.h) to the real
authenticated Internal Services route. C++ owns ten fixed rows, exact-name current
selection, process-transient scroll offset, source-sized clipped thumbnails,
three caption reveals, live affordability and same-host return. Input rechecks
principal/route/access/session identity; prepared replacement retains the old
menu or details on failure. Native English keeps recovered geometry. Localized
views measure complete names/quotes and row heights, stack detail fields in a
separate column and reject overflow/missing glyphs before publication. UI text
uses seventeen catalog keys; no Lua presentation host is added. Actual exchange
and dynamic definition discovery are still unsupported. Base 0.120.0/runtime v119
version five new read/declaration hosts and the seventeenth game provider. Numeric
patches, dependencies and body 8 are unchanged. No catalogue/VM cursor or quote is
saved. This stateless price query does not satisfy recurring-rule acceptance L3.

## Tutorial chapter three

T12b adds the [native chapter-three graph](docs/evidence/tutorial-chapter-three.md)
to the selected Lua tutorial. The existing snapshot exposes mission board, Help
root/category/document and gateway-catalogue tags from published C++ owners.
Help kind is independent of captions and native page numbers. Lua preserves the
difference between any MenuScreen and exact Help root/main-menu predicates.
C++ owns picker input, reveal timing and the existing speed-control hints; no Lua
UI host or second progression owner is introduced.

Base 0.121.0/runtime v120 require tutorial-progression-v6 and retire v5. The public
select-future event and page vocabulary version that binding; exports, host
signatures, numeric patches, seventeen providers and body 8 stay fixed. Temporary
chapter-unavailable code/catalog feedback retires. Tutorial state remains
transient, with fresh chapter one after restore. Viewing an empty board, reading
Help and examining gateways do not implement narrated mission generation or
exchange. Full tutorial/custom/platform acceptance and L3 remain separate work.
