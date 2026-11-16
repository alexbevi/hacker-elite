# Content packs

## Shipped content

The project ships only the English catalog. Custom-provider packs used by tests
live under `tests/fixtures/rule-packs` and are not installed. Historical evidence
records retain the content and locales used at their recorded revisions.

Pack metadata keeps author, license and source attribution. Native findings and
text origins belong to [repository evidence](evidence/README.md), not to a
pack-side ledger. Keep one focused native contract per behavior; public APIs
belong here, current ownership belongs in runtime-inventory.md, and Git retains
retired APIs and release bookkeeping. Preserve independent test inventories
without shipping them as content. Build staging copies only the manifest,
scripts and catalogs; installed packs also contain project license/notices.
No evidence files, test inventories or README history are installed.

## Script debug logging

Runtime org.hackerelite.lua-5.5.1.v124 adds the common host function
`host.debug(component, level, message) -> nil`. Packs using it declare
`debug-log-v1` alongside `behaviors-v1`. Base 0.125.0 declares this capability;
exact test/replacement dependencies advance with it. There is no new behavior,
export or saved field.

Component is a name from [the central registry](../src/debug/components.def).
Level must be an integer 1..5 without coercion, and message must contain 1..1024
bytes. Validation applies even when output is disabled. Messages share the C++
verbosity/component filter and stderr stream, with host-owned behavior, provider,
script and export fields. Control bytes are escaped. The host does not parse a
Lua message as a format string and does not expose file/console libraries.

The debug name is reserved. Each VM retains capacity for 64 caller bindings plus
this common binding. Calls are allowed only during exported invocations, consume
the usual host-call/instruction budgets and preserve cancellation checks. A bad
call fails the selected provider through the existing host-error path, without
default fallback. Diagnostic formatting/output uses bounded stack storage and
cannot unwind a valid operation. Default and custom providers use the same API.

Logging options are not saved, hashed or passed into rules. Adding this host
surface advances the runtime contract and therefore gameplay identity; adding
calls to a rule changes its normal source identity. Saved gameplay fingerprints
remain diagnostic under the existing save contract. No state schema changes.
See [logging policy](DEBUG_LOGGING.md) for the level/component inventory and
the ban on entered text, credentials, payloads and repeated per-tick output.

Base tutorial diagnostics report candidate lesson/suspend outcomes through
`host.debug("tutorial", 2, ...)`. The C++ progression owner logs accepted publication
separately. Diagnostic messages contain semantic IDs, not localized narrative.
They do not change lesson IDs, exports or persistent state.

Base file-mission diagnostics use the `mission` component for bounded candidate
reasons. C++ adds the mission ID to validated evaluation records and reports
completion IDs, remaining missions and scores only after world publication.
Offers prepared during initialization are labeled candidates. Registration does
not add mission acceptance, generation or campaign progression.

## Ownership decision and current API

Lua packs own game rules/data, gameplay timing and semantic outcomes. C++ owns
UI/UX flow and functional mechanisms. Display text stays in catalogs. Rules can
select game-authored narrative content; C++ owns its presentation, navigation,
animation, focus and UI sound. The [current runtime inventory](runtime-inventory.md)
lists active exports, host capabilities, state and test fixtures. The
[ownership decision](script-boundary.md) records their required boundary.

Development verification follows the [local macOS policy](../ARCHITECTURE.md#development-verification).
Windows/Linux and hosted execution are deferred unless explicitly requested;
they are not required to complete a pack-contract or migration slice.

Base 0.131.0/runtime v129 declares nineteen game rules/data providers. All mixed/UI
providers are retired or split; C++ owns their presentation and navigation.
Historical UX replacements below are not the intended extension model. Add no new
UX Lua behavior or presentation host. Historical sections describe their landed
versions; current L1/L2 sections identify retired APIs. This decision
was documentation-only in L0; L1a below records the first API removal.
Historical headings such as Password Breaker preparation, Draft attachments and
Mission mail recovery describe their landed checkpoints. Their pending-work
claims do not override the current inventory or later implemented contracts.
Earlier mismatch errors describe the releases when those checks landed. See
[Saves and compatibility](#saves-and-compatibility) for current restore policy.

For new Ghidra work, map game decisions to selected default/custom providers,
validated game operations and owned narrative/catalog IDs. Map UI flow to the
C++ controller and catalogs. Split mixed responsibilities so UI code does not
absorb game rules. Removing a UX behavior must preserve UI translation lookup,
retire its public hosts and version affected gameplay/save identity.

Provider-owned persistent state remains unsupported. The required bounded
[recurring gameplay acceptance](evidence/recurring-interest.md) now passes locally
for native-backed loan interest and a custom cap through the same public API.
Canonical loan/deadline state survives session/process restarts, and existing
bank/mail UI displays the consequences. This does not support arbitrary stateful
providers or replace L4/localization/physical/platform acceptance.

## Password Breaker preparation

T8a1 [recovered the native tool](evidence/password-breaker.md). T8a2 implements
`org.hackerelite.base:tasks.password-breaker`, its selected Lua work rule and the
shared world-authentication-v2 credential query. Lua owns difficulty/security
modifiers, variance, counters, retarget progress, RNG order and completion.
[The public API](#password-breaker-rule) defines bounded candidate evaluation,
raw-byte guesses, cancellation and default/custom checks. C++ owns numeric
primitives, stable targets, task transport and validated publication.

T8a3a removes the one-code-per-host storage limit through the
[remembered-code contract](#remembered-code-storage). T8a3b connects installed
tasks, scoped targets and checked progress/RNG/discovery publication. T8a4 adds
the C++ window, click routing and launcher capability.
Raw guesses are not captions; the view projects whole graphemes.
Tracing, password-only screens and mutable account banks remain later work.
This transient tool does not meet L3 recurring-rule/save/restart acceptance.

## Draft attachments

T10a verifies the copied-file Mission Reply/picker path through the existing
C++ composer and owned draft. Picker selection copies the first current raw-title
match in sparse file-array order; translations do not become filename identities.
Draft attachments persist independently of the gateway file. This adds no rule,
host or schema. Sending and mission outcomes remain T10b. See
[the native/standalone mapping](evidence/mail-files.md#t10a-copied-data-attachment-2026-11-12).

## Mission mail recovery

T10b1 [recovers native sending and test-mission evaluation](evidence/mission-mail.md).
This is not yet a public scripting API. Base/runtime v111, thirteen providers
and body 6 stay fixed; Send remains unavailable.

The next slices must place recipient/claim matching, processing cadence,
single-file acceptance and payment/rating/narrative outcomes in selected Lua
providers. C++ owns draft capture, ordered queues, stable references, Data
ownership, validation, storage and presentation. Both defaults and replacements
must activate through ContentSet::activate. Mission removal must not remove the
mailbox or make a repeat send bounce as an unknown recipient.

Native matching searches the body for the full mission description and ignores
the subject. Define the localized claim contract before enabling that operation:
raw saved drafts must remain usable after locale changes, and translations must
not replace mission IDs or silently change gameplay. Define producer-authorized
response SessionText, saved score values, queue/cursor state and older-record
migration with the implemented API. Preserve the zero-payment bank log and
completion-before-promotion mail order. Validate compound effects before one
publication, including duplicate sends, provider errors and save retry. Tutorial
narration alone cannot prove success or satisfy recurring-rule acceptance.

## Mail routing and result candidates

T10b2b introduced `org.hackerelite.base:world.mail` under world-mail-v1.
The current base 0.151.0/runtime v145 requires world-mail-v6, behaviors-v1 and
null state_schema. MS2c added canonical company mailbox observations during route;
MS6a adds captured assigned-mission failure outcomes during process.
The [MailRule](../src/game/mail_rule.h) owner activates this provider and the
independently selected missions.file-copy, missions.file-delete and missions.record-change
queries through ContentSet::activate.
Replacing file acceptance therefore changes the result seen by world.mail.
There is no default fallback after a provider fails.

The exports are exactly:

```text
initialize(uplink, neuromancer, credit: integer) -> nil
route(recipient, agent: string) -> string
process(event: string) -> string
targetable(address: string) -> string
```

Initialize emits one ratings candidate, using the current displayed ranks to
initialize missing scores. It does not write or migrate a save. The default uses
the recovered 17 Uplink/11 Neuromancer thresholds. The host accepts int32 scores
and ranks/credit 0..65535; unsupported default rank indexes fail explicitly.

Route returns an empty string for unknown recipients, PLAYER for the player's
inbox, or a canonical person-mailbox ID. These IDs are bounded UTF-8 values up to
127 bytes, independent of translations and active missions. The default checks
PLAYER/the exact player-handle alias, internal@Uplink.net, then the captured
SessionCompanyWorld company mailboxes. No parsing, case folding, suffix matching
or trimming occurs. Removing a job does not remove its employer mailbox. Other
native people and plot hooks remain outside this supported population; selected
replacements can define additional known IDs.

### Canonical employer routing

world-mail-v3 adds `host.mailbox_count() -> integer` and
`host.mailbox_name(index: integer) -> string` only during route. C++ captures a
copy of the ordered raw company mailbox IDs for each Send, queued dispatch and
document-mail query. At most 256 nonempty, distinct, UTF-8/NUL-free IDs of at
most 127 bytes are allowed; PLAYER and the player handle are reserved. Unknown or
known-empty company state supplies an empty list, leaving the initialized
player/Uplink adapter available. The caller validates saved company references;
no mission contact or displayed employer caption supplies a known recipient.

Mailbox lookup uses zero-based checked indices. Module load, initialize,
process and targetable cannot read these observations. Existing process/effect
hosts remain unavailable during route. Invalid provider results, forbidden hosts,
errors, budget exhaustion or cancellation retire the selected owner and publish
nothing. There is no default fallback after a custom route denies or fails.
Changing the selected rule can make a queued mailbox unavailable; dispatch then
fails without dropping, bouncing or consuming that accepted queue head.

C++ owns admission/queue identities, one-head-per-mailbox delivery under the
existing strict shared world gate, captured claims/Data and atomic publication.
Lua still owns recipient recognition and mission/file/reward outcomes. Completion
uses the existing evaluator; duplicate/post-removal submissions are consumed
without another reward, while unmatched mail to a known employer is silent.
Full, half and already-paid statuses retain their existing numeric semantics.
Raw sender identity and producer-authorized employer text remain separate.

Runtime v129 accounts for the two new bindings; nineteen behaviors/forty-one
exports and body 10 are unchanged. Old world-mail-v1/v2 declarations reject.
Saved company mailboxes and queued IDs persist without a Lua heap or new field.
Cross-recipient dispatch retains deterministic raw-key order, including ordinary
companies. The omitted native people-tree topology is not reconstructed; this
is a standalone ordering adaptation, not native preorder parity. Per-recipient
head/mission-scan/removal order retains the recovered behavior. See the
[delivery evidence](evidence/ordinary-missions.md#employer-mail-delivery).

Process receives recipient, bounce or abandon and a copied/bounded C++ snapshot:

- Agent identity, date, current balance/ratings, current message/log counts.
- Sender, canonical mailbox, raw To/Subject/body, owned Data and captured claims.
- Ordered missions, explicit payment status and targetable links. Each targetable
  link must belong to that mission. IDs/claims are unique and nonzero; a stale
  claim whose mission is absent does not create work.

Only process may use its input/effect hosts. Initialize may only call ratings;
route may only read its canonical mailbox observations. Module-loading calls are
forbidden. No filesystem, UI, clock or RNG host is exposed. Existing world.security owns the shared
world-update gate. Integration must use its accepted cursor and preserve
computer-before-person order, not add a second mail timer. The dispatcher supplies
one queued head per recipient per eligible update. The default process rule
scans current missions by index; completing one removes its candidate entry and
the loop still advances, preserving the native shifted-index skip.

| Host | Contract |
| --- | --- |
| agent(), sender(), mailbox(), body() -> string | Raw copied identity/body fields, with no translation. |
| analysis() -> boolean | Actual connection-analyser ownership fact. |
| balance(), mission_count() -> integer | Current candidate balance and remaining mission count. |
| mission(index: integer, field: string) -> integer | Zero-based remaining index; field type, difficulty, payment or payment_status. |
| contact(index: integer) -> string | Current mission's protocol contact. |
| has_claim(index: integer) -> boolean | Whether the submission carries that stable mission ID. |
| file_result(index: integer) -> string | Requires a captured claim; invoke the selected file evaluator with actual Data/body. No C++ acceptance fallback. |
| encryption() -> integer | Requires an attachment; return its actual level for failure narrative. |
| rating(field: string) -> integer | Current candidate uplink_score, neuromancer_score, uplink, neuromancer or credit. |
| ratings(uplink_score, neuromancer_score, uplink, neuromancer, credit: integer) -> nil | Set checked candidate values. Exactly once during initialize; available during process for ordered awards. |
| pay(delta: integer, description_key: string) -> nil | Checked int32 addition and one owned log description, including delta zero. The description resolves through this selected provider. |
| reply(sender, from_key, subject_key, body_key: string) -> nil | Append a player-directed response recipe with a raw sender and three text references. No live message ID, date stamp or delivery occurs. |
| text(slot, name, value: string) -> nil | Add a literal string argument to the last reply. Slots are from, subject or body. |
| integer(slot, name: string, value: integer) -> nil | Add an integer argument to the last reply. |
| reference(slot, name, key: string) -> nil | Add a plain catalog reference under this selected provider's authority. |
| employer(index: integer, slot, name: string) -> nil | Copy the mission's existing producer-authorized employer reference. Do not resolve English into an argument. |
| hide_links(index: integer) -> nil | Recipient only. Request hiding only that mission's supplied targetable links, deduplicated. |
| complete(index: integer) -> nil | Recipient only. Record that completed ID and remove its remaining-index entry. |
| failure(index: integer) -> nil | Abandon only. Record that failed ID and remove its remaining-index entry. |
| employer_name(index: integer) -> string | Captured canonical company name when supplied; an empty string means unknown. It is independent of employer captions. |
| mission_description(index: integer, slot, name: string) -> nil | Copy the captured producer-authorized description reference into the last reply. Like employer, this requires a plain reference without nested references. |

Raw fields reject NUL/invalid UTF-8 and preserve the draft/file bounds. Collections
are bounded to 256. Current count plus new response/log count must fit that same
limit; there is no eviction. A reply field has at most 32 unique arguments and
references combined. Field/name/namespace/signature errors reject the candidate.
Formatted reply keys are resolved after all typed arguments/references are staged.
`formatMailText` resolves the one-level references at the requested display locale,
then formats the parent under its producer authority. Raw sender remains separate
so a translated From caption cannot become a routing address.

The default single-file result keeps full/half/already-paid payment semantics,
signed half-payment truncation, the zero-credit bank log, Uplink score/rank/credit
updates and type-1 zero Neuromancer change/recomputation. Completion mail precedes
rank mail. Entering exactly Skilled can add analyser information before the
promotion mail. Employer/rank values remain catalog references. The native
targetable flag controls requested link hiding. No RNG is used by this supported
single-file path. Negative payments that would require the unsupported overdraft
fine branch, matching other mission families and ALL return unsupported.

Processed returns an owned MailEvaluation, including balance/ratings, completed
IDs, hidden links, log descriptions and ordered responses. Unsupported returns
no candidate and discards even earlier staged effects; the instance stays usable.
Wrong results, invalid host operations, bounds, provider errors, limits or
cancellation discard everything and retire the owner. Bad caller inputs reject
before invocation and preserve a healthy instance. Repeated preparation against
the same unchanged input is possible; it is not a publication or reward.

The base owns 22 mail.* catalog IDs. The custom-rejected response and raw-sender
formatter are authored additions; other text is mapped in
[provenance](evidence/mission-mail.md).
[The training test fixture](../tests/fixtures/rule-packs/org.example.mail/manifest.json) changes
mailboxes, payments, scores and narrative through the same API. These changes
are deliberately different from native defaults and require no C++ UI changes.
T13b's [installed submission/restore check](evidence/tutorial-custom-gameplay.md)
uses this public replacement on a saved default world. The actual copied file
and Send produce 25 credits, score 6, rank Novice and the pack's response.
Finance, Status and MailReader present the result before and after restart.
Known saved initialization facts remain unchanged. This one-shot result does
not satisfy L3's recurring-gameplay/provider-state acceptance.

T10b3/T10b4 now store the claims, owned queue Data, scores, scheduling cursor and
deferred text; initialize only missing saved facts; and bind publication to live
session/queue identities. Composer capture includes manually written matching
bodies and retains earlier claims after locale changes. Send uses Desktop's
checked notification/view preflight. session-mail and tutorial-hack cover live
publication and restore separately from world-mail's candidate checks. This
one-shot result does not establish recurring-rule/provider-state acceptance.

### Mail storage in body 7

T10b3a adds storage, not live dispatch. SessionDraft now owns its claim snapshots
alongside raw text and optional Data. Queued records own a full copy of that draft,
a nonzero ID/date, raw sender and canonical non-player mailbox. Queue IDs are
strictly increasing; next_queue_id must exceed every retained ID. The inbox's
next_message_id must exceed every retained message ID. Both counters are nonzero
uint32 values and must never wrap or reuse an erased ID. Queue and claim lists
are bounded to 256; the complete record remains bounded to 4 MiB.

The optional mail object stores signed-int32 uplink_score and neuromancer_score,
allocation cursors and pending mail. Absence means selected initialization is
still required, not zero scores. Displayed ranks remain in the existing ratings
object. Missions store signed-int32 payment_status; hosts store nullable boolean
targetable. Unknown targetability is not false. The next dispatch slice must
obtain these facts through the selected rule/data owner before evaluating mail.

SessionText now stores references alongside arguments. Each of at most 64
combined names is unique; a reference cannot collide with a literal argument.
A reference is a leaf SessionText with its own producer authority and typed
arguments. Nesting beyond that level rejects, as do unresolved/foreign catalog
keys. formatSessionText resolves leaves in the requested display locale before
formatting the parent. MailRule still bounds its authored reply fields to 32
combined arguments/references; MailText is an alias for this saved representation.
An inbox message's raw sender is stored separately from its translated From text.

world_next_update is the existing shared gate's uint32 cursor. Security
preparation/commit now reads/writes it through SessionState and rejects a stale
cursor. The same value must gate future computer-before-person dispatch. Unlike
native serialization, standalone stores both queued Data and this cursor so a
reload does not lose the attachment or repeat a sweep at the strict boundary.
Transient trace/connection state continues to reset on open.

Readers accept bodies 1..7; writers emit 7. Older bodies gain empty reference/
claim collections, empty raw sender, unknown targetability, absent mail scores/
queues and cursor zero. The existing unpaid mission subset gains payment status
zero. Structural decode executes no Lua and writes no files. The next selected
preparation must initialize missing scores/facts explicitly; it must not regenerate
inboxes, missions or files. Body-7 null mail/targetability also preserves an older
world saved before that upgrade. Base/runtime v113, fifteen providers, Lua/numeric
patches and public rule signatures are unchanged.

Live queue admission, selected fact initialization, one-time publication, UI
preflight and duplicate/save-retry acceptance remain T10b3b/T10b4. No mission
completion or recurring-rule acceptance follows from a codec round trip.

### Prepared world mail

T10b3b1 extends world.mail to `world-mail-v2` under base 0.114.0/runtime v114.
The three existing exports retain their signatures. The fourth is
`targetable(address: string) -> string`, with no hosts, returning targetable,
protected or unsupported. Unsupported leaves the saved host fact unknown. The
base identifies only 128.185.0.4 as protected from the recovered generator;
other addresses remain unsupported. This is initialization data, not permission
to reinterpret an existing saved flag on every open. Custom providers can supply
different facts for new/previously unknown locations. Old world-mail-v1 providers
must update explicitly; there is no compatibility fallback.

prepareMailState uses selected initialize/targetable queries for missing scores
and flags. Existing scores, flags, queues, allocation cursors and other world
values are preserved. New worlds prepare these fields before returning from
createSession; older worlds upgrade in memory during prepareSession. No inbox,
mission, file bank, date or RNG is regenerated and no upgrade save is forced.
The default initial scores remain 1/0 for Registered/Neutral. A custom initializer
may choose its returned ratings; that is a custom migration policy.

SessionMail uses the independently selected file and mail rules. It supplies
actual account/rating/draft/claim/payment facts, gateway upgrade ownership and
saved targetability. Missing targetability on a mission link is explicitly
unsupported. HUD_ConnectionAnalysis is the existing canonical upgrade tag for
native HasHUDUpgrade(2), independent of translated software names.

GameSession::prepareWorldUpdate stages computers first, then recipients when the
selected security rule changes the shared next-update cursor. An unchanged cursor
suppresses the sweep; there is no C++ date formula or catch-up loop. Each canonical
recipient consumes at most its first queued message. The default supported world
has one non-player recipient, internal@Uplink.net. For custom recipients the API
uses ascending raw mailbox-key order, independently of arrival order across
mailboxes. This is a deterministic standalone choice, not a claim that native
BTree traversal is sorted. Native UpdateBTree converts the tree using node/left/
right preorder; general native people/tree construction remains unsupported.

The prepared result includes queue consumption, mission removal, account/logs,
scores/ratings, response IDs/raw sender/deferred text, host display and the shared
cursor. Hiding a targetable location sets its existing display state to hidden;
it does not delete the saved link, its codes or route. Each response gets a
monotonic inbox ID and the current world date. Completed-mission count is a
semantic result for future C++ success cues, not a Lua audio operation.

commitSecurity publishes the combined result after checking its session, owners,
access epoch and complete captured world. Transport-only save-generation changes
are allowed; draft/queue, mission, funds, ratings, host, clock or RNG edits reject
as stale. A preparation can publish once. Failed/unsupported dispatch returns no
partial world and retires its mail owner, with no default fallback. Successful
publication is in memory; existing checked save/retry publishes its complete
record without rerunning the rule. Tests compare uninterrupted and restarted
processing, duplicate submissions and saved custom effects.

An unchanged selected dispatch cursor produces a security-only candidate. It
uses the existing connection/date/RNG/access guards and publishes no mail,
board, record, account or other world collection. Unrelated draft edits remain
untouched. C++ defers complete-world encoding until the cursor changes, before
recipient/event processing begins; those dispatch candidates retain the complete
captured-world guard above. SessionSecurityChange::dispatchesWorld identifies
which preview may be used for world presentation. Desktop refreshes world views
and notifications only for that preview, while retaining normal trace/UI updates
on idle frames. Dispatch permission and owner-liveness checks remain in effect
for every prepareWorldUpdate command. This avoids repeated save encoding on
idle frames with a populated world and does not move scheduling policy into C++.

T10b3b2 adopts prepareWorldUpdate in Desktop. The selected provider's candidate
must pass C++ notification/control/tooltip/render preparation, prospective text
checks for open Finance/Status views, cue capacity and any caught-disconnect
destination before world publication. Dropped preparation leaves the complete
world, queue, RNG and cursor intact. Success cues publish before new-mail cues;
both use quarter gain. Audio sample decoding/playback remains best effort.

These checks preserve native view timing: Finance changes on its existing poll,
and an open Status pane retains its entry ratings until reopened. Notifications
retain their existing arrival/reflow and selection semantics. Custom rewards,
ratings and mail use the same C++ consumers as defaults. This changes no Lua
signature, provider/schema identity, save body or content version.

T10b4b/T10b4c must still supply raw-sender reply routing and checked admission/
Send. Backend and Desktop checks use authored queues; they do not
prove real Send, complete tutorial gameplay or the recurring-rule acceptance.

### Composed mission claims

T10b4a connects the existing body-7 claim field to Mission Reply and MailComposer.
The UI captures the mission ID and exact description that it formats into the
reply body. It does not translate that snapshot again when storing, restoring or
evaluating the draft. Editing, changing attachments and replacing/reopening the
local pane preserve the claim. Clear and an unrelated email Reply reset claims;
failed reply preparation leaves the old draft and pane intact.

This metadata is input to selected missions.file-copy, not a completion flag.
Default Lua still requires the captured description as a literal body substring.
A partially revealed body or an edit that removes the description cannot bypass
that predicate. A saved French reply can still match after an English/pseudo
locale reopen, because delivery uses its captured text rather than a new catalog
lookup. New manually composed submissions still need admission-time claim capture
in T10b4c; this slice captures Mission Reply only.

No new Lua host/export, behavior ID, catalog key, state schema or runtime identity
is introduced. Fifteen providers, base/runtime v114 and body 7 remain unchanged.
T10b4b below supplies raw sender recovery/routing; admission/Send remain T10b4c.

### Raw sender facts

T10b4b adds session-initialize-v4 under base 0.115.0/runtime v115. The selected
org.hackerelite.base:session.initialize provider retains its three nil-returning
initialize/deliver/initialize_files exports and must additionally declare:

```text
message_sender(message_id: integer, from_key, subject_key: string) -> string
```

This query runs in a fresh initialization context with no hosts, clock, RNG or UI
operations. Treat it as a deterministic data lookup; VM locals are not durable
state. One context serves the missing entries of one preparation. It receives a
persistent nonzero uint32 message ID and qualified
catalog references, never rendered captions, message body or credentials. It
returns a raw identity of at most 127 UTF-8 bytes without NUL. Empty means unknown.
The identity need not name an available recipient; selected world.mail still
owns recipient lookup and future bouncing.

The default recognizes its welcome From/Subject references and returns the native
value Uplink public access system. It does not substitute internal@Uplink.net.
New/restored world preparation asks only for empty sender fields whose From and
Subject producer target is session.initialize. Other producers retain explicit
unknown state. Inbox order determines query order. Existing nonempty senders are
saved facts and never invoke the query or change with selection/catalog/locale.
Tutorial's sender-reference observation remains a separate semantic input. This
query supplies raw mail routing, not a replacement for that objective predicate.

T12a2c reuses this same contract for live server-document receipts. Base 0.119.0
also recognizes session.host.internal and returns its canonical native computer
name. C++ supplies the new message ID and qualified source/document references;
there are still no hosts or UI operations in this query. Subject/Body recipes
retain the source initializer's namespace authority. This adds data and a C++
consumer, without changing the v4 signature or runtime v118. See
[Help document receipts](#help-document-receipts).

Preparation returns a checked copy and publishes no files, RNG/date, new messages
or regenerated world/file banks. Query errors, invalid output and cancellation
discard the complete candidate, including earlier assigned sender fields. No
default provider is invoked after custom failure. A normal explicit save persists
accepted facts through the existing body-7 sender field.
Structural record inspection does not run the query. Live GameSession preparation
runs it before publication; restore's stale-record check retains the original
decoded record rather than comparing storage to upgraded fields.

C++ MailReader copies the captured raw sender into Reply's To field. It continues
to localize displayed From and reply framing separately. If the raw fact remains
unknown, existing failure feedback and an explicit diagnostic leave the reader
and retained draft intact; Close/Delete remain available after dismissing it.

Version-3 initializer requirements retire. Custom initializers must implement
this same export and use the v4 feature plus an exact base dependency. No new host,
behavior/provider, schema or body version is introduced; fifteen providers remain.
Saved gameplay fingerprints remain diagnostic, so supported older worlds reopen
under the current selection. Admission and actual Send remain T10b4c.

### Canonical computer names

L3b3a adds session-initialize-v5 under base 0.124.0/runtime v123 and retires v4.
The same selected org.hackerelite.base:session.initialize provider now declares
five exports with null state_schema. Alongside initialize/deliver/initialize_files
and message_sender, it supplies:

```text
computer_name(name_key: string) -> string
```

C++ queryComputerName accepts an initializer-owned SessionText with no arguments
or nested references. Its qualified key must be an authorized plain catalog entry.
C++ checks that reference through ContentSet::lookup, then passes only the key to
a fresh host-free selected context. The catalog's value never supplies the raw
identity. Other producer targets, missing/unauthorized keys and dynamic recipes
reject. This explicit data API is a standalone decision, not a native Lua API.

The result is a canonical computer name, at most 63 UTF-8 bytes without NUL,
matching native Computer's supported name capacity. Empty means explicitly
unknown; consumers decide whether the operation can proceed. The default knows
session.host.bank and session.host.internal, returning Uplink International Bank
and Uplink Internal Services System. Other authorized keys return empty. Custom
initializers supply their own names through this same export. UI captions remain
catalog-driven and may differ from these raw facts.

No clock, RNG, world-generation, mail or UI host is available. Activation/query
errors, wrong result types, invalid UTF-8, overlong/NUL results, budget exhaustion
and cancellation reject without fallback. VM locals are not persistent state.
The query does not mutate its input, change saved state or write files. No new
behavior/provider, catalog ID, state schema or body version is added: eighteen
providers and body 9 remain. Current replacements need all five exports and an
exact base dependency; no v4 compatibility path is retained.

The existing message_sender boundary stays limited to initializer-owned messages.
It is not used with a fabricated message to look up a bank name. L3b3b queries
computer_name while preparing interest notices and captures the accepted raw
sender in the existing saved message field. See
[live publication](#l3b3b-live-loan-interest).
[Native evidence](evidence/loan-interest.md#l3b3a-canonical-computer-data)
records the generator, name capacity and notice use sites.

### Send admission

T10b4c1 implements GameSession::prepareMailSend(draft, locale) and commitMailSend.
The caller supplies an owned snapshot of accepted visible text, attachment and
claims. Preparation publishes nothing. Its move-only SessionMailSend exposes a
read-only proposed world and Queued/Delivered/Bounced outcome for C++ preflight.
T10b4c2 connects the composer through [the C++ Send path](#composer-send).

Selected world.mail route chooses the canonical destination, independently of
active missions and translations. PLAYER or the selected player alias delivers
immediately. An unknown recipient invokes the selected bounce event immediately;
the default creates MAIL SERVER mail with the original body and recovered
unknown-recipient subject. Bounce input has no mission/link facts because native
Message::Send does not evaluate missions. No default is called after custom error
or unsupported output. Other canonical recipients append one owned body-7 queue
entry stamped with the current date and raw sender PLAYER.

Recipient admission captures any missing claim IDs from the current mission
descriptions in the composing locale. This is text capture, not an acceptance
predicate. Existing claim snapshots are never reformatted. The selected file rule
still searches the actual body and evaluates actual Data at the later world gate.
An older manually written draft without metadata has no recoverable prior locale;
its missing claims use the locale supplied for this submission. Reply-created
saved claims retain their original text across locale/catalog changes.

Direct player mail keeps raw To/sender and stores From/Subject/body through the
new mail.authored ICU template, whose sole value argument contains literal user
text. Both English and en-xa use exactly {value}; braces/apostrophes inside the
argument are data. No authored text enters Lua source or a formatting template.
Incoming player attachments remain outside the current inbox model and reject
explicitly, without clearing the draft or discarding Data as success. Recipient
queue attachments remain owned and persist independently of gateway files.

Admission does not change RNG, date, world cursor, security connection or task
state. It does not process a recipient mission inline. IDs are monotonic, queues
and inboxes retain the 256-entry bound, and no existing message is evicted. Full
collections/exhausted IDs reject; freeing capacity allows a new preparation.
Immediate player delivery and bounce both require a free inbox slot and ID before
invoking an outcome provider. This is the standalone capacity contract, not a
native eviction policy. Custom bounce output must also fit the remaining space.
Candidate encoding checks the existing record-size contract before publication.

Commit checks the original session/revision, selected rule owner, cancellation
and complete encoded world. A changed transport generation alone is permitted,
so an explicit save between preparation and commit neither repeats nor consumes
the candidate. Stale, moved, consumed, reset or cancelled candidates reject.
Successful commit retains the SessionState allocation and atomically publishes
draft clearing with inbox/queue and any selected bounce effects. It never invokes
Lua a second time. Explicit saves retain their existing separate ownership.

The existing world dispatcher consumes queued recipient heads under its strict
computer-before-person gate; no timer is added. Default/custom admitted Data and
manual claims reach that same path after save/reload. No Lua signature, host,
feature, schema, provider, base/runtime version or body version changes. Only the
literal catalog recipe is added under base/runtime v115. T10b4c2 below supplies
the UI handoff and completes T10b4's local automated acceptance.

### Composer Send

MailComposer now emits one owned SessionDraft from the committed captions at the
Send click. It captures the visible prefix of a reveal, not its future target,
and excludes IME preedit. Claims and Data are copied with those fields. A pending
request coalesces duplicate callbacks; cancellation, failed ownership or teardown
discards it. C++ owns this UX path, with no new Lua UI behavior or host.

Desktop passes the snapshot to checked admission, temporarily detaches the
composer/picker registrations, and prepares prospective notification callbacks,
tooltips and rendering through the same path as world-result publication.
Only after acceptance does it commit mail, publish notifications and destroy the
composer. Ordinary close storage is deliberately bypassed so old visible fields
cannot overwrite the cleared draft. Selection/input retire with the controls.

Preflight or capacity failure leaves live game state, retained draft, controls
and files intact. Existing generic failure feedback appears once; the user can
dismiss it, edit or repair capacity and click Send again. No automatic Send retry
occurs. A selected provider error retains the existing retirement/no-fallback
contract, including when the next request addresses PLAYER.
Previously prepared computer-only updates recheck the queue at commit. If Send
has admitted recipient mail, those commands reject instead of advancing the
shared cursor without recipient processing. The combined world path remains the
only update authority for pending mail.

Send itself adds no Close or success cue. Immediate player/bounce arrivals use
the HUD's native arrival cues. Recipient outcomes still publish later under the
shared gate, with success cues before arrival cues. Save failure after accepted
Send does not resubmit or restore the draft; a later explicit save persists the
already accepted queue/outcome.

Default/custom UI checks exercise actual Mission Reply, copied and owned Data,
manual and partial/edited claims, wrong/missing/encrypted Data, direct/unknown
recipients, rollback, explicit retry and duplicate clicks. A saved French reply
still completes after its translation pack is removed and the locale changes
to en-xa. Installed-content frontend drivers check default/custom queued and
completed restart, the existing Finance presentation and no repeated outcome.
These use synthetic input and controlled game dates; physical listening/native
raster and other-platform acceptance remain separate.

The temporary desktop.compose.send.unavailable.title/body keys retire. No Lua
signature, feature, provider/schema, runtime/base version, numeric patch or
body-7 field changes. Fifteen providers remain. Incoming player attachments,
plot recipients and other mission families remain explicitly unsupported.

## Assigned-mission failure preparation

MS6a implements backend abandonment under world-mail-v4. MS6b connects the
mission pane's native confirmation to the checked outcome.
`GameSession::prepareMissionAbandonment(id)` captures one live assigned mission
and the complete world. It uses the session's retained SessionMail/MailRule
owner and selected `world.mail.process("abandon")` through ContentSet::activate.
The input has exactly one remaining mission, no attachment/claims, current
ratings/economy/message limits and canonical employer facts. This is a player
action, independent of the world-event gate; it does not run recipient queues.

The default supports types 1 and 2. It applies ChangeUplinkScore(-2*difficulty): zero
changes are ignored; negative changes are ignored below rank 3, otherwise the
score is floored at 2 and the rank is recomputed. The shared Lua rating helper
also retains promotion/Skilled-information branches for differing saved
score/rank facts. Rank notifications precede the employer's failure message.
Neuromancer and historical credit remain unchanged on ordinary demotion. The
helper rejects an int32-overflowing score calculation rather than inventing a
native overflow result. There is no default payment/refund, bank log, link hiding,
Data deletion, deadline or RNG draw. Completion retains its existing ordering
and uses the same rating helper.

Native failure's raw From is the employer name, distinct from the completion
contact mailbox. Current ordinary jobs use canonical company mailbox/name facts;
C++ supplies the matching name in the captured failure observation. The default
Lua initialized-world adapter maps internal@Uplink.net to Uplink. An unknown
employer remains unsupported; no formatted caption or arbitrary mail address is
parsed into an identity. Additional employer/contact relationships require a
separate authored mapping. Failure From/subject/body use qualified
mail.failed.from, mail.failed.subject and mail.failed.abandoned catalog IDs under
org.hackerelite.base. Employer/description remain producer-authorized references.
Nested description/employer references are unsupported by the existing reply
format; errors discard the complete candidate.

The rule must mark exactly the captured assigned ID failed and may not mark a
completion or hide links. Custom providers may choose different ratings, payment,
log and response consequences, or return unsupported. Effects remain candidates.
SessionMail validates the result, allocates message identities and removes only
that assignment. It preserves available offers, nextMissionId, source Data,
retained drafts and accepted queues, including old claims for the retired ID.
Such a claim cannot complete a newly allocated assignment with the same text.

The existing move-only SessionMailSend carries this mail/lifecycle candidate with
outcome MissionAbandoned. Its ordinary commitMailSend path rechecks the retained
owner, session revision and full canonical record, normalizing only storage
generation. Dropped, stale, cancelled or repeated commands publish nothing.
Explicit saves may occur between preparation and publication. Provider failure
retires the shared mail owner without fallback; presentation preflight failure
can retry before commit. Preparing/publishing does not itself save.

world-mail-v3/v4/v5 are retired. v4 added failure, employer_name and mission_description
hosts; v5 extended file_result to the selected deletion predicate and its copied
target-bank observation. v6 adds record_result for typed record-change objectives
and delivery-time bank snapshots. Four exports remain. Runtime v145 includes these bindings,
Contact facts and deletion work/claims. The 30 behaviors declare 60 exports with null
state schemas. These mail operations use the current [record layout](#saves-and-compatibility).
Current selected rules own failure effects after reload; saved gameplay identity
remains diagnostic. See [native mapping](evidence/ordinary-missions.md#ms6a-assigned-mission-failure).

### Abandon confirmation and publication

MissionPane owns the two-release confirmation and pending captured notification
identity. The first release changes only the caption to desktop.mission.abandon.confirm;
it does not run Lua or save. Closing/replacing the pane cancels confirmation.
The second release rechecks the captured index/ID. Desktop checks the request
against its current pane and notification before preparing the failure outcome.
A shifted/removed assignment closes the pane without failing its replacement.
The normal HUD pause dialog blocks both releases; resuming retains the armed
confirmation. No new simulation gate or Lua UX host is introduced.

Desktop prepares notification registrations/pixels and the close cue before
commitMailSend. The old pane's controls are temporarily detached under the same
rollback transaction. Failure leaves the world and old pane intact; a repaired
presentation can retry the confirmed action. Provider errors keep the backend's
permanent retirement/no-fallback contract. Acknowledging feedback does not submit
another abandonment request.

Successful publication removes the pane and selected mission notification,
clears its selection and publishes the prepared notification rows. The native
local-none transition requests sounds/close.wav at one-quarter gain, followed
by ordinary arrival cues for the new rating/failure messages. It never requests
the mission-completion success cue. Finance, Status and MailReader present the
selected consequences through their existing code. No save occurs until the
normal explicit save/autosave path runs. Confirmation itself is transient;
only its published world consequences persist.

The obsolete desktop.mission.abandon.unavailable.title/body catalog entries are
retired. The controller adds no VM, behavior, export, schema or saved field.
Base 0.151.0/runtime v145 remain current. See
[controller evidence](evidence/ordinary-missions.md#ms6b-abandonment-controller).

## Contact eligibility and negotiation

Selected `org.hackerelite.base:missions.contact` uses mission-contact-v1,
behaviors-v1, API 1/Lua 5.5 and null state_schema. The current base 0.151.0/runtime v145 includes
its bindings; 30 behaviors declare 60 exports. Its stateless commands are:

```text
eligible(rank, minimum: integer, convictions_known: boolean, convictions: string) -> string
question(question: string) -> string
```

[MissionContactRule](../src/game/mission_contact.cpp) creates a fresh VM per
command, with no retained script locals between preparations. Provider errors
retire that conversation's rule, including later eligibility/question calls;
there is no fallback. Content outlives the rule, active conversation and prepared
changes. Eligibility has no domain hosts. The known flag distinguishes missing
criminal data from a known empty field; an unknown value's string argument is
empty and must not be mistaken for a known empty record.
The default provider declares a 1 MiB heap, one million instructions and 4,096
host calls per invocation. This covers byte scanning at the raw-record storage
bound without adding a C++ conviction predicate or exposing pattern matching.

Eligibility outcomes are eligible/criminal-refusal/insufficient-rating/
unsupported/denied. The default first applies the Contact minimum-rank check,
then rejects unknown criminal facts as unsupported. A newline byte in the raw
field restricts exactly-minimum-rank agents to refusal; other words or CR alone
do not count. Higher-rank agents pass that criminal-history branch. A replacement
can explicitly choose different eligibility using the same known/raw inputs.
Viewing and automatic-Accept policy remain separate.

Question protocol values are money-reason/target/security/more-money/half-upfront/
all-upfront/agree/refuse. Nonterminal questions return answered, denied or
unsupported; agree returns agreed, denied or unsupported; refuse returns refused.
C++ rejects mismatched outcomes. These are game decisions, not navigation calls.
C++ owns which choice is clicked, legal controls, chat presentation, return to the
board and screen retirement. Domain hosts are active only during question:

```text
mission_integer(field: string) -> integer
mission_flag(field: string) -> boolean
random(low, high: integer) -> integer
terms(payment, status: integer, money_requested, upfront_requested: boolean) -> nil
pay(amount: integer, description_id: string) -> nil
answer(field: string) -> boolean
reply(string_id: string) -> nil
reply_integer(name: string, value: integer) -> nil
reply_text(name, value: string) -> nil
reply_reference(name, string_id: string) -> nil
```

Integer fields are rank/minimum/acceptance/difficulty/payment/status/maximum/
original-payment/original-status. Flags are money-requested/upfront-requested.
Inputs are current captured-offer facts and the C++ conversation's opening terms
and attempt flags. Rank is read afresh for each answer. maximum requires known
Contact terms. random uses inclusive signed-32 bounds and a copied session RNG.
Even a fixed range consumes a draw. There is no real-time, storage or UI host.

terms emits at most one complete signed-32 payment, status 0..2 and next attempt
flags. C++ imposes no price increase, ceiling relationship or status-upgrade rule.
Lua owns those decisions. pay is allowed once, only for an agreed agreement;
zero remains a real request. C++ checks account/log bounds and owned description.
Denied/unsupported commands cannot emit terms or consume RNG. Other valid
commands can choose new terms/flags through the same narrow candidate API.

answer fields money/target/security copy a present stored SessionText into the
reply list and return true. Absent answers return false. Known empty text remains
present. reply emits a selected-provider-authorized reference. There are at most
two replies; named arguments apply only to the latest reply owned by this
behavior, with unique names of at most 64 bytes and at most 64 combined scalar/
reference arguments. Existing one-level reference/format authority applies.
Formatting is checked before return. Catalog IDs `missions.contact.*` retain the
recovered responses; optional answers keep their original producer authority.

The default uses separate information fallbacks and native difficulty buckets.
Security's proxy/firewall continuation appears only without an explicit security
answer. More-money threshold is `(rank-3-acceptance)*30+90`; half upfront uses
`(rank-7)*10+100`, all upfront `(rank-10)*10+100`. At most zero rejects without a
draw; at least 100 succeeds without a draw; otherwise random(0,99) <= threshold
succeeds. More-money rolls before testing maximum zero/equality and can replace
payment with any distinct nonzero maximum. Requests consume their attempt even
when rejected; half/all upfront share a flag. Reopening resets both flags.
Agreement bypasses automatic admission's rating gate, with signed truncating
half/full upfront policy in Lua. Native odd half payments round down separately
upfront and on completion, so payment 101 pays 50+50, not 101. Refusal selects the
opening payment/status; ordinary interruption preserves current terms. Stored
public/details text is not regenerated by negotiation.

GameSession's prepareMissionContact captures one available ID and eligibility.
Eligible starts require known Contact terms. Criminal refusal permits only the
explicit Refuse command. prepareMissionContactQuestion rechecks live membership;
a missing offer yields unavailable without RNG/effects, while Refuse safely ends
the conversation without dereferencing it. No automatic acceptance or stale row
can transfer a replacement ID. Agreement and automatic Accept share the checked
C++ assignment/grant/account mechanism, with independently selected policy for
their distinct native triggers. A mission transfers and receives grants once.

SessionContactChange is move-only and owns a candidate world/replies. Dropping it
publishes nothing. commitMissionContact checks the session revision, current
Internal Services access, conversation epoch, provider liveness and complete
captured record, ignoring only an intervening save-generation advance. C++
prepares before UI preflight, then commits with no-throw swaps while preserving
FileBank addresses. Every committed answer advances the conversation epoch,
including no-effect information replies. Parallel/stale preparations cannot
reuse an earlier flag snapshot. Account/assignment capacity errors remain
unpublished and can be explicitly retried after repair.

interruptMissionContact, authentication revocation, disconnect, reset and session
publication retire the context without restoring terms. Save/reload preserves
payment/status/RNG in body 13; it restores no active chat, original-term snapshot,
attempt flags or VM. Known partial terms remain authoritative under changed
providers. The [C++ Contact controller](#contact-presentation) presents this runtime. See
[native evidence and checks](evidence/ordinary-missions.md#ms7a3-contact-eligibility-and-negotiation).

### Contact presentation

MS7b connects the mission board's Contact action to C++ MissionContactPage and
Desktop. Selected missions.contact still owns eligibility, information replies,
terms, attempts, RNG and agreement/refusal outcomes. The controller adds no Lua
behavior, host, export or persistent field. At that checkpoint, base 0.138.0
versioned its English catalogs; runtime v135, 23 behaviors/50 exports, null
schemas and body 13 were unchanged.

C++ owns the native header, fourteen transcript rows, eight two-column choices
and criminal-refusal-only choice. It drains a FIFO one line at a time, retaining
the old bottom caption while revealing the next at UTF-8 byte count times five
milliseconds. CaptionReveal advances complete graphemes. Choice input remains
available during reveals. Return has no text-input target and Escape has no
navigation effect. Explicit Refuse returns to a fresh board through selected
policy; disconnect/page retirement interrupts without restoring terms.

Entry prepares all text, fonts, art and controls before committing the runtime
start. Each nonterminal answer prepares its complete queued text before game
publication. Agreement/refusal preflight the replacement board and affected HUD
notifications before commit. Text/control/capacity failures preserve the live
context for explicit retry; a failed Lua provider retires to the board without
fallback. Session revision, route/access identity, owned controls and conversation
epoch reject stale callbacks, including a reopened conversation for the same ID.

Insufficient-rating/denied starts reveal the native response in board details;
unsupported starts show the existing unavailable notice. No rejected start
publishes a conversation or game changes. A removed offer produces the native
unavailable reply; refusal can safely close that conversation. Nonterminal
unsupported/denied outcomes without authored replies use explicit standalone
feedback. No UI action implicitly saves. Negotiated state survives normal
save/reload, while transcript, queue and conversation remain transient.

UI catalogs under org.hackerelite.base are remote.contact.* and
mission.board.ui.contact.*. They own introductions, choices, speaker/entry
formatting and rejected-start feedback. Game replies retain the selected rule's
SessionText authority and existing missions.contact.* references. Catalog-only
overrides do not change gameplay identity. Fixed native row bounds clip longer
text using the existing remote text painter; this slice adds no alternate layout
or bundled language. [Native mapping and checks](evidence/ordinary-missions.md#ms7b-contact-controller)
separate default behavior, custom outcomes and rendering limits.

## Contact fact preparation

`org.hackerelite.base:missions.contact-facts` uses mission-contact-facts-v1,
behaviors-v1, API 1/Lua 5.5 and a null state_schema. Base 0.151.0/runtime v145
includes this provider and its bindings; the 30 behaviors declare 60 exports.
It supplies durable game facts, separately from Contact eligibility, negotiation
and C++ chat/navigation. Its stateless exports are:

```text
convictions() -> string
mission() -> boolean
```

[prepareMissionContactFacts](../src/game/mission_contact_facts.cpp) validates and
copies the input. When convictions are unknown it invokes convictions once.
It then invokes mission for each unknown assigned mission in stored order,
followed by each unknown offer in board order. A known object, including a zero
ceiling with absent answers, is never regenerated. Known convictions, including
an empty string, are never regenerated. If everything is known, it does not
activate or validate a provider's script/command declaration.

The mission export returns true with exactly one terms declaration, or false
without one to leave explicitly unsupported facts unknown. Mismatched outcomes,
duplicate emission, invalid text/record data, cancellation, budget exhaustion,
script/host errors or unsupported declarations discard the whole candidate.
There is no default-provider retry. Domain hosts operate only during mission, after
module initialization; convictions has no domain hosts. There are no RNG, clock,
storage, world-mutation or presentation hosts. The ten extended-math hosts are
available during mission with fresh invocation-local handles.

```text
mission_integer(field: string) -> integer
mission_text(field: string) -> string
terms(maximum: integer, money_id, target_id, security_id: string) -> nil
answer_text(field, name, value: string) -> nil
answer_integer(field, name: string, value: integer) -> nil
answer_reference(field, name, string_id: string) -> nil
```

mission_integer fields are id/type/difficulty/payment/payment-status.
mission_text fields are producer/description/contact/target/file. Producer and
description are the stored description's behavior target and catalog ID, not
translated text; other fields are raw canonical data. Read hosts observe only
the captured mission. terms declares a signed-32 ceiling and three optional
producer-authorized SessionText answers. An empty ID means absent; a nonempty
reference that formats to empty remains present. Answer fields are money/target/
security and must already be present. Argument names are unique across scalar
and reference arguments, nonempty, at most 64 bytes, with at most 64 combined
entries. References use the existing one-level owned-text contract. C++ validates
authority/formatting and the stored raw-record bounds described below.

The default convictions export explicitly returns the native registered-player
value None. This also prepares missing facts in older standalone worlds, whose
supported mechanics have not produced criminal history. It is selected migration
policy, not evidence that an arbitrary missing retail record is clean. Retail
save import is unsupported. A replacement may supply different raw data.

For supported type-1 missions the default uses the starter mission's producer/key
to retain SetPayment(payment,-1)'s ceiling, otherwise truncates the extended
product of payment and the binary64 constant 1.1. It supplies
`org.hackerelite.base:missions.theft.money_reason` above difficulty 3 and leaves
the other answers absent. Type 2 uses the same extended payment ceiling and
`org.hackerelite.base:missions.deletion.money_reason` above difficulty 4. Other
types return false. This derivation also fills
missing older standalone terms. Known negotiated/saved terms remain authoritative.
Extended arithmetic outside signed-32 representability rejects; enabling native
out-of-range generated terms is outside this supported subset.

New-session creation prepares registered-player/starter facts. Live opening fills
remaining missing facts after initial generation. Initial/live generation adds
facts to its complete staged file/offer candidate, so a fact-provider failure
discards generation's Data, IDs, RNG and offers together. Preparation does not
itself save; ordinary checked opening/world publication and saving remain C++.
Pure codec/storage inspection still leaves unknown fields unknown without Lua
or writes. Body 13's shape is unchanged by this provider. See
[storage](#contact-and-criminal-record-storage) and
[native recovery/checks](evidence/ordinary-missions.md#ms7a2-selected-contact-facts).

## Initial ordinary mission generation

Selected `org.hackerelite.base:missions.generate` uses mission-generation-v6,
behaviors-v1, API 1/Lua 5.5 and null state_schema under base 0.163.0/runtime v156.
Its exports are `initialize(date, rank: integer) -> nil`,
`generate(date, rank: integer, connected_address: string) -> nil` and
`next_deadline(date: integer, initial: boolean) -> integer`. Initial population
and live attempts use the same validated hosts below. The cadence query has no
domain hosts. These are stateless command activations; VM locals are not a saved
cursor. The 35 providers declare 70 exports.

This version retains academic offers and adds social-security offers using the
recovered [family/subtype and numeric contract](evidence/social-security.md#ms8d5a-selected-social-generation).
Generation v5 and earlier reject at load; no compatibility fallback remains.

[prepareInitialMissionOffers](../src/game/mission_generation.cpp) activates the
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
indices reject. system_enabled reads actual canonical enabled systems. Unknown
company state has count zero. The existing ten extended-math hosts plus
ext_store_float preserve the recovered binary80 expressions/binary32 stores.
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

academic_computer and social_security_computer return the canonical computer's
one-based index from the corresponding saved academic/social role, or zero when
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

The default Lua module retains the native 17-rank/11-type weights and makes 20
attempts, without renormalizing or guaranteeing a nonempty board. The
single-file theft/deletion and academic branches are delivered. They choose raw employer/target identities,
native terms/name/description/backdating and file insertion/shuffle order;
jobs receive newest-first, stable equal-date ordering. Named-file theft now
includes its native encrypted branch. ALL-files and other unsupported families are skipped without creating a file or
offer or rerolling. Missing-bank targets cannot produce a job. Private targets
retain native eligibility and use the existing same-company relay admission. The
[evidence](evidence/ordinary-missions.md#ms3-initial-supported-offers) records
the exact numeric conversions, selection differences, omitted draws/population
and warm-up. This is a supported startup subset, not native world/RNG parity.

MS8a3b adds the named-file deletion branch without renormalizing type weights or
rerolling skipped ALL/unsupported attempts. Both supported kinds consume their
native single/ALL choice. Deletion uses difficulty*800 payment, binary32 payment
stores and signed truncation/hundreds, while its size truncates the extended normal
result before adding one. Theft retains its prior binary32 size store and optional
encryption draw. Deletion creates unencrypted Data without an encryption draw.
The native mainframe bonus is outside these ordinary type-2 targets; mainframe
and ALL mechanisms remain unsupported. Starter B, full population and native
startup warm-up are still separate work.

For type 4, Lua consumes the native three-way record-family draw. Only academic
is supported; social/criminal choices return no offer without retry. An unknown
academic role also returns no offer, before difficulty draws. This is an explicit
adapter-world difference from native's required named computer/assertion. With a
known role, Lua preserves the four subtype filters, conditional subject/qualification
selection, registered-player exclusion, payment conversions and date-draw order.
It uses the canonical employer mailbox; default world.companies supplies the native
internal@<company>.net value. Custom world providers retain their own mailbox.
Live academic offers still consume both unused backdating draws. Empty match
lists consume no record-selection draw; selecting the player ends the attempt.
Subject/qualification pools, filtering and reuse belong to Lua, independently of
the population rule's distinct qualification pool. C++ does not parse degree classes.
English briefs and Contact answers use the missions.academic catalog family.
Four descriptions, four reasons, one target answer and five formatted messages
bring the catalog to 1282 entries, 1175 plain and 107 ICU. Runtime v146 changes
host semantics; behavior/export counts, numeric patches and body 17 are unchanged.
The [MS8c5c paid journey](evidence/academic-records.md#ms8c5c-paid-academic-journey)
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
and explanation rule. See [numeric/text recovery](evidence/file-deleter.md#ms8a3b-generated-deletion-missions).

MS8b3 publishes the encryption draw instead of discarding its job. Difficulty 2
keeps level zero without that draw. Other theft difficulties use direct extended
normal truncation with a default cap of 7, after naming and before placement.
Theft assigned details choose missions.theft.details.encrypted for levels 1..4
or missions.theft.details.heavy-encryption above 4; zero retains the existing
recipe. Both new ICU messages use the same named arguments and native blank
lines. File copy preserves the encrypted metadata. Decrypter transforms the local
copy, and an encrypted mail submission still gets a retry without payment or
assignment removal. No generation, task or claim rule is duplicated in C++.
See [native numeric and content mapping](evidence/decrypter.md#ms8b3-generated-encrypted-theft).

mission-generation-v2/v3/v4/v5 are retired. v3 prepended required kind to
file_offer; v4 inserted required encrypted after size. v5 added canonical record
observations and typed record-offer/Contact operations. v6 adds
social_security_computer without changing existing hosts or the three behavior
exports. Replacements must declare v6 explicitly. Retired features reject at
load; invalid host calls discard the candidate without fallback. Base
0.163.0/runtime v156 retain 35 behaviors/70 exports and null schemas. Body 20 is
unchanged. Known saved offers, Data, IDs, RNG and schedules restore without
replaying initialization; selected live attempts use the current rules.

The default type-4 family draw now handles academic at 0 and social at 1;
criminal at 2 remains unsupported with no retry or weight renormalization.
An unknown/absent social role returns no offer before family-specific draws.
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
the same draws but keep the current date. Equal-date order remains stable.

The eight missions.social-security.* English entries own descriptions, public
terms, assigned briefs and the three Contact answers. Public terms take payment,
difficulty and rank; briefs take location/address/person/contact. Raw record and
field/status identities remain Lua data. The English inventory becomes 1352;
no provider, export, runtime file or save field is added. Existing type-4 deferred
record evaluation and mail rewards handle completion; there is no second social
completion callback. The [paid social journey](evidence/social-security.md#ms8d5b1-paid-social-journey)
checks default/custom earned access, purchased Proxy Disable, Contact, retry,
record editing and deferred rewards through the C++ UI. Fresh processes restore
all four fields and match complete saved records and three controlled recurring
world/RNG/queue projections without profile writes.
The [live social acceptance](evidence/social-security.md#ms8d5b2-live-recurrence-and-rule-reselection)
also checks recurring assignments before/after process restart, changed catalog
captions and both saved origins under a new fifteen-minute generator. Its UTF-8
objective and payment reach the existing C++ brief UI, with three exact future
record comparisons and unchanged profile files. A retained custom pack removes
its generation replacement explicitly; the new provider declares the dependency
needed to authorize its saved private text. Local retail-asset views also pass.
This changes acceptance coverage, not the public API or saved schema.

Custom providers use the same activation and hosts to choose names, templates,
terms, placement and initial population. A provider may emit no offers; that is
distinct from failure. Invalid references/data, module/export errors, budgets or
cancellation discard all file, capacity, placement, offer, ID and RNG changes.
No default is invoked after custom failure. Saved file/offer facts and text
recipes use the existing codec; no generator closure or VM local is persisted.
Catalog-only edits keep canonical terms and raw references intact.

The [paid UI/restart check](evidence/ordinary-missions.md#ms4-paid-mission-ui-and-restart)
combines default generation with actual admission, target access, copying and
deferred company mail. A separate replacement changes generated Data/terms and
the award through the same UI; both saved outcomes reopen in a fresh process.
This covers initial jobs. The following contract adds recurring attempts.

## Scheduled world events

Body 11 introduced optional `world_schedule`, containing `next_sequence` and ordered
`events` with `kind`, `date` and `sequence`. Bodies 12/13 support `mission-generation`,
`offer-expiry` and `loan-interest`; body 11 accepts only generation/interest.
Body 19 also supports [security-reset](#scheduled-security-resets).
Arbitrary callback/module names are invalid. Dates are
nonzero uint32 seconds; insertion sequences are distinct nonzero uint64 values
below next_sequence. The queue holds at most 256 events, with exactly one interest
event, at most one generation event, one reset event and one expiry event. Generation
requires known company/board facts; expiry requires a known board. There are no
placeholder events for unsupported native simulation.

C++ inserts before the first later date and retains equal-date insertion order.
The native fast clock can shift only the head one second without resorting, so
validation permits that head exception. Other dates/order must remain sorted.
Known queues restore exactly, including overdue events and insertion identities.
Their wire `loan_interest_next` is null: the decoder derives the existing C++
loanInterestNext compatibility view from the interest event and validates equality.
It is not a second authority. With world_schedule null, loan_interest_next retains
its body-9/10 nonzero form for unprepared/tool worlds. Bodies 1..10 decode without
creating a queue, running Lua, advancing time or writing storage.

Opening preparation preserves the selected interest deadline. Missing generation
uses next_deadline(current_date, new_world). Default new worlds start at the
current date, matching the native type-2 opening event. Restored worlds missing a
generation schedule start 12 hours later, an explicit standalone migration policy
because native warm-up is omitted. Adding company facts to a known queue adds
its missing generation event. Existing dates never reseed when providers change. Missing expiry uses its selected
next_deadline(current_date, new_world); the default starts now for new worlds
and one week later for restored worlds. This restored-world phase is an explicit
migration choice. Equal deadlines in a new queue put generation, expiry and
interest in that order, matching the native supported opening order. Adding an
event to a known queue preserves its existing insertion order.

Under the shared strict world gate, C++ prepares computer/security updates, then
recipient mail, then the event queue. Each pass detaches the complete strictly due
prefix before invoking its callbacks. A second pass runs only if callbacks changed
the remaining list count. There are at most two passes, including during large
jumps; no rule has an independent catch-up loop. Newly generated jobs observe ranks
changed by earlier mail. `generate` makes one attempt, not the 20 startup attempts.
Its default still consumes backdating draws but publishes the current world date.
It skips shuffle/pack and their RNG draws when connected_address names the target.
An unsupported/no-job attempt still schedules its successor.

After generation, next_deadline(prior_event_date, false) must return a nonzero
uint32 strictly later than that event date. Default cadence is 720 minutes.
Custom providers choose different cadence and job consequences through these same
exports. There is no C++ default period, extra reroll or fallback after failure.
Interest retains its selected evaluate/schedule operations and uses its captured
prior event date. Its compatibility view updates mechanically with that event.

Queue, offers, target bank changes, RNG, earlier mail, loan and scores share one
candidate/publication. Host and FileBank object addresses remain stable; file-page
and copier references continue to resolve the current memory slot as native does.
Open board/file pages prepare replacement rows before the world commit. Failures,
stale records, cancellation, capacity/identity exhaustion and unrepresentable
successors discard the complete world candidate. A failed generation, expiry or
interest owner stays inactive for that session; no custom error calls the default provider.
Clock stepping and its head mutation are a preceding atomic operation, described
below. Normal save/autosave owns storage. No VM closure or UI timer is persisted.

See [native recovery and checks](evidence/ordinary-missions.md#ms5a-scheduled-generation).
NPC uptake and other scheduled native events remain unsupported.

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

Only the available-offer portion of native type 8 is supported. Old log/news
cleanup, NPC competition and assigned-job failure are separate contracts. See
[native evidence and checks](evidence/ordinary-missions.md#ms5b-offer-ageing).

## Mission board data and visibility

`org.hackerelite.base:missions.board` uses mission-board-v3, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Automatic admission was introduced under v2;
v3 adds record objectives, authored Contact terms and detail arguments described
below. Current base 0.151.0/runtime v145 retain 30 providers/60 exports and body 17.
Providers export exactly:

```text
initialize(next_mission_id: integer, world_date: integer) -> nil
visible(uplink_rank: integer, minimum_rating: integer) -> boolean
admit(uplink_rank, accept_rating, type, payment, payment_status: integer,
      contact: string) -> string
```

[prepareMissionBoard](../src/game/mission_board.cpp) activates the selected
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
ordered candidate because C++ does not impose game-policy sorting. Types 1, 2 and 4
are supported. Creation dates are 1..UINT32_MAX;
minimum rating/difficulty are 0..65535; accept rating is -1..65535; payment is
signed int32. Viewing and acceptance thresholds remain distinct facts. The latter
is used by automatic admission; [Contact negotiation](#contact-eligibility-and-negotiation)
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
are documented under [record authoring](#authored-and-delivered-record-missions). Links use known host
addresses. Existing SessionState bounds, UTF-8, formatting and producer checks
apply to every completed candidate.

[MissionBoardRule](../src/game/mission_board.h) activates the same selected
provider for visible with no permitted hosts. Inputs are rank/minimum 0..65535. The default
returns rank >= minimum, including equality. Bad caller inputs reject before Lua;
provider failures or cancellation retire that rule owner. UI code must consume
the result without duplicating the threshold. T12a1c retains one owner per
prepared GameSession. missionOfferVisible checks the current Internal Services
principal/ListMissions permission and live offer identity before querying rank.
The authenticated C++ page consumes this result; it never recomputes visibility.

Body 8 introduced mission_board, retained in current body 21, as null for unknown state or an object containing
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
body 21. A changed provider cannot refill an already known-empty bank. These are
canonical world values, not persistent provider state; non-null state_schema
remains unsupported. The HESESS01 envelope/checksum is unchanged.

The [native evidence](evidence/mission-board.md) separates a constructor's empty
list from populated NewGame startup. The default declares an explicitly empty
current-world subset; full native startup/recurring generation is unsupported.
The [custom-provider fixture](../tests/fixtures/rule-packs/org.example.mission-board/manifest.json) emits
two authored offers and deliberately permits viewing one rank earlier. It owns
an English catalog and uses typed arguments/references. The focused contract
checks both policies, bounds/failures, unchanged caller/RNG, identity exhaustion,
known/unknown restore and read-only inspection. These checks do not establish
native generation, Contact or complete tutorial acceptance.

### Automatic admission

MS1 adds the selected admit export. It returns exactly accepted, contact-required,
insufficient-rating, denied or unsupported. The default tests accept_rating=-1
first, then excludes type 6 addressed to PLAYER, then compares Uplink rank to
accept_rating inclusively. Viewing rank is not an admission requirement. The
current C++ adapter admits only the supported named-file type-1 payload; ALL
targets return unsupported. Codes are absent from that payload and have no host
or wire field, so required code grants cannot be emitted or silently dropped.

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
in native order and reveals their map locations. Existing links are not duplicated
or reordered; existing orange display flags remain. A requested payment stages
the ordinary account log even at zero. Unsupported overdraft, int32 overflow,
account-log capacity and assigned-list capacity reject before publication.

Commit rechecks the complete captured world, selected owner, session/access
epochs and authorization, allowing save-generation changes only. It publishes
account, assigned missions, available bank, known links and display flags once
without replacing SessionState or rerunning Lua. Dropped, stale, repeated and
failed preparations leave live state/storage intact. Provider errors retire the
rule; expected host-capacity failures leave it available for a later retry.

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

[FileMissionRule](../src/game/file_mission.h) activates the selected provider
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
[MissionClaim](../src/game/mission_claim.h) with that mission's nonzero ID. The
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
encryption. See [native recovery](evidence/mission-mail.md).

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

The [replacement test fixture](../tests/fixtures/rule-packs/org.example.file-mission/manifest.json)
requires type-1, uncompressed version-2 data of at least six units and software
type zero. It declares an explicit replacement and exact base dependency. The
focused `file-mission-contract` checks that changed acceptance separately from
native defaults, captured Unicode claims and failures. No new display strings
are added; result names and file identities are protocol data.

## Decrypter work rule

MS8b1 adds selected `org.hackerelite.base:tasks.decrypter`, requiring decrypter-v1
and behaviors-v1, API 1/Lua 5.5 and null state_schema. Base 0.151.0/runtime v145
include this provider among 30 behaviors and 60 exports. Its two exports are:

```text
required(size: integer) -> integer
advance(required, completed, units: integer, version: number, encrypted: integer) -> nil
```

DecrypterRule activates the selected provider with a fresh VM per call. Content
outlives the owner. required receives size 0..65536 GQ and returns nonnegative
signed-32 work. It has no domain hosts. advance receives nonnegative signed-32
required/completed/units/encrypted values and the task's binary32 version as a
number, finite and greater than zero through 1000, matching FileData bounds.
It must return nil after exactly one scoped candidate declaration:

```text
publish(completed: integer, outcome: string) -> nil
```

Completed is 0..INT32_MAX. Outcome is exactly progress, decrypted or failed.
Completed may exceed required: native work retains its crossing-unit overshoot,
and replacements can choose a different completion predicate. C++ does not clamp
counts, compare levels or infer completion. Missing/duplicate/out-of-phase
publication, wrong types/results, unknown outcome, bounds, provider errors,
budget exhaustion or cancellation retire the owner without fallback. Invalid
caller inputs reject before invocation without retiring a healthy owner. VM
locals do not survive calls. Default limits are 1 MiB heap, 100,000 instructions
and sixteen host calls. The common bounded debug binding remains available;
there is no file, bank, phase, UI, clock, RNG or storage host.

The default chooses size*90 work. Zero units preserve count/progress. Each positive
unit adds one, except that a higher version adds trunc(version-encrypted). The
first count at or above required selects decrypted if version >= encrypted,
otherwise failed. It stops at that unit, retains overshoot and discards surplus
allocation. Fractional differences below one produce a zero increment; zero-size
work still completes after the first positive allocation. Bulk arithmetic avoids
iteration proportional to a large allocation while preserving those results.
The default source costs stay below 5,898,241; an output outside the public
nonnegative signed-32 counter range fails explicitly.

[DecrypterTask](../src/game/decrypter_task.cpp) now owns targeting, identity,
phases and checked encryption-field publication. It captures required work at
binding and observes the same file ID's current encryption on each work tick.
A replaced or vanished source enters failed; remote disconnection removes the
task. Hidden views pause the task. The first visible bound tick selects decrypting
without spending work; a later visible terminal tick clears fields. Successful
candidates set only the captured file's encryption to zero on a copied bank.
Before publication, C++ rechecks the session/access revision, source observation,
selection, view and world. Saving during preflight may advance generation; other
world changes reject. Bank views and captions prepare before mutation. Provider,
caption, bank-view or stale-publication errors retire the task without fallback.
Closing cancels it. No task or VM heap is saved; canonical encryption metadata
already persists under body 14. No record or runtime-contract change is needed.

The shared C++ FileToolWindow uses software/dec.tif, native controls, hover/press
colors, target movement and catalog IDs decrypter.ui.title, progress.tooltip,
close.tooltip and status.target/decrypting/finished/failed. Terminal reset retains
the native width and caption; reselection only occurs if this task remains the
last target. Progress retains crossing-unit overshoot and masked x87 conversion
indefinite for zero/overflow. MS8b2 added seven plain English messages. With MS8b3's two encrypted-brief recipes,
the current catalog has 1,232 entries (1,133 plain and 99 ICU). Existing memory-interval targeting does
not expose zero-size entries; the work rule checks their arithmetic separately.
MS8b3 now supplies encrypted generated objectives through the generation API.
See [native mapping](evidence/decrypter.md).

## Proxy Disable work candidates

Selected `org.hackerelite.base:tasks.proxy-disable` requires proxy-disable-v1 and
behaviors-v1, API 1/Lua 5.5 and null state_schema. Base 0.155.0/runtime v149 add
this provider for 32 behaviors and 65 exports. The two fresh-VM exports are:

```text
required(stage: string, system_count: integer) -> integer
advance(stage: string, required, completed, units: integer, version: number) -> nil
```

Stage is analyze or disable. required receives count 0..64 and returns
0..INT32_MAX work, without domain hosts. advance receives nonnegative signed-32
work/units, a positive finite binary32 tool version at most 1000 and an immutable
captured system list of at most 64 entries. Types and levels are nonnegative
signed-32 values; enabled/bypassed are independent flags. Its hosts are:

```text
system_count() -> integer
system_type(index: integer) -> integer
system_level(index: integer) -> integer
system_enabled(index: integer) -> boolean
system_bypassed(index: integer) -> boolean
disable(index: integer) -> nil
publish(completed: integer, outcome: string, trace: boolean) -> nil
```

Indices are zero-based and refer only to that captured list. disable stages each
index at most once. It changes no live or saved system. publish must occur exactly
once, last among domain host calls, with completed 0..INT32_MAX. Analyze permits
progress or ready; disable permits progress, succeeded or failed. This typed
result distinguishes finished analysis from finished disabling. A complete export
returns explicit nil. C++ returns owned completed/outcome/trace/disabled-index
candidates; the caller retains responsibility for checked world publication.

The default Lua budgets are count*50 and count*100, including all systems. Each
advance increments work by one regardless of admitted units. It returns progress
below the budget. Completed analysis returns ready and requests tracing when any
enabled, unbypassed type-4 Monitor exists. Completed disabling visits enabled,
unbypassed type-1 Proxies in captured order. It stages levels at most the tool
version and reports failed if any eligible higher level remains. Earlier disables
survive that semantic failure. No eligible Proxy is succeeded. A zero budget still
requires one advance; bar division/rendering is outside this rule.

Replacements can choose budgets, unit consumption, early/delayed outcomes, trace
requests and other captured systems. C++ does not infer completion from work,
enforce a native type/version predicate or undo a valid partial failed outcome.
Disable indices and trace requests may accompany progress or analysis candidates
as an explicit custom-policy extension. The default preserves native timing and
selection. No resource, RNG, bank, session mutation or UX host is available.

Content outlives ProxyDisableRule; input systems are borrowed only for advance.
Each export gets a fresh selected ContentSet::activate instance. Module-time or
post-publish host use, invalid/duplicate indices, missing/duplicate/wrong-stage
outcomes, bad work values, errors, exhaustion and cancellation retire the owner.
Diagnostics suppress private script errors and never fall back. Caller input
validation does not retire a healthy owner. Clearing an observed cancellation
token cannot revive it. Default limits are 1 MiB heap, 100,000 instructions and
512 host calls.

This API adds no task, controls, canonical system publication, reset recurrence,
catalog entry or saved field. Body 18 and English bytes are unchanged. The
[native contract](evidence/proxy-disable.md) separates partial disable from the
later credential/reset paths; the playable tool remains gated on both.

## File Deleter work rule

MS8a1 adds selected org.hackerelite.base:tasks.file-deleter, requiring
file-deleter-v1 and behaviors-v1, API 1/Lua 5.5 and null state_schema. Base
0.151.0/runtime v145 include this provider among 30 behaviors and 60 total exports.
Its two stateless exports are:

```text
required(size: integer) -> integer
advance(required, completed, units: integer) -> nil
```

FileDeleterRule activates the selected provider through ContentSet::activate
with a fresh VM per call. Content outlives the owner. required receives a size
0..65536 GQ and returns 0..INT32_MAX work. It has no domain hosts. advance receives
nonnegative signed-32 work values, with completed at most max(1,required), and
must explicitly return nil after exactly one scoped declaration:

```text
publish(completed: integer, erase: boolean) -> nil
```

The declared count is 0..max(1,required). Publication during module loading or
another export, missing/duplicate publication, wrong types/results, bounds,
provider errors, budget exhaustion or cancellation retire the rule without
fallback. Invalid caller inputs reject before invocation without poisoning a
live owner. VM locals are not carried between queries. Default budgets are 1 MiB
heap, 100,000 instructions and sixteen host calls. The common bounded debug
binding remains available; no file, UI, phase, clock, RNG or storage host exists.

The default chooses size*9 work. Zero units preserve the current count with
erase=false. Positive units advance by their allocation, capped at max(1,required),
and emit erase when the count reaches required. This retains native completion
on the first positive unit for a zero-size file and discards surplus work.
Replacement providers can change cost/progress or suppress/request deletion
independently of that default comparison. C++ validates a candidate, without
repeating the factor or deciding completion from the count itself.

The task owner will retain phases, captured bank/FileId/session identity,
permissions, source-loss retirement and checked removal. UI visibility, motion,
captions, selection and notifications remain C++. MS8a2 now connects installed File_Deleter launch, task/view integration and
checked bank removal as described below. The [named-file claim rule](#named-file-deletion-missions)
and [generation rule](#initial-ordinary-mission-generation) now supply type-2 missions.
MS8a1 added no catalog, saved field or record-body change. Known worlds remain
authoritative and saved gameplay identity remains diagnostic. See
[native recovery, scope and checks](evidence/file-deleter.md).

## File Deleter task and window

MS8a2 connects installed File_Deleter to GameSession's FileDeleterTask and the
C++ FileToolWindow. The latter shares rendering, caption reveal and movement
with File Copier while retaining each tool's catalogs, icon, control IDs,
geometry and presentation adapter. No Lua UI host or phase API is added.

The task binds an authorized Memory/File Server selection through the shared
SessionFileTarget command. FileTargetPosition includes row height for the native
move below the clicked row; FileTaskTargetCommit serves both file tools. The
command captures the selected handle, source bank and current remote principal/
route/access epoch, rechecking them before publication. Free/other targets and
targets while already deleting are ignored but retain native target-completion
selection behavior.

C++ owns Target/Deleting/Finished phases. A bound Target consumes its first
visible tick entering Deleting without spending allocation. Deleting checks the
captured source and remote connection before querying the selected work rule.
The source retains its bank/address, memory slot and FileId. Replacement Data
cannot inherit deletion work. The same file may change encryption between ticks
without cancelling deletion; the full current FileInstance is captured across
each publication preparation, so a metadata change during preflight still
rejects. Native remote
work requires a connection, without requiring that the current route still
ends at the original host. Target authorization remains distinct from these
later source-lifetime checks. A later visible Finished tick resets the source
and counters. Last-target eligibility controls reselection. No live view means
no work or source-loss check; Close removes the task without deleting anything.

An erase outcome prepares a validated bank clone and candidate world. The window
prepares its next caption/progress/movement; Desktop preflights affected Memory
and File Server pages before one checked publication. Current session/task/view,
source, selection and complete record must still match, ignoring only an
intervening storage generation. Publication swaps the bank while retaining its
address, then publishes prepared task/view state. FileBank preserves capacity,
other files and monotonic IDs, and records formatted when the last file is gone.
Preparation/provider failure retires the task with no unpublished deletion;
explicit relaunch can retry a presentation failure. There is no implicit save.

C++ uses input time for the 1000-ms target movement, independent of the last
rendered frame. Native x87 ratio-times-120 width, including integer-indefinite
at required zero, uses the shared file-tool helper. Captions use complete
graphemes, immediate Deleting... and existing fifty-ms reveal for other changes.
Task phases, handles, source snapshots and views remain transient across restore;
normal body-14 saves retain the resulting bank.

Six org.hackerelite.base:file-deleter.ui.* keys own title/progress/close tooltips
and Target/Deleting/Finished captions. Base 0.140.0 versions these catalogs.
This UI-only slice left runtime/state unchanged. MS8a3a adds the
[named-file mission lifecycle](#named-file-deletion-missions), and MS8a3b adds generation. See
[native task/UI mapping](evidence/file-deleter.md#ms8a2-task-and-window).

## Named-file deletion missions

MS8a3a adds selected `org.hackerelite.base:missions.file-delete`, requiring
`file-delete-mission-v1`, `behaviors-v1`, API 1/Lua 5.5 and null state_schema.
Base 0.151.0/runtime v145 declare 30 behaviors and 60 exports. Its one export is:

```text
evaluate(recipient, body, contact, description, filename: string,
         bank_known, file_present: boolean) -> string
```

FileDeleteMissionRule activates the selected provider through ContentSet::activate.
Inputs carry the exact recipient/contact, body, captured claim description and raw
filename. C++ SessionMail copies the current target bank's title-existence fact at
deferred processing, after Send and before reward publication. Known empty and
unavailable banks differ. A valid entry with any Data type counts as present;
titles compare exact bytes, without case folding or metadata checks. The host
`contains(body, needle: string) -> boolean` performs bounded literal byte matching,
with the same 32,768-byte UTF-8/NUL validation as file-copy claims. Contact is
bounded to 127 bytes and filename to 63. No attachment, player bank, backup list,
UI, RNG, clock or storage host is exposed to this predicate.

Results are exactly `unmatched`, `file-present`, `completed`, `rejected` or
`unsupported`. The default requires exact contact and description substring;
ALL and unavailable banks return unsupported, present files return file-present,
and absence returns completed. The query is a candidate only. Wrong results,
provider errors, invalid host calls, budget exhaustion or cancellation retire the
owner without fallback. Caller validation fails before invocation without retiring
a healthy rule. An explicit replacement can change the predicate using the same
observations; C++ does not repeat the absence decision.

`world-mail-v5` introduced `file_result(index)` dispatch to file-copy for type 1
and file-delete for type 2. Current v6 retains this dispatch and adds the separate
record_result host. The default handles
file-present with `mail.incomplete.not-deleted`, consumes the queued reply and
keeps the assignment for retry. Completed type 2 uses the existing full/half/
already-paid payment, log and response order, then Uplink difficulty score and
Neuromancer score +5 with signed-32 wrap and no stored-score clamp. Lua recomputes
rank and selects rank-change mail before link hiding/removal. Abandonment uses
the existing -2*difficulty Uplink policy without a Neuromancer change, refund or
target deletion. C++ validates the compound outcome and publishes through the
existing captured queue/session/full-record guard. Changing a bank after preparation
invalidates a pending completion. Neither evaluation nor publication implicitly saves.

The existing session.initialize `mission` and missions.board `offer` hosts now
accept types 1 and 2. Automatic admission uses the existing selected thresholds
and signed upfront payment policy. Contact-facts supports type 2 with the existing
binary80 payment-times-1.1 truncation, and `missions.deletion.money_reason` only
above difficulty 4. Known Contact facts remain authoritative. These APIs let Lua
author supported deletion assignments/offers; the default generator still emits
its supported theft/deletion subset. ALL admission remains gated on news mechanisms.

Record body 14 expands the validated mission type domain to 1/2 with no added
fields. Assigned and available missions retain raw names, Contact terms, payment
status and canonical IDs. Bodies 1..13 remain type-1-only and reject type 2 even
when their remaining fields have a valid legacy shape. Pure decoding invokes no
rule, fills no bank/terms, consumes no RNG and writes nothing. Active provider
selection owns subsequent claims/rewards; saved fingerprints remain diagnostic.
See [native evidence and checks](evidence/file-deleter.md#ms8a3a-named-file-claims).

## File Copier rule

T9b1 implements org.hackerelite.base:tasks.file-copier under file-copier-v1,
behaviors-v1 and null state_schema in base 0.111.0/runtime v111. The selected
[FileCopierRule](../src/game/file_copier.h) activates through ContentSet::activate;
default and replacement providers use the same context and candidate validator.
[Native evidence](evidence/file-copier.md) supplies the default phases and numeric
stores. T9b2b connects its session task and C++ view; T9c1 publishes bank placement.
Mail attachment publication remains T10.

```text
evaluate(event: string, phase, required, completed: integer) -> nil
host.publish(phase, required, completed: integer, action: string) -> nil
```

Events are target and tick. Phases are 0 selecting source, 1 downloading,
2 awaiting destination and 3 stored. Counts are nonnegative signed-32 integers;
completed is at most max(required, 1), preserving the native zero-work case.
Without a source binding, state must be phase/counts 0. A bound source may be
unavailable; a remote/available source must also be bound. C++ owns those facts
and rejects invalid caller extents before invoking the provider.

| Read-only host | Scope and contract |
| --- | --- |
| source_bound(), source_remote(), source_available() -> boolean | Either event. A scoped reference exists, came from a remote file-server target, or still resolves to the intended source. No pointer or FileId is exposed. |
| target_kind() -> string | target only; other, bank or message. Native object IDs do not become a script ABI. |
| target_available() -> boolean; target_size() -> integer | target only; an actual file at the candidate bank interval, with size 0..65536 from the supported FileBank model. Free memory is not a file. |
| placement_free() -> boolean | target only; C++ has validated the requested/automatic destination for the current source metadata. This is not publication authority. |
| modem(), bandwidth_limit() -> integer | target only; installed modem 1..100000 and positive signed-32 definition cap. Default Lua takes their minimum. |
| units() -> integer; visible(), connected() -> boolean | tick only; nonnegative signed-32 CPU work and observed view/connection facts. The rule cannot change visibility or navigate. |

Target evaluation alone enables the existing bounded extended-math hosts and
binary32 store. Handles expire at return. Default Lua stores size as binary32,
divides by effective bandwidth in binary80, multiplies the live ratio by 45 and
truncates to required work. A non-popping native ratio store does not round that
live value. Required zero remains zero; its first positive download work unit
sets completed to 1 and phase to 2. C++ progress rendering must separately recover
the native divide-by-zero conversion rather than invent a minimum duration.

Exactly one publish is required, returning nil within 1,000,000 instructions,
8 MiB heap and 32,768 host calls. Actions are none, bind-source, store, attach,
clear-source or retire. Bind requires a real bank file. Store requires a bound,
available source, bank target and valid placement; attach requires that source
and a message target. Clear releases the source and must publish unbound state.
These are candidate requests, not successful file writes. The C++ session must
recheck source/destination identities and publish the file plus rule state once.
Missing/duplicate results, invalid state/action, forbidden hosts, wrong types,
budget errors, cancellation or a late script error retire the provider without
fallback or partial publication. Diagnostics omit provider error text.

The default preserves one phase transition per Tick, visible-only work,
source/remote checks before the phase-1 units gate, phase-2 connection-only checks,
and next-visible-Tick reset after placement. A ready copy rereads/clones its source
at destination targeting; it does not own a downloaded snapshot. Copying preserves
metadata, with no encryption/compression/version work multiplier. Native
last-target reselection, movement, captions and progress colors remain C++ UX.
No filename, UI control, clock, RNG, arbitrary file or navigation host is exposed.

[The fast-copy test fixture](../tests/fixtures/rule-packs/org.example.file-copier/manifest.json) halves
required work and uses a minimum of one. That is a deliberate custom difference;
its other phases/outcomes match the default. Script overrides cannot bypass the
validated C++ effect capabilities. The API has no display/narrative keys or UI
catalog changes in this slice. Thirteen providers are game rules/data; body 6
and saved fields stay unchanged. Transient task counters/source references are
not serialized Lua locals. This candidate rule does not close L3 recurring
world-rule/save/restart acceptance or the full tutorial.

T9b2a supplies the C++ last-target mechanism needed by the copier view. Checked
file/UserID targets record completion separately from manual deselection. A
view can reselect only its still-live completed origin, with no intervening
selection or explicit empty drop. Lua cannot request selection or inspect these
handles. This adds no host, behavior, catalog, persistent field or runtime change;
base/runtime v113 and body 7 remain current; this File Copier API is unchanged.

T9b2b activates the selected rule through the real installed-software route.
The task copies the selected retail gateway catalog at admission, then supplies
current modem and definition bandwidth on each source target. File-server
permission still runs before row/task evaluation. Source binding retains the
session's remote host identity and memory slot; subsequent work rereads that
slot, so replacing its file does not silently turn it into an early snapshot.
The initial row click still validates its FileId and bank/grant/task scope.

Target preparation evaluates a fresh selected instance and accepts it only at
commit. Stale preparations discard it; provider/preflight failures retire the
task without partial progress or fallback. Work dispatch supplies visible=false
when no active view exists; default Lua then preserves the native hidden-task
return. Keep copy state in the explicit arguments/outcomes, not private Lua
locals. The transient source reference, counters and VM are not saved.

C++ presents phase changes and clear/retire outcomes, including valid custom
transitions. Scripts cannot move a window, select a task or choose captions.
Seven file-copier.ui keys own the icon/task labels, source/downloading/destination
captions and tooltips, with [native provenance](evidence/file-copier.md).
English keeps native unclipped text; localized text clips horizontally to the
fixed 120-pixel field while retaining vertical glyph ink. Caption reveal uses
whole graphemes at the native 50 ms cadence; Downloading uses the native 1 ms
minimum. An existing caption retains its rendering/language until the new text
is revealed, including a translation followed by a reference English caption.
Recreation starts with Select source and width 120 even during a live
download, independently of game counters.

T9c1 accepts store candidates through checked gateway-memory and remote-bank
targets. A source can be local or remote. C++ supplies source_remote from the
typed bank reference, not a translated control/file name. Gateway targets can
select any occupied block, and an explicit destination -1 uses native first fit.
The remote page still requires a displayed interval start and runs the selected
firewall query before target evaluation. Local targets do not acquire or require
remote grants. Default remote disconnection checks remain in visible work, not
an extra C++ target policy.

Placement clones current source metadata at target preparation and exposes a
read-only candidate bank for C++ presentation preflight. A slot replacement
accepted before this preparation therefore supplies the new Data; changes during
preparation make the command stale. Commit rechecks the bank/task/source/view
scope and swaps the prepared bank with its new bank-scoped FileId. No accepted
copy points into the original bank. Occupied, full and outside placements retain
the ready state, record native target completion and permit conditional pickup.
Successful storage enters phase 3; the next visible eligible Tick clears the
source/counters and requests pickup. Pausing can retain phase 3 after storage.

Memory and File Server preflight their proposed text before durable publication;
Memory also accepts its prepared page at commit. Provider/preflight failure does
not insert a file or call another provider. Copied Data uses existing body-6
storage and survives save/reload; transient copier state still drops on restore.
Mail attachment targets remain T10. Base/runtime v111, thirteen providers and the
Lua API are unchanged. Custom work changes are checked separately from default
native timing; this transient task does not close L3 recurring-rule acceptance.

## Security rule

[T8b1](evidence/connection-tracing.md) recovers connection tracing, monitor scans,
account-delay arithmetic, caught actions and Trace Tracker presentation. The
current `org.hackerelite.base:world.security` requires behaviors-v1 and
world-security-v8 under base 0.162.0/runtime v155, with null state_schema.
T9a2a added the read-only file-target permission export; MS2b1 adds canonical
computer facts to describe without adding an export.
[WorldSecurity](../src/game/world_security.h) activates base and replacements
through ContentSet::activate. T8b2b adds session ownership, prepared publication
and saved caught counters. T8b2c connects real target/login/calendar dispatch and
prepared C++ disconnect presentation. T8b3 adds the separate C++ tracker observer.

```text
describe(address, bank: string) -> nil
evaluate(event: string, now: integer, login_name: string, tracing: boolean,
         cursor, deadline, monitor, index, monitor_deadline, flagged,
         next_update: integer) -> nil
caught(action, recent, current_period, previous_period: integer) -> nil
idle(now, next_update: integer) -> integer
file_target_allowed() -> boolean
```

The context supplies computer TYPE, speed, action and ordered systems, plus one
validated account Security per route entry, including gateway and target. -1
means no valid account. Credential validity must come from the existing account
authority; this rule receives no secrets and must not maintain another account
table. now/deadlines/next_update use uint32 game seconds. Cursor indexes the
captured route of 2..256 entries for remote events. v8 also admits one local entry
for trace-request and systems-changed only. Its account observation remains -1
when the canonical local bank has no valid account. Computers allow nonnegative int32 TYPE,
signed-int32 speed, action mask 0..31 and up to 64 systems with nonnegative
int32 type/level and separate enabled/bypassed flags.

Events are connect, password-target, login, update, end-trace, disconnect,
trace-request and systems-changed. The latter two accompany checked system
publication below. The five export signatures are unchanged. Replacements must
declare world-security-v8 and handle both remote and singleton local contexts.
Earlier security feature tags reject; the default uses the same policy for both.
The session prepares login only for a validated authentication outcome and target
only for validated Password Breaker setup. Each trigger publishes with its grant
or task after presentation preflight. Denial, failed preparation and immediate
task retirement do not begin tracing. Lua owns start eligibility and exact
admin-name comparison. The default update preserves strict sweep/trace/scan
deadlines, one hop per eligible call and the terminal variance draws. It computes
TimeRemaining independently of elapsed/varied delay. C++ supplies portable
binary80 operations and stages SessionRandom draws; it owns no delay formula.
Default trace-request calls the shared native BeginTrace policy: positive action
and an inactive trace start cursor zero without replacing the connection deadline.
It adds no Monitor check because the requesting rule owns that decision.
Default systems-changed retains trace/monitor progress, then recomputes the estimate
from the new captured flags. Neither event advances a hop, dispatches world work
or consumes RNG by default. Replacements may choose other valid state/RNG results.

| Host | Availability and contract |
| --- | --- |
| computer(type, speed, action: integer) -> nil | describe only; exactly one computer or unavailable outcome. |
| system(type, level: integer, enabled, bypassed: boolean) -> nil | describe only, after computer, in native order; at most 64. |
| unavailable() -> nil | describe only; unknown host, without fabricated metadata. |
| has_computer() -> boolean | describe only; whether C++ supplied canonical computer facts. Unknown differs from an empty system list. |
| initialized_known() -> boolean; computer_role() -> string | describe only; captured preparation and role. A supplied role requires known preparation and canonical facts. Empty role is distinguished by initialized_known. These observations are unavailable during evaluation/file checks/module load. |
| computer_type(), trace_speed(), trace_action(), system_count() -> integer | describe with known canonical facts, evaluate or file_target_allowed; immutable captured computer. |
| route_size() -> integer | evaluate only; captured route length, including one for local trace-request/systems-changed. |
| system_type(index), system_level(index: integer) -> integer; system_enabled(index), system_bypassed(index) -> boolean | describe with known canonical facts, evaluate or file_target_allowed; zero-based bounds-checked system lookup. |
| account(index: integer) -> integer | evaluate only; zero-based captured route facts, not account authority. |
| random31() -> integer | evaluate only; one copied RNG draw in 0..INT32_MAX. |
| publish(tracing: boolean, cursor, deadline, monitor, index, monitor_deadline, flagged, next_update: integer, caught: boolean, remaining: integer) -> nil | evaluate only, exactly once. All state extents/dates must be valid; remaining is nonnegative int32. Caught requires an active terminal cursor. Final RNG includes any later successful draws. |
| caught(recent, current_period, previous_period: integer, outcome: string) -> nil | caught only, exactly once. Counters are nonnegative int32; outcome is none, disconnect or unsupported. No RNG, context or numeric hosts are available in this phase. |

Monitor status is 0, 1 or 2. Index is valid for the captured system list, or zero
for an empty list. Status 2 requires one valid flagged index; other statuses
require flagged=-1. This compacts the native array whose scan flags one system
at a time. Existing extended-math hosts and ext_store_float are available only
during evaluate; handles expire when it returns. Descriptions cannot draw RNG,
read route/account/evaluation state or publish state. They can read only their
copied canonical computer facts. Module load cannot call hosts.

describe, evaluate and caught return explicit nil within their declared
instruction/heap/host-call limits. Base limits are 1,000,000 instructions, 8 MiB
heap and 32,768 host calls.
idle has no hosts. It receives and returns a uint32 next-update date, with the
same instruction/heap limits. The default uses a strict now > next_update test
and sets the date to now+2 once, without catching up missed intervals. This
preserves the world sweep while disconnected, without inventing target metadata.
Connected evaluate handles that same cursor; Connect resets the target binding
but retains the cursor. Negative/overflow results, wrong types, host calls and
budget failures retire the provider. Its cursor remains transient on restore.
Inputs and RNG remain unchanged on discarded/failed candidates. Provider,
type/budget/phase, cancellation, missing/duplicate or invalid outcomes retire
the instance without fallback. Diagnostics name the provider without its error
text or login name. Invalid caller extents reject before invoking the provider.
Unrepresentable dates, delay conversions, shifts or estimate sums reject instead
of copying native overflow. The [practice test fixture](../tests/fixtures/rule-packs/org.example.security/manifest.json)
changes first-hop timing, uses no RNG and increments caught counters by two
through the same public API. The default increments recent/current_period by
one, preserves previous_period, and returns none for action 0, disconnect for
action 1, or unsupported for other masks. Unsupported does not report success
or publish partial consequences. General legal/account/log effects remain absent.

### Checked system disable publication

C++ GameSession::prepareSystemDisable takes SecurityDisableRequest with captured
system indices and a semantic trace request, plus optional cancellation. A selected
tool rule supplies these decisions. The method requires a live supported connection
to a canonical computer, without requiring a committed login grant. The initialized
host adapter has no mutable canonical systems and remains unsupported here.

securityComputer returns the selected current target description, borrowed until
security/connection publication or reset. A caller copies it before evaluating
the selected tool rule. The description's system count/type/level/enabled values
must map in order to the canonical list. Each requested index must be in scope
and unique. C++ clears only those canonical enabled flags. It chooses no Proxy
type, level predicate, work threshold or outcome from the tool's semantic result.
A valid partial failed result can therefore publish its successful indices.

Preparation copies the full world and re-describes changed canonical facts through
selected world.security. Resulting systems must map to the new flags without
changing system identity or trace metadata. A custom description that changes
shape/metadata or ignores canonical enabled values cannot support this mutation;
the operation rejects without fallback. Current transient bypass flags are retained
and never copied into durable state. It then evaluates trace-request or
systems-changed against the new captured description and validated route-account
facts. Caught consequences are outside this operation and reject.

The returned SessionSecurityChange previews flags, RNG and world-update cursor
without changing live facts. It retains the complete before-record, session/access/
security lifetime and cancellation. Commit uses the existing checked security
publication: stale, foreign, moved, consumed, cancelled or inactive preparations
publish nothing. Observed request cancellation latches. An explicit save during
preflight may advance generation; other world changes still reject.

Commit changes enabled flags in place, swaps the prepared derived description and
active trace snapshot, and adopts a prepared copy of canonical authentication
facts. It does not replace the live SessionState, computer, RecordBank or FileBank.
Credentials, personal fields, IDs, order, metadata and current access epoch remain
unchanged. Valid grants and active password targets survive; the advanced security
epoch invalidates older security/login preparations. External unapproved changes
still fail WorldAuthentication::matchesWorld. This is a trusted C++ mechanism,
not a new script mutation host or a second rule implementation.

No implicit save, credential rotation, reset event, task/window or catalog change
is added. Body 18 already persists canonical enabled flags. Restore drops transient
grants/tracing and derives fresh owners from those saved flags. A later connection
to a still-disabled system follows selected Connect policy; the default starts
tracing rather than re-enabling it. Selected credential/reset recurrence and the
playable Proxy task remain later work. [Native mapping and checks](evidence/proxy-disable.md#ms8d3a2b-consistent-system-publication)
record the supported scope.

### Selected security reset candidates

`org.hackerelite.base:world.security-reset` requires security-reset-v1 and
behaviors-v1, with API 1/Lua 5.5 and null state_schema. Base 0.157.0/runtime v151
add three exports:

```text
sweep() -> nil
disconnect(cursor: integer) -> nil
next_deadline(date: integer, initial: boolean) -> integer
```

[SecurityResetRule](../src/game/security_reset.h) prepares owned password,
system-enable, lost-login and final-RNG candidates from captured facts. Every
query uses a fresh ContentSet::activate VM. No bank, session, grant, connection
or saved queue changes in this rule owner. The checked C++ publisher below binds
runtime resources and applies these candidates; saved recurrence remains separate.

The sweep/disconnect hosts use zero-based captured indices:

```text
computer_count() -> integer
computer_name(i), computer_address(i), computer_role(i) -> string
computer_type(i), system_count(i), account_count(i) -> integer
computer_running(i), computer_writable(i) -> boolean
name_compare(i, j) -> integer
system_type(i, s), system_level(i, s) -> integer
system_enabled(i, s), system_bypassed(i, s) -> boolean
account_name(i, a) -> string
account_index(i: integer, name: string) -> integer
resource(key: string) -> string
random(minimum, maximum: integer) -> integer
password(i, a: integer, value: string) -> nil
enable(i, s: integer), enable_all(i: integer) -> nil
lost_login(i: integer) -> nil
```

Only disconnect additionally registers route_count() -> integer,
route_computer(hop: integer) -> integer and route_account(hop: integer) -> integer.
lost_login rejects during sweep. No domain host is available to next_deadline,
and module initialization cannot use these hosts. Shared host.debug retains its
existing contract; there is no UI, bank, filesystem or live-mutation host.

Captured computers are in creation order, at most 256, with unique nonempty
addresses of at most 23 UTF-8 bytes. Known raw names are nonempty and at most
63 bytes; equal names are allowed. Read-only disconnect adapters may have an
unknown raw name, represented by an empty captured field. computer_name and
name_compare reject an unknown observation; sweep still requires known names.
Role is at most 63 bytes. Runtime publication now supplies the six initialized
role strings alongside academic/social-security, with an empty string for no role.
Default reset decisions retain native type/address semantics; custom rules can
observe these roles without a second bank/security owner. Type and system type/level are
nonnegative signed-32 values; there are at most 64 systems per computer. At most
256 accounts have positive unique bank-local uint64 IDs and unique nonempty
UTF-8 names of at most 127 bytes. Passwords are never observations. C++ resolves
account positions to captured record IDs, including IDs above INT64_MAX.
account_index returns -1 for an absent exact name. name_compare returns -1/0/1
using raw UTF-8 byte order, leaving tree insertion/traversal policy to Lua.

password requires a writable computer and a nonempty UTF-8 value of at most
63 bytes without NUL. Duplicate writes to a captured computer/record reject.
enable and enable_all stage only disabled-to-enabled changes, requiring writable
facts and rejecting duplicate actual changes. Already-enabled systems are
confirmed no-ops, including on read-only initialized adapters. Bypass flags are
untouched. lost_login stages a unique computer index as a semantic outcome,
independently of presentation and remembered-code deletion.

A disconnect captures 2..256 hops, cursor 0..size-1, and account values >=-1.
Each known computer index must be in range and occur only once; -1 account means
no valid captured login. route_computer returns -1 for an unresolved hop. Other
account values are observations selected by the caller's authentication check,
not a C++ reset threshold. A default reset that reaches an unresolved logged-in
hop rejects instead of inventing mutable authority.

resource accepts normalized relative data/ keys of at most 127 bytes, without
absolute, colon, dot, parent, empty or trailing components. At most eight distinct
keys return at most 65,536 raw bytes each, cached for one query. The synchronous
source and facts are borrowed only for that call; the caller owns their lifetime.
Lua chooses paths and parsing, or can supply its own password values without a
source. C++ has no retail path or fallback pool. random draws inclusive signed-32
bounds from staged nonzero session RNG, including fixed-range draws. Neither
resource nor RNG is available during deadline evaluation.

The resource owner offers Resources::reader for runtime binding. A C++ source
captures that Reader by value and calls read(key), retaining the selected mount
across owner destruction/reload. This retains archive bytes and the loose index,
not loose contents; read failures still reject through the rule. It does not
retain opening callbacks that capture local mask/error state. The mechanism is
bound by the session publisher below; saved event dispatch is not connected yet.
It adds no Lua host, pack/runtime identity change or saved field. See
[retained-reader checks](evidence/resource-mounts.md#retained-dataset-readers).

next_deadline accepts a nonzero uint32 date and requires a nonzero uint32 result,
at least the date for initial scheduling and strictly later otherwise. Invalid
caller facts reject before activation without retiring a healthy rule. Provider
errors, malformed outcomes, resource failures, budgets and observed cancellation
retire the owner without exposing script/resource error text or falling back.
The default limits are 4 MiB heap, 4,000,000 instructions and 65,536 host calls.

The default reconstructs native name-tree insertion and preorder traversal,
resets running computers with any disabled system, and uses the recovered
disconnect cursor/half-route order without an active-trace gate. It enables all
systems on each reset. Types 2/4 rotate admin; type 0 at the three native database
addresses rotates admin, readwrite, readonly in that order. The academic and
social-security roles also select those accounts at custom addresses, an explicit
standalone extension. Missing required accounts reject. Offline repair/news/
Revelation recovery is unsupported and rejects rather than silently repairing.

Default complex passwords use data/wordlist.txt with ASCII whitespace parsing
and retain its final token. They consume the checked discarded word, copied word,
0..4 mutation count, then index/letter draw pairs over an eight-byte buffer.
An overlong discarded word or NUL-containing pool rejects; the copied word can
truncate to eight bytes. Final values still require valid UTF-8. The first
deadline is the supplied date; later deadlines add 480 minutes from that date.
[Evidence and checks](evidence/proxy-disable.md#ms8d3a3a-selected-reset-candidates)
separate this policy from live publication and recurring-save acceptance.

### Checked reset publication

GameSession::prepareSecurityReset(cancellation) prepares a sweep through the
selected reset rule and returns SessionSecurityChange. It can run while connected
or at the gateway. The publisher requires booted, current authentication/security
authority and a live reset rule. It captures the complete world and stages
password RecordBank changes, canonical enabled flags, derived descriptions, copied
authentication authority, RNG and current trace binding together. Preparation
changes no live record or connection and adds no implicit save.

Canonical computers retain their saved creation order. Facts project only
Password-bearing record IDs/names, canonical type/running/systems and the selected
academic/social roles. Sweep does not invent the omitted native world or insert
initialized adapter nodes into its name tree. For disconnect, known read-only
initialized adapters are appended as route observations; an unmodeled raw name
stays unknown. A valid account at an unresolved computer rejects when selected.
Already-enabled adapter systems can confirm a no-op; actual writes remain
unsupported. No adapter credentials are fabricated as mutable records.

prepareSession accepts an optional final Resources::Reader. SessionSecurity
retains that mount by value, independently of the borrowed opening
CompanyWorldSource. Frontend passes its selected retail mount for created and
restored sessions. Asset-free callers may omit it, but a selected rule that
requests bytes then fails explicitly. A custom rule requiring no resource can
still run; there is no C++ password source or default fallback. Known saves do
not activate reset Lua merely by opening, publishing or rebuilding authority.

The normal prepareConnection transaction resets an existing connection before
preparing its replacement or return home. It validates remembered codes through
selected authentication and supplies the old trace cursor even when tracing is
inactive. The reset and destination Connect evaluation share staged RNG. Redial
admission and route-account observations use prepared post-reset authentication
facts, so stale codes cannot extend the new trace. A rejected new destination
still stages the old disconnect, then returns home through the existing admission
outcome. The full preview is available from SessionConnectionChange::state;
lostLogins exposes owned raw addresses for later C++ presentation preflight.

Caught-hack Disconnect resets with the updated trace cursor and RNG before trace
teardown and recipient/event dispatch. Logoff prepares the same disconnect and
saves its complete candidate before retiring the session. A failed logoff save
retains the original live world/access for retry. Session restore itself retains
the existing structural disconnected-opening contract and does not replay a reset.

Every changed computer must map its canonical systems to the selected description
before and after publication, preserving count/type/level/enabled order and
description metadata. Current transient bypass flags survive; they are not saved.
Unknown/mismatched descriptions, changed metadata, rule/source errors or invalid
results reject the whole preparation. Passwords modify existing records only;
IDs, next ID, account names/security, unrelated fields and bank order stay intact.

Commit rechecks the complete before-record, session/access/security epochs,
selection-owned authority and cancellation. A preflight explicit save may advance
generation; other world changes reject. Foreign, moved, consumed, stale or
cancelled preparations publish nothing. Observed request cancellation latches.
Accepted publication swaps prepared RecordBank contents in place, writes enabled
flags, swaps derived descriptions/trace and adopts prepared authentication facts
without allocating. SessionState, computer, host, RecordBank and FileBank objects
keep their addresses. The security epoch retires older prepared security/logins.

An actual credential change at the connected endpoint additionally retires that
endpoint's access/password-target epoch. This is a C++ lifetime guard for the
standalone model, not a recovered native forced-logout UI operation. Other
computers' changes preserve a valid current grant; flag-only changes do likewise.
Old cracking work retires on its next admitted visible tick without publishing
an old credential, code or RNG. Remembered code strings are retained and become
stale through authentication checks. C++ owns any resulting UI flow and text.

There is no Lua binding/signature, numeric, catalog, pack/runtime identity or
body-18 schema change in this integration. Existing records already store the
accepted bank/security/RNG fields. The saved breach queue and migration/order
are described below. Offline repair/news/Revelation and general legal/log effects remain unsupported.
[Native mapping and checks](evidence/proxy-disable.md#ms8d3a3b2-checked-reset-integration)
record the supported transaction separately from recurrence and lost-login UI.

### Scheduled security resets

WorldSchedule admits one `security-reset` event. Body 19 adds this tag to the
existing kind/date/sequence shape, without another deadline, callback, heap or
provider-state field. Body 18 rejects it. Bodies 1..18 decode structurally without
rules or writes, leaving a missing reset phase unprepared. loan_interest_next
still derives only from the canonical interest event when the queue is known.

prepareWorldSchedule calls selected world.security-reset next_deadline only when
this kind is absent. New worlds pass initial=true. Supported initial order is
generation/reset/expiry/interest, matching native types 2/3/8/9. Missing restored
phases pass initial=false, preserving existing dates, sequences, banks and RNG.
The default first event uses the current date; missing restore uses current date
plus 480 minutes. Known dates, including overdue ones, survive provider changes.
An absent kind is unprepared, not a persistent request to suppress scheduling.

World admission processes mail before the strictly due event prefix in saved
order. A reset sees preceding callbacks' candidate facts/RNG, stages a selected
sweep and inserts its successor with next_deadline(event.date,false). Cadence
uses the prior event date, including the existing fast-clock head alias. Stable
equal-date insertion and the two-pass bound remain; large jumps leave overdue
successors queued for later admission.

Bank/flag/description/authentication, trace/RNG, recipient results and the complete
queue publish together for connected and disconnected updates. Trace processing
precedes events, so a reset cannot retroactively prevent a caught hack. Current
trace/monitor progress remains for later observation. Target credential changes
retire old access/password scopes; unrelated grants survive. Default enabled
computers consume no reset RNG; replacements can choose other valid effects.

Sweep, cadence or later callback failures publish none of the staged effects.
The failing domain retains its retirement semantics. The scheduler sanitizes
script error bodies without default fallback. Reset publication reuses an existing
complete-world guard rather than encoding it twice for one candidate.

Explicit saves retain phases/effects under body 20. Restore fills only missing
preparation and adds no implicit save. The active rule owns later outcomes after
the preserved pending date. Base 0.157.0/runtime v151, 33 behaviors/68 exports,
null schemas, bindings, numeric semantics and English catalogs remain unchanged.
Offline repair, general legal/log effects and lost-login presentation remain
unsupported. [Evidence and checks](evidence/proxy-disable.md#ms8d3a3c-saved-breach-recurrence)
separate kernel/codec behavior from the live UI acceptance.

### Playable Proxy Disable on canonical targets

MS8d3b1 connects the existing tasks.proxy-disable required/advance exports to
[ProxyDisableTask](../src/game/proxy_disable_task.cpp) and
[ProxyDisableWindow](../src/ui/proxy_disable_window.cpp). The installed raw title
Proxy_Disable selects the task through the normal owned-file/version admission.
It appears in Security, matching the retail catalogue's category 3. This adds no
Lua binding, signature, behavior, state schema or presentation host.

Lua still owns work budgets, advancement, trace requests, version/eligibility
checks and partial outcomes. Each admitted visible task tick calls advance once
with the CPU owner's units; the default advances one work unit regardless of
that input. C++ owns Idle/Analyze/Disable/Failed/Success task phases, current
endpoint and cancellation, controls, progress conversion, caption reveal and
terminal presentation time. No login is required to start the tool on a supported
connected computer.

Go captures the current canonical endpoint, clears work and requests the selected
analysis budget. It leaves the visible bar and caption intact. Ready requests
the selected disable budget from the current systems, clears work and publishes
any selected trace/system candidate before entering that phase. Terminal outcomes
publish successful partial disables even when the overall result is Failed.
Close removes the task and controls without re-enabling systems or rotating codes.

Hidden/detached views return before endpoint or deadline checks. A visible
positive-phase tick removes the task when its endpoint differs. A same-endpoint
credential/reset publication does not invalidate the task; later work observes
the current systems. Terminal completion retains the task until a later visible
admitted tick observes whole seconds strictly greater than completion seconds
plus two. C++ extends the scoped monotonic uint32 task clock across wrap, using
the existing less-than-half-cycle observation bound. This is a presentation
clock mapping, not a new game-time rule or a recovered Unix epoch phase.

Work/flags/trace and prepared UI publish once after task/view/endpoint, session,
access and security-epoch checks. Flag commits use SessionSecurityChange, keeping
canonical facts, selected descriptions and authentication consistent. A failed,
stale, cancelled or unrenderable preparation publishes no candidate effects and
retires the failed task. Successful existing disables survive failure of later
work. Tool/view/clock state is transient; explicit saves retain only the accepted
canonical world effects under body 20. Reopen does not recreate a task.

The C++ window uses proxydisable_title/border/progress/close identities plus task
instance, independently of text. Seven English IDs add proxy-disable.ui.title,
go.tooltip, progress.tooltip, close.tooltip, status.success, status.failed and
desktop.software.program.proxy_disable under org.hackerelite.base. Work bars use
the recovered extended division and truncation. Zero required work retains native
integer-indefinite conversion; rendering bounds the resulting rectangle to the
viewport. English terminal captions use the existing 50-ms reveal contract;
new text advances by complete graphemes.
The border and progress controls retain native null pointer callbacks. They do
not acquire hover/press feedback or request tooltips through pointer movement.
Their draw branches still accept an explicit programmatic highlight.

Known initialized roles now supply canonical local and built-in remote targets.
Local Go observes the saved gateway computer, including its native zero systems,
and uses the same selected two-stage work. Local flag publication does not create
a remote connection, grant or trace. Unknown-phase read-only adapters still reject
mutation. Default/custom local/public/test/Internal/bank/InterNIC saved Desktop
continuation now passes the [supported UI acceptance](#initialized-service-ui-acceptance),
including unknown/empty role restoration and changed live reset rules. This closes
the supported initialized-target gate. The social generator remains gated on its
search/edit controller and generated-job acceptance. See the [initial task mapping](evidence/proxy-disable.md#ms8d3b1-canonical-task-and-window)
and [initialized routing integration](#initialized-opening-and-local-tool-routing).

### Initialized-computer recovery boundary

MS8d3b2a [records the native initialized subset](evidence/initialized-computers.md).
Local Gateway has zero systems. Fixed Uplink public/Internal/test computers use
TYPE 0; their purpose does not make them ordinary TYPE-1/2 machines. Internal
Services has a generated admin and a distinct registered security-5 member.
The bank uses TYPE 8 and a decimal account-number login with Security 3. Its
customer credentials and financial account have separate native owners. The
fixed services' reset paths re-enable without rotating these passwords, and
PasswordScreen secrets are not RecordBank admin records.

The [initialized_world storage contract](#initialized-computer-role-storage) is
implemented separately from selected world.initialized-computers preparation.
Selected candidate preparation and opening activation are implemented below,
with authentication/reset/UI-role owners consuming the same facts. Raw names,
initial accounts, resources/password draws and role decisions belong in
Lua; controller dispatch, local observation and atomic publication belong in
C++. No new UX Lua behavior or hardcoded fallback is authorized by this recovery.

### File-target permission

T9a2a adds file_target_allowed() -> boolean to world-security-v4. C++ validates
and captures one SecurityComputer before invoking the selected instance. The
export can read that computer and its ordered systems through the getters above.
It receives no account, route, login, task, file, clock or RNG authority. Descriptor,
publication, RNG and extended-math hosts are unavailable. A wrong return type,
forbidden host, script error, exhausted budget or cancellation retires the
instance without default fallback. Invalid caller inputs reject before invocation.

Default Lua allows targeting unless a type-2 system is enabled and not bypassed.
This matches the firewall check at the start of native FileClick, before row or
selected-task lookup. It does not start/advance tracing or authorize files.list.
The practice replacement deliberately permits targeting through a firewall.
C++ still owns authorization, current bank/FileId/memory identity, task lifetime,
target dispatch and the localized denial dialog. No Lua UI host is introduced.
T9a2b connects this query to the C++ file-server page and checked target handoff.

Base 0.110.0/runtime v110 retire world-security-v3. Replacements must declare the
new feature and all five exports. Current examples pin base 0.113.0. The File
Copier and file-mission additions leave the security API unchanged. The v110 checkpoint had
twelve providers. Security state_schema stays null. Body 6 and saved fields
do not change; older
standalone saves reopen under the active rules without inspection writes.
[The evidence](evidence/file-server.md#t9a2a-selected-file-target-permission)
records the native predicate and its limits. This stateless query does not close
L3 recurring gameplay or the full tutorial.

### Authorized remote file server

T9a2b's [FileServerPage](../src/app/file_server_page.h) opens from the real test
machine menu only with a current files.list grant. It projects the existing
host-owned bank in memory order, including free intervals; a null bank is an
explicit unavailable operation. It never regenerates files from a separate UI
list. C++ owns headings, fifteen-row scrolling, current-row targeting, Close to
menu page 2, Escape and catalog presentation. The local panes and shared security
update keep their existing owners. Opening/browsing the page does not stop tracing.

The prepared [session target](../src/game/session_file_target.h) captures the
session, grant epoch/principal/registration, route, security owner/epoch, bank
contents and selected task handle. C++ validates FileId plus interval start;
free space has a null FileId. Commit rechecks those inputs after presentation
preflight. Moves consume the old command; successful/failed commits cannot be
replayed. Row controls are replaced on bank/offset changes, and callbacks retain
a weak page plus its display generation. A stale display refreshes without
consuming a selection. No caption, display index or reused sparse slot is a file
identity. Reconnect with matching account values still invalidates the old page.

The selected world.security permission runs before row/task targeting, including
invalid rows. Firewall refusal preserves task selection and uses the existing
C++ modal. No selected task/row is a no-op. Tutorial and Trace Tracker inherit
empty native bank-target handlers; Password Breaker rejects this object type
before work/RNG/tracing. These supported ignored targets only end selection.
An unmodeled task rejects explicitly, even if its title matches a supported one.
File Copier and its Lua work outcome remain T9b; this is not a copy success API.
Remote access logs remain unsupported, separate from purchase-account logs.

The remote.files catalog family contains title/subtitle, header.filename/size/
encryption/compression, free-space, row.tooltip, close.tooltip, denied.title/body,
name.test-data/random-file/sample-program and size/level templates. size takes
integer size; level takes integer level, both without digit grouping. Zero levels
are omitted. Native filename aliases affect display only. Other canonical file
names display as stored; a general per-file catalog-reference schema remains
future work. English retains native unclipped row glyphs. Translated single
lines are shaped whole and clipped to their columns; long headings can clip,
without truncating UTF-8 or changing target identity.

[Caption provenance](evidence/file-server.md)
and [native evidence](evidence/file-server.md#t9a2b-authorized-page-and-targeting)
record the mapping. This adds no Lua UI host, export, feature, provider or saved
field. Base 0.110.0/runtime v110, twelve providers and body 6 remain unchanged.
Gameplay identity is independent of these new UI catalogs. Public/installed tests
cover default/custom permission, actual bank changes, translated captions,
preparation failures and target lifetimes; platform and physical/listening gates
remain separate.

### Session authority and publication

[SessionSecurity](../src/game/session_security.h) belongs to GameSession. Session
preparation activates the selected rule and describes the saved host set using
the actual bank address. Unavailable descriptions remain explicit. Failed
opening leaves the existing live owner intact; successful replacement/reset
cancels it and invalidates pending commands.

GameSession::prepareSecurity captures the current route, registration, remembered
codes, date, RNG, access epoch and target counters. For every route entry it
parses matching codes and queries the existing selected WorldAuthentication.
The smallest valid Security wins; otherwise the fact is -1. This query publishes
no remote grant and creates no second account table. Two-quote native codes use
the same text as name and password, without the UserID prefill's admin fallback.
The default authority covers initialized Internal Services/test accounts only;
bank and mutable account records remain unsupported.

A prepared command owns the candidate state and RNG. Caught candidates invoke
the selected caught export. Disconnect candidates also evaluate trace teardown
and prepare a home route. GameSession::commitSecurity rechecks captured inputs
and owner epochs before publishing only the RNG, target counters, trace snapshot
and supported connection/grant changes. Discarded, stale, consumed or failed
commands publish none of those fields. Unrelated accepted fields and save
generation are retained. Provider errors retire the selected instance without
fallback; unsupported consequences reject without changing the live world.
No command writes storage implicitly. Connection preparation includes the
selected Connect candidate and account queries. Publication replaces target
state even on a same-route reconnect. An external disconnect clears that binding;
it is not a separate prepareSecurity event. Login preparation includes the
selected login candidate; committing the grant also commits its trigger. The
public standalone login event requires an already accepted grant. A Password
Breaker target stages security against its candidate RNG/codes and publishes
both after view/field and task-removal checks.

Desktop services security after the calendar advances and before pane/task
updates. Positive game speed admits one update; Lua owns its sweep/hop/scan
gates. Pause stops dispatch. A caught outcome is supported only from a world
update; other trigger callbacks must not request caught consequences. An
unavailable target description or unsupported consequence rejects explicitly.
C++ prepares the disconnected page, header and map against the
candidate before committing route, RNG, counters and grant revocation. Failed
destination preparation leaves accepted state and controls intact and reports
failure. Repeated failures are reported once until a successful update. Remote
termination collapses an expanded map and uses the catalog ID
desktop.gateway.disconnected.remote.body. Its English text comes from native
gateway page 2, distinct from manual page 1. Both reveal over 2000 ms and
acknowledge to Links. Closing the tool or its CPU row does not cancel the connection's trace. No tracker task
or tutorial timer is involved.

### Saved counters and transient tracing

HESESS01 body 6 adds required recent_hacks to each host, with exact keys recent,
current_period and previous_period. All three are nonnegative int32. Versions
1..5 decode with zero counters without writes, RNG draws or rule activation.
Normal checked saves write body 6, which older builds reject. Existing files,
logs, codes and their older validation/conversion retain their contracts.

These counters map to native Computer offsets +4/+8/+c. Period names are
structural; rollover and any later consumers need their own recovered rules.
Trace deadlines, monitor scan state and the shared next-update cursor are
transient. Saving keeps them live; restore deliberately disconnects and creates
a fresh owner with no trace. This preserves standalone restore policy rather
than claiming native deadline restoration. The caught counters survive restore.

Provider-state storage and L3 recurring-rule/restart acceptance remain open.
Transient traces plus saved counters do not satisfy that gate. This API retires
world-security-v1/v2, updates active fixture/example pins and adds the remote-
termination catalog entry without changing body-6 records. Rules replacing
security now declare all four exports, including idle. Other legal/account/log
effects remain unsupported; live tracing alone does not complete chapter 2.

### Trace Tracker presentation

T8b3 admits installed canonical Trace_Tracker versions 1..4 through GameSession
and the shared task registry. This C++ observer reads the accepted selected
security snapshot; it does not start/advance tracing, consume game RNG or choose
caught consequences. Custom security providers use this same view unchanged.
Unknown versions remain explicitly unavailable.

TraceTrackerState owns presentation prediction, caption throttling, beep phase
and mute state. Tick observes only while its view is present and the selected
CPU policy supplies work. Pause and zero allocation stop observation; hiding or
closing the observer cannot stop shared tracing. View recreation retains timers
and mute, starts with the native title and repeats the entrance movement.
Save retains live tasks; restore drops the tracker and transient trace, retaining
purchased software. TraceTrackerWindow owns controls, glyph/bitmap preparation,
500-ms movement, clipping and quarter-gain tracebleep.wav requests. A failed
preparation publishes neither caption state nor a beep; dispatch retires a
failed task through the existing registry contract.

The trace-tracker.ui catalog family contains title, task.title, close.tooltip,
audio.tooltip and status.traced/none/begun/progress/imminent/percentage/seconds/
estimate. Percentage takes integer percentage; seconds takes integer seconds;
estimate takes integer seconds and estimate. Templates suppress digit grouping.
English retains native wording; translated single lines are shaped whole and
clipped to the native 100x13 display, which can clip long translations. Canonical
file/task/control/resource identities remain independent of text.
[Evidence](evidence/trace-tracker.md)
records the native mapping. This adds no Lua UX behavior, public host, feature,
runtime/base version or saved field. Base 0.109.0/runtime v109 and body 6 remain
unchanged; catalog changes do not change gameplay identity.

T8b4's installed checks exercise default and custom security through this same
observer with the native direct/prescribed three-relay routes. Caught counters
survive save/reload while transient tasks/tracing drop; actual target credentials
remain usable. [The acceptance record](evidence/connection-tracing.md#t8b4-installed-trace-acceptance)
defines controlled clock/input scope and the remaining mutable-account/log,
physical/listening and full-chapter limits. It adds no API or persistence change.

## Software market contract

T7b2 adds `org.hackerelite.base:software.market` under base 0.104.0/runtime v104,
with software-market-v1, behaviors-v1 and null state_schema. The selected
session-owned SoftwareMarket activates through ContentSet::activate. It freezes
one ordered catalogue during preparation, independently of any shop page.

```text
catalogue() -> nil
purchase(offer: string, version, balance: integer,
         can_place, connection_analysis, lan_view: boolean) -> string
```

Only catalogue can use these declaration hosts; module load and purchase reject
them. Each export uses the declared instruction/heap/host-call limits. The base
allows 1,000,000 instructions, 8 MiB heap and 4,096 host calls per invocation.

| Host | Contract |
| --- | --- |
| product(id, title: string, category: integer, name_id, upgrade: string) -> nil | Up to 256 unique offers and canonical titles. ID is 1..64 ASCII lowercase letters/digits/dots/hyphens. Title is UTF-8, 1..63 bytes, NUL-free. Category is nonnegative int32. name_id resolves as plain provider-authorized text. upgrade is empty for a stored program, or one of HUD_MapShowTrace, HUD_ConnectionAnalysis, HUD_IRC-Client, HUD_LANView. |
| version(offer: string, version, cost, size: integer, description_id: string) -> nil | Existing offer only; 1..1000 version value, unique per offer. Cost 0..INT32_MAX credits, size 0..65536 Gq. Up to 256 versions per offer and 2048 overall. Description resolves as plain provider-authorized text. Preserve declaration order; numeric versions are not row indices. |
| charge_description(id: string) -> nil | Exactly once. Plain provider-authorized catalog ID for the saved charge description. |

Catalogue must declare at least one product and one version per product, then
return one explicit nil. Catalog IDs are nonempty, NUL-free and at most 255
bytes. English resolution validates text ownership during preparation; a view
must still preflight its selected locale/font. No constructor-local callback
references or ContentSet borrow survive declaration. The VM retains its own
program snapshot. The catalogue cannot change during purchases.

purchase receives the captured account balance, actual first-fit memory result
and canonical HUD ownership. It returns exactly one semantic string: purchased,
memory, credits, connection-analysis, lan-view or denied. It cannot mutate files,
accounts, clocks, RNG or UI. Unknown offers/versions reject before rule execution.
Wrong results, script/host/budget errors or observed cancellation retire the
selected instance without default fallback. Default/custom providers use the
same declaration and purchase API.

Default data preserves all [27 products/73 versions](evidence/software-catalogue.json),
prices, categories, description bytes and [failure order](evidence/software-market.md).
Repeated purchases remain allowed. Product upgrades select a supported mechanism
independently of their launcher category; defaults map native category 9 to HUD.
C++ does not own the price table or bypasser/LAN prerequisite decisions. A custom
provider may change prices and eligibility but cannot request invalid placement
or an unsupported negative-balance/fine effect. Overdrafts and multiple/current
accounts remain unimplemented. The [test fixture](../tests/fixtures/rule-packs/org.example.software-market/manifest.json)
changes two prices and owns its saved charge text.

GameSession prepares a move-only SessionSoftwarePurchase only with the current
software.purchase permission and frozen gameplay selection. The preview contains
candidate state, semantic outcome and an optional new FileId. Preparation changes
no live state. Catalogue references last until session reset/republication;
preview pointers last until successful commit, move or destruction. C++ stages
ordinary type-2 Data with full metadata, or idempotent
canonical gateway.upgrades ownership, then the debit and log. First-fit insertion
keeps the existing sparse bank/IDs. Repeated HUD purchases charge/log again without
adding duplicate ownership. Full file/log/upgrade bounds fail without publication.

Commit consumes the handle and rechecks owner, session revision, access epoch,
route/connection, registration, date, account, gateway, active market, content
and current permission. It validates against the live world before no-throw
account/gateway swaps. It does not replace unrelated mail, RNG or save generation.
Cancelled, stale, foreign, consumed or failed candidates cannot charge/install/log.
SoftwareMarketPage preflights presentation before commit. Declines publish
no game-state difference. There is no forced save or UI callback in this API.

HESESS01 body **version 4** adds required account.logs, up to 256 immutable
purchase entries, each `{date:uint32, source:string, owner:string, type:int32,
suspicious:int32, description:SessionText}`. Date is nonzero, source is unknown,
owner nonempty UTF-8 at most 127 bytes, type 1 and suspicious 0. Description is
engine-stamped with the selected software.market target and its authorized ID.
It localizes when read, including after restart. There is no native amount field.
Native data2/data3 are null, and an unedited original equals the visible record;
editing, deletion, sparse log indices and separate modified originals are not
implemented by this subset. Versions 1/2/3 decode with empty logs without rules,
RNG draws, invented history or inspection writes. Current normal saves write version 7.

T7b3's C++ SoftwareMarketPage owns authenticated entry, selection, version and
scroll controls, description/feedback reveals, failure audio and Exit/Escape.
Product names/descriptions use `software.market.product.<offer>.name` and
`.description.v<version>`, with provider authority independent of canonical titles.
The launcher resolves known installed titles through that same selected catalogue;
Tutorial and starting-title aliases remain fallbacks for titles absent from it.
Rules never select a UI flow or callback.

Thirty `software.market.ui.*` catalog IDs cover headers/tooltips, actions,
scrollbar tooltips, semantic feedback and named integer version/cost/size values.
The default wording follows the native page; feedback.denied is authored for the
new API outcome. Catalog contributions can translate this UI independently of
the selected rule. Market rows and action captions keep full UTF-8 values and
clip horizontal overflow. Localized actions widen from 72 to 124 pixels. Details
wrap within the panel and clip vertical overflow, without an invented scrolling
API. Launcher program/version rows widen to measured translated names/suffixes
within the logical screen; text that still cannot fit rejects before publication.

Selection is absolute and survives scrolling offscreen. Descriptions reveal over
2,000 ms; feedback uses UTF-8 byte length times 50 ms and whole-grapheme reveals.
Purchase preflights the full feedback and updated rows before commit; a declined
outcome emits the native quarter-gain failure cue, with no game-state change.
Provider or presentation errors retain accepted state and stop that page's actions;
Exit remains available. No implicit save occurs. Existing Memory, Finance and
launcher consumers read the committed inventory/balance through their own refresh
contracts. Buying a tool does not implement its task. Base/runtime, public API,
record schema and gameplay digest are unchanged by this C++/catalog-only slice.
This stateless one-shot rule does not close L3 recurring gameplay or T5b physical
window/listening acceptance.

## Remote authentication and permissions

`org.hackerelite.base:world.authentication` requires behaviors-v1,
world-authentication-v5 and null state_schema. It exports exactly:

```text
authenticate(address, name, code, registered_name, registered_code: string) -> nil
permits(address: string, name: string, security: integer, operation: string) -> boolean
credential(address, name, registered_name, registered_code: string) -> nil
connection(address, source_address, company, source_company: string,
           running, externally_open: boolean) -> string
```

The game-owned [WorldAuthentication](../src/game/world_authentication.h) activates
the selected provider through ContentSet::activate. GameSession prepares it
before session publication and owns it until replacement/reset. C++ supplies
the actual remote address and current saved profile's registered credentials.
Known-code strings are UI prefill data and never supply the account record.
MS2b1 supplies an owned snapshot of SessionState.companyWorld to the same owner.
The default reads known canonical accounts before considering the initializer's
registered-agent/test-machine adapter. An existing canonical computer with no
matching account denies; it cannot fall back to a fixed address's credentials.
The adapter remains only while initialized_world is unknown and no canonical
computer exists. A prepared phase, including an empty role map, disables that
fallback. There is one selected authentication/credential authority.

Authentication must emit exactly one outcome through these hosts, then return
explicit nil:

```text
grant(name: string, security: integer) -> nil
deny() -> nil
```

grant is available only during authenticate. deny is available during authenticate
or credential. Neither is available during module load, permits or connection.
Names must be nonempty UTF-8, at most 127 bytes, without NUL. Security is an
integer in 0..INT32_MAX. Input strings are UTF-8/NUL-free and bounded by 65536
bytes, with addresses at most 23 bytes. These are engine bounds. Default Lua
preserves native input truncation to 127/63 bytes and semicolon-to-period
sanitization before case-sensitive comparison. It grants the registered agent
level 5 on 128.185.0.8. At 128.185.0.4 the fixed admin/rosebud account receives
level 1; the agent's credentials do not apply there. Ordinary canonical accounts
use their stored passwords/security and the computer's login difficulty.
Bank-password login, mutable account banks and remote login logs remain unsupported.

T8a2's credential query shares the same account function as authentication.
It emits one `credential(name: string, code: string, security: integer,
difficulty: integer) -> nil` or deny(), then returns nil. The query cannot call
grant, and authenticate cannot call credential. The queried name is
UTF-8/NUL-free and at most 127 bytes; its lookup sanitizes semicolons to periods,
as recovered in RecordBank::GetRecordFromName. The returned name retains the
query bytes and is nonempty with the same
bound, code is nonempty UTF-8/NUL-free up to 63 bytes, security is 0..INT32_MAX,
and difficulty is signed-32. Registered inputs retain the authenticate bounds.
The default returns security 5/difficulty 300 for the registered Internal Services
account and security 1/difficulty 30 for test-machine admin/rosebud. Unknown
records deny without retiring the rule. Malformed, missing, duplicate or errored
outcomes retire it; errors omit credentials and never fall back. This component
query creates no grant, discovered code, task target or saved mutation. T8a3
must bind the returned value to live session/connection/field identity before
publication. The unknown-phase initialized account adapter does not support mutable
remote record banks. Known phases use canonical records and role authority below.
world-authentication-v1/v2/v3/v4 are rejected; examples and checks use v5. Existing standalone saves remain structurally compatible
under the current diagnostic-fingerprint policy.

### Initialized authority and known absence

Base 0.159.0/runtime v153 advance authentication to world-authentication-v5 and
security to world-security-v7, retaining all export signatures. The former v4/v6
feature tags reject. There are 34 behaviors/modules, 69 exports, 36 runtime files,
null schemas and 1289 English messages; body 20 is unchanged. Numeric/RNG semantics
are unchanged. The resolved gameplay SHA-256 is
`8e19d8513499a4174814b1790f468f1b5061ab823082bd9ca84e65729fb2355f`.

WorldAuthentication copies initialized_world with its canonical computer/account
snapshot. Its initialized_known and computer_role hosts observe only captured
facts during authenticate/credential/permits/connection, never module load.
computer_type is now available during connection as well; account hosts and
outcome grants remain forbidden there. The target role comes from the selected
address, independently of raw name, display text or TYPE. Role/preparation edits
invalidate cached authority, accepted/pending grants, password scopes and security
observations. Checked flag/password publication replaces the canonical snapshot
while retaining the unchanged role authority. It does not duplicate credentials
or create a mutable role host.

Default Lua still reads the one canonical RecordBank for authentication and tool
credentials. Internal Services' uplink-internal role uses its service thresholds;
uplink-test retains test file/log/console thresholds even when TYPE is zero.
Other initialized roles do not inherit generic TYPE-0 record permissions. This
keeps the registered member at Security 5, the bank customer at 3 and the generated
Internal admin separate. Guest is not a record or remembered account. HasAccount
route observations revalidate saved codes through this same selected authority;
a bank credential string alone creates no grant.

WorldSecurity::describe receives InitializedSecurityFacts with canonical metadata.
Both description preparation and later flag/reset refreshes use the same captured
phase/role. The role is borrowed for that synchronous call, nonempty only with known
preparation and canonical facts, and bounded to 31 UTF-8/NUL-free bytes. Default
Lua emits canonical security when supplied. Otherwise known preparation returns
unavailable, suppressing all legacy fixed-address descriptions. Only an unknown
phase can use the existing read-only adapters. Trace/caught/RNG rules are unchanged.

Security reset snapshots now include initialized role strings and canonical bank
IDs. Default resets for the six fixed computers re-enable without rotating
admin/member/customer credentials, consuming password RNG or reporting lost-login. Changed flags,
derived descriptions/trace and authentication publish through the existing checked
transaction, preserving RecordBank addresses/IDs and valid grants. Selected custom
reset rules may distinguish roles and choose different outcomes through the same
hosts. Account, finance, files and scheduling retain their existing owners.

This records the MS8d3b2c1 core authority/publication integration. The subsequent
[opening and local tool integration](#initialized-opening-and-local-tool-routing)
activates these facts and routes the C++ pages. [Core native mapping and checks](evidence/initialized-computers.md#ms8d3b2c1-core-initialized-authority)
remain distinct from full saved Desktop acceptance.

### Initialized opening and local tool routing

Base 0.160.0/runtime v154 advance security to world-security-v8 for the singleton
local evaluation input. Authentication remains v5. Provider/module/export/runtime
file counts, null schemas, body 20 and 1289 English messages are unchanged. The
resolved gameplay SHA-256 is
`b0e2b77ea77be489d273c364d30086380b994c53d8232941bd7b25aff21a11af`.

prepareSession now prepares initialized facts after ordinary company, population
and social preparation when supplied the application's world source. Creation
passes new_world=true; restoring a missing phase passes false, preserving unknown
historical Created fields. Known phases skip selected activation/resources. All
preparation remains a copied candidate; later failure writes nothing and does not
publish a partial opening. Tools without a world source may retain an unknown
phase. A selected empty initializer remains known-empty without default fallback.

C++ binds Internal Services/test/public controllers through saved roles. Internal
Services board, Contact, Help, software-market and gateway-catalogue domain guards
use that same service binding. Known absence suppresses fixed-address dispatch;
only unknown phases retain the old routing. Help button identities use the live
address. This binding chooses a controller, while selected authentication still
owns operation permissions. Physical gateway files/hardware and financial accounts
retain their separate owners.

GameSession::securityComputer observes a disconnected canonical local computer
only for the known gateway role at the sole localhost route, with live matching
authentication and security authority. It creates no remote connection. Checked
local disables use the existing canonical flag/description/authentication transaction
and the one-entry security evaluation context. Local results may change RNG or
next_update, but must leave remote trace/monitor state quiescent, with no caught
outcome and zero remaining time. Invalid local outcomes reject before publication;
they are not discarded or replaced by another rule. Default local action zero
leaves those fields and RNG unchanged. Default zero-system work reaches Success
through the same two admitted task phases and real C++ window.

[Evidence and checks](evidence/initialized-computers.md#ms8d3b2c2-role-routing-local-tool-and-opening)
cover local default/custom work, real flags, built-in remote work, relocated Help
and missing/known opening. Supported default/custom Desktop continuation now
passes below, including public bank/InterNIC entry, full tool continuation and
remaining unknown/empty role UI outcomes.

### Initialized service UI acceptance

MS8d3b2c3a checks selected initialized metadata, real local/public/test/Internal
Proxy windows, canonical member/test login and password discovery, exposed versus
unexposed disconnect, repeated default/custom reset policy and fresh-process UI
continuation. The custom initializer changes raw metadata, password resource path
and initial test credentials. Its recurring reset changes test credentials with
session RNG, enables Internal systems, keeps disconnect a no-op and recurs every
four hours. These are deliberate custom outcomes through the public APIs.

Synthetic fixtures install tools and provide discovered relays. Internal work uses
forty actual map relays, normal game time and native budgets/trace semantics.
Fixed Internal/customer banks retain addresses, IDs and credentials. Fresh-process
checks compare the whole saved record and three recurring-boundary hashes,
including RNG and ordered events, while changed broken initialization stays inactive.
Continued UI work rejects stale selected credentials, discovers current ones and
retains canonical service permissions. Saved bytes/timestamps remain unchanged.

Bank Finance entry retains its canonical Go setup/cancel check. Public bank map
entry and InterNIC pages use the [entry controller](#public-bank-and-internic-entry).
MS8d3b2c3c now completes their actual tool/window, exposed/unexposed disconnect,
recurring reset and fresh-process paths. Bank titles display the Lua-owned raw
company name, and public callbacks remain live after Proxy flag publication.
Three complete recurring-record comparisons include both bank and Internal work.
An additional fresh process reselects a bank-only two-hour reset rule and checks
two recurring UI continuations, preserving saved initialization under an erroring
provider. Save bytes/timestamps remain unchanged.

The public-entry check separately saves/restores unknown and known-empty roles.
Known-empty preparation skips changed initialization/resources and suppresses old
public destinations. Unknown preparation without a world source retains read-only
compatibility; mutable tool work rejects with feedback and retirement. Supplying
the selected source prepares missing canonical facts without inventing historical
Created values. No VM/export/schema/catalog or save-body changes accompany these
acceptance extensions. [Earlier supported-target checks](evidence/initialized-computers.md#ms8d3b2c3a-supported-initialized-ui-and-recurrence)
and [bank/InterNIC continuation](evidence/initialized-computers.md#ms8d3b2c3c-bank-and-internic-continuation)
close the supported initialized-target gate. Unimplemented bank destinations,
InterNIC search/admin, PasswordScreen secrets and social UI remain separate.

### Bank customer UserID difficulty

Base 0.161.0 corrects the default initialized player bank's login_difficulty to
100. GeneratePublicBankServer 0x08157500 sets customer UserIDScreen 2 to that value,
separately from its generated admin PasswordScreen 13 at difficulty 300. This is
Lua initial metadata in world.initialized-computers. C++ observes it through the
same canonical credential query; it adds no difficulty override or fallback.

Known preparation and already canonical computers remain unchanged. Older saved
zero values, custom values, records/IDs, credentials, systems, RNG and schedules
are preserved. Missing banks receive 100; custom initializers can choose another
value through the existing declarations. No generic bank entry controller or
PasswordScreen secret is added. Runtime v154, all API features/signatures, body 20,
provider/export/file counts, null schemas and English messages are unchanged.
The resolved gameplay SHA-256 is
`36073883fde487cab6a85c8f36022cee339db5ef7036d805a21e5a763c0e9440`.
[Native evidence and checks](evidence/initialized-computers.md#bank-customer-userid-correction).

### Public bank and InterNIC entry

PublicServicePage is a C++ UI owner for the bank's public menu and InterNIC's
welcome/menu. Desktop selects these controllers by initialized role, preserving
fixed-address compatibility only for unknown preparation. Known absence suppresses
that fallback. Selected world.authentication connection admission remains in force.
Entry adds no Guest record, authentication grant or financial identity.

The bank title formats the canonical computer.company through
org.hackerelite.base:public-service.bank.title with company:string. Lua supplies
that raw name through the existing initialized-computer API. Unknown legacy
computers use the host's existing owner text. The controller never infers a company
from its displayed caption. The ordinary company generator's name-token sources
also remain selected Lua policy.

Nineteen catalog IDs under public-service.internic and public-service.bank add
welcome/menu captions and tooltips. English inventory is now 1308. C++ owns reveal,
row motion, icon hover art, Return/OK navigation and callback/dialog lifetime.
Connection and page publication preflight text/images/rendering before retiring
the old view. Bank About/Create/Manage/Admin and InterNIC Browse/Admin destinations
give explicit unavailable feedback and retain the public page. Finance retains
its separate owned-account route. Full bank/InterNIC task/reset/reopen acceptance
now passes through the preceding initialized-service checks.

This UI/catalog slice adds no Lua behavior, host, feature, state schema or saved
fact. Base 0.161.0/runtime v154, 34 modules/behaviors, 69 exports, 36 runtime files,
body 20 and the preceding gameplay SHA-256 are unchanged. The
[entry check](../tests/public_service_entry.py) covers selected names/text/admission,
role relocation/absence, actual map/link routes, stale callbacks, cancellation,
preparation rollback and menu pixels. Optional --retail reads local assets on the
macOS host. [Native mapping and limits](evidence/initialized-computers.md#public-bank-and-internic-entry).

### Connection admission

Base 0.129.0/runtime v128 add connection to authentication-v4, retaining nineteen
behaviors and adding the forty-first export. It receives the target and immediate
preceding route address, their raw canonical company identities, and the target's
running/externally-open facts. Missing canonical companies are empty strings;
initialized targets without canonical facts receive true for both flags. No
caption is treated as an owner. Raw ownership of initialized adapter hosts is
not modeled by this API yet; they cannot establish company trust for a canonical
private target. The default ordinary population uses canonical public hosts for
such routes.

The selected rule returns exactly `allowed`, `offline` or `private`. These are
semantic outcomes, not screen names. Default Lua checks running first, then denies
an externally closed target unless the preceding computer's company matches
exactly. Intermediate hops' running/external flags are not admission checks.
No RNG, clock or account observations are available to this export. Custom
providers can replace the decision from the same facts. Invalid output, forbidden
host use, provider failure or cancellation retires the owner without fallback.

GameSession prepares connection security first, then admission, matching the
native Connect/RunNewLocation order. It stages the final route as either the
requested route or the single local gateway. Commit revalidates the captured
security/account/world facts, applies prepared security effects and retires a
rejected connection's transient security binding. Explicit disconnect does not
invoke admission and remains available after a rule failure. A rejected candidate
never creates an active principal or a briefly visible connected target.

Desktop preflights the final header/map and native gateway error screen before
publication. Offline and private outcomes use recovered MessageScreen text,
two-second UTF-8 caption reveal and mouse/Enter return to gateway links. The
catalog IDs are `desktop.gateway.connection.offline.{title,subtitle,body}` and
`desktop.gateway.connection.private.{title,subtitle,body}`. C++ owns those screens,
controls and timing. Screen preparation failure keeps the preceding UI/model.
This supplies connection restrictions for initialized and ordinary type-2
target routes. C++ presents the accepted canonical target as described below.

### Ordinary target interface

Base 0.130.0 adds the C++ type-2 target controller mapping and English captions.
Runtime v128, authentication-v4/security-v5, nineteen behaviors/forty-one exports
and saved body 10 are unchanged. No Lua UX behavior or presentation host is added.

Desktop and RemoteComputer select a canonical type-2 computer before considering
initialized IP adapters. Other canonical types do not acquire a type-2 screen
through an address match. Public type-1 computers can be route hops; their own
public/company-info screens are not implemented yet. Display names and raw company
identities do not select capabilities.

An accepted type-2 connection opens UserID directly with the canonical company
title and Log in subtitle. The selected credential/authentication/permission
owner remains authoritative. Password Breaker uses the same C++ field targeting,
work and discovery flow. Successful login preflights a four-entry menu before
publishing the grant. File Server, View records, View links and Admin retain native
page identities 2/4/6/7 and 250/500/750/1000ms row arrivals. Selected denial dims
an entry and removes its callbacks. Record/link/admin page mechanics remain
unsupported and show explicit unavailable feedback when an allowed entry is used.

File Server reuses the actual SessionHost FileBank, row generation, firewall/tool
permissions, File Copier and Memory placement. Its company title, File server
subtitle and Close-to-page-1 identity replace the test-machine adapter's headers
and next page. Test-file display aliases apply only to the initialized test
screen; an ordinary file with the same raw title keeps its own name. Return and
disconnect preserve the existing grant/route/cancellation checks. Missing banks
or failed text/renderer preparation retain the preceding page and world state.

C++ owns `remote.company.title` with a named company string, the UserID/menu/file
subtitles, menu labels/tooltips and unavailable/denied messages in the English
catalog. Lua owns the raw company name and stored account/security facts. The
[native and source mapping](evidence/ordinary-missions.md#ordinary-target-interface)
records delivered scope and the generated-target UI/copy check.

### Canonical account observations

Base 0.128.0/runtime v127 advance authentication to v3 and security to v5. Exports
and saved body 10 are unchanged. GameSession captures canonical company/computer
facts when preparing its rule owners. Known facts, including empty account/system
lists, are explicit data. They do not trigger an initializer fallback.

| Authentication host | Scope and result |
| --- | --- |
| computer_type() -> integer | All four exports; stored target type, or -1 when no canonical computer was supplied for this address. |
| initialized_known() -> boolean; computer_role() -> string | All four exports; captured initialized preparation and target role. Empty role means unknown or known absence, distinguished by initialized_known. Role strings use the six stored identities. No account or mutation capability. |
| account_count() -> integer | authenticate or credential; count of canonical accounts, zero for an absent record. |
| account_name(index), account_code(index: integer) -> string | authenticate or credential; raw name/password at a zero-based checked index. |
| account_security(index: integer) -> integer | authenticate or credential; that account's nonnegative security level. |
| login_difficulty() -> integer | authenticate or credential with a known canonical computer; its stored UserID difficulty. |

The snapshot is owned C++ data, not mutable provider state. Inputs are validated
before activation, and scripts receive no pointers or container mutation API.
Permission calls cannot read passwords or use grant/deny. Default authentication
and credential lookup share the canonical account function, including native
semicolon sanitization; credential results retain the requested name for known
code identity. C++ wraps provider errors without entered or stored credentials.
Invalid indices/phases, malformed results or provider errors retire the owner
without publishing or falling back.

The same selected account authority validates remembered codes for every route
entry and chooses the lowest valid security level. Password Breaker uses the
stored password/security/difficulty; its progress, RNG, discovery and login remain
separate checked operations. Security describe receives a copied SecurityComputer
for known canonical hosts. The default preserves its type/speed/action/ordered
systems; custom rules can return different valid descriptions or unavailable.
No secret is passed to the security rule. Its existing trace, monitor and firewall
permission mechanisms consume the accepted description.

External mutation of these facts invalidates current opened rule owners. Connected-target
preparation, login and security publication require the captured canonical facts.
Changed facts invalidate access/password work; disconnect remains available.
Restore prepares fresh owners from the saved facts.
The [checked system publication](#checked-system-disable-publication) below can
update flag authority without discarding unchanged credentials or valid access.
There is no live account or metadata editing API yet. Private/offline connection
outcomes and their C++ screens are implemented. Ordinary C++ destination routing
and type-2 target UI are implemented. Native warning-mail,
code-change/fine/legal effects for caught actions beyond 0/1 remain unsupported;
canonical action values are preserved rather than weakened to disconnect-only.

Default permits uses the native menu thresholds for these semantic game
operations. C++ passes canonical values from RemoteOperation, not translated
captions or control IDs.

| Operation | Maximum permitted level |
| --- | --- |
| news.read, missions.list, software.purchase, hardware.purchase | 10 |
| gateway.exchange, rankings.read, help.read | 10 |
| host.admin | 1 |
| files.list, logs.read, console.open (test machine only) | 10 |
| files.list, records.read, links.list (ordinary type-2 internal services) | 10 |
| logs.read, console.open (ordinary type-2 internal services) | 1 |

host.admin also uses level 1 on ordinary type-2 internal services. Uplink's
news/mission/purchase/gateway/rank/help operations remain specific to Uplink
Internal Services. Host identity is part of the decision; a level-1 principal
alone grants no operation on another host. Permission calls remain queries,
not game progression.

Permission is not successful execution. T7b implements software purchases;
other destination mechanics remain separate work. Their future validated backend operations must enforce
permission themselves; dimming a menu is not that authority.

GameSession::prepareAuthentication returns a move-only accepted outcome, or
no value on denial. It changes no live rights/world/storage. Commit checks the
owner, session revision, access epoch, complete route, connection, account
snapshot and active provider, then publishes once. The session outlives its
preparations. Another grant supersedes old preparations. Denial retains a
valid same-connection grant. Provider/type/budget/duplicate/missing outcome
failures publish nothing, latch the context and revoke effective access with
diagnostics naming the selected provider without its exception text or entered
credentials. There is no fallback.

Every runtime connection publication uses prepareConnection/commitConnection.
It validates the route and rechecks its source before one swap. Successful
publication revokes access and advances the epoch, including same-route
reconnects. Failed/stale/foreign/consumed publications preserve the live state.
Mutable SessionState remains a legacy C++/fixture interface; connection writers
must use this publication API. Observed profile/host/route changes invalidate
grants too. Arbitrary unobserved mutation and restoration of raw C++ fields is
outside this API contract.

remotePrincipal is absent for Guest. permitsRemote requires a current committed
principal. Save preserves live access; successful restore disconnects and starts
with none, following the existing standalone restore policy. Failed restore or
logoff preserves it. Successful logoff/reset destroys it. No principal, epoch,
candidate or authentication VM is serialized. Native security serialization is
not claimed. Existing supported saves retain their field layout and reopen
with fresh selected rules; saved gameplay metadata remains diagnostic.

Base 0.100.0/runtime v100 version the new binding. The
[custom test fixture](../tests/fixtures/rule-packs/org.example.authentication/manifest.json)
deliberately grants level 8 and rejects hardware purchasing through the same
public API. It is transient authentication policy, not L3 recurring saved-game
acceptance. The [contract](../tests/world_authentication.py) checks native default
vectors separately from custom rules, publication, failure and save/restore.
[Evidence](evidence/internal-services-entry.md) records the native mapping and
remaining record-bank, log and trace work. No UI flow, widget or presentation
host is added.

### Internal Services presentation

T6a3 connects the existing world.authentication API to the C++
[RemoteComputerPage](../src/app/remote_computer.h). No rule, export, host,
feature or saved field is added. Base 0.100.0/runtime v100, its nine providers
and gameplay digest stay fixed. The 34 new `remote.internal.*` catalog IDs own
UserID/menu headings, labels, tooltips and feedback. The named string argument
`code` in `remote.internal.userid.known-code` is literal saved prefill data.
Changing that caption, including its quotes, does not change parsing or login.

Known-code clicks retain the native two-quote admin and four-quote name/code
branches. Other quote counts leave fields alone. They animate whole graphemes
at 50 ms each, without an authentication call or forced focus. Proceed/Return
submits the current visible fields, bounded to 127/63 bytes without splitting
graphemes. It does not finish pending prefill. A denied login reveals the
native failure caption; an accepted grant and its menu publish together after
all fallible presentation work. The login cue publishes only on success.

GameSession::permitsRemote(prepared, operation) evaluates a current unpublished
grant for menu preparation. Stale, foreign or inactive values reject. This is
permission preview, not live access. The operation-only overload still requires
a committed grant, and future backend actions must enforce it themselves.
Permission queries may repeat during preflight and operation checks; providers
must not treat query count as gameplay progression.
The menu displays the eight recovered rows; denied choices have no callbacks.
Allowed choices currently show page-unavailable feedback. Permission failure
does not invoke a fallback or publish a grant.

Reference English retains retail UserID/Proceed art. Translated panel labels use
a 340-pixel C++ panel and plain button rendering; the 148×15 fields keep their
native positions. Other text uses the existing shaping/fallback rules. Known
codes clip horizontally rather than rejecting an otherwise valid long code.
The [evidence record](evidence/internal-services-entry.md#userid-and-main-menu-route)
maps native callbacks, clocks, art and explicit adaptations. Tool targeting,
login logs, administrator records/traces and later destination pages remain
separate work. Neither these transient permissions nor translated UI close L3.

### Test-machine presentation

T6b extends the same C++ RemoteComputerPage to the test machine. Real saved-link
and bounced-map routes first publish its native welcome page. Start the test or
Return reaches an empty UserID form, without authentication or fabricated known
codes. The welcome text reveals over two seconds and can be advanced earlier.
Native form behavior and connection-scoped grants are shared with Internal
Services; no Lua navigation or presentation host is added.

The fixed default account and permission thresholds live in selected
world.authentication. The custom example instead accepts tester/practice at
level 7, permits files/console and denies logs. Both use the same C++ form/menu,
credential validation and grant publication. The three menu arrivals are
333/666/999 ms. Empty native tooltips remain empty. Allowed choices report
unimplemented destinations until their actual mechanics land.

Twelve `remote.test.*` IDs own the host-specific welcome, subtitles, menu labels
and failure feedback. The common form retains its existing catalog IDs. Default
gameplay selection changes under v101; catalogs do not enter that digest. No
saved field or state schema is added. Current rules reopen existing saves with
the existing diagnostic-fingerprint policy. Native admin login's log write and
trace initiation are recorded dependencies, still unimplemented alongside trace
progression and the remote pages. [Evidence](evidence/test-machine-entry.md)
maps these limits and the C++/Lua owners.

## Gateway file-bank contract

T7a2 implements the gateway portion of the [native bank contract](evidence/file-banks.md).
T7a3 introduced **session-initialize-v3** under base 0.103.0/runtime v103;
[the current v5 contract](#canonical-computer-names) also requires message_sender and computer_name.
The old software host and v1/v2 feature declarations are rejected. There is one
mutable inventory per bank. The existing initializer owns initialize, deliver and
initialize_files() -> nil; the [file phase](#remote-banks-and-one-time-file-initialization)
below supplies remote data without rerunning the world initializer.

The selected `org.hackerelite.base:session.initialize` now receives:

```text
gateway_file(title: string, type, size, encrypted, compressed: integer,
             version: number, software_type, memory_start: integer) -> nil
```

This host is valid only during initialize, after hardware has declared capacity.
It inserts an owned value into the first sparse hole and checks placement before
publication. Title is a canonical UTF-8 identity of 1..63 bytes, never translated
for matching. Type, encryption, compression and software_type are nonnegative
int32 values. Size is 0..65536, version finite in (0,1000] converted to binary32,
and memory_start a nonnegative int32. The normal nonzero-size placement must fit
free memory; zero-size values occupy no slots. A failed insert fails the complete
candidate without a default-provider fallback. C++ bounds are 256 sparse entries
and 65536 memory slots; native array limits differ.

Lua owns initial metadata/categories and later gameplay transformations. C++ owns
bank-local instance IDs, the sparse table, slot-to-index map, checked placement,
copy ownership and atomic session publication. IDs survive saves and deletion
never reuses them. Consumers must also validate their owning session/bank; an ID
alone is not a global reference. Native randomized insertion and relayout remain
separate unimplemented policy/RNG contracts. Ordinary insertion does not grow
capacity. Formatted is saved history and stays true after a later insertion.

Memory resolves slots and native type colors. The launcher scans type-2 values
and stored categories in file-entry order, preserving first-title order and the
strictly greatest version. The known three software captions retain catalog
keys desktop.software.program.file_copier, program.file_deleter and
program.tutorial in the base namespace. Additional program titles display their
canonical value; a general catalog-backed label mapping is not added here.
Composer menus include duplicate titles in file-entry order. A click searches
the current bank for its first exact canonical title and copies all metadata.
No match preserves the preceding attachment.

HESESS01 body version 2 introduced gateway.files; current version 7 retains
that gateway/draft schema and adds remote state below:

```text
files = {entries: [null | {id: uint64, data: FileData}],
         memory: [int32], formatted: boolean, next_id: uint64}
FileData = {title: string, type, size, encrypted, compressed: int32,
            version: exact binary32 JSON number, software_type: int32}
draft.attachment = null | FileData
```

Memory uses -1 for a free slot or a live entry index. Entries include trailing
holes. IDs are nonzero, unique within the bank and less than next_id; zero or
exhausted counters cannot issue a reused ID. Restoration rejects missing,
fragmented or excess slot mappings, invalid IDs and narrowing metadata. The
memory-map length must equal installed gateway capacity. Draft attachment data
owns its value independently of inventory. Persisting it is a standalone
extension; native Message Save/Load omit attached Data.

Version-1 standalone records remain readable without filesystem writes, rule
execution, RNG draws or delivery. The converter preserves valid titles,
binary32 versions and occupied slots, assigning entry order/IDs by ascending old
slot order because historical native indices were not stored. Missing metadata
becomes type 2, encryption/compression 0, category 1 for File_Copier/File_Deleter,
10 for Tutorial and explicitly unknown 0 otherwise. A valid occupied attachment
slot becomes a copy; unused in-range slots become null. Invalid old fields reject.
A normal checked save now writes version 7. Older engines reject that new format.

Storage alone does not prove playable mission completion. The
[generated academic journey](evidence/academic-records.md#ms8c5c-paid-academic-journey)
supplies the later UI/payment/restart check for that family.

## Remote banks and one-time file initialization

T7a3 extends the existing selected session.initialize provider, rather than
introducing a second starting-content rule. The current session-initialize-v6
requires null state_schema, initialize/deliver/initialize_files() -> nil and the
host-free [message_sender](#raw-sender-facts) and [computer_name](#canonical-computer-names) queries. Update earlier replacement
manifests and implement initialize_files when moving from v2. No compatibility host or default
fallback is provided for failed custom content.

A new session runs its existing world/date/delivery phases, then initialize_files
in a fresh VM. It must not depend on locals from initialize/deliver. This VM has
only these hosts, with no general world-generation, credential, date or RNG hosts:

| Host | Contract |
| --- | --- |
| has_host(address: string) -> boolean | Read canonical host existence in the candidate. No host is created. |
| remote_bank(address: string, capacity: integer) -> boolean | Known non-gateway host only, capacity 0..65536. Create a missing bank and return true. Return false without changing an existing bank, including an empty or differently sized one. |
| remote_file(address, title: string, type, size, encrypted, compressed: integer, version: number, software_type, memory_start: integer) -> nil | Add only to a bank created by this invocation. The gateway FileData bounds apply. -1 requests first-fit placement; otherwise memory_start is a nonnegative int32. Placement cannot grow capacity. Missing, existing or invalid bank/placement requests fail the complete candidate. |

Default Lua checks has_host before declaring the test machine's bank. It skips
a host absent from an older custom world, without recreating a computer or
rerunning world generation. The default bank has 20 units and three files in
native order: Uplink test data, Random file and Sample program. Their exact
metadata and automatic slots 0,6,9 are in [the evidence](evidence/file-banks.md).
A custom provider uses the same API to choose other definitions, a zero-capacity
empty bank or no bank at all. These are one-time world definitions, not a live
file-manipulation or mission API.

T9a1's C++ file-server row projection reads this owned memory map, including
free intervals and stable bank-local FileIds. It does not add a Lua UI provider,
host, catalog, feature, runtime version or saved field. Row order is presentation;
selected initialization still owns the file definitions. T9a2b presents and
targets that bank through the selected T9a2a firewall query.
[The native mapping](evidence/file-server.md)
records which target decisions need game rules and which checks belong to C++.

HESESS01 body **version 3** adds required state.remote_files_initialized:boolean
and a required nullable files field on each host. A present bank uses the same
entries/memory/formatted/next_id schema as gateway.files. Localhost must keep
files null because its gateway owns that bank. IDs are bank-local, qualified by
the owning host and session; matching numbers in two banks are not one identity.
A null remote bank means unmodeled/absent data, not an empty initialized bank.

The engine marks remote_files_initialized only after successful candidate
validation. True prevents reactivation even when a custom provider deliberately
left a bank null or empty. False may coexist with existing banks during upgrade;
the host API protects those banks and permits additions only to missing ones.
This is engine-owned initialization state, not serialized Lua locals/provider
state. Translation-only changes do not alter it or gameplay identity.

Version-1/2 records decode structurally with null remote banks and the marker
false. The codec/storage --load inspector activates no rules and writes nothing.
GameSession preparation calls only initialize_files for a pending world, before
publishing it. It preserves RNG/date, generation, profile, account, messages,
missions and all existing banks, including holes, capacity and deleted/empty
state. initialize, the date rule and deliver do not run. Failed preparation or
cancellation leaves live owners and stored records intact. The existing stale-
snapshot and generation checks still protect publication. No upgrade save is
forced; normal autosave/explicit save writes version 7.

Once initialized, replacing content does not refill or resize those banks. A
future content-state migration needs an explicit operation. Required provider
failures are errors, never reasons to call a default rule. The remote file server,
remote credentials/logs, file-transfer tasks and randomized placement remain
separate work. Persistent recurring gameplay and L3 acceptance remain open.

## Session-owned transient tasks

T3a3a's [TaskRegistry](../src/game/task_registry.h) consumes the CPU and Tutorial
contracts below. It adds no Lua export, host, rule or persistent state schema.
Base 0.97.0/runtime v97 and all eight existing scripts stay fixed. That slice retained v97 save compatibility. Translation-only contributions keep gameplay identity.

GameSession prepares the empty registry before publication. Failed preparation,
save, logoff or publication keeps live tasks. Successful restore/replacement,
reset/logoff and destruction cancel them all. Ordinary save leaves priorities,
work and independent Tutorial cursors running. No task/clock/handle/VM is saved;
relaunch starts a fresh rule. Selected content must outlive its Tutorial contexts.

C++ handles contain a registry identity and increasing instance number, never
Lua pointers or list indices. Duplicate names remain distinct; first-name lookup
uses current order. Add/remove/priority changes publish complete selected-policy
outcomes. Stale/foreign handles cannot affect another instance. Selection follows
launch and explicit valid selection; removing that instance clears it.
Generic C++ admission requires a nonempty canonical ASCII title of at most
63 bytes without whitespace and a finite version in (0,1000], matching the
supported session-software domain. These are engine bounds, not native caps.

Dispatch samples a monotonic uint32 clock, asks selected cycle once, then visits
the live list in increasing index order. Each task gets current priority/work
inputs immediately before selected work. C++ publishes accumulated work before
one callback and the remainder only if that handle survives. Removal can skip
an entry shifted behind the current index; appending can run a new entry later
in the same cycle. Entries remain alive through their own callback even after
removal/reset. The count bound also bounds traversal. Update cannot reenter.

After one due dispatch, including an empty list, C++ samples time again and
consumes the shared timestamp. It preserves elapsed time through pause and uint32
wrap, saturates the input interval and rebases ambiguous backward/half-range
jumps. Lua still chooses cadence, rate and pause behavior. A task callback error
removes that task and reports once; already completed callbacks stay committed,
and survivors resume at the next due cycle. CPU-provider failure freezes the
registry without fallback. A failed post-dispatch clock sample also freezes it
so completed callbacks cannot replay.
Tutorial intents and new launches reject while that registry is inactive.

GameSession's direct Tutorial launch preserves Script43's lack of an installed
file check. Software-menu admission checks the live canonical title and finite
exact float version before dispatch; unsupported tools remain unavailable.
Tutorial ignores work units and updates once with current typed pane/map and real
session message/mission observations. UI intents cannot call Tick. There are no
new task mutation, widget or clock hosts in Lua.

[The registry contract](../tests/task_registry.py) checks actual default/custom
dispatch, callback mutation/lifetime, time, selected failures and session
save/load teardown. [Evidence](evidence/task-registry.md) records the native
mapping. Desktop clock/observation wiring, CPU-column/view/target lifecycle and
the visible daemon remain T3a3b/T3b. These transient checks do not satisfy L3's
durable recurring-gameplay/restart requirement.

## Remembered-code storage

T8a3a adds the C++ [remembered-code mechanism](../src/game/access_codes.h) and
[its native evidence](evidence/access-codes.md). Lua decides when a discovery
occurs; SessionState::rememberCode operates on a prepared world candidate and
performs no authentication, RNG consumption or disk write. T8a3b uses this on a
prepared candidate when the selected cracking rule completes. It is not a new
Lua behavior or direct world-write host.

The player's bank can hold multiple codes per host. Exact host/value duplicates
are unchanged. Two- or four-quote values use the first quoted field as their
storage key; matching host/key replaces the old entry by erase/append. Other
values append as opaque data. Labels do not define the key. A password-only
value's key is its password, while UserID prefill separately supplies admin.
No escaping is invented; extra apostrophes can make a value unparseable.
New insertions and protocol construction require UTF-8/NUL-free values up to
127 bytes. A full 256-entry bank permits duplicates/replacements, but rejects an
additional entry without mutation. Persisted legacy values retain their 128-byte
bound. Keys and protocol bytes are independent of translated captions.

HESESS01 body version 5 keeps address/value entries and expands their collection
validity. The player bank rejects duplicate values and colliding parsed keys;
message bundles permit distinct updates to the same key, with delivery still
unimplemented. Versions 1–4 retain their original per-host uniqueness checks
when decoded. Read/open converts in memory without writes; normal save writes
version 5. Base 0.106.0/runtime v106 record expanded initialization output validity.
Host signatures, Lua sources, eleven providers and null state schemas stay fixed.
Initialization's existing code(address, role) host can now declare distinct
account/agent keys for one host. Exact duplicate definitions still fail candidate
validation; this host is not GiveCode. message_link(..., true) still attaches the
first declared matching-host value. Remembered values never create account records.
Existing agents reopen with the selected content under the diagnostic-fingerprint
policy. The UserID controller shares the quote parser and preserves independent
row values; its existing viewport bound remains, with no new scrolling.

## Password Breaker rule

T8a2 adds `org.hackerelite.base:tasks.password-breaker`, requiring behaviors-v1,
password-breaker-v1 and null state_schema under base 0.105.0/runtime v105.
[PasswordBreakerRule](../src/game/password_breaker.h) activates the selected
provider through ContentSet::activate. T8a3b consumes candidates through the live
C++ task owner described below; T8a4 connects its C++ window/target click route.

```text
target(secret: string, difficulty: integer, security: integer, locked: integer) -> nil
advance(secret: string, nominal: integer, threshold: integer, counter: integer,
        locked: integer, guess: string, work: integer, visible: boolean,
        target_alive: boolean) -> nil
```

C++ supplies captured account data and accepted progress. secret is nonempty,
NUL-free UTF-8 up to 63 bytes. difficulty, nominal, threshold and counter are
signed-32 values; security is nonnegative signed-32; locked is 0..63. The cursor
can exceed a new shorter secret after retargeting. guess is a NUL-free byte buffer
of exactly the secret's byte length. It can contain partial UTF-8 while native
byte work runs; it is not a caption or a saved text value. The future C++ view
must project complete graphemes. A complete outcome reveals the captured secret,
even when retargeting left the working guess with an unrevealed prefix.

The exports return explicit nil after exactly one outcome:

```text
publish(nominal: integer, threshold: integer, counter: integer, locked: integer,
        guess: string, status: string, locked_events: integer) -> nil
random31() -> integer
```

Status is active, idle, complete or retired. locked_events is 0..63, for C++ to
present character-lock cues after publication. No host grants access, changes
world state, targets controls, presents UI or plays audio. random31 consumes one
inclusive 0..INT32_MAX draw from a private SessionRandom copy. The accepted result
contains candidate progress and RNG state; evaluating or discarding it does not
mutate caller inputs. SessionRandom preserves the existing saved RNG sequence,
not native libc rand's sequence. The default preserves native draw order/count.

advance accepts nonnegative signed-32 work. C++ transports it in consecutive
quanta of at most 128, with fresh numeric scratch/VM budgets each time and no
other task interleaving. It stops on idle/complete/retired and aggregates lock
counts across the evaluation. The default declares 1,000,000 instructions,
32,768 host calls and an 8 MiB heap per invocation. Remaining work is never
silently dropped on an active outcome. Provider state must be in the supplied
progress/outcome values; call partitioning is not a game clock. VM locals are
transient, not serialized or rolled back. A failed quantum discards the entire
candidate and retires that context. A caller abandoning publication after a
custom provider ran must retire that context before retrying.

The rule receives the CPU context's ten extended numeric hosts plus
`ext_store_float(value: integer) -> number`, a direct nearest-even binary32 store
returned as an exact double. Scratch IDs follow the same per-invocation bounds
and cannot cross calls or quanta. These hosts are inactive during module load.
Overflow, invalid handles, malformed/duplicate/missing outcomes, provider errors,
budget exhaustion and observed cancellation retire the rule without fallback.
Diagnostics omit secret/guess values and provider exception text. Default
security modifiers cover 0..10; other levels or signed-32 numeric overflow fail
explicitly. These bounds do not define additional native account support.

The [native evidence](evidence/password-breaker.md) records exact numeric stores,
retarget cursor retention, signed counter wrap, randomization order, final-byte
variance and next-unit completion. The [custom test fixture](../tests/fixtures/rule-packs/org.example.password-breaker/manifest.json)
uses two units per byte without RNG draws through the same API. Independent
rational vectors check the default; replacement and failure checks are separate.
Neither direct evaluation nor transient task cancellation proves L3 persistence.

### Live task publication

T8a3b activates the same selected tasks.password-breaker provider for each real
installed Password_Breaker task. It also queries the active world.authentication
provider for the named account; remembered strings never supply a secret or grant.
The C++ host consumer keeps progress, captured account data and accepted RNG per
instance, while the session shares CPU dispatch and the saved RNG sequence.
Retargeting uses a fresh rule context and the accepted locked cursor.

C++ presentations prepare owned publication commands before any candidate becomes
live. The form owns a scoped target token tied to the session, connection/access
epoch, full route, registration and original controls. Reconnecting to the same
host, closing/replacing the form or replacing session ownership makes it stale.
Weak task views implement hiding; hidden work does not call the cracking rule.
An expired target retires the task when visible work resumes.

Both target and advance accept active, idle, complete and retired outcomes.
On complete, the consumer prepares the full captured field value and remembers
that account/code through the existing bounded storage operation. It removes the
task through selected CPU policy before publishing progress, RNG, codes and
prepared views without failure. A failed/stale presentation discards candidates
and retires that rule; no default provider runs as fallback. CPU cleanup failure
cancels the affected registry rather than leaving live payloads with dead policy.

Completion does not change the name field, authenticate, click Proceed or start
a tutorial-specific trace. Only empty-name targeting requests the native admin
fallback. Saves keep active work running; restore/logoff/reset drop it, preserving
durable codes/RNG under the save contract. T8a4 supplies tool presentation and
target clicks; security tracing remains T8b. This slice adds no Lua host/export,
behavior ID, VM contract, base version or save format. It is transient gameplay,
not L3's recurring persisted-world acceptance.

T8a4 keeps targeting, caption timing and sounds entirely in C++. The window
retains its caption on target and updates it on work. Semantic lock counts map
to done.wav at quarter gain. UserID completion prepares a Code reveal lasting
50 ms per secret byte; its prefixes use whole graphemes. Name, its active
composition and unrelated pending animation are unchanged.
The C++ phase marker distinguishing target/work/reattachment is not a Lua export
or argument. No script host, behavior declaration, runtime/base version or save
format changes. The five password-breaker.ui catalog IDs own title, waiting,
body tooltip, Close tooltip and compact CPU caption. Canonical Password_Breaker
remains unchanged.

English ASCII work uses native cells. For a partial multibyte grapheme the view
shows an unlocked ASCII working byte or x until the complete captured grapheme
is available. Long secrets wrap within the logical viewport so Close remains
reachable. These are C++ presentation adaptations; byte work, RNG, thresholds,
completion and code identity remain selected-rule outcomes.

## Task CPU policy

Target `org.hackerelite.base:tasks.cpu-policy` requires behaviors-v1 and
`task-cpu-policy-v1`, null state_schema, and exactly these exports:

```text
allocate(event: string, count: integer, index: integer, removed_priority: number) -> nil
work(budget: integer, priority: number, accumulator: number) -> nil
cycle(cpu_speed: integer, elapsed_ms: integer, game_speed: integer) -> nil
```

Return explicit `nil`; returning no values is a contract error. The game-owned
[TaskCpuPolicy](../src/game/task_cpu_policy.h) selects/activates through
ContentSet::activate. It owns a VM and numeric scratch arena, independent of
views and of the selection/files after activation. It computes checked
candidates without changing caller state or invoking tasks. T3a3a's registry
publishes them with session ownership and ordered headless dispatch. Desktop
wiring, CPU rows and a visible launcher remain T3a3b/T3b.

### Cycle, allocation and work outcomes

Cycle receives nonnegative signed-32 CPU speed, uint32 elapsed milliseconds since
the shared dispatch timestamp, and game speed 0..4. Its only outcome host is:

```text
publish_cycle(due: boolean, budget: integer) -> nil
```

Emit exactly once, with a nonnegative signed-32 budget. A non-due outcome must
have budget zero. A due outcome can also have zero budget. The default Lua rule
requires positive game speed and elapsed >= 100, then grants cpu_speed // 10.
Positive game speeds do not multiply the budget. Lua owns these thresholds and
rates; C++ only transports clock/hardware inputs and validates the outcome.
The registry dispatches at most once per update and publishes the shared timestamp
after dispatch, including an empty list. Pause retains that timestamp. Resume can
therefore produce one due cycle, without catching up missed periods. Monotonic
clock wrapping/rebase transport and registry publication are implemented in T3a3a.

C++ accepts at most 256 entries. This is a standalone resource bound, not a
recovered native task limit. Each priority is a finite fraction in [0,1]; their
sum may exceed one, as native redistribution can over-allocate. Each accumulator
is finite in [0,2147483647]. These are integrity bounds, not a C++ clamp or
normalization rule. Invalid caller count/index/enum/numeric input rejects before
execution without poisoning a valid policy.

The C++ add/remove/change methods create a post-operation ordered snapshot.
Add appends one zero-priority/zero-work slot. Remove omits the chosen slot and
passes its former priority. Change retains the list. Existing accumulated work
is preserved across all allocation operations. C++ indices are zero-based;
Lua indices and publication rows are one-based. The allocation inputs are:

| Input | Meaning |
| --- | --- |
| event | `add`, `remove`, `increase`, `decrease`, chosen through typed C++ operations. Lua owns the adjustment amount and allocation policy. |
| count | Snapshot entry count after add/removal, otherwise current count. |
| index | Chosen one-based index for increase/decrease; zero for add/remove. |
| removed_priority | Removed task's fraction for remove; 0.0 otherwise. |

Allocation-only hosts:

```text
priority(index: integer) -> number
publish_priority(index: integer, priority: number) -> nil
```

Reads always observe the immutable input snapshot, never earlier staged output.
Publish every row exactly once. Missing, duplicate, invalid or out-of-phase
writes fail the whole call; zero survivors require zero writes and explicit nil.
Lua can compute working arrays locally. C++ validates complete output before
returning it, preserving accumulated work and ordered cardinality.

Work receives one task's current priority/accumulator and a nonnegative signed-32
work budget. Evaluate one current task per call so later registry dispatch can
observe callback priority changes before evaluating the following task. Its
work-only host is:

```text
publish_work(accumulated: number, units: integer, remainder: number) -> nil
```

Emit exactly once. Both accumulators obey the bound above; units are in
[0,2147483647]. Zero units require identical accumulated/remainder double bits,
so an undispatched second value cannot be silently ignored. For a due task, the
registry publishes accumulated before calling Tick once with units, then publishes
remainder only if the same task still exists. This API does not invoke callbacks
or determine list mutation order. A custom policy may grant a different count;
there is no C++ permission or fallback calculation hiding behind this host.

### Extended numeric operations

T3a1's [finite binary80 helper](evidence/task-arithmetic.md) now has narrow
primitive bindings in [ScriptExtendedMath](../src/scripts/extended_math.h).
They are supplied to the selected CPU and Password Breaker contexts, not added
to Lua globals or unrelated behaviors. Numeric IDs refer to scratch values, not tasks or pointers:

| Host | Signature and result |
| --- | --- |
| ext_number | `(value: number) -> integer`, exact finite double promotion. |
| ext_integer | `(value: integer) -> integer`, exact signed-32 promotion. |
| ext_add, ext_sub, ext_mul, ext_div | `(left: integer, right: integer) -> integer`, 64-bit-significand nearest-even operation. |
| ext_neg | `(value: integer) -> integer`, sign negation. |
| ext_compare | `(left: integer, right: integer) -> integer`, -1/0/1 numeric ordering, with signed zeros equivalent. |
| ext_store | `(value: integer) -> number`, explicit nearest-even binary64 store. |
| ext_truncate | `(value: integer) -> integer`, signed-32 truncation toward zero. |

IDs are positive signed-64 integers, local to the owner and valid only during
one exported invocation. At most 16384 values may be created per call. All
numeric values are cleared on success or failure; IDs never reset/reuse within
that owner. A stale, forged, exhausted or out-of-phase reference fails. Preserve
intermediates through these operations until an explicit store is required.
Integer and number arguments do not coerce into one another. Division by zero,
nonfinite input and unrepresentable conversion fail through the selected rule.
No numeric token or VM heap is serialized.

Default [task_cpu_policy.lua](../packs/org.hackerelite.base/scripts/task_cpu_policy.lua)
owns cycle eligibility/budget, add/remove redistribution, +/-0.2 change/clamping,
deficit-only compensation and strict work dispatch/truncation. The numeric ledger
fixes evaluation/store order, including multiplying actual_delta * other_priority before the negative
ratio. Tutorial remains one transition per eligible Tick, not one per work unit.
The chosen x87 precision profile is checked independently; the retail process's
ambient FPU mode remains unmeasured. Do not equate these vectors with native
runtime parity.

### Failure, identity and extension checks

Host writes remain staged until the declared export returns exactly nil and
all output/cancellation checks succeed. On selected module/type/host/budget/
math/publication failure, discard candidates and numeric values, retire that
instance and report its provider. There is no default fallback or automatic
retry. Observed cancellation latches even if a caller clears its token. Construct
an explicit fresh context for retry. VM locals are transient; these exports
compute candidates from supplied state, not a supported persisted provider heap.
Registry lifetime and drop-on-load are implemented in T3a3a; durable world/provider
state is still separate and required for L3.

The default declares 32768 host calls, 500000 instructions and 8 MiB Lua heap
per invocation. The independent C++ scratch/count bounds apply even when a
custom provider chooses other valid VM limits. Maximum-size default add/change/
remove calls are tested within these budgets.

Base 0.97.0/runtime org.hackerelite.lua-5.5.1.v97 add this feature, selected rule,
three exports and fourteen context hosts. All eight providers are game rules/data.
API 1, existing saved fields/schema/wire formats, catalogs and seven other rule
signatures stay fixed. v96 saves reject unchanged without conversion; catalog-
only contributions preserve gameplay identity. The [custom-provider test fixture](../tests/fixtures/rule-packs/org.example.cpu-policy/manifest.json)
gives a new task all CPU, leaves other allocations unchanged, uses a 5 ms cycle
with cpu_speed // 5 budget and doubles per-task work within the host's numeric
bounds. It deliberately differs from native. The
[contract](../tests/task_cpu_policy.py) checks exact-rational default outcomes,
that actual example, translation identity, complete candidates, numeric lifetime,
errors and cancellation. [Evidence](evidence/task-cpu-policy.md) maps the native
contract. No live task or persistent recurring-rule acceptance is claimed.

## Tutorial progression, chapter 1

The v3 Tutorial binding supplies the first mail's sender, matching native
step 1.22. [Setter evidence](evidence/tutorial-chapter-one.md#sender-mapping-correction)
supersedes the earlier subject-field mapping. C++ passes the reference;
the selected Lua provider decides which sender satisfies its lesson.

T4's C++ MissionPane presents the existing SessionMission. The initialization
provider retains authority over employer, description, details and attached
host names. The `desktop.mission.*` catalogs own headers, controls, reply
formatting and unsupported-action feedback. Reply captures a current mission
identity and prefills the existing composer. The selected tutorial observes
`mission` and targets the live `mission_close` control through its existing
`close-mission` hint. The opaque panel covers the halo under the recovered
draw order. Abandonment consequences remain with the later mission rules.
[Evidence](evidence/mission-details.md) records the native mapping and limits.

Target `org.hackerelite.base:tutorial.progression` requires behaviors-v1 and
`tutorial-progression-v6` and a null state schema. It exports `advance`.

```text
advance(state: integer, event: string, pane: string, map: string,
        first_mail_sender_id: string, first_mission_employer_id: string) -> integer
```

[TutorialProgression](../src/game/tutorial_progression.h) activates the selected
provider through ContentSet::activate. It is a game-owned transient context,
borrowing a booted GameSession and its immutable ContentSet. Both must outlive
it. The tutorial uses the live session's gameplay selection. No UI owns this VM. T3a3a's
registry owns contexts. T3b1 connects the C++ daemon through `--run-tutorial`.
T3a3b emits `recreate` when Desktop attaches a missing view to a live task.
Clicking the CPU row of a visible daemon leaves its rule state alone.
The C++ CPU view looks up the plain single-line catalog ID
`org.hackerelite.base:tutorial.ui.task.title` for its displayed caption. A catalog
contribution can translate it independently of the canonical `Tutorial` name
used for launch, lookup and Lua observations. English keeps the native spelling.
This adds no rule API, provider state or gameplay identity change. Row drawing
retains native unclipped text; long translations can overlap adjacent controls.
See [caption evidence](evidence/hud-cpu.md#tutorial-task-caption-localization-2026-11-13).
Gateway Setup Yes shares the direct Script43 launch with `--run-tutorial`.
No opens Links directly. Software menu launch requires a live installed
canonical title/version. Its C++ callback uses GameSession::runInstalledSoftware,
which activates the same selected tutorial provider. The launch cue follows
successful task/view attachment. Each admitted launch creates a distinct task.

The integer is an opaque nonnegative signed-64-bit token. C++ starts with zero,
passes each accepted result into the next invocation and never interprets it.
It is eight bounded transient bytes, not a persisted schema or serialized VM.
Default Lua privately packs its cursor, Next eligibility and latch. Custom
providers may choose another encoding. VM locals are never durable state.

| Input | Values and ownership |
| --- | --- |
| event | `start` is constructor-only. Typed caller events are `tick`, `continue`, `skip`, `select-desktop`, `select-hack`, `select-future`, `recreate`. Start/recreate select chapter 1; selection events start chapters 1/2/3 without prerequisites. |
| pane | C++ reports `none`, `hardware`, `memory`, `status`, `finance`, `mail`, `mission`, `composer` or `other`. These are observations, not navigation commands. |
| map | C++ reports `hidden`, `compact` or `expanded`. Hidden does not satisfy the default close-map objective. |
| first mail sender | The first actual SessionMessage.from.key, or empty only when there is no mail. No translated text or C++ classification is passed. The subject does not select the default branch. |
| first mission employer | The first actual SessionMission.employer.key, or empty only when there is no mission. |

The hosts stage a semantic outcome and return nil.

```text
lesson(lesson_id: string, narrative_id: string, can_continue: boolean)
hint(target: string)
suspend()
```

An invocation may emit at most one outcome. Start must emit one. A later call
may emit none, retaining the current lesson and outcome revision while accepting
its new token. A lesson carries stable qualified IDs of at most 257 ASCII bytes,
with a single colon, nonempty sides and letters/digits/dot/hyphen/underscore.
Narrative lookup additionally enforces the catalog's full ID grammar and the
selected provider's namespace/direct-dependency authority. It requires plain
text without arguments. A snapshot retains owned text and catalog selection
metadata. `can_continue` is rule eligibility, not a button or input callback.
Suspension clears the current lesson. C++ decides whether/how to present it.
Call `hint` after `lesson` in the same invocation. Use up to eight distinct
semantic targets. Each emitted lesson replaces its entire hint list. Suspension
clears it and an invocation with no outcome retains the accepted lesson.

| Purpose | Targets |
| --- | --- |
| Tutorial | `tutorial-body` |
| Toolbar | `hardware`, `memory`, `status`, `finance`, `compose`, `software` |
| Header | `date`, `location`, `pause`, `normal-speed`, `fast-speed`, `fastest-speed` |
| Tasks and map | `first-task-priority`, `open-map`, `close-map` |
| Notifications and mission | `first-mail`, `first-mission`, `close-mission` |
| Chapter-two actions | `disconnect`, `welcome-continue`, `third-task-increase`, `mission-reply`, `attach-file`, `send-mail` |

C++ resolves the named purpose to a live control and owns the pulse, geometry,
input and cleanup. Missing controls are skipped for the current lesson.
`first-task-priority` resolves to the first live CPU row. Mission Close awaits its
view. Widget names, coordinates and visual parameters are outside the provider
contract.

```lua
host.lesson("org.example.tutorial:inspect-finance", "org.example.tutorial:finance.prompt", false)
host.hint("finance")
```

Base 0.99.0 and runtime `org.hackerelite.lua-5.5.1.v99` version the corrected
sender argument. Primitive arity/types, hints and saved fields/formats stay fixed.
That revision required v3 and migrated the fifth argument to sender references.
T11b introduced v4 observations below; T11c now requires v5 and rejects
v1/v2/v3/v4 declarations. The custom Finance fixture uses v5 too.
Older saved gameplay metadata remains diagnostic; restoring supported world
state binds fresh rules to the current selection and never restores a tutorial
cursor. Catalog-only contributions still preserve gameplay identity.
See [hint evidence](evidence/tutorial-hints.md) for unchanged presentation.

Each call stages its outcome, invokes the exact declared export, validates the
returned token and checks cancellation/session identity before a no-throw commit.
The outcome revision changes only for an emitted outcome, so an unmet Tick or
latched Next cannot restart presentation. Wrong types, negative state, duplicate
outcomes, inaccessible/formatted text, module/host/budget failures or cancellation
preserve the last accepted snapshot and retire the context. No default fallback
or retry occurs. An explicit fresh context is required. Invalid typed caller
events/observations reject before invocation without poisoning a valid context.

Default [tutorial.lua](../packs/org.hackerelite.base/scripts/tutorial.lua) owns
all 29 chapter-1 branches, including one transition per eligible Tick, inherited
flags, Next latching, missing-mail/mission entry redirects and menu suspension.
Native English comparisons map to stable initialized references
`org.hackerelite.base:session.mail.welcome.from` and
`org.hackerelite.base:session.owner.uplink`. This adapter preserves default entry
paths independently of translation; custom initializers should retain those
semantic references or replace the tutorial rule. First-list order matters.
The 29 narrative IDs use `tutorial.desktop.*.prompt`, including the generic
mail variant, with original English and authored en-xa catalogs. The default rule
supplies the recovered lesson hints and C++ owns their timing.

Saving leaves a context active. Session reset/republication or observed token
cancellation retires it permanently. Reload cannot restore a token from the
unchanged save format; an explicitly constructed replacement starts at 1.1.
Recreate and desktop selection also restart at 1.1, fixing native menu-mode
incoherence. T3a3a implements registry-driven destruction/drop-on-load and headless
scheduling. T3b1 connects actual Desktop pane/map observations and the shared
TaskClock to a visible C++ daemon. The replay flag requests one fresh context
after login/boot, leaving persistent world state untouched. Lua decides lesson
IDs, objectives and Next eligibility; C++ owns controls/menu/reveal/dragging.
`tutorial.ui.*` catalogs supply native control wording and the authored later-
chapter notice. Localized text may grow the panel to 200 pixels; larger text
rejects. The original replay slice kept the v97 gameplay identity. Translation
contributions retain the selected gameplay identity.
Default/custom replay contracts exercise the same selected tutorial/CPU APIs.
See [replay evidence](evidence/tutorial-replay.md) for UI and acceptance limits.

### Chapter-two observation reads

T11b introduced `tutorial-progression-v4` under base 0.116.0/runtime v116. The
advance signature, lesson/hint/suspend operations and null state schema remain
unchanged in current v6. T11c adds chapter-two selection/progression below; T12b adds chapter three.
These reads report facts needed by
[the recovered predicates](evidence/tutorial-chapter-two.md), without deciding
whether an objective is complete.

Every advance invocation captures an owned snapshot before entering Lua. Queries
read only that snapshot, including files/tasks in their accepted order and the
current presentation observations. They cannot navigate, launch, target, copy,
Send, modify the clock/RNG, access credentials or save. They reject during module
initialization/outside invocation. Cancelled/stale owners cannot publish a token
or outcome. A failed query preserves the previous accepted snapshot and retires
the provider with no fallback.

| Host | Result |
| --- | --- |
| is_connected() -> boolean | Committed session connection state. |
| remote_host() -> string | Connected route's final host; gateway while disconnected, even if the prospective route has more nodes. |
| remote_page() -> string | Published `none`, `welcome`, `user-id`, `main-menu`, `software-sales`, `file-server`, `other`, `mission-board`, `help-root`, `help-menu`, `help-document` or `gateway-catalogue`. The final five tags are v6 additions; captions and pending navigation are excluded. |
| software_menu_open() -> boolean | Actual launcher overlay visibility. |
| attachment_title() -> string | Live composer's owned Data title, or empty for no attachment/composer. The `composer` pane distinguishes those cases. No draft storage occurs. |
| route_count() -> integer | Accepted route length, including the gateway; 1..256. |
| route_host(index: integer) -> string | Address at that 1-based route index, at most 23 UTF-8 bytes. |
| file_count() -> integer | Occupied gateway file count, 0..256. Sparse holes are omitted. |
| file_title(index: integer) -> string | Canonical Data title at that 1-based occupied-file index, preserving sparse-array order; at most 63 UTF-8 bytes. |
| file_version(index: integer) -> number | Stored binary32 version widened exactly to binary64. No threshold or title classification is performed. |
| task_count() -> integer | Live registry count, 0..256, including hidden tasks. |
| task_title(index: integer) -> string | Canonical task name at that 1-based registry index; at most 63 ASCII bytes. |
| task_phase(index: integer) -> string | File Copier's `source`, `downloading`, `destination` or `stored`; empty for another task implementation. A title alone does not make a task a copier. |
| selected_task() -> integer | Current selected task's snapshot index; zero for no valid selection. Remembered last targets are excluded. |

Indexed reads require an integer in 1..the corresponding count. Zero, negative,
fractional, wrong-type and out-of-range inputs fail rather than returning a
sentinel file/task/host. Read selected_task zero before indexing. Missing titles
are discovered by enumeration, not by translated labels. Duplicate titles remain
visible; Lua chooses the first task or scans all file versions as native requires.
Indices belong to one invocation; recalculate them after list changes.
No live pointer, task handle, file ID or callback escapes the invocation.

The base declaration allows 4096 host calls, with the existing 8 MiB heap and
100000 instruction limit. This accommodates full bounded enumeration. Replacements
choose their own supported limits and must budget their queries accordingly.
Queries still count against those limits, and repeated reads do not advance work.

```lua
local function has_tracker()
    for i = 1, host.file_count() do
        if host.file_title(i) == "Trace_Tracker" then
            local version = host.file_version(i)
            if version < 0 or version >= 2 then return true end
        end
    end
    return false
end
```

The negative-version branch is native, but current standalone FileData/storage
requires positive finite versions up to 1000. T11b does not broaden that format
or claim negative-version file support. Existing valid metadata is transported
without rounding or filtering beyond the owning model's validation.

Current replacements require v6 and the exact base 0.125.0 dependency.
T11b added no chapter-two event/hint/catalog or persisted field. Fifteen
providers and body 7 remain. Saved gameplay fingerprints stay diagnostic; restore
binds fresh current providers and drops transient tasks as before.

### Chapter-two progression

T11c extends the same selected `tutorial.progression` provider under base
0.117.0/runtime v117 and tutorial-progression-v5. `select-hack` begins chapter
two at its welcome; `select-desktop` begins chapter one. The C++ chapter picker
dispatches those intents; T12b adds chapter three below. The custom Finance
example handles all three selections through the same public API.

Default Lua owns all 75 chapter-two entry/completion branches, inherited Next
and latch flags, exact host/title/version predicates and wrong-site/route-reset
retries. It uses the read-only snapshot API above. Its opaque token now includes
the chapter; no C++ code decodes that packing and no saved bookmark is added.
Each eligible Tick advances once, including entry-time cursor redirects. The
silent already-disconnected entry changes the token without restarting the
previous caption, hint or Next state. Next can latch before caption reveal ends.

Lua chooses the first matching copier for phase checks, but accepts any currently
selected File_Copier for pickup. Stored title possession and the live attachment
title are distinct gates. Composer closure satisfies the native Send narration
gate even without actual Send. The tutorial cannot complete a mission, deliver
mail, pay, grant software or change RNG; selected mail/mission/security/tool rules
remain the authorities for those effects. T11d checks the complete actual hack
independently of this progression through real controls and the selected clock.
The default and pseudo-locale runs preserve the native purchases, caught attempt,
three-relay hack, copy and deferred zero-payment/promotion result. The separate
custom run selects org.example.software-market and verifies its lower prices,
without replacing Tutorial or modifying the C++ UI. Save/restore retains the
resulting files, codes, counters, bank logs and mail but starts a fresh Tutorial.
This is chapter-two acceptance, not the separate recurring-rule L3 proof.

The six new hint purposes map in C++ to the live disconnect control, current
welcome continuation, third registry row's increase arrow, Mission Reply, File
picker and Send. The third-row hint deliberately does not search for a copier by
title. Missing/replaced controls follow the existing weak-registration lifetime.
Later narration drops Send attention once the composer is removed; it cannot
rebind that old hint to a newly opened composer.

The 75 `tutorial.hack.*.prompt` catalog entries retain exact native English and
separately authored en-xa text. C++ owns their recovered reveal durations
(1000/1500/2000/3000 ms), layout, dragging, focus and pulse timing. The existing
tutorial.ui.unavailable key now describes chapter three only. The
[evidence](evidence/tutorial-chapter-two.md#t11c-progression-and-daemon) and pack
provenance map native branches/strings to the implemented owners. No new host,
provider, persisted field or format is added; the event/hint contract versions
from v4 to v5 and all current exact base pins advance together.

T2b introduced the original `tutorial-progression-v1` provider in base 0.96.0
and runtime v96. The current [custom-provider fixture](../tests/fixtures/rule-packs/org.example.tutorial/manifest.json)
changes the objective to Finance and supplies its own narrative using the same
API. The [contract](../tests/tutorial_progression.py) checks default/custom rules,
translation identity, atomic errors and transient save/reload separately.
[Evidence](evidence/tutorial-progression.md) maps native branches and limits.

All three chapters and their supported hacking/copy/mission mechanics are now
implemented; see [current scope and open acceptance](STATUS.md). Durable provider
state remains unsupported. The separate [recurring-interest proof](evidence/recurring-interest.md)
establishes persistent recurring gameplay; transient tutorial checks alone do not.

## L2b link permission and C++ Links view

Target org.hackerelite.base:world.link-policy requires behaviors-v1 and
world-link-policy-v1. It declares null state_schema and exactly
can_remove(address: string) -> boolean. It receives one nonempty address of at
most 23 bytes, without NUL or line breaks, and no hosts, UI, catalogs, clock,
RNG or storage. The default Lua rule denies only 458.615.48.651. Providers must
compute permission from the address; VM locals are not saved. Stateful rules
need a later explicit provider-state contract.

WorldLinkPolicy activates the selected provider through ContentSet::activate.
SessionOpening prepares one owner for new/restored sessions; checked publication
transfers it to GameSession. Reset/logoff or a new session retires it. UI teardown
never cancels it. Execution/type/budget failure or observed cancellation latches
the rule without fallback. Invalid caller strings reject before execution and do
not poison the owner. The VM owns its selected program after activation.

GameSession::prepareLinkRemoval validates booted ownership, saved index/address
and known host before evaluating permission. Denial returns no candidate.
Approval prepares a move-only SessionLinkRemoval with original/remaining ordered
lists and session revision, without changing live data. The borrowed session
outlives the candidate. commitLinkRemoval checks owner, revision, full original
list, known host and active policy before swapping once. Failed commits consume
the candidate; moved-from, foreign, stale, reset, cancelled or reused candidates
cannot change links. Save-generation changes alone do not invalidate the session
revision. Commit does not re-run Lua or remove a world host. Candidates are
transient C++ values, not serialized objects or a new Lua userdata API.

Links owns literal ASCII-folded name matching, filtering, full/filtered order,
row and thumb offsets, scrolling, editing/IME, display cycling, connect intents
and dialogs in C++. It preflights candidate names/rows/captions before game commit;
remaining publication uses swaps and bounded widget updates. Denial and failed
preparation preserve live links and accepted rows. UI-only failure does not
cancel the game rule. Native two-pass deletion refresh and separate row/thumb
behavior remain, along with shared modal/pause/map/lifetime guards. Fixed captions
resolve through CatalogSet; producer-owned host names retain their authority.

Base 0.95.0/runtime v95 retire desktop.links, desktop_links.lua, activate/filter/
matches, apply_filter/request_connect/remove/set_display/show_message and
both desktop-links-v1/desktop-links-filter-v1. Add world.link-policy,
world-link-policy-v1 and can_remove. All six providers are game rules/data.
Catalog IDs, API 1 and saved fields/schema/wire formats stay fixed. v94 sessions
reject unchanged without conversion; translations preserve gameplay identity.
[The custom test fixture](../tests/fixtures/rule-packs/org.example.link-policy/manifest.json)
protects the test machine instead of InterNIC, deliberately differing from native.
Its deletion persists through ordinary save/reload, using the same game operation
and C++ UI. This one-shot permission does not satisfy the L3 recurring-rule gate.
[Evidence](evidence/world-link-policy.md) records native/source contracts and limits.

## L3b1 loan-interest candidates

Target org.hackerelite.base:bank.loan-interest requires behaviors-v1 and
bank-loan-interest-v2, null state_schema,
`initialize(now: integer) -> integer` and
`evaluate(loan: integer, deadline: integer) -> nil`. L3b2 adds the host-free
initializer described below. BankLoanInterest activates
it through ContentSet::activate. Its borrowed ContentSet and BankLoanTerms must
outlive it and come from the same prepared selection. The rule evaluates one
already-admitted event. It does not inspect current time or publish game state.

C++ supplies a nonnegative signed-32-bit loan, nonzero uint32 prior deadline,
canonical address/account number and producer-owned bank name. The account number
is at most INT32_MAX, address is nonempty UTF-8 of at most 23 bytes, and the bank
name must be a valid leaf SessionText. Caller rejection precedes execution and
does not retire a healthy rule. Captured text must remain valid for the synchronous
call; returned recipes own their values and bank reference.

| Host operation | Contract |
| --- | --- |
| annual_rate() -> integer | Invoke the borrowed selected BankLoanTerms for this input loan. No duplicate tier table, implicit default activation or fallback. |
| schedule(next: integer) -> nil | Exactly once; next must exceed the preceding deadline and fit uint32. It may still precede processing time during catch-up. |
| charge(amount: integer, subject: string, body: string) -> nil | At most once; amount and resulting loan must be nonnegative signed-32-bit values. C++ checks the addition and stamps the producer target and canonical text arguments. No loan, cash, log or inbox write occurs here. |

The ten existing [extended arithmetic operations](evidence/task-cpu-policy.md)
are available only during evaluation, with the same finite values, signed-32-bit
integer conversion and expiring handles. There is no binary32-store extension in
this context. A successful call must return exactly one nil and schedule exactly
one successor. No charge explicitly waives this event; it must not call a default
provider. Module-scope host use, repeated/missing effects, stale numeric handles,
range/text failures, rate dependency errors, budget errors and cancellation
retire this owner and discard its candidate. There is no partial result or retry
through the same failed owner. Invalid current caller input alone does not latch it.

The default Lua provider skips zero loans, obtains the selected annual rate,
converts percent to a binary64 fraction, multiplies/divides with extended handles
and truncates to an integer. A 100% rate skips multiplication. It emits a notice
even for a zero-truncated positive charge, then advances the previous deadline
by 2,592,000 native seconds. [Native evidence](evidence/loan-interest.md) establishes
these computations and effects. A 7200 loan incurs 419, preserving the missing
binary64 product store. Native overflowing additions are deliberately unsupported.

Default catalog IDs org.hackerelite.base:loan-interest.subject and
org.hackerelite.base:loan-interest.body retain the native notice. Subject is plain;
body uses named address:string, bank:string, account:integer, interest:integer and
loan:integer arguments. Numeric patterns use integer formatting without grouping.
The bank argument is a leaf producer reference resolved in the display locale.
C++ validates English formatting and subject/body lengths of 127/32768 bytes before
returning the candidate; the eventual UI owner must still preflight its locale.
Custom keys must be authorized by the selected provider. Raw sender facts are
not derived from translated text; final inbox metadata belongs to publication.

[The capped-charge test fixture](../tests/fixtures/rule-packs/org.example.loan-interest/manifest.json)
uses this public API to cap each charge at five credits and select its own text.
The independent annual-rate example also affects default charge calculation.
These are deliberate custom differences, not native behavior.

L3b1 introduced the eighteenth provider under base 0.122.0/runtime v121.
L3b2 adds the initializer and body 9. Saved fingerprints remain diagnostic;
canonical state
and references must still validate against the active selection. No required
provider-state schema is enabled. Lua locals are not durable state.
Providers must derive outcomes from supplied canonical facts; a private counter
cannot be used as a substitute for persisted game state.

## L3b2 persisted loan-interest schedule

Bodies 9 and 10 store the pending type-9 deadline in loanInterestNext. Current
body 20 uses the [ordered schedule](#scheduled-world-events) when prepared. Body 9 requires loan_interest_next as a nonzero unsigned-32-bit
integer. Missing/null/zero/negative/floating/string/boolean/out-of-range values
reject. Any representable nonzero date is allowed, including overdue dates and
custom phases. Current-format errors must not be treated as older unknown state.
The normal encoder rejects an unprepared unknown deadline and writes body 21.

Bodies 1..8 retain an unknown deadline on decode. Record decoding and
SessionStorage::load perform validation/selection only: no Lua, seeding, date
advance, charge or file write. The read-only probes show null for this unknown
state. Selected preparation is a separate operation. The explicit storage-probe
--save-current command prepares a missing deadline before writing; --load does not.

prepareLoanInterestSchedule checks the selected v2 declaration, copies the
candidate and activates initialize only if the deadline is missing. The initializer
receives current game serial time and no host functions, UI, RNG or storage. It
must return exactly one integer at or after that time, nonzero and within uint32.
Host use, wrong output, budget/error/cancellation or an unrepresentable successor
fail without replacing the caller or writing files. Known deadlines skip module
execution and initialization, even when overdue or a newly selected provider
would choose a different phase. Invalid known zero is rejected rather than seeded.

The default seed is the first native monthly 24th at midnight at or after current
world time. Exactly that instant remains pending until strict due admission;
one second later seeds next month's 24th. Native thirty-day months and year carry
are retained. This is an explicit standalone new/legacy policy: the simplified
warm-up never saved an event queue, and native interactive first-paid-date timing
remains unverified. No historical charges are guessed. Custom providers may choose
a different valid seed; it is saved once, independently of future selections.

createSession applies this after chosen start time and existing world preparation.
prepareSession fills older missing state in its private opening candidate. It
retains exact selected record bytes for the stale-publication comparison, so it
never re-encodes an unprepared older record or writes it merely to inspect/open.
A successful later ordinary save persists the chosen deadline in body 10; restart
preserves it. Prepared openings are still checked against the current stored
bytes before publication. Storage still requires a quiescent directory.

Base 0.123.0/runtime v122 require bank-loan-interest-v2 and retire v1. The new
initialize export changes the execution contract; existing evaluate hosts/numeric
patches stay fixed. Eighteen providers remain, with no required provider-state
schema or saved Lua locals. Default/custom examples and fixture dependency pins
advance together. The one canonical deadline suffices; no generic event queue or
provider counter is introduced for this rule.

L3b3b now supplies [live shared-world publication](#l3b3b-live-loan-interest).
L3c's recurring default/custom uninterrupted/restart/UI proof stays open.

## L3b3b live loan interest

SessionSecurity, the existing shared world owner, retains one BankLoanTerms and
one BankLoanInterest for the selected session. The interest rule borrows those
same terms used by GameSession::bankLoanRate and the account page. A prepared
world command retains this owner, so terms outlive interest even after reset or
replacement. Reset/replacement cancels both. Opening must activate the selected
live rule even when a known deadline skips seed initialization; invalid live
modules fail preparation before replacing the old session.

GameSession::prepareWorldUpdate first prepares the existing computer and recipient
mail work. Only an admitted shared world update dispatches events. The C++ event
mechanism compares current serial time strictly after the saved pending date.
Interest joins generation in the [shared queue](#scheduled-world-events); the
conditional second pass applies to that queue, not separately to each rule. Lua owns
eligibility, charge calculation/text and successor selection; C++ does not impose
a monthly period on custom output. Each pass uses the updated candidate loan.
Zero-loan events still advance the deadline. Positive zero-truncation charges
still create a notice. No additional clock or unbounded catch-up loop is added.

Each charge appends immediate PLAYER inbox mail after recipient responses, with
the current processing date, next checked message identity, the bank's name
reference for displayed From, the selected subject/body recipes and the accepted
canonical computer_name fact as raw sender. Unknown/raw-name failures, exhausted
identities, a full 256-message inbox and invalid resulting state reject the whole
candidate. A later pass failure discards earlier charges and earlier computer/
recipient effects. Such dispatch errors retire the interest owner; no default
provider runs after custom failure. Cash, logs, RNG and mission completion are
unaffected by interest. Earlier computer/mail effects retain their own semantics.

Publication rechecks the whole captured record, excluding save generation, plus
live owner/revision and active security/mail/interest/terms rules. Stale, consumed,
cancelled or failed candidates cannot publish. One no-throw commit transfers
loan, inbox, mail identity and next deadline with the other accepted world fields.
Preparation/publication never writes profiles; normal save/autosave/logoff owns
storage. Computer-only Update rejects pending mail or due interest, including a
held command whose inputs changed, so it cannot consume their shared gate.

Desktop uses its existing notification, Finance, Status, cue and disconnect
preflight. A collision, unsupported glyph or other preflight failure preserves
all live world fields and publishes no cue; fixing presentation allows retry.
Interest contributes no mission-success cue. Its new inbox row uses the normal
mail-arrival cue and existing reader. Cached account values keep their native
strict polling cadence; this slice does not force an early page refresh.

No Lua export/host, feature, catalog ID, saved field or schema changes. Base
0.124.0/runtime v123, eighteen providers, body 9 and numeric patches remain.
The capped-interest and annual-rate examples use this same live path. L3c now
compares complete default/capped records over four boundaries with matched saves
and fresh session/VM restores before and after events. Separate OS processes
resume events five and six against uninterrupted snapshots. Adding a catalog
contributor changes display text without changing world bytes or gameplay digest.
Existing Desktop bank/account/mail navigation displays retained loans, a live
fifth charge and its localized notice, then displays them after another restore.
Current record/opening/error/publication contracts cover failure and unsupported
state independently. See [recurring acceptance](evidence/recurring-interest.md).
The stateless default and cap need the canonical loan/deadline, not saved Lua
locals. Stateful replacements still require an explicit supported schema contract;
this result does not make arbitrary provider schemas supported. L4 inventory and
native runtime, physical/listening, localization and platform gates remain.

## L2a bank loan terms and C++ account view

Target org.hackerelite.base:bank.loan-terms requires behaviors-v1 and
bank-loan-terms-v1. It declares null state_schema and exactly
annual_rate(loan: integer) -> integer. The host supplies a validated nonnegative
signed-32-bit principal and accepts a nonnegative signed-32-bit whole percentage.
There is no float coercion, implicit percent division, account mutation or host
function. The default Lua rule uses inclusive thresholds 3000/7000/10000 for
20/40/70, then 100. These are recovered displayed terms, not an implemented
interest charge or proven accrual schedule.

BankLoanTerms activates the selected rule through ContentSet::activate. Prepare
one owner with SessionOpening for created and restored sessions. Checked publish
transfers it to GameSession alongside state/clock/autosave; failed preparation or
publication preserves the old session. GameSession::bankLoanRate supplies the same
rule to game consumers and the account page. Closing a page cannot cancel or
reactivate it. Invalid results, execution errors, budget failure or cancellation
latch that owner inactive without fallback. Invalid caller principal rejects
before execution and does not poison the owner. Reset/logoff or a new published
session retires it. The VM owns its selected program after activation.

Providers must compute terms from the supplied principal. They receive no UI,
wall clock, RNG or storage access and declare no persistent state. VM locals are
not serialized; restore creates a fresh VM. A stateful economy needs the later
explicit provider-state/scheduling contract. This slice does not satisfy L3's
recurring gameplay/save/restart gate. Custom percentages deliberately differ
from native; [the test fixture](../tests/fixtures/rule-packs/org.example.loan-terms/manifest.json)
uses 17% through 3000, with the other thresholds unchanged. It uses the same
public activation/evaluation path as base content.

BankAccountPage owns fixed catalogs/layout, an immediate first poll, strict
whole-second >5 refresh, snapshots, Close/Escape, dialogs and staged publication
in C++. Desktop retains pause/access/connection and page replacement guards.
Each refresh evaluates terms from the captured loan and prepares balance/loan/APR
before replacing accepted text. Rule or formatting failure retains that text and
latches the page; preparation failure publishes no controls. UI-only failure
never cancels the session rule. Fixed owner/number, button identities and borrowed
callback lifetimes stay independent of translated text.

Retire desktop.bank-account, scripts/bank_account.lua, desktop-bank-account-v1,
start/advance/activate and seven hosts: present, field, balance, loan, update,
request and show_message. No presentation API replaces them. Base 0.94.0/runtime
v94 adds bank.loan-terms/bank-loan-terms-v1 and annual_rate. Six providers remain:
five game rules/data and one mixed Links controller. API 1, catalogs and saved
fields/schema/wire formats stay fixed. v93 sessions reject unchanged without a
converter; translation-only contributions preserve gameplay identity. Account
text remains under org.hackerelite.base:desktop.bank.account. and resolves through
CatalogSet, independent of terms selection. Replacements use explicit gameplay
selection; translations use catalog contributions. [Evidence](evidence/bank-loan-terms.md)
records native/source contracts, error ownership and checks.

## L1d19 C++ click feedback

ClickSound preloads fixed sounds/mouseclick.wav once at native 32/128 gain.
It has no ContentSet/VM dependency. ButtonManager requests feedback after a valid
pressed-state update, including repeated presses. Hover/release, keyboard
activation, passive and stale controls add no click. Frontend binds the active
manager before dispatch and blocks feedback after accepted close/required saving.

Retire ui.click, scripts/click_sound.lua, ui-click-v1, configure() and the
click_sound host under base 0.93.0/runtime v93. Required-feature/replacement
requests reject before startup or profile/preferences writes; installed content
omits the script. Six providers remain, four game rules/data and two mixed cases.
The bank-account and Links game rules stay in Lua when their views move to C++.
API 1 and saved fields/schema/wire formats remain fixed. v92 sessions reject
unchanged without conversion; catalog-only contributions preserve gameplay identity.

Resources resolves retail precedence independently of pack selection. Ready and
Unavailable are the only click states. Missing/corrupt samples skip without
repeated lookup; repair needs a new owner. Preparation cancellation rejects before
sample replacement and preserves existing voices/music. AudioOutput keeps owned
bytes, per-sample/effects-master gain and the shared fifteen-voice budget; clicks
neither steal voices nor change music. Output outlives ClickSound; existing
frontend lifetime guards own post-preparation cancellation. No catalog text,
gameplay rule or persisted provider state is added. [Evidence](evidence/cpp-click-sound.md)
records fresh native checks, the retained preload adapter and validation limits.

## L1d18 C++ menu music

MenuMusic owns fixed native track order, pending request, enabled state, index and
85/128 infinite-repeat selection in C++. It has no ContentSet/VM dependency.
Repeated request/enable preserves playback; disable stops and resets the index
while retaining intent. Re-enable starts the first track on a subsequent eligible
update. AudioOutput retains owned bytes, decoder/refill, current-track repetition
and independent effects/master gains. Ordinary module EOF loops the same track;
an inactive music stream permits the next native playlist entry.

Retire menu.music, scripts/menu_music.lua, menu-music-v1, request/enabled/update
exports and music_start/music_stop hosts under base 0.92.0/runtime v92. No Lua UI
API replaces them. Required features and replacements reject before startup or
writes; installed content omits the script. Seven providers remain: four game
rules/data, one pending C++ click service and two mixed cases. API 1 and saved
fields/schema/wire formats remain fixed; v91 sessions reject unchanged without
conversion. Catalog-only contributions preserve gameplay identity.

Resources/output outlive their control-thread owner. Resource/decode failure
stops music, clears selection and closes that owner without affecting effects;
repair alone cannot retry it. Cancellation is observed once; already-cancelled
preparation leaves existing playback alone and an old cancelled owner's destructor
cannot stop newer music. Frontend retains pre-first-draw setup, one device across
screens, preferences and checked-close lifetime. Refill stays independent of UI
updates. No gameplay rule, catalog text or persistent provider state is added.

The menu-music probe now takes only resource variant/directory and reports the
last selection/finished state; provider/gameplay-digest fields retire with the
UI API. It uses the same C++ owner as Frontend. [Evidence](evidence/cpp-menu-music.md)
records native ordering/gain, source adapters and tested limits. Historical
M10d1/M10d2 APIs below no longer describe current authoring capabilities.

## L1d17 C++ autosave scheduling

SessionAutosave owns the fixed strict whole-second >60 timer in C++. It has no
ContentSet or VM dependency. Start follows session publication; repeated start
does not rebase. Timing retains the last-attempt millisecond phase through uint32
wrap and ignores backward/half-range observations. Pause and unfinished boot do
not stop automatic saving. Each due update makes one checked attempt; Frontend
rebases after either success or failure, including I/O time. Restore starts a
fresh transient timer. Cancellation stops that owner once and reports feedback;
a cancelled timer cannot restart by clearing its token or calling start again.

Retire session.autosave, scripts/session_autosave.lua, session-autosave-v1 and
its due(integer)->boolean export under base 0.91.0/runtime v91. It had no hosts.
Required features and replacements for the retired API reject before startup or
storage writes. Installed content omits the script. Eight providers remain:
four game rules/data, two pending C++ audio services and two mixed cases. API 1
and saved fields/schema/wire formats stay fixed; v90 sessions reject unchanged
without conversion. Catalog-only contributions preserve gameplay identity.

Existing checked storage, generation-only publication, visible draft capture,
boot completion freshness, modal-safe failure/retry and logoff/reset lifetime
remain C++ mechanisms. Authored failed/stopped catalog IDs and visible wording
remain; their context now describes scheduler cancellation. Storage retry does
not become a game rule or satisfy the L3 recurring-gameplay/save/restart gate.
[Evidence](evidence/cpp-autosave.md) records current native checks and adapters.
The historical M9e1 replacement API below is retired.

## L1d16 C++ Desktop navigation

Desktop owns fixed Started/Setup/Login/Links, toolbar/notification/pane, map,
dial-completion, public/bank and mail/composer routing in C++. The current page,
connection mode and captured account/link/message identities determine routing;
translated captions do not. Existing dialogs, route/connection validation,
component owners and staged sound publication remain. Gateway controls prepare
before page retirement, so a registration conflict rolls back. T3b2 connects
Setup Yes to the selected game-owned Tutorial task.

Retire desktop.navigation, scripts/desktop_navigation.lua, start/request exports
and all 28 navigation/query/presentation hosts under base 0.90.0/runtime v90.
The thirteen navigation/shared UI feature flags also retire: desktop-navigation-v1,
desktop-map-v1, desktop-disconnect-v1, desktop-connection-v1,
desktop-public-server-v1, desktop-quick-link-v1, desktop-account-v1,
desktop-bank-pages-v1, desktop-layout-v1, desktop-local-v1, desktop-compose-v1,
desktop-mail-v1 and desktop-software-v1. Their original controller providers had
already retired. Required features or replacements for these retired contracts
reject before startup or writes. No new Lua UI hosts replace them.

Nine providers remain: four game rules/data, three pending C++ services and two
mixed Links/bank-account cases. Those mixed rules keep their own feature flags
until L2 splits their policies/views. Existing display keys resolve from frozen
base-qualified catalogs independently of behavior selection; translation-only
changes preserve gameplay identity. API 1 and saved fields/schema/wire formats
stay fixed; v89 sessions reject unchanged without conversion.

Gateway Yes starts Tutorial before opening Links. No opens Links directly.
Disconnect still reveals over 2000 ms, independent of pause, and
acknowledges to compact Links. Existing close/map/layout cues use quarter gain.
No mission success, purchase, bank transaction, authentication model or world
simulation is added. [Evidence](evidence/cpp-desktop-navigation.md) records native
reads, source-model adapters and checks. Earlier navigation APIs below are
historical and cannot be required by current packs.

## L1d15 C++ bank menu

BankMenu owns the supported current account's fixed five-option menu in C++.
Titles, labels and tooltips resolve directly from the frozen base-qualified
catalogs; title formatting keeps the named bank argument and producer-owned
company text. The existing fourteen contextualized keys remain translatable.
Catalog edits cannot change action identities, order or movement durations and
do not change gameplay identity.

Retire desktop.bank-menu, scripts/bank_menu.lua, desktop-bank-menu-v1 and its
start/activate exports and present/option/request/show_message hosts under base
0.89.0/runtime v89. Installed content omits the script; retired feature requests
and replacement targets reject before startup/storage writes. Ten providers
remain: four game rules/data, four pending C++ controllers/services and two mixed
cases. No new UI Lua API replaces this one. v88 saves reject read-only without
conversion; API 1 and saved fields/schema/wire formats are unchanged.

Native rows start offscreen and reach their fixed destinations over successive
200-ms intervals. Preparation validates every label/tooltip and image before
registration. Modal/pending actions block another request; lost registration
fails once without emitting navigation. Cancellation removes only owned controls
and dialogs. Desktop retains authenticated account identity, dial completion,
remote/map handoff and unavailable-page feedback. View Account opens the existing
overview; statement/transfer/loans/Done remain unavailable. General bank security,
transactions and interest are unsupported. Loan-rate policy stays in the selected
bank-account provider until L2a splits the rule/view. [Evidence](evidence/cpp-bank-menu.md)
records the recovered contract and focused checks. The historical M11b3d2 menu
API below describes its earlier implementation only.

## L1d14 C++ Finance pane

FinancePane owns fixed framing, loading text, first poll, strict polling interval,
previous-balance sentinel/delta formatting and Close/Account intents in C++.
The view and staged page preparation retain their mechanisms. All thirteen
existing desktop.finance IDs remain under frozen base-qualified catalog lookup.
Labels and tooltips preflight before registration; full totals/columns prepare
before a page and its control captions publish together. Raw account/bank values
stay independent of translated captions. No gameplay rule or Lua UI API is added.

Poll immediately on the first positive-speed Desktop update, then only after
more than five integral UI seconds. Speed gates delivery without scaling this
clock. Unsigned elapsed seconds preserve the source wrap adapter. Previous -1
or equal balance suppresses the delta. Signed comparison chooses the positive/
negative pattern; subtraction wraps at 32 bits. C++ subtracts unsigned values and
bit-casts the result to signed, preserving native output without signed overflow.
Commit the previous value/deadline only with an accepted page. A preparation or
registration failure freezes the view, discards intent and reports once.

The one-account source model supplies the displayed total and row. Native account
collections, failed lookup/authentication and current-account switching remain
outside this model. Native epoch time becomes UI time; previous displayed balance
is held as a value instead of parsed from translated captions. Reference English
keeps fixed columns and split loading tokens; translated loading stays whole.
Dense-column fit and RGBA8 overlay quantization remain rendering limits.

Desktop still owns local selection, positive-speed updates, the checked account
dial, remote/map/sibling lifetimes and close audio. The shared desktop-local-v1
navigation API remains; it grants no finance presentation API. Retire
desktop.finance, scripts/desktop_finance.lua, desktop-finance-v1, three exports
and five hosts under base 0.88.0/runtime v88. Eleven providers remain: four game
rules/data, five pending C++ controllers/services and two mixed cases. v87 saves
reject unchanged without conversion or saved field/schema/wire changes.
Catalog-only translations preserve gameplay identity. Transactions, economic
rules and recurring gameplay acceptance stay separate. [Evidence](evidence/cpp-finance-pane.md)
records current recovery and checks. The M11b3d1 API below is historical.

## L1d13 C++ Mail composer

MailComposer owns fixed framing, Close/Clear/unavailable Send, reply prefill and
contact/file menus in C++. Existing desktop.compose catalogs remain independently
translatable through frozen base-qualified lookup. Raw draft, recipient and file
identities are separate from displayed labels. No game rule or new Lua UI API
is added. Delivery, incoming Data and mission execution stay unsupported.

Retained editing uses the existing 127/127/32768-byte limits, whole graphemes,
IME preview isolation and stamped input ownership. Only visible committed fields
enter SessionDraft on retirement or save. Clear publishes three single-space
fields and cleared attachment metadata together, stops pending captions and
leaves both picker lists open. These actions do not save by themselves.

Reply stages full targets before handoff, preserving attachment metadata. To
uses 1 ms, Subject uses the fitted target's byte count times 50 ms, and Body
uses 1000 ms. Empty targets never overwrite accepted text. Typing does not cancel
pending reveals; pause does not stop them. Contact selection replaces only To's
pending reveal. Preparation failure preserves the accepted pane/draft. A live
action or registration failure freezes work, stops input and reports once.

Contacts snapshot mission order and duplicates. Files snapshot software values,
display ascending memory slots and resolve a captured raw title against fresh
inventory at selection, choosing the lowest current matching slot. Missing titles
clear metadata. This retains the source adapter: native files use sparse file
indices and copied Data, and an unmatched native selection retains old Data.
Those native data/identity semantics need a separate model contract. Empty rows
have no selection callback or tooltip. Both lists can coexist; the newest draws
and receives overlapping hits last. Native row sizes, spacing and integer fan
pacing remain; no scrolling or viewport clamping is added.

desktop.compose, scripts/desktop_compose.lua, five exports and 29 hosts retire
under base 0.87.0/runtime v87. The shared desktop-compose-v1 flag remains solely
for Desktop navigation's composer_open, open_composer and open_reply hosts.
It grants no composer provider API. Twelve modules remain: four game rules/data,
six pending C++ controllers/services and two mixed cases. v86 saves reject
unchanged without conversion or save wire/schema changes. Translation-only
contributions preserve gameplay identity. [Evidence](evidence/cpp-mail-composer.md)
records current recovery and adapters. M13b1/M13b2/M13c1/M13c2 below are historical
provider contracts, not available composer extension APIs.

## L1d12 C++ Mail reader

MailReader owns fixed catalog framing, sender/date/subject headers, 100 ms
reveals, body sections, identity polling and Close/Delete/Reply in C++. Entry
mail/host values stay copied. SessionText resolves through its saved producer
authority; framing uses frozen base-qualified catalogs and the existing game
calendar. Links retain list order. Codes retain the source adapter's unsigned
byte sort. Fresh native BTree helpers traverse root/left/right, so byte sorting
is not native ordering parity. Recovering native tree order needs a separate
message-data contract; this slice preserves the accepted standalone adapter.

All existing mail and calendar IDs remain. Full labels/tooltips/headers and
scrolling body prepare before local-pane replacement and notification selection.
English reference wrapping/clipping and Unicode shaping/range keep their existing
mechanisms. Headers reveal while paused; identity polling uses integral UI seconds
under the source unpaused gate, immediately once and then after unsigned elapsed
seconds exceeds one. Index plus persistent ID replaces native pointer equality.

Close and stale actions request retirement without deletion. Delete removes only
the live captured entry; existing serialization persists it at the next normal
save. Reply prepares strict UTF-8 fields bounded to 65536 bytes each and rechecks
identity before handoff. Desktop and the selected composer still validate/preflight
before replacing the reader or draft. Delivery, sending, incoming data and world
rules remain separate. Registration/preparation failure freezes the reader,
retains accepted controls and reports once. A composer handoff error remains a
Desktop/composer failure and retains the reader/draft.

Retired: desktop.mail, scripts/desktop_mail.lua, three exports and sixteen hosts.
The shared desktop-mail-v1 flag still grants Desktop navigation's open_mail host;
it grants no reader provider API. Base 0.86.0/runtime v86 mark the removal.
Thirteen modules remain: four game rules/data, seven pending C++ controllers/
services and two mixed cases. v85 saves reject unchanged without conversion or
save wire/schema changes. Translation-only packs preserve gameplay identity.
[Evidence](evidence/cpp-mail-reader.md) records native reads, source adapters and
checks. Historical M13a/M13b reader APIs below remain provenance.

## L1d11 C++ Software launcher

SoftwareLauncher owns seven categories, grouping/highest-version selection,
version copies, fan motion, retained anchors, strict >1000-ms one-shot hover and
menu cues in C++. First title order and first copy on equal versions remain;
version rows keep every matching copy. Category availability freezes on entry,
while later scans read fresh validated inventory. Empty available categories retain
their selection/cue behavior; unavailable hover clears visible submenus without
inventing a new selection. Motion uses UI time; the deadline follows the source
HUD pause gate.

All 23 catalog IDs remain. Frozen base-qualified labels/tooltips/version and
notice patterns prepare before publication. Menu/anchor/category/notice/close and
bounded cues still commit together after preparation and live ownership checks.
Failure keeps accepted rows, stops motion/deadline, discards staged cues and
reports once. Shared modals, blank-release observation, foreign controls and
cancellation retain their mechanisms. Desktop keeps navigation and sibling order.

The three starting identities File_Copier/File_Deleter/Tutorial still use a
limited metadata adapter. It is now explicit temporary C++ data, not an arbitrary
catalogue or a modding API. Native catalogue recovery must define base-pack-owned
metadata and its session-model contract separately. Slot-order scans remain a
source adapter for native sparse file-array order. Canonical one-decimal float
selection remains independent of translated labels. The C++ owner receives
the canonical selection after revalidation. Tutorial attaches through the
session task registry before the menu closes and requests full-gain
`sounds/runsoftware.wav`. Unsupported tools retain the catalog notice.
Absent/unmatched copies close silently.

desktop.software, scripts/desktop_software.lua, five exports
and twelve hosts retire under base 0.85.0/runtime v85. The shared
desktop-software-v1 flag still gates the two legacy Desktop navigation hosts; it
grants no launcher API. Fourteen modules remain: four game rules/data, eight
pending C++ controllers/services and two mixed cases.
v84 sessions reject unchanged without conversion or save wire/schema changes.
Catalog-only changes preserve current identity. No game rule, provider state,
formatter style or catalog key is added. M12c2 below records the historical API.
[Evidence](evidence/cpp-software-launcher.md) records fresh native reads and limits.

## L1d10 C++ Status pane

StatusPane owns the stored-rating label mapping, displayed grade, legal adapter,
50-ms reveal and Close intent in C++. It snapshots the two saved indices on entry;
reopen to see changes. Uplink indices 0..16 map to 17 labels and grade 17-index;
Neuromancer indices 0..10 map to eleven labels. Other indices fail before replacing
the current pane. The session model's wider validated integer range is unchanged.
Rating progression is a separate game rule and is not implemented here.

All 35 catalog IDs remain, including native Veteren and TERMINAL spellings.
Frozen base-qualified catalogs retain labels and typed templates. Full targets,
glyphs and tooltips prepare before controls register; changed prefixes prepare
together before publication. Captions follow UI time while gameplay is paused,
using the existing stored-float/grapheme mechanism. Close checks publication,
registration, shared modals and pending intent. Failure freezes accepted captions,
discards Close and reports once; cancellation removes owned controls/dialogs.

The source model still has no conviction records or award flags: the pane shows
initial legal None and no awards. No fake record or award host is added. Desktop
retains navigation, pane/map/layout/remote/dialler ownership and close audio.
Transient reveal/view state is unsaved.

desktop.status, scripts/desktop_status.lua, desktop-status-v1, exports start/
activate and hosts present/value/text/caption/request_close retire under base
0.84.0/runtime v84. Fifteen modules remain: four game rules/data, nine pending C++
controllers/services and two mixed cases. v83 sessions reject unchanged without
conversion or save wire/schema changes. Catalog-only changes preserve current
identity. No game rule, provider state, formatter style or catalog key is added.
M12b below records the historical API. [Evidence](evidence/cpp-status-pane.md)
records fresh native recovery, all 28 label comparisons and retained adapters.

## L1d9 C++ Memory pane

MemoryPane owns slot/group lookup, empty/program palettes, first/last outlines,
file/version captions, hover and Close in C++. It presents the validated numeric
capacity and nonoverlapping SessionSoftware intervals. Titles remain saved UTF-8
labels. Labels appear only at the actual first slot, including when scrolling into
a continuation. Native task targeting, other file types and special task
highlighting remain unsupported.

Frozen base-qualified catalogs retain all ten titles, tooltips and numeric/file
patterns. Title, tooltip, full page and images prepare before registration. Refresh
prepares all rows and capacity before publishing; failure preserves the accepted
snapshot/page/offset/thumb, blocks later actions and reports once on current UI
time. Ownership, modal and pending-close guards remain scoped; cancellation removes
only owned controls/dialogs. Cached gradients retain source alpha/interpolation,
with only the two palettes used by the source model.

Desktop retains offset/group across local-pane replacement and keeps navigation,
map/layout/remote/dialler ownership and close audio. Inventory polling pauses with
game time; scrollbar observation/hover remain live, and release/focus loss ends a
grab beneath shared modals. Refresh still compares all capacity/software fields,
beyond native file-count invalidation. Transient view state is unsaved.

desktop.memory, scripts/desktop_memory.lua, desktop-memory-v1 and exports
start/refresh/activate retire under base 0.83.0/runtime v83, together with all twelve
presentation/query/action hosts. Sixteen modules remain: four game rules/data, ten
pending C++ controllers/services and two mixed cases. v82 sessions reject unchanged
without conversion or save wire/schema changes. Catalog-only changes preserve
current identity. No game rule, provider state, formatter style or catalog key is
added. M12a3 below records the historical API. [Evidence](evidence/cpp-memory-pane.md)
records fresh native recovery, retained source adapters and verification limits.

## L1d8 C++ Hardware pane

HardwarePane owns CPU aggregation, displayed bandwidth cap, ordered list formatting,
caption timing and Close/View Gateway intents in C++. It reads one validated entry
snapshot. CPU/bandwidth/memory and upgrades reveal at 50 ms per grapheme; devices
use 1000 ms. Empty devices end with None without a newline; empty upgrades retain
the newline. Saved security/upgrade labels remain verbatim. Native item identities
and upgrade flags still use the existing source-model adapter, with no purchases
or world effects.

Base-qualified frozen catalogs retain numeric/list patterns, titles, tooltips and
empty labels. Full target/glyph preparation finishes before controls register.
Every changed caption prefix prepares before any publish. UI time advances while
game time is paused. Fixed actions check publication, registration ownership,
shared modals and pending intent; cancellation removes only owned controls/dialogs.
Failure freezes the accepted captions, discards intents and reports once.
Desktop retains navigation, lazy gateway metadata, pane/map/sibling replacement,
layout publication and close audio. No transient pane state is saved.

desktop.hardware, scripts/desktop_hardware.lua, desktop-hardware-v1 and
start/activate/present/value/cpu/item/text/stat/list/request retire under base
0.82.0/runtime v82. Seventeen modules remain: four game rules/data, eleven pending
C++ controllers/services and two mixed cases. v81 sessions reject unchanged without
conversion or save wire/schema changes. Catalog-only changes preserve current
identity. No new game rule, provider state or catalog key is added. M12a1b below
records the historical API. [Evidence](evidence/cpp-hardware-pane.md) records native
recovery, retained adapters and the verification boundary.

## L1d7 C++ Desktop gateway layout

GatewayLayout owns fixed title/tooltips, slot occupancy and Close intent in C++.
CPU/security slots below installed counts are occupied; memory uses integer
memory/8 slots; modem and power are occupied. The modem tooltip displays the
minimum of installed modem and definition bandwidth. CPU speeds use the existing
numeric source-model adapter; security labels remain verbatim. These are read-only
presentation decisions, with no hardware purchase or simulation effect.

All nine gateway.layout.* catalog IDs remain available to translation packs.
Frozen title/tooltip formatting and glyph validation finish before control
registration. Required images prepare before publication; unused diagrams/types
are not loaded. Existing geometry, intrinsic drawing, hover feedback and clipping
retain their mechanisms. Slot releases remain inert. Close checks live publication,
registration ownership, shared modals and pending intent. Failure reports once
without retry; cancellation removes only owned controls/dialogs.

Desktop retains entry/close publication, local/map retirement, retained compact/
expanded owners, camera/phase handoff, sibling ordering and the close cue. The
layout emits one Close intent without saving or mutating session state. Gateway
and world rules keep their separate owners.

desktop.gateway-layout, its module, desktop-gateway-layout-v1 and start/activate/
present/count/value/cpu/security/place/request_close retire under base 0.81.0/
runtime v81. Eighteen modules remain: four game rules/data, twelve pending C++
controllers/services and two mixed cases. v80 sessions reject unchanged without
conversion or save wire/schema changes. Catalog-only changes preserve current
identity. No new game rule, provider state or catalog key is added. M12a2 below
describes the historical API. [Evidence](evidence/cpp-gateway-layout.md) records
native recovery, retained source/rendering adapters and checks.

## L1d6 C++ Desktop dialler

DesktopDialler owns the fixed (100,100) keypad, zero time boundary and strict
elapsed >109-ms pacing, protocol-byte scan, prefix/highlight, quarter-gain digit cues and
one-shot completion in C++. Each eligible update scans to at most one digit 1..9,
skipping other bytes. An invalid tail consumes one update; completion follows at
the next eligible update. Large gaps do not catch up. Pause retains the boundary.

Shared PhoneDialler presentation prepares images, textures, captions and control
registrations. Nine preload commands remain a standalone preparation choice;
native loads samples on demand. Candidate presentation and bounded cues prepare
before publication. Failure freezes the last accepted keypad, discards undrained
cues and reports once. Cancellation removes only owned controls and clears pending
completion. Registration ownership is checked before updates and completion.
Completion remains available once while controls stay registered, so Desktop can
route before retiring them. Desktop retains singleton replacement, pause gating,
route/permission validation, destination preparation and connection publication.

The controller no longer receives ContentSet or activates a provider. Protocol
numbers require at most 63 printable ASCII bytes; key identities remain
untranslated. No catalog key, game rule or provider state is added. desktop.dialler,
its module, desktop-dialler-v1 and
start/advance/show/display/complete/cache_sound/play_sound retire under base
0.80.0/runtime v80. Nineteen modules remain: four game rules/data, thirteen pending
C++ controllers/services and two mixed cases. v79 sessions reject unchanged;
no converter or save wire/schema change is added. Catalog-only changes preserve
current identity. M11b3b1 below describes the historical API.
[Evidence](evidence/cpp-desktop-dialler.md) records native recovery, adapters and
checks. Custom connection/navigation rules remain separate pending owners.

## L1d5 C++ Desktop expanded map

ExpandedMap owns visibility/color, strict elapsed >200-ms stipple pacing, zoom,
location toggles, Save/Load/Cancel and connection intents in C++. Referenced nodes
are green, display-2 nodes orange, others white; localhost, routed nodes and saved
nodes with display >0 are visible. Pause retains the animation boundary and each
eligible update advances one phase. Existing geometry, projection, label layout,
hover, clipping and ordinary/DEFCON drawing keep their mechanisms.

Save copies the complete ordered route, including localhost, while connected or
disconnected. It reveals map.expanded.connection-saved at 50 ms per grapheme.
Disconnected location input toggles that hop and stages sounds/addlink.wav at
quarter gain. Load restores the independent snapshot, or localhost when empty;
Cancel resets a planned route or requests Close at localhost/while connected.
Load/reset are silent. Connected location/Load reveals map.expanded.cannot-modify.
Zoom retains native float steps and slider mapping, clamped to 1..4. Connect and
Close remain typed intents consumed by Desktop's separate controllers.

Frozen base-qualified catalogs retain labels, tooltips, hover and status text.
They can be translated without replacing actions or changing gameplay identity.
Text, candidate state, controls and cues prepare before publication; failure
retains the old route/snapshot/view, discards cues and reports once. Publication,
route/connection freshness, shared modals and cancellation retain their guards.
Save itself writes no files; existing session persistence remains the adapter for
the snapshot. Native map-owned snapshot lifetime is not a save-format claim.

The desktop.expanded-map behavior/module, desktop-expanded-map-v1,
desktop-route-snapshot-v1, desktop-route-edit-v1 and their hosts retire under
base 0.79.0/runtime v79. Twenty modules remain: four game rules/data, fourteen
pending C++ controllers/services and two mixed cases. v78 sessions reject unchanged;
no converter, save schema, rule or provider state is added. M11b1b2/M11b2a/M11b2b
below describe historical APIs. [Evidence](evidence/cpp-expanded-map.md) records
fresh native recovery, retained adapters and the verification boundary.

## L1d4 C++ Desktop compact map

CompactMap owns a strict elapsed >100-ms stipple threshold, one phase per eligible
update and fixed expand/disconnect intents. Pause retains the boundary; no catch-up
occurs. Map/corner release requests expansion; the connected strip requests
disconnect. The disconnected strip remains invisible and inert. Requests capture
route/connection state and recheck the bound GameSession publication when consumed.
Shared modals block input and a pending request cannot be overwritten.

Geometry, selected ordinary/DEFCON bitmap, projection, stippled routes/markers,
border/hover, caption rendering and clipping keep their C++ mechanisms. The three
map.* catalogs remain translatable without changing timing or actions. Text/image
preparation finishes before registration. Cancellation removes only owned controls
and feedback. Desktop retains mode publication, phase/boundary handoff and checked
route/connection consumers; this component does not mutate routes, save, consume
RNG, play audio or open destinations itself.

desktop.compact-map, desktop-compact-map-v1 and advance/activate/expand/disconnect/
show_message retire under base 0.78.0/runtime v78. Twenty-one modules remain: four
game rules/data, fifteen pending C++ controllers/services and two mixed cases.
v77 sessions reject unchanged without conversion or save wire/schema change.
Catalog-only changes preserve current identity. No rule or provider state is added.
[Evidence](evidence/cpp-compact-map.md) records the native contract, retained
integer-clock/raster limits and checks. M11a3a below describes the historical API.

## L1d3 C++ Desktop notifications

HudNotifications owns fixed 1000-ms arrivals, 300-ms mission reflow and selected-
icon open/close requests. Mail slots precede missions and retain geometry during
compaction; missions retarget only after accepted movement finishes. Missing
controls are arrivals and request one sounds/newmail.wav cue at 0.25 gain each.
Existing controls, reflow and selection produce no new cue.

Frozen catalogs retain generic tooltips, the typed subject/sender hover pattern
and producer-scoped SessionText. Kind/index/persisted-ID and GameSession publication
guards still validate callbacks, selection and pending requests. Shared modals block
input; UI movement continues independently of pause. Refresh runs only while the
session speed is positive, apart from initial preparation.

New rows/text/cues preflight together. Failure retains accepted rows/movement,
discards pending navigation/audio and stops the owner with common feedback.
The 512-command bound, publication/start gating, save-retry behavior and shared
EffectPlayback cache/voice/mute mechanisms retain their existing contracts.
Cancellation and owner retirement discard undrained work. No message delivery,
mission execution, world rule, RNG or save mutation is added.

desktop.notifications, desktop-notifications-v1, desktop-notifications-sounds-v1
and duration/activate/arrive/open/close/show_message/play_sound retire under base
0.77.0/runtime v77. Twenty-two behaviors/modules remain: four game rules/data,
sixteen pending C++ controllers/services and two mixed cases. v76 sessions reject
unchanged without conversion or save wire/schema change. Catalog-only changes
preserve current identity. [Evidence](evidence/cpp-hud-notifications.md) records
native/source contracts and checks. M11a2b/M10d6 below are historical APIs.

## L1d2 C++ Desktop toolbar

HudToolbar owns fixed 200/300/400/500/600-ms button movement and click routing.
Clicking the acknowledged local pane requests close; other pane buttons request
that destination. Software emits an independent toggle intent. A shared modal
blocks activation without stopping movement. One pending request remains until
consumed; a failed destination preparation does not change selection.

Catalog contributions still translate hud.toolbar.* captions/tooltips. Captions
are metadata on image-only controls. Image state swaps, opaque drawing, clipping,
clock rebasing and identity-scoped cancellation retain their C++ mechanisms.
Toolbar input does not mutate sessions, consume RNG, save or open destinations.
Desktop and the selected pane/launcher consumers retain those responsibilities.
The remaining navigation/pane APIs are scheduled for separate retirement.

desktop.toolbar, desktop-toolbar-v1, duration/activate and navigate/show_message
hosts retire under base 0.76.0/runtime v76. Twenty-three behaviors/modules remain:
four game rules/data, seventeen pending C++ controllers/services and two mixed.
v75 sessions reject unchanged; no conversion or save wire/schema change is added.
Catalog-only contributions preserve current gameplay identity. No rule or saved
provider state is added. [Evidence](evidence/cpp-hud-toolbar.md) records the native
contract, standalone ownership and check boundaries. M11a2a below is historical.

## L1d1 C++ Desktop header

desktop.header and desktop-header-v1 are retired. HudHeader owns visible speed
selection, pause/resume and logoff intent in C++. Pause opens the fixed
hud.pause.title/body catalogs before committing speed zero; both title and Close
resume at one. Visible speed controls select 0..3 without resetting the clock.
Stored speed four remains valid state with no selected visible icon. Shared
modal ownership blocks header actions while another dialog is open.

Date/calendar formatting, route-address display, images and rendering keep their
existing C++ owners. The header never advances game time, saves, disconnects or
plays logoff audio; those remain with the clock/session/Desktop consumers. Catalog
contributions translate captions/tooltips without changing input behavior.
Preparation/late text errors preserve ownership and accepted speed. Cancellation
removes only owned controls/dialogs and emits no later intent.

Base 0.75.0/runtime v75 leave 24 behaviors/modules. v74 sessions reject unchanged
without conversion or a wire/schema change; catalog-only contributions retain
current identity. No game rule or provider state is added.
[Evidence](evidence/cpp-hud-header.md) records native/source reads, checks and
limits. M11a1 below describes the historical UI API, which no longer authorizes
header replacements.

## L1c9 C++ gateway boot

session.boot, gateway-boot-v1 and gateway-boot-sounds-v1 are retired. GatewayBoot
owns the blank wait, 5000-ms resize, previous-frame progress/package sampling,
fourteen check rows, quarter-gain done cues and completion intent in C++.
Completion retains accepted rows until Frontend prepares Desktop and saves the
completed session. Save retry repeats publication without replaying boot.

The first download title, percent format and tooltips preflight before candidate
publication. Later package/check text prepares transactionally at its phase;
failure keeps accepted controls, feedback and Return, discards staged audio and
stops future work. Fixed boot.* catalogs and shared Return text remain
localizable; translation contributions cannot change timing, packages, rows,
cues or navigation. Native literal hardware claims remain text, not game rules.

Base 0.74.0/runtime v74 leave 25 behaviors/modules. v73 session identities reject
unchanged without conversion or a wire/schema change. Catalog-only contributions
retain current gameplay identity. No persistent provider state or world rule is
added. [Evidence](evidence/cpp-gateway-boot.md) records fresh native/source reads,
the first-frame preparation decision and verification limits. M9c2/M10d4b below
record historical UI APIs; they no longer authorize boot replacements.

## L1c8 C++ initial loading

onboarding.initial-loading and initial-loading-v1, initial-loading-scene-v1,
initial-loading-dialler-v1, initial-loading-handoff-v1 and initial-loading-sounds-v1
are retired. LoadingSequence owns both Initial and Gateway flow in C++, with no
VM/provider lookup or presentation hosts. Initial keeps its native scene,
strict waits, 234.773.0.666 digits, acknowledgement and quarter-gain cues.
Frontend retains audio execution, preferences/music and checked About publication;
world/session creation stays with its existing later owner.

The two base-qualified onboarding.loading.connecting/acknowledging catalogs and
Return text stay localizable. Catalog contributions cannot change choreography.
Staged scene/caption/dialler/cue failure retains accepted controls, feedback and
Return, cancels future work and publishes no partial effects. No game rule or
persistent content state is added.

Base 0.73.0/runtime v73 leave 26 behaviors/modules. v72 sessions reject unchanged
without conversion or a wire/schema change. Catalog-only changes retain current
gameplay identity. No distribution example existed. [Evidence](evidence/cpp-initial-loading.md)
records native/source checks and remaining limits. M8a2–M8a5/M10d4a below record
historical UI APIs, which no longer authorize replacements.

## L1c7 C++ gateway connection

onboarding.gateway-connection, gateway-connection-v1, gateway-connection-dialler-v1
and gateway-connection-sounds-v1 are retired. LoadingSequence's Gateway kind uses
fixed C++ scene/digit/caption/cue phases and the existing transactional mechanisms,
strict timer-before-movement
ordering, cancellation and view preparation. The two base-qualified
gateway.connection.establishing/acknowledging IDs remain localizable. Catalog
contributions cannot change address, geometry, timing, controls or cue requests.

All gateway-only presentation/dialler/completion hosts are removed, as are its
sound grants. Initial loading retained its legacy API until L1c8 above. Eleven
entry preloads and departure/arrival/digit cues keep quarter gain; acknowledgement
and completion stay silent. Late caption errors discard staged effects/cues while
retaining accepted controls, feedback and Return. Future art still prepares before
replacing explanation. Frontend retains sound execution, completion/session/save
publication and retry without replaying accepted choreography. No new game rule,
world operation or persisted Lua state is introduced.

Base 0.72.0/runtime v72 leave 27 behaviors/modules. v71 identities reject unchanged
without a converter or wire/schema change. Translation-only changes retain the
current gameplay identity. No distribution example existed. [Evidence](evidence/cpp-gateway-connection.md)
records native/source checks and verification limits. M8b7/M10d4b below describe
historical APIs; their gateway contracts no longer authorize replacement packs.

## L1c6 C++ gateway explanation

onboarding.gateway-explanation and gateway-explanation-v1 are retired.
GatewayExplanation uses five fixed base-qualified gateway.explanation catalogs
and C++ Done/Return intent. Text is immediate; no caption timer is introduced.
Server art is required and uses the existing fixed resource/geometry/alpha path.
Page text/tooltips and artwork prepare before controls publish, and the texture
uploads before replacing the locked map.

The present/request_connection/show_message hosts are removed. Catalog
contributions translate title/subtitle/body/Done/tooltip without omitting art,
suppressing the page or substituting navigation. Matching-window Enter/keypad
Enter still invokes the retained Done callback. Escape stays unbound. Preparation
failure keeps feedback/Return and the saved map/checkpoint; connection failure
keeps the accepted page for retry. Cancellation drops controls and pending intent.
Later scene assets, timing/audio and checked completion remain with the connection
consumer. The rent description performs no charge or game-state mutation.

Base 0.71.0/runtime v71 leave 28 behaviors/modules. v70 identities reject unchanged
without conversion or schema/wire changes. No distribution example existed.
[Evidence](evidence/cpp-gateway-explanation.md) records native/source and catalog
checks. M8b6 below describes the historical provider API.

## L1c5 C++ gateway selection

onboarding.gateway-selection and gateway-selection-v1 are retired. NearestGateway
uses fixed gateway.* catalogs, eight stable slots, both map variants and a
2000-ms whole-grapheme help reveal. Catalog contributions translate title/help,
city labels and the formatted location-tooltip with its named city argument.
They cannot suppress the map, change slots/timing or substitute click behavior.

world.gateway-locations remains a host-free selected Lua game-data provider.
The shared resolver queries x/y for every slot with the selected map variant and
validates x 0..593/y 0..314. C++ projects the accepted coordinates into its fixed
canvas. Invalid values, script errors or exhausted budgets reject the candidate
without a default fallback or partial markers. Custom coordinates retain the
same index/map persistence contract and must be deterministic for that snapshot.

The UI coordinate/defcon_map/present/location/request_gateway/show_message hosts
are removed. Frontend retains the registration until model/texture preparation,
checked profile publication before committing a choice, write-failure retry and
explanation-failure retry/Return. No native world mutation moves into this UI
owner. Cancellation drops requests, callbacks and caption work.

Base 0.70.0/runtime v70 leave 29 behaviors/modules. v69 identities reject
unchanged without conversion or schema/wire changes. No distribution example
existed. [Evidence](evidence/cpp-gateway-selection.md) records the current contract;
M8b5a below describes the retired UI API. The later world.gateway-locations API
remains supported independently of that historical map host.

## L1c4 C++ registration

`onboarding.registration` and `registration-v1` are retired. RegistrationScreen
uses fixed base-qualified registration.* catalogs and C++ form/submission logic.
Configured input still owns editing, masking, IME and keyboard Done. C++ bounds
the three submitted values at 63/32/32 bytes without splitting graphemes or
rewriting fields. It compares the equally bounded selected placeholder and keeps
the native first-error order before portable/read-only profile preflight.

The text/present/field/prefix/already_registered/check_name/accept/show_message
hosts are removed. Catalog contributions retain form/feedback translation and
gameplay identity, including the localized placeholder. They cannot suppress the
form, change validation limits/order or substitute an accepted draft. One accepted
draft per visit also guards literal NEWAGENT. Return/cancellation drops pending
intents; unexpected failures preserve fields and common feedback/Return.

Frontend keeps checked membership/gateway preparation, retry and later profile
publication. No profile write or native Script33 world mutation moves into this
UI owner. No distribution example existed. Base 0.69.0/runtime v69 leave
30 behaviors/modules. v68 identities reject unchanged without conversion or
saved schema/wire changes. [Evidence](evidence/cpp-registration.md) records mapping,
extensions and checks. M8b4b below describes the historical provider API.

## L1c3 C++ public-server membership

`onboarding.public-server-membership` and `public-server-membership-v1` are
retired. PublicServerMembership uses CatalogSet without a provider/VM. C++ owns
immediate presentation and Menu/Registration intents. The seven base-qualified
IDs are public-server.title and public-server.membership.subtitle/body/cancel/
cancel-tooltip/continue/continue-tooltip. Catalog contributions retain translation
and gameplay identity. Return/keypad Enter activate the retained Continue control;
Escape has no action. The description's 3000-credit value remains display text.

The present/request_menu/request_registration/show_message hosts and transient
provider requirement for embedded membership are removed. Packs can no longer
suppress/re-present membership or intercept/redirect its actions through this API.
Desktop's general public-page routing keeps its owner. Frontend/Desktop retain
checked destination preparation, shared controls/dialogs, cached menu return and
cancellation. Standalone text failure keeps Return/common feedback; embedded
failure throws. No distribution example existed.

Base 0.68.0/runtime v68 leave 31 behaviors/modules. v67 identities reject unchanged
without conversion or saved schema/wire changes. [Evidence](evidence/cpp-public-server-membership.md)
records the native/source mapping and checks. M8b3 below describes the historical
provider API.

## L1c2 C++ public-server menu

`onboarding.public-server-menu` and `public-server-menu-v1` are retired.
PublicServerMenu uses CatalogSet without a provider/VM. C++ selects the fixed
public-server.title, public-server.menu.subtitle/about/about-tooltip/register/
register-tooltip IDs in the base namespace, the two 500/1000-ms concurrent
movements and About/Membership destinations. Catalog contributions retain
localization and gameplay identity. The retired API no longer lets packs suppress
the menu, redirect its options, change timing or intercept actions with a message.

The present/request_about/request_membership/show_message hosts and transient
provider requirement for embedded menus are removed. Desktop's general
public-page routing and membership provider keep their current contracts. Shared CPU
images, checked text/tooltip/image preparation, destination rollback and owned
cancellation remain C++. Embedded failure throws before publication; standalone
failure keeps Return/common feedback. No distribution example existed.

Base 0.67.0/runtime v67 leave 32 behaviors/modules. v66 identities reject unchanged
without conversion or saved schema/wire changes. [Evidence](evidence/cpp-public-server-menu.md)
records the native/source mapping and checks. M8b2 below describes the historical
provider API.

## L1c1 C++ public-server About

`onboarding.public-server-about` and `public-server-about-v1` are retired.
PublicServerAbout uses CatalogSet and fixed base-qualified public-server.title,
public-server.about.subtitle/body/ok/ok-tooltip IDs. C++ owns geometry, 2000-ms
caption reveal and menu intent from OK/Return/keypad Enter. Catalog contributions
retain localization and preserve gameplay identity; they cannot suppress the
page/action, change timing or show a script-defined message.

The present/request_menu/show_message hosts and embedded About requirement for
a transient selected provider are removed. Desktop's general public-page routing
capability and the remaining menu/membership providers retain their current
contracts. Shared PublicServerControls needs catalogs only and claims a dialog
only after successfully showing it. Cancellation removes owned registrations,
stops reveal and clears intents while preserving foreign overlays/controls.

Preparation failures keep fixed feedback/Return in standalone use; embedded
failure throws before destination publication. Base 0.66.0/runtime v66 leave
33 behaviors/modules. v65 identities reject unchanged without conversion or saved
schema/wire changes. No distribution example existed for this API.
[Evidence](evidence/cpp-public-server-about.md) records mapping and checks.
M8b1 below describes the historical provider API.

## L1b6 C++ startup routing

`onboarding.startup` and `onboarding-startup-v1` are retired. C++ startup_policy
chooses saved flag or observed roster emptiness and maps known transitions to a
flag. New User sets true; return/resume/connection/boot/logoff clear false.
Frontend retains explicit directory selection, checked settings, destination
publication and Yes/No retry. No policy context or host grant remains.

Packs cannot invert startup, override transition flags or insert policy errors.
Catalog contributions can translate preferences.startup.failed/update.failed;
IDs remain stable and gameplay identity stays independent of text. Startup
failure text now refers to settings or the roster. Native/source differences
and absent-version/retail-options limitations remain explicit.

Settings-only retry retains a computed bool, not an event to reevaluate. A newer
transition supersedes it. Settings failure preserves published screen/world
owners; read/roster failure retains login and explicit retry. No path or private
input is interpolated into feedback. Preferences v1 and session/checkpoint
formats are unchanged. Base 0.65.0/runtime v65 leave 34 behaviors/modules; v64
identities reject unchanged without conversion. No distribution example existed.
[Evidence](evidence/cpp-startup-routing.md) records mapping, checks and limits.
M8c2 below describes the historical provider API.

## L1b5 C++ load feedback and restore intent

`login.load-feedback`, `login-load-feedback-v1` and `login-restore-v1` are retired.
LoginLoading takes CatalogSet plus captured gameplay identity. C++ maps typed
read errors, legacy/mismatch and unsupported saved-provider-state outcomes to
base-qualified ui.load catalogs. Compatible standalone selected/connected records
produce one owned restore intent; unrelated modals block it. Frontend keeps
checked destination preparation/publication and explicit retry. Code and
credentials stay out of feedback selection.

The show_message/request_restore VM hosts and suppression/deferred/redirect
fixtures are gone. Packs cannot choose decode-only mode or intercept restoration.
Normal catalog contributions translate fixed feedback without changing gameplay
identity. A later failed read clears an earlier pending candidate. Cancellation
clears pending/result/error state and closes only this owner's box. Presentation
errors show fixed feedback and disable the owner; ordinary read/compatibility
failures stay retryable. Required provider state is rejected, never discarded.

Base 0.64.0/runtime v64 record 35 remaining behaviors/modules. v63 sessions reject
unchanged without conversion or saved schema/wire changes. No distribution
example existed for this API. [Evidence](evidence/cpp-login-loading.md) records
native/source mapping, checked storage/destination boundaries and actual checks.
M7c2/M7c3a below describe the historical provider APIs.

## L1b4 C++ agent retirement

`login.retire-agent` and `login-retirement-v1` are retired. LoginRetirement uses
CatalogSet directly. C++ owns bounded prompt membership, confirmation/rejection,
close-before-current-Name reread and checked retirement followed by roster refresh.
Empty Yes skips work. Storage failures still refresh and add no dialog. Explicit
active/retired directory configuration, storage integrity and session protection
retain their existing owners. Code is never used here.

The prefix/agent_exists/retirement_available/show_message/show_prompt/
show_confirmation/retire_agent/refresh_roster hosts and dry-run example are gone.
Packs cannot suppress confirmation, redirect the target or perform retirement
through Lua. Old capability requirements and missing-target replacements reject
explicitly. Base-qualified login.retire and ui.retirement/ui.action catalog IDs
remain available through normal translation selection and typed formatting.
Translation-only packs cannot intercept file operations and preserve gameplay
identity. Name is literal argument data, not a template.

Base 0.63.0/runtime v63 record 36 remaining behaviors/modules. v62 sessions reject
without changing bytes/mtimes; no converter or saved schema/wire change is added.
[Evidence](evidence/cpp-login-retirement.md) records native mapping, ownership,
checks and limits. M7b2 below describes the historical API.

## L1b3 C++ roster selection

`login.select-agent` and `login-roster-v1` are retired. LoginRoster uses the live
row caption as Name and the native PASSWORD filler for Code, through the existing
50-ms-per-grapheme guarded animation. Code renders as asterisks; the fixed filler
preserves the native mask length. It is not a credential or visible prose.
Selection does not read/decode a profile or authenticate. Labels, tooltip and
fixed feedback still resolve through base-qualified catalog IDs.

Packs can no longer suppress selection, replace Name/Code/pace or insert a roster
message. The animate_fields/show_message VM hosts are gone with their roster
context. The separate C++ animation mechanism remains. The roster
example and its install-only license rule are removed; old feature requirements
and replacements of the missing target reject explicitly.

Row ordering/rendering, validation and refresh remain C++. Refresh keeps an
accepted animation; a failed selection preserves it and reports fixed feedback.
Owner cancellation/destruction stops animation and removes only owned rows.
Catalog-only changes preserve gameplay identity. Base 0.62.0/runtime v62 version
the removal and 37 remaining behaviors/modules. v61 records reject unchanged;
no converter or saved schema/wire change is introduced.
[Evidence](evidence/cpp-login-roster.md) records native mapping and actual checks.
M7a2b below describes the historical API.

## L1b2 C++ login navigation

`login.proceed`, `login.new-user`, `login.options` and `login-navigation-v1` are
retired. LoginActions now creates C++ navigation requests directly. Proceed
snapshots valid full UTF-8 Name and ignores Code. Return shares that path, including
under an open message box. New User clears the tooltip before its request;
Options leaves fields/tooltip unchanged and gets existing unavailable feedback.
One pending slot owns Name; taking/cancelling clears it and newer requests replace
it. Invalid Name preserves an earlier request, disables only Proceed and shows
fixed common failure text. Technical detail is never interpolated into feedback.

The old request_load/request_new_user/request_options/show_message hosts and
navigation VM contexts are removed. Packs cannot suppress, redirect or rewrite
these UI requests. Base-qualified labels and ui.action feedback continue through
normal CatalogSet selection; catalog-only changes preserve gameplay identity.
Legacy capability requirements or replacements of any removed target reject
explicitly. Loading, onboarding/music and game initialization retain their own
current owners; this slice does not change a game rule or add a default fallback.

Base 0.61.0/runtime v61 record the reduced API and 38 remaining behaviors/modules.
v60 checkpoints/sessions reject unchanged; there is no converter or save-wire/
schema change. [Evidence](evidence/cpp-login-navigation.md) records native anchors,
UTF-8 adaptation, lifecycle checks and limits. M6c2b below is historical.

## L1b1 C++ login Exit

`login.exit` and `login-exit-v1` are retired. LoginExit binds the existing icon
and label to C++ close state. It has no Lua selection, host operations, reminder,
suppression or script-error context. Cancellation/destruction disables retained
callbacks; Frontend and the application retain close/save/teardown ownership.
Native Exit has no confirmation, field input or timer.

The `org.example.exit` reminder pack is removed from the source and installation.
Old packs requesting the capability or replacing the missing target fail
explicitly. `org.hackerelite.base:login.exit.label` and `.tooltip` still resolve
through catalogs and normal translation contributions. Catalog-only changes
preserve gameplay identity and cannot replace close behavior.

Base 0.60.0/runtime v60 record this API removal, leaving 41 behaviors/modules.
v59 checkpoints/sessions reject as incompatible without changing their bytes;
no converter or save-wire/schema change is introduced. Other UX providers remain
pending. [Evidence](evidence/cpp-login-exit.md) records the actual checks; M6c2a
below is the historical API that this section supersedes.

## L1a C++ login help

`login.help` and `login-help-v1` are retired. LoginHelp resolves the fixed UI ID
`org.hackerelite.base:login.help.body` through CatalogSet, with the existing
locale/provider/fallback rules. C++ owns startup, the 50-ms-per-grapheme reveal
adapter, cancellation and rendering. An empty translation suppresses the caption
without creating an animation. No Lua entry, pace argument or presentation host
is available for this view.

Base 0.59.0/runtime v59 change canonical gameplay identity because the prior
selection included help source/hosts. v58 checkpoints/sessions remain intact and
incompatible. No wire/schema change or converter is introduced. Other UX APIs
retain their current implementations until their own removal slices. The M5c1/
M5c2 sections below are historical API records, superseded by this section for
help. [Evidence](evidence/cpp-login-help.md) records the current checks and limits.

## Document ownership

[ARCHITECTURE.md](../ARCHITECTURE.md) owns engine boundaries and library choices.
[UPLINK-ARCHITECTURE.md](../UPLINK-ARCHITECTURE.md) owns native findings and their
implementation mappings. This file owns pack structure, selection, script APIs,
text ownership and compatibility. [The runtime inventory](runtime-inventory.md)
identifies active providers and hosts; [STATUS](STATUS.md) records remaining
acceptance and future work. Versioned migration sections below preserve earlier
contracts and retirement mappings, not additional active APIs or a work queue.
Keep native investigation details in focused evidence rather than copying them
here. Update the owning contract when behavior changes.

## Default and custom content

The default pack has the stable ID `org.hackerelite.base`. It contains recovered
native policy and text. Custom packs use the same registration, lookup and
validated host operations. The engine dispatches a behavior by ID through the
resolved content set. It must not bypass that lookup to call the default rule.

A custom pack can add missions, replace declared behaviors, supply translations,
or combine those contributions. It can use the mechanics exposed by the host
API. New mechanics may require C++ work. Replacing a rule does not replace
engine ownership, file parsing or state-integrity checks.

Default-pack parity checks select the reference locale/catalogs with custom
gameplay and translation overrides disabled. Custom-pack tests establish
extension contracts, not native parity. Preserve native evidence separately
from intentional custom changes.

## Structure and manifest

Start with local directories and a JSON `manifest.json`. A later ZIP packaging
slice must preserve the same logical paths and behavior. Online distribution,
subscriptions and hot reload are deferred. Planned repository layout:

```text
packs/org.hackerelite.base/
    manifest.json
    scripts/
    locales/
```

User packs live in a separate configured content directory. Do not modify the
installed default pack or retail archives. Create repository pack files only
when their first implementation lands.

The manifest must describe these fields. This is a logical contract; M4/M5 will
define and validate the versioned JSON schema and exact field names before
accepting user packs.

| Field | Contract |
| --- | --- |
| Manifest format | Supported format version; reject unsupported versions and unknown required features. |
| Identity | Stable pack ID, release version and title. Duplicate pack IDs are errors, including attempts to shadow the installed default pack's identity. |
| Script API | Required host API version and compatible Lua language version for packs containing code. These are separate from the pack's release version. |
| Dependencies | Required pack IDs and version constraints, including dependencies used for replacement targets or borrowed text. Define constraint syntax with the loader. |
| Contributions | Behavior/mission IDs, script entry points and declarative gameplay data they require. |
| Replacements | Explicit target ID to provider ID declarations. Dependencies alone do not authorize replacement. |
| Catalogs | Supported locales, default locale, catalog paths and namespaces the pack contributes to. |
| Persistent state | Schema versions for persistent behaviors/missions and supported migrations. Stateless contributions need no saved state. |
| Provenance | Authorship, license and origin of shipped scripts/text/data. Native evidence can link to repository evidence records. |

Use lowercase dotted pack IDs, such as `org.example.custom-help`. Qualify
behavior, mission and string IDs with their owning pack, for example
`org.hackerelite.base:login.help` and `org.hackerelite.base:login.help.body`.
Paths remain relative to the pack root with `/` separators. Reject paths that
escape the root and path/case collisions that cannot load consistently across
Linux, Windows and macOS. Restrict module lookup to declared pack content.

## Implemented M4a manifest and plain catalogs

The probe accepts one explicitly selected directory. It reads `manifest.json`
and all declared catalogs before publishing a text snapshot. It does not scan
for enabled packs, select competing providers or load Lua. The fields below are
the implemented subset of the broader manifest design above. Unknown fields,
format versions and required features fail. M5 must version any incompatible
change when it freezes the script/manifest contract.

An original example manifest, containing no recovered game content:

```json
{
  "format_version": 1,
  "requires": ["catalogs-v1"],
  "id": "org.example.training",
  "version": "1.0.0",
  "title": "Training example",
  "default_locale": "en",
  "catalogs": {
    "en": "locales/en.json",
    "fr": "locales/fr.json"
  },
  "provenance": {
    "author": "Example author",
    "license": "CC0-1.0",
    "source": "Original example text"
  }
}
```

All shown fields are required. A pack using only M4a fields declares `requires`
as `["catalogs-v1"]`; the M4b extension below enables two additional fields.
`format_version` is integer 1, not a string,
float or boolean. The reader validates provenance fields as nonempty text; it
does not independently verify authorship or redistribution rights.

Pack IDs contain at least two dot-separated segments. Each starts with `a-z`,
contains lowercase ASCII letters/digits/hyphens and ends with a letter/digit.
An ID is at most 128 bytes. Release versions have three decimal components,
each at most nine digits, without leading zeroes except `0`. Prereleases, build
metadata and version ranges are not implemented. Title is nonempty UTF-8 text,
at most 1,024 bytes. Author/source allow 4,096 bytes each; license allows 1,024.

Locale IDs use lowercase ASCII: a two/three-letter language, optional four-letter
script, then optional two-letter or three-digit region. Examples are `en`,
`fr-ca`, `es-419` and `zh-hant-tw`. This is a deliberately
limited spelling contract, not a full BCP 47 parser or a claim of language
support. Aliases, extensions and underscore-separated OS locale names fail.
Locale identifiers stay independent of host number/date locale settings.

The default locale must have a declared catalog. Each declaration has a distinct
relative path, with lowercase ASCII letter/digit/`-`/`_`/`.` components separated
by `/`. Empty components, `.`/`..`, trailing dots, Windows device stems,
backslashes and absolute paths fail. Paths allow at most 240 bytes/16 components.
Actual component spelling must match, including on a case-insensitive host;
ambiguous ASCII case variants fail. The explicitly selected root is canonicalized.
Below it, symlinks fail and resolved paths must remain inside the root. The reader
inspects declared paths; it does not validate every unused file in a directory.

The corresponding `locales/en.json`:

```json
{
  "format_version": 1,
  "locale": "en",
  "messages": {
    "training.greeting": "Welcome, pilot!"
  }
}
```

Catalogs require exactly these fields and must match their declared locale.
Message IDs are local to the owning pack. They contain dot-separated segments
starting with `a-z`, followed by lowercase ASCII letters/digits/`-`/`_`, with a
128-byte total limit. `:` is reserved for qualifying a lookup ID. This example
is addressed as `org.example.training:training.greeting`.

The declared `locales/fr.json` can translate that entry:

```json
{
  "format_version": 1,
  "locale": "fr",
  "messages": {
    "training.greeting": "Bienvenue, pilote !"
  }
}
```

Plain messages may be JSON strings, as shown above, or objects with required
`text` and optional `format`. The default format is `plain`, so `"Welcome!"`,
`{"text": "Welcome!"}` and `{"format": "plain", "text": "Welcome!"}` are equivalent.
Objects remain useful for formatted messages with named arguments below.
`context` is no longer supported; remove it from existing catalogs. Unknown
object fields fail validation. These forms apply to owned catalogs and
translation contributions under `format_version: 1` and `catalogs-v1`.

Braces and `%` sequences remain literal in plain text. Plain entries cannot
declare `arguments`. Text allows 65,536 UTF-8 bytes, including empty text;
NUL is rejected. A catalog can contain at most 65,536 messages. The default
catalog must contain at least one; other locales may contain any subset of its
IDs, but may not introduce IDs absent from the default. String and object
spellings do not affect format/signature compatibility or provider selection.

Lookup tries the exact requested locale/key, then the owner's declared default
locale/key. There is no implicit parent-locale search: requesting `fr-ca` does
not select `fr`. The returned value reports the actual locale and whether it
used fallback. Empty translated text is a successful lookup. A missing key or
wrong namespace is an error that identifies the owner and key; it never selects
another pack's text. Default/custom pack IDs use the same reader.

JSON must be UTF-8. Comments, trailing commas, duplicate object keys, malformed
UTF-8 and unpaired surrogate escapes fail. A parser callback rejects duplicate
decoded keys before object insertion and limits nesting to 32 levels. Manifest
input is limited to 1 MiB, each catalog to 8 MiB, and the manifest plus all
catalog inputs to 64 MiB. At most 256 locale declarations are allowed. These
are input limits, not a bound on total parser allocations. Parse diagnostics
report the file, byte offset and error code without echoing invalid input bytes.

Snapshots own all loaded messages; results own their strings. Edits apply when
the caller successfully loads/replaces a complete snapshot. No file is read
during lookup. The directory must stay stable during loading; these filesystem
checks are not a sandbox against concurrent hostile path replacement.

Use the installed `hacker-elite-catalog-probe` to validate the example and report
a lookup as UTF-8 JSON:

```sh
hacker-elite-catalog-probe /path/to/training-pack fr org.example.training:training.greeting
```

Its output includes pack/version, requested/selected locale, key, fallback
and text. Exit 0 means the selected pack validated and the lookup succeeded;
errors exit 1 and usage errors exit 2. A missing or broken
declared catalog fails even when the requested locale would not need it.

M4b adds translation contributions, explicit catalog replacement/conflicts and
dependencies below. Named arguments, plurals and GUI text remain later M4 slices.
There is no shipped base pack yet. Native caption extraction must still record
use-site evidence, qualified IDs and distribution provenance before replacing
M3's temporary text file. [Catalog evidence](evidence/catalogs.md) records the
dependency choice and validation limits.

## Implemented M4b translation selection

Enable packs by passing an explicit list of directories to CatalogSet or the
probe. The engine does not scan folders or automatically enable dependencies.
The single-directory probe syntax also resolves a selection, so it reports
missing dependencies instead of ignoring declarations. The additional mode
reports the supplying pack and resolved order:

```sh
hacker-elite-catalog-probe --selection fr org.example.training:training.greeting /path/to/training /path/to/training-fr
```

The translation pack's `manifest.json` can be:

```json
{
  "format_version": 1,
  "requires": ["catalogs-v1", "translations-v1"],
  "id": "org.example.training-fr",
  "version": "1.0.0",
  "title": "French training translation",
  "default_locale": null,
  "catalogs": {},
  "dependencies": {"org.example.training": "1.0.0"},
  "translations": [
    {
      "namespace": "org.example.training",
      "locale": "fr",
      "path": "locales/training.fr.json",
      "replaces": ["training.greeting"]
    }
  ],
  "provenance": {
    "author": "Example translator",
    "license": "CC0-1.0",
    "source": "Original example translation"
  }
}
```

The declared `locales/training.fr.json` uses the same catalog schema:

```json
{
  "format_version": 1,
  "locale": "fr",
  "messages": {
    "training.greeting": "Salut à bord !"
  }
}
```

The two supported `requires` values may appear in either order, once each.
`catalogs-v1` is always required. `translations-v1` permits and requires the
`dependencies` object and `translations` array. Without that feature, those
fields fail. Unknown fields/features still fail; an older M4a reader rejects
the new required feature. No incompatible format-version change is needed.

Dependencies map pack IDs to exact supported release strings, such as `1.0.0`.
There are no ranges or automatic upgrades. Self dependencies, missing packs,
wrong versions, duplicate pack IDs and cycles fail before publication. A pack
may declare dependencies without contributing translations; it still needs
`translations-v1` and an empty `translations` array. It can retain its own
catalogs at the same time. Duplicate identity is an error even for two copies
of `org.hackerelite.base`; paths and input order do not select a winner.

An owned namespace keeps the M4a default-locale/catalog rules. A translation-only
pack uses `default_locale: null`, empty `catalogs`, and at least one contribution.
It has no owned string namespace or fallback text. A pack combining owned text
with contributions retains a declared default locale and nonempty owned catalogs.
The target namespace must be a direct dependency with owned catalogs. A transitive
dependency does not grant translation access, and own text belongs in `catalogs`.

Each contribution requires exactly `namespace`, `locale`, `path` and `replaces`.
It must be nonempty and may only supply IDs defined in the target's default
catalog. New locales and previously untranslated keys may be added with an empty
`replaces` list. Every entry already present in the owner's exact locale/key
must be named in `replaces`. Replacing owner-default text also needs that explicit
declaration. A replacement key must be unique and supplied by this contribution;
stale targets and duplicate namespace/locale declarations fail. Paths share the
M4a spelling/containment checks and must be distinct across the pack's own and
contributed catalogs.

Two enabled contributors supplying the same namespace/locale/key conflict, even
if one depends on the other or both declare replacement. Replacement chains are
unsupported. Disable a contender to resolve the selection. Different keys in
the same namespace/locale can have different suppliers. Validation compares all
contributions with original owner catalogs before applying any of them, so a
previous contribution cannot authorize a later replacement.

Dependencies determine order, with the lexically smallest ready pack ID breaking
ties. Input-directory order never chooses a text provider. Lookup uses the
resolved exact locale/key, then the owner's resolved default locale/key. It
never uses a translator's default locale. Provider identity follows the actual
selected entry, including fallback. `--selection` adds `provider` and `packs`
to the probe JSON; `pack`/`version` continue to identify the namespace owner.

A selection accepts 1..128 explicitly enabled packs, at most 128 dependencies
and 256 contributions per pack, and 256 MiB of combined manifest/catalog input.
Per-file/per-pack M4a limits still apply. These are input limits, not a total
allocation budget. Parsing/resolution stages a new owned snapshot. Failure
preserves the caller's existing selection; lookup reads no files. An unresolved
ContentPack candidate with dependencies/contributions rejects direct lookup.

This is catalog selection only. There is no Lua VM, behavior registry, live
reload, gameplay fingerprint or save-compatibility implementation. Exact catalog
dependencies do not define the future saved-game compatibility policy. M5/M9
must keep translation-only selection separate from gameplay identity.
[Selection evidence](evidence/catalog-selection.md) records checks and limits.

## M4c1 formatter boundary

The independent [Message API](../src/i18n/message.h) and developer probe now
implement stable ICU MessageFormat 1. M4c2 connects it to catalogs below through
an explicit capability and formatted-message schema. Plain entries keep literal
braces and accept no arguments. An older reader rejects the new capability
rather than displaying raw syntax.

The formatter uses a named signature with `String`, `Integer` and `Number`
arguments, supplied as UTF-8 strings, signed integers and finite doubles. Names
start with an ASCII lowercase letter and continue with ASCII letters/digits or
underscore, at most 64 bytes. Each declared name must occur in the pattern; each
call must supply exactly the declared names/types. Integers/doubles are distinct,
with no coercion. Numeric magnitudes are limited to 9,007,199,254,740,991 because
ICU plural comparisons use doubles. String values are literal and never parsed
as nested patterns.

Supported syntax includes `{user}`, `{amount,number}`, number styles `integer`
and `percent`, `select`, `plural` and `selectordinal`. ICU supplies quoting,
`other` validation, explicit `=n` selectors, plural offsets and `#` substitution.
M9a1 also accepts exactly `::precision-integer group-off` and
`::precision-integer group-off integer-width/*00` as number styles, for ungrouped
calendar fields and minimum two-digit clock padding. Other number skeletons,
date/time, currency, choice and custom formats are unsupported.
All branches validate eagerly, including arguments absent from the selected
branch. Pattern/string inputs are strict UTF-8 without NUL, at most 65,536 bytes.
Limits are 64 arguments, 256 references, 16 nested branches and 1 MiB output.
The output limit applies after ICU formatting, not to peak allocation.

A caller supplies an explicit lowercase ICU language tag; unknown languages
fail. The formatter never chooses the host's default locale. This stand-alone
probe does not implement catalog fallback. M4c2 compiles each entry with its
declared locale and selects it before formatting. An English fallback uses
English plural/number rules, even when French was requested. An external
translation must match the owner's default format/argument signature before
publication; its pattern and branch choices remain translator-owned.

ICU data is a trusted engine installation resource, separate from catalog paths.
Packs cannot replace it or initialize their own ICU runtime. Compiled messages
retain their data owner and copies share immutable pattern/signature storage;
format calls serialize access to ICU's internal caches. Detailed sources and
checks are in [formatting evidence](evidence/message-formatting.md). Unicode
rendering, shaping/bidi, editing/reveal and the GUI remain later slices.

## Implemented M4c2 formatted catalogs

A pack declaring any formatted owned or contributed entry adds `messageformat-v1`
to `requires`. Translation contributors still need `translations-v1` and the
existing exact dependency/replacement declarations. Supported capabilities may
appear in any order, once each; `catalogs-v1` remains required. For an owner:

```json
["catalogs-v1", "messageformat-v1"]
```

An `icu-mf1` message requires exactly `format`, `text` and `arguments`.
The last field maps named arguments to `string`, `integer` or `number`. It is
required even when empty. All other fields, UTF-8/path/input limits and qualified
IDs keep their existing meaning. For example, `training.queue` in the English
catalog may contain this entry:

```json
{
  "format": "icu-mf1",
  "text": "{user}: {count,plural,one {# request} other {# requests}}",
  "arguments": {"user": "string", "count": "integer"}
}
```

The French entry may reorder the arguments and choose its own plural branches:

```json
{
  "format": "icu-mf1",
  "text": "{count,plural,one {# requête pour {user}} other {# requêtes pour {user}}}",
  "arguments": {"count": "integer", "user": "string"}
}
```

Every owned translation and contributed entry must match the original owner's
**format kind and entire named argument/type signature**. Declaration order does
not matter. A translator cannot add/drop/rename an argument, change integer to
number, or replace plain with formatted text, even with zero arguments. Existing
replacement/provider conflict rules still apply. The original owner default
remains the contract even if another provider replaces its default-locale text.
Pattern wording may differ. Malformed patterns, unsupported formats,
unknown formatted-entry languages and incompatible signatures fail the whole
load before publication, including content that was not queried.

`ContentPack::load` and `CatalogSet::load` accept an optional `const IcuData *`.
Any formatted entry requires it during loading. Compiled values retain the shared
runtime; the caller need not keep its original owner alive afterward. Plain-only
loads continue without data initialization. No catalog field controls the engine
data file or host locale. Patterns compile with their declared catalog locale;
exact/requested then owner-default selection runs before formatting. There is
still no implicit parent-locale lookup, and no retry after a formatter error.
Results own text and retain selected locale/fallback/provider reporting.

`lookup(locale, id)` accepts plain entries and rejects formatted ones, preventing
raw patterns from reaching a screen. `format(locale, id, arguments)` requires the
exact typed signature. It also handles plain entries with an empty argument map,
without interpreting braces/apostrophes/percent signs. Empty formatted text with
an empty signature is valid. Wrong/missing/extra arguments are content errors
with owner/key/selected-locale diagnostics.

The installed probe adds this mode:

```sh
hacker-elite-catalog-probe --format /path/to/icudt79l.dat /path/to/arguments.json fr org.example.training:training.queue /path/to/training
```

An original `arguments.json` for the example:

```json
{"user": "Zoë", "count": 0}
```

The selected French text is `0 requête pour Zoë`. If the French key is absent,
the English fallback is `Zoë: 0 requests`, using English's plural rules. Output
is the existing selection JSON, including owner, provider, locale, fallback and
dependency order. The argument file is an explicit developer input, at most 1 MiB
and 64 names, parsed with the same strict UTF-8/duplicate-key/depth rules as
catalogs. String values map to string arguments; integral JSON tokens in signed
64-bit range map to integers, and decimal/exponent tokens map to numbers.
`0` and `0.0` therefore have different types. Booleans, null, arrays and objects
are unsupported; the formatter's finite/exact-range/text limits still apply.

[Catalog-format evidence](evidence/catalog-formatting.md) records API/lifecycle
checks. No retail strings, Lua providers, saved gameplay identity or GUI layout
were added. M4c3 supplies Unicode editing/reveal/layout; M4d integrates native
base strings with the preview.

## M4c3a Unicode text boundaries

Catalog/formatter output remains UTF-8. The C++ TextBuffer now supplies extended
grapheme boundaries, editing and reveal for that output. This adds no catalog
field, required capability, Lua binding or pack-selected Unicode data. Default
and custom content will use this same mechanism when the UI integration lands.

A buffer owns its text and logical caret, retains the pinned IcuData runtime and
preserves bytes without normalization. All caret/edit/reveal positions are
**grapheme indices**, not byte/code-point counts or visual bidi positions.
Replace uses a half-open grapheme range, validates/segments a complete candidate
and commits only on success. Joining combining marks, emoji or regional indicators
can change boundaries outside the replaced range. The new caret goes to the first
boundary at or after the inserted bytes, including after a joined cluster when
its former boundary disappears. Backspace/delete each remove a whole adjacent
cluster. Previous/next movement saturates at the ends. Reveal returns an owned
prefix, clamps excess counts and does not move the caret.

Inputs are strict UTF-8 without NUL, at most 1 MiB. Views into text/boundaries
expire on mutation/destruction; copied buffers own independent text/caret state.
The probe and focused tests exercise combining/emoji/flag/Indic/Hangul/CRLF cases,
malformed input, failed edits and retained runtime ownership. The ICU release's
Unicode 18 grapheme test vectors provide boundary expectations; NUL vectors
are rejected under the engine's existing text-input policy. See
[Unicode-text evidence](evidence/unicode-text.md) for counts and exact coverage.

This is a logical text mechanism. Grapheme clusters are not shaped glyphs, word
or line boundaries. M4c3b must establish measured layout, shaping/direction and
font coverage. Native caption timing is separate from
choosing safe reveal boundaries. M6 must integrate SDL input/IME and visual caret
mapping, and recover credential/profile/file encoding limits. A localized label
must never become a resource path, protocol value, behavior/save key or identity.

## M4c3b1 shaped run boundary

The C++ Font owner can now shape one uniform script/direction run with explicit
language. This adds no pack schema, Lua operation or font-selection manifest.
The caller must resolve the entry's locale before choosing run language; it
must not substitute the host locale. Paragraph bidi/script itemization and
surrounding shaping context are supplied by M4c3b2 below.

A shaped result owns glyph IDs, UTF-8 byte clusters, advances/offsets in 1/64
pixel units and break-safety flags. These are **shaping clusters**, not grapheme
cursor indices or a count of characters. A ligature can cover several graphemes;
a combining cluster can produce several glyphs. Reveal/caret logic must retain
TextBuffer's boundaries and coordinate with later layout/reshaping.

The initial coverage policy rejects missing required glyphs. Default-ignorable
characters follow HarfBuzz removal rules; unsupported presentation selectors do
not establish color/emoji support. There is no platform-font discovery, automatic
fallback or UI claim for a whole language. Font selection, wrapping, drawing and
Drawing checks still follow. Existing preview text remains on the native
legacy-byte path.

[Run-shaping evidence](evidence/run-shaping.md) records the pinned library, original
Latin/Greek/Arabic fixture, explicit properties and remaining support limits.
No recovered game strings, rule providers or gameplay-save identities changed.

## M4c3b2 paragraph boundary

TextParagraph now resolves one unwrapped UTF-8 block into logical script/level
runs and a separate visual run order. The caller selects forced LTR/RTL or
first-strong with a stated LTR/RTL fallback. It never guesses from the host locale.
ICU handles bidi controls, isolates and embeddings before shaping; separators
and tabs still require block/line layout. Script_Extensions and base-owned
combining sequences determine script spans; paired brackets retain enclosing
script context. [Paragraph evidence](evidence/paragraph-runs.md) specifies the
deterministic common/ambiguous-script rules and limits.

The selected catalog entry's language and an explicit Font feed shaping. Full
paragraph context reaches HarfBuzz for each byte range; clusters stay relative
to the original UTF-8 text. Missing required glyphs fail the candidate, without
silently retrying the owner default or using system fonts. Default/custom packs
will share this mechanism when preview integration lands. No pack field, font
manifest, Lua operation or saved gameplay identity was added.

These are unwrapped paragraph results, not caret stops. M4c3b3 adds the line
mechanism below. Font fallback and positioned drawing
remain pending.

## M4c3b3 wrapped text boundary

TextParagraph can now find locale-specific ICU break opportunities and wrap by
shaped advance width. It uses the selected entry's language, not the host locale.
Line opportunities stay on complete graphemes. If a word cannot fit, emergency
breaks may override word/glue restrictions but never split a grapheme. A single
over-wide grapheme reports overflow; missing glyphs remain errors.

Lines retain source byte ranges and absolute glyph clusters. Trailing ASCII
spaces/bidi controls remain in line metadata while contributing no painted width.
ICU derives line bidi/whitespace levels from the full paragraph; the font shaper
recomputes each line's glyph range. Context stays within resolved paragraph
level runs, preserving Arabic joining across soft wraps. A failed candidate
returns no partial layout and does not select another catalog or provider.

Discretionary hyphen insertion, hard-block splitting, alignment,
positioned UI drawing and visual caret/IME behavior are not supplied here.
[Wrapping evidence](evidence/text-wrapping.md) specifies the greedy policy, resource
limits, original fixtures and actual checks. Default/custom packs will share
this mechanism when preview integration lands. No catalog field, pack font
manifest, Lua operation or gameplay-save identity changed.

## M4c3b4 font fallback boundary

The C++ FontCascade now supplies explicitly ordered font bytes to paragraph/wrap
layout. A whole grapheme uses one covering face; adjacent choices coalesce before
shaping. Missing glyphs exposed by substitution can move the complete shaping
cluster to a later face. Final lines use selected-font metrics and preserve
paragraph shaping context. Exhausted coverage is an error; it never retries a
different catalog, locale or behavior provider. Other font/shaping errors also
remain errors. Language still comes from the selected catalog entry.

This mechanism adds no pack font manifest, Lua binding or automatic retail/system
font search. The C++ caller supplies files/order; pack-declared font ownership,
licensed distribution and selection will need an explicit future schema. The
existing catalog schema rejects undeclared fields. Default/custom packs will use
the same resolver when UI integration lands.

Results contain numeric positions and transient font slots, interpreted only
with that exact retained cascade. Slots are never string IDs, behavior IDs or
save keys. Future font-only presentation changes must remain independent of
gameplay fingerprints, like translation-only changes; that persistence contract
is still scheduled for M9. Equal point sizes do not establish equal ink bounds
or usable typography. [Fallback evidence](evidence/font-fallback.md) records
coverage/work limits and original fixture checks. Positioned drawing is required
before claiming UI support.

## M4c3b5 drawing boundary

TextRenderer now draws visual-order shaped runs using their exact retained font
list, glyph IDs, offsets and advances. Per-face texture caches keep identical
glyph IDs in different fonts separate. UTF-8 bytes and cluster offsets are never
used as display widths or draw order. Positive shaping Y is converted to SDL's
downward axis; fractional pens accumulate before bitmap positions are floored.
The legacy byte renderer keeps its original baseline convention.

An asset-free application preview exercises this path with explicit fonts, ICU
data, language, direction and a UTF-8 file. It does not look up catalogs or accept
pack font fields. M4d must feed selected/formatted catalog text into this same
layout/drawing path, preserving the selected entry's locale. Font/coverage errors
must not switch catalog/provider. [Drawing evidence](evidence/unicode-drawing.md)
records pixel/lifetime checks and limits. No catalog/manifest/Lua/save schema
changed; native inventory integration remains required.

## M4d1 base login text

The first [base pack](../packs/org.hackerelite.base/README.md) now owns the native
single-player login/dialog strings listed in [the inventory](evidence/login-strings.json).
Its manifest declares existing `catalogs-v1` and `messageformat-v1` capabilities,
default `en` and pack release `0.1.0`. This release number is
independent of the native reference footer `1.55` and the future script API.
The text-only pack contains no behavior provider. M4d2 connects it to the static
preview and adds three raster-derived labels in release `0.1.1`.

Use qualified IDs such as `org.hackerelite.base:login.help.body` and
`org.hackerelite.base:login.retire.confirm`. The latter takes `{agent}` as a typed
literal string; quote it with ICU `''{agent}''` to retain the native punctuation.
Keep the sidebar Retire label separate from its dialog title, and retain the
native singular/plural distinction between Retire tooltips. Translations may
reorder wording while preserving the owner's format/argument signature.

Keep native control/row IDs, resource paths, agent names, masked `PASSWORD`
placeholder and version data outside translation. The help body preserves two
English hard breaks; the presentation layer must compose them rather than pass
separators to a single TextParagraph. M4d2 supplies that compositor and replaces
the English authorization/Proceed images in localized layout with themed regions
and drawn captions. The inventory records raster wording separately from native
executable literals, including the original asset hashes.

Installation includes catalog files, native provenance and project license/
notices. The public catalog probe uses explicit ICU data and `--format` with `{}`
for plain entries, since the whole pack's formatted entries validate up front.
Missing locales use owner-default English; coverage errors do not change providers.
M5 must dispatch the recovered initial-help trigger through `login.help` using
the same provider lookup/API as custom rules. Host operations, Lua entry points
and persisted state remain unimplemented; no rule was duplicated in C++ here.

## M4d2 preview selection and presentation

`--login-preview VARIANT RETAIL_ROOT ICU_DATA_FILE BASE_PACK` loads an explicit
CatalogSet before preparing the scene. `--locale` defaults to `en`; repeat
`--pack DIRECTORY` to enable declared contributors. Existing dependency,
replacement, conflict and owner-default fallback rules apply without a UI bypass.
Missing glyphs or an oversized caption fail with its ID; they do not choose
another catalog/provider. Shaping uses each selected entry's actual locale.

The visible text IDs are the four sidebar `.label` entries, `login.roster.title`,
`login.help.body`, `login.panel.heading`, `login.username.label`,
`login.password.label` and `login.proceed.label`, all in `org.hackerelite.base`.
The three panel IDs come from the retail raster, not executable string addresses.
Tooltips, dialogs and dynamic profile values remain for their interactive slices.
The technical reference footer stays outside translation.

Base-owned ASCII English preserves the reference rendering. Other requested
locales and custom providers use measured Unicode text and themed replacements
for English panel/Proceed art. Use `--localized` when editing base English or
checking its expansion. It never draws those English bitmaps behind translations.
The brand logo remains an image. Explicit ordered `--fallback FONT_FILE` inputs
supply coverage after Dungeon, with no host font discovery or pack font schema.

Messages retain hard paragraph breaks, blank/final lines and original UTF-8
cluster offsets. The compositor wraps using the selected locale and checks ink
as well as advance/face metrics. It tries the region's allowed 12/8/7pt roles and
rejects overflow. This is a static LTR panel with bidi text support, not complete
RTL UI mirroring. Captions are fully revealed; no input, native reveal timer or
Lua help policy is active. [Preview evidence](evidence/catalog-login-preview.md)
records the allocations, bounded inputs and validation limits. No script API,
manifest feature or gameplay/save identity changed.

## Selection and replacement

Resolve one explicit enabled-pack selection before starting a session:

1. Read manifests without executing scripts. Validate identities, versions,
   contained paths and dependencies. Reject missing or cyclic dependencies with
   the affected pack IDs.
2. Build the contribution registry in dependency order with a documented stable
   tie-break. Reject duplicate contribution IDs. Build replacement mappings only
   for declared targets whose public contract the provider satisfies.
3. Reject multiple replacements for the same target. The player must disable a
   contender or select one explicitly. Filesystem enumeration and Lua execution
   order must not choose a winner. Initially allow one direct replacement per
   target; replacement chains and global monkey-patching are unsupported.
4. Validate scripts/catalogs and stage registration before activation. Discovery
   and registration must not mutate a live game. If activation fails, report
   the pack, contribution and cause without partially changing active content.
5. Freeze the resolved gameplay selection for the session. All calls use the
   selected provider. Provider errors must not silently call the default rule.
   Changes apply to a new session or an explicit supported load/migration, not
   midway through a running mission.

An added mission can register `org.example.training:first-job`. A different
provider could explicitly replace `org.hackerelite.base:login.help`. These are
distinct actions: publishing a similarly named Lua file does not override an
ID. Record exact registration syntax and callback signatures when M5 implements
them.

Keep this resolver separate from `Resources` and native archive precedence.
Packs request retail resources through host APIs. They do not gain arbitrary
filesystem access or override every retail member by appearing later in a
search path. Future asset replacement needs its own declared contract.
M2 implements retail dataset mounts and loose-file overrides through the C++
`Resources` owner. That API does not discover packs or select behavior/catalog
providers. CatalogSet resolves text separately; script behavior resolution
remains M5 work.

M12a1a adds the C++ retail gateway definition catalog for inspection metadata.
`data/gatewaydefs.txt` follows Resources precedence, independently of selected
packs. Padded legacy definition names remain resource identities, not catalog
text. The probe exposes no script host or replacement provider. Base 0.47.0,
runtime org.hackerelite.lua-5.5.1.v47 and resolved gameplay identity stay fixed.
The hardware pane must introduce its own selected behavior/text mapping in a
later slice; this parser does not install a C++ game rule.

M4d2's static login preview resolves the selected catalog directly. M3d2's
temporary nine-line developer input is removed; it was never a pack format.

## Host API and mission lifecycle

C++ owns session state, validation, persistence, devices and resources. Scripts
receive stable IDs/checked handles, query supported state and request validated
operations. Keep globals and module caches isolated between packs. M5a now uses
an independent VM per execution owner. Do not expose internal structs as a public
writable API.

Mission authors will need eligibility/offering, acceptance, ordered progress
events, completion, failure/cancellation and rewards. Add each event/operation
when its underlying mechanic exists. Document payloads, delivery order,
re-entrancy, numeric semantics and state changes. Obtain time and RNG from the
session host. Keep queries free of side effects and stage compound mutations
so a failed callback cannot leave a half-awarded reward.

Give each mission instance its own namespaced serializable state. Cancellation
or owner teardown removes pending work and callbacks. Save stable state and
scheduled-event descriptions where needed; reconstruct execution on load.
Do not serialize closures, VM stacks, object pointers or arbitrary Lua objects.
Record API/state migrations before changing persisted contracts.

An API addition needs an actual recovered or authoring use case and focused
checks. Do not build a speculative mission framework during the help-flow slice.

## Implemented M5a execution boundary

[ScriptProgram](../src/scripts/program.h) owns one isolated VM per execution owner;
pack/session orchestration remains M5b. Source modules return a table of named
exports; host calls are unavailable during initialization. Synchronous export
calls accept up to 16 primitive values and return one primitive. Bindings declare
exact kinds/arity and expose no Lua state or C++ object pointers. Strings preserve
bytes; future host operations must validate text/IDs and catalog ownership.

[Runtime evidence](evidence/lua-runtime.md) defines limits, supported libraries,
source-only loading and C/C++ error separation. A failure or cancellation closes
the context, and reentry rejects. There is no default-provider fallback, rollback
of prior host effects, coroutine serialization or live reload. Stage compound
mutations in the relevant host operation. Time/RNG are absent from the script
surface; gameplay ordering must not depend on unspecified `pairs` order.

Lua 5.5.1 plus the two pinned upstream numeric fixes is part of the future
execution/fingerprint contract, not a user-selected system library. The probe
is a mechanism harness, not a behavior provider. No manifest/script API version,
base-pack script or new pack capability is declared in M5a. M5b must add explicit
behavior registration/resolution, immutable source snapshots, compatible host API
versions and gameplay fingerprints. M5c then maps the recovered help trigger,
strings, timing, results and owner cancellation through the selected provider.
Default/custom flows must use the same dispatch path; completing the VM does not
complete M5 or establish native gameplay parity.

## Implemented M5b1 behavior candidates

ContentPack now owns catalog and gameplay candidate data; it replaces the former
CatalogPack class name. Manifest `format_version` stays 1. `behaviors-v1` enables
and requires `script_api`, `lua`, `behaviors`, `replacements` and `dependencies`.
`catalogs-v1` remains required. There may be up to 32 unique supported required
features; unknown features/fields still fail. Dependencies no longer require
`translations-v1` when `behaviors-v1` is present; translation contributions still
do. Script-only packs use empty catalogs and null default locale.

A behavior-enabled manifest adds these fields to the common identity/provenance
and catalog fields:

```json
{
  "requires": ["catalogs-v1", "behaviors-v1"],
  "script_api": 1,
  "lua": "5.5",
  "dependencies": {},
  "behaviors": {
    "demo.echo": {
      "script": "scripts/echo.lua",
      "exports": {
        "start": {"function":"enter", "arguments":["string"], "result":"string"}
      },
      "state_schema": null
    }
  },
  "replacements": {}
}
```

`script_api` is exactly unsigned integer 1, independently of the pack release.
Lua language is exactly `5.5`; the engine pins its release/patch execution
contract separately. This describes the primitive invocation mechanism, not a
new game-command API. Game host operations still need their recovered use case.
There are 1..256 local behavior IDs using the existing local-ID spelling, and
1..32 public exports per behavior. Public/Lua function names are 1..64-byte ASCII
identifiers (letter/underscore, then letters/digits/underscores). Each export
requires `function`, `arguments` and `result`; at most 16 argument kinds, chosen
from `nil`, `boolean`, `integer`, `number`, `string`. Result is one of those kinds.
The declaration does not prove the source actually exports/returns that contract;
activation and invocation must enforce it in M5b2.

`state_schema` is required: null for stateless declarations, otherwise a positive
32-bit schema version. This is identity metadata; saved-state transport,
validation and migration remain M9. Optional `limits` requires all three keys:
`heap_bytes`, `instructions`, `host_calls`, using M5a's supported ranges/defaults.
Normalization records defaults explicitly in the digest. Host APIs must still
bound C/host work; these limits do not promise a wall-clock deadline.

Source paths use existing portable root/role rules. Shared modules are read once;
each must be nonempty UTF-8 text without NUL/binary prefix, at most 1 MiB. The
64 MiB pack and 256 MiB catalog-selection input totals include source bytes.
ContentPack retains those exact bytes and hashes. It does not compile/execute
Lua or select a live provider. No lazy filesystem reads or module search paths.

`replacements` maps qualified targets to owned local behavior IDs. For example,
`"org.example.original:demo.echo": "custom.echo"` requires a direct dependency on
`org.example.original` and a local `custom.echo` declaration. There are at most
256 mappings. Target existence, exact public-contract compatibility, competition
and replacement-chain policy remain M5b2. Discovery alone does not authorize a
replacement or mutate the current session.

[Candidate evidence](evidence/gameplay-pack-candidates.md) defines the canonical
per-pack record and SHA-256 encoding. Catalogs, locales, release/display metadata,
root paths and dependency release strings do not affect that local digest.
Code, behavior contracts, state schemas, resource limits and replacements do.
Pure catalog packs have no gameplay record. The resolver must add actual
providers/gameplay dependency relationships to form a session identity; the
per-pack digest is not that identity or an implemented save-compatibility check.

## Implemented M5b2 selection and activation

[ContentSet](../src/content/content_set.h) loads one explicit enabled selection,
reusing CatalogSet's identity/exact-version/dependency/cycle/catalog checks.
Every owned behavior initially provides itself. A replacement must target an
existing behavior and have exactly the same public export names and ordered
argument/result kinds. Its Lua names, code, limits and provider-owned state schema
may differ. Competing providers and replacement chains reject. Input order never
selects a winner. Direct dependencies and exact versions remain required.

Discovery/resolution executes no Lua. `activate(target, host, cancellation)`
initializes only the selected provider from retained bytes and checks all declared
Lua functions by protected raw lookup before returning a BehaviorInstance. It does
not invoke exports to guess signatures. Calls enforce their declared kinds and
map public names to the selected Lua names. Extra undeclared functions cannot be
called through this interface. Default/custom providers follow the same path.

A failed activation returns no instance. Construct the replacement before changing
a live owner. Instances outlive source files and the selection, own independent
VM state and follow M5a's thread/cancellation rules. Caller preflight errors preserve
the context; script failures, quotas, cancellation and wrong result kinds close it.
No failure calls a default rule. Host effects still need domain transactions.
No new game host operation or base script is supplied by this mechanism.

The canonical gameplay selection record contains the runtime-contract tag,
all enabled gameplay pack IDs/local digests and direct gameplay dependency edges,
and every target-to-provider mapping. Sorted compact UTF-8 JSON without a trailing
newline is hashed with SHA-256. Pure catalog nodes/edges, translations, locales,
display metadata and release strings are excluded; release requirements still
validate. The record is unchanged by enabled-pack input order. M9 must persist
and compare it before save compatibility is implemented.

The installed pack probe adds:

```sh
hacker-elite-pack-probe --selection /path/to/base /path/to/custom
hacker-elite-pack-probe --invoke org.example.flow:sample.flow start arguments.json /path/to/base /path/to/custom
```

Append `--icu ICU_DATA_FILE` for formatted catalogs. Selection mode reports the
canonical record/hash, provider map and diagnostic pack order. Invoke mode reports
the selected provider, typed result and selection hash. `arguments.json` uses
M5a's array of `{"kind":"integer","value":41}` records; no host functions are bound
by the probe. [Evidence](evidence/behavior-selection.md) records exact hashing,
activation/failure behavior and checks. Lua syntax/export validation happens at
activation, not discovery; a resolved candidate is not a live or tested provider.

## M5c1 caption timing boundary

[CaptionReveal](../src/ui/caption_reveal.h) provides the C++ timing/Unicode
mechanism needed by help and message boxes. It owns one request, accepts an
explicit duration and returns completion after committing text/removing that
request. Cancellation, replacement and destruction never complete it. Callers
supply the session/UI clock; no Lua, catalog lookup or reading pace is embedded.
Targets reveal whole grapheme clusters. ASCII float/truncation behavior follows
the recovered contract; integer-clock/wrap adaptations are explicit in
[the native evidence](evidence/login-help.md).

The future default `org.hackerelite.base:login.help` owns the initial trigger,
`login.help.body` reference and reading pace. M5c2 must bind this through the
resolved provider and validated, namespace-scoped host operations in the real UI.
M5c3 adds message boxes separately. No new script feature/API or base policy is
published in M5c1; the existing preview remains fully revealed.

## Implemented M5c2 live help

Base pack `0.2.0` registers `org.hackerelite.base:login.help` with exactly one
public export, `start`: no arguments, nil result. The owned state schema is null.
It declares `behaviors-v1` and `login-help-v1`, script API 1, Lua language 5.5.
M5c2 introduced runtime tag `org.hackerelite.lua-5.5.1.v2`; Exit introduced v3 and
the current navigation hosts use v4 as described below. These additions change
gameplay fingerprints while leaving Lua release/patch bytes unchanged.

`--login` creates one execution owner at screen setup through ContentSet. The
base rule is:

```lua
return {
    start = function()
        host.reveal_caption("org.hackerelite.base:login.help.body", 50)
        return nil
    end
}
```

`login-help-v1` binds only `reveal_caption(qualified_id, milliseconds_per_grapheme)`.
It returns nil and accepts zero or one request per start. No request leaves help
empty; another request fails. Initializers cannot call host operations. Pace must
be an exact integer from 0 through 2147483647, with grapheme-count times pace
below 2^31 ms. Zero duration takes one ms. The initial English message still takes
6,100 ms. Unicode reveals whole clusters, a deliberate extension of native bytes.

Lookup uses the selected provider's own namespace or a direct declared dependency.
An enabled pack alone does not grant access to its strings. Plain entries only;
typed formatting arguments are not exposed by this host version. The selected
entry's locale/default fallback and font/layout checks still apply. No arbitrary
control target, filesystem, clock/RNG, Lua module import or mission API is exposed.

Start stages the complete text/layout/VM result before returning an owner. Failure
after a request discards it and preserves a caller's previous owner. Errors never
run the default rule. Close/teardown cancels pending reveal without callback.
There is no completion export or Lua timer for native initial help. Sources/text
stay frozen until a new selection. M9 still owns save compatibility.

The original Lua example declared `custom.help`, owned English/French `help.body`
catalogs and requested a 30-ms pace. That API is retired in L1a. The
regression fixtures exercise catalog selection through the C++ controller
without a Lua behavior or pace setting.

[Evidence](evidence/scripted-login-help.md) records exact ownership, rendering,
frame/clock checks and limits. `--login-preview` stays fully revealed and executes
no Lua. The message-box C++ mechanism below does not extend this host API.

## Implemented M5c3 message boxes

[MessageBox](../src/ui/message_box.h) is a C++ presentation mechanism with Close
or Yes/No responses. Shared captions/tooltips resolve existing qualified
`org.hackerelite.base:ui.messagebox.*` IDs through CatalogSet. Title/body are
owned CatalogSelection values, including already formatted results. Translation
contributions use ordinary locale/fallback/replacement rules. Response identities
and callbacks do not depend on translated captions.

No new behavior, entry point, host function, feature, script-runtime tag or saved
schema is introduced. `login.help` remains a caption, not a modal trigger. Future
recovered rules must obtain title/body through their selected provider's scoped
ContentSet lookup/formatting and request the same C++ mechanism; do not embed a
second C++ retirement/mission rule or bypass provider lookup. Define/version any
Lua response API when its real use case migrates. M7 still owns retirement policy.

A box owns its pending caption and responses; teardown cancels without completion.
A supplied response replaces default dismissal and decides whether to close. Its
retained callable may close/replace/destroy the box. The reference UI default is
50 ms per ASCII byte, extended to 50 ms per grapheme for localized text. Custom
text uses existing Unicode layout/fallback and must fit the native region;
errors are reported before opening rather than silently substituting default text.
[Evidence](evidence/message-boxes.md) records geometry, input, ownership and limits.
M6a connects screen dispatch below; keyboard behavior and tooltip presentation
remain later M6 work.

## Implemented M6a pointer controls

Live login now registers separate stable icon/label/field identities through
[LoginControls](../src/ui/login_controls.h). Captions and tooltip requests resolve
existing base `login.*` entries through CatalogSet, retaining locale fallback and
translation contribution rules. Localized sidebar hit regions follow measured
text; changing the caption never renames a control or changes action identity.
Message boxes use the same ButtonManager, preserving passive blocking and callback
lifetime across screen teardown/replacement.

This is a C++ mechanism slice. There are no newly bound policy callbacks or Lua
operations, and the runtime/manifest/base-pack versions and saved schemas do not
change. Initial help still uses the selected `login.help` provider. Later login
rules must use ContentSet activation and scoped text lookup, with an explicit
versioned host contract; do not add a parallel C++ default action. Retirement
and profile operations remain M7. [Evidence](evidence/login-pointer.md) records
native mappings, queued SDL checks and the remaining keyboard/tooltip/action work.

## Implemented M6b1 field input

Live Name/Code editing is a C++ mechanism. Display labels/tooltips keep the existing
base catalog IDs; entered values are UTF-8 data, not translation keys. The editor
preserves bytes, edits whole graphemes and masks Code by grapheme count. It does
not decide whether an agent exists, authenticate a Code, load or retire a profile.
Return activates the existing Proceed callback; no new rule is bound in this slice.

Programmatic field updates must use LoginInput::replace or a later validated host
operation, so preparation/rejection stays atomic. Future recovered row/animation
rules must route through selected content providers and this preparation boundary;
do not write field captions behind the editor or add a C++ default action. Input
errors were technical controller results at M6b1; the next section records M6b2
feedback, composition and caret handling. [Evidence](evidence/login-input.md) records
limits and native/Unicode differences.

There is no new Lua entry point, feature, signature, runtime-contract tag, persistent
state schema or pack-version change. Initial help still uses the same selected
provider. Existing gameplay identity/fingerprints remain unchanged.

## Implemented M6b2 composition and rejection text

IME preedit, cluster marks, caret timing/positioning and validation remain C++
mechanisms. Preedit is transient window state, never a field value, script input
or saved state. Only committed SDL text publishes through validated replacement.
The selected gameplay provider still owns future login decisions.

The base pack now supplies `ui.input.rejected.title` and `ui.input.rejected.body`,
with English and authored `en-xa` text. These are new standalone feedback, not
recovered native strings. [Provenance](evidence/login-composition.md)
records that distinction. Existing catalog selection/translation contributions
apply, including explicit layout/coverage failures. No input/diagnostic is passed
as an argument. Rejection requests the shared Close box and preserves an already
visible box. No new Lua API, gameplay digest input or version change is involved.
[Evidence](evidence/login-composition.md) defines event ownership and limitations.

## Implemented M6c1 tooltip mechanism

Default hover and shared message-box controls now request the manager-owned
tooltip using their already selected catalog text. Equal requests retain reveal;
one space clears and empty text preserves the visible prefix. The shared UI
service owns the default 50-ms-per-grapheme pace and validates complete text
before replacement. Localized bars wrap and grow upward within the logical screen.
Coverage/fit errors are explicit and do not select another locale.

No new text, behavior, Lua feature, runtime tag, pack version or persistent state
is introduced. The tooltip is transient UI state; initial help still uses the
selected `login.help` instance. Future actions may request clearing through
ButtonManager::requestTooltip; do not write its internal caption/cache directly.
M6c2 supplies action policy and its host API. [Evidence](evidence/tooltips.md) records
source/native mappings and the deliberate Unicode/layout extensions.

## Implemented M6c2a Exit actions

Base `0.3.0` adds `org.hackerelite.base:login.exit` with exactly one public export,
`activate() -> nil`, state schema null, script API 1 and required feature
`login-exit-v1`. A replacement declares a compatible export and the same feature.
The engine creates it through ContentSet before binding the Exit icon/label.

The scoped host exposes `request_close() -> nil` and
`show_message(title_id, body_id) -> nil`. IDs must be qualified plain catalog
entries in the selected provider or a direct declared dependency. Each activation
may request close or one existing Close box; at most one effect is accepted.
Requests stage until a successful explicit `return nil`. No request suppresses
Exit. Type/scope/budget/script errors discard requests, cancel the action context
and never call the base rule. Runtime failure requests fixed engine feedback
through `ui.action.failed.title`/`.body`, preserving an existing box and keeping
login open. These authored catalog entries contain no technical diagnostic or
entered value. There is no native default confirmation or field input.

The former default Lua rule requested close. The
[retired reminder example](evidence/login-exit.md) replaced the first click with
its own message and closed on a later click after dismissal. Its local flag
lasted only for that window. L1b1 moves Exit UX policy into C++ and retires both
providers; game rules remain Lua-owned.

This host addition advances `scriptRuntimeContract` to
`org.hackerelite.lua-5.5.1.v3`. Lua release/numeric patches are unchanged. Base
version/declarations/scripts/features and the tag change gameplay fingerprints;
no saved schema is introduced. The help example and fixtures now depend exactly
on base `0.21.0`. Existing older exact dependencies need an explicit update.
Navigation requests are described below; retirement remains M7.
[Evidence](evidence/login-exit.md) records native mapping and validation limits.

## Implemented M6c2b navigation requests

Base `0.4.0` adds required `login-navigation-v1` and three null-schema behaviors:

| Behavior ID in `org.hackerelite.base` | Export | Its request host |
| --- | --- | --- |
| `login.proceed` | `activate(name: string) -> nil` | `request_load(name: string) -> nil` |
| `login.new-user` | `activate() -> nil` | `request_new_user() -> nil` |
| `login.options` | `activate() -> nil` | `request_options() -> nil` |

Each independently selected instance also receives `show_message(title_id,
body_id) -> nil`, restricted to plain selected-provider/direct-dependency strings.
Other actions' request functions and Code are absent. Proceed receives full
validated UTF-8 Name, including empty names; a replacement can validate/change
it. Request names reject invalid UTF-8/NUL and are never truncated. No credentials
or profile lookup is implied by the request.

Each call stages zero or one message/navigation effect. Explicit `return nil`
publishes it; zero effects suppress the action. Failed calls discard staged work,
disable only their own instance and show common action-error feedback without
fallback. Cancellation shows no error. All selected modules initialize before
bindings change; retained callbacks use weak owner state. This slice introduced
`org.hackerelite.lua-5.5.1.v4`; M7a2b below advances it to v5. Lua release/patches
and script API 1 are unchanged.
Gameplay fingerprints change; no saved schema is introduced.

For example, a compatible custom Proceed export can require a nonempty Name:

```lua
return { activate = function(name)
  if name == "" then
    host.show_message("org.example.login:name.title", "org.example.login:name.body")
  else
    host.request_load(name)
  end
  return nil
end }
```

Declare the two plain catalog entries, the feature, dependency on base `0.21.0`
and explicit replacement of `org.hackerelite.base:login.proceed`. Declare exactly
`activate` with one string argument and nil result. Native default Proceed has
no empty-name check; this example deliberately changes policy.

Only Load carries an owned Name. New User's committed request clears the tooltip;
onboarding flags/timers and enabled music await M8/M10. The latest committed
navigation replaces one pending slot. Consumption after dispatch returns an
owned value and clears that slot. Suppression, messages and errors do not erase
an earlier accepted request. M7c2 below replaces the temporary Load consumer with
fresh validation and selected feedback. M8a2 below replaces the New User temporary consumer with initial loading.
Options still uses authored `ui.action.unavailable.title` and its own body. Automatic failure logs
use provider identity because arbitrary script diagnostics can echo Name.
[Evidence](evidence/login-navigation.md) records native/default/custom boundaries.

## Implemented M7a1 profile discovery boundary

The engine-owned ProfileDirectory reads only active-directory names, retaining
owned filenames and the native first-`.usr` name bytes. Filesystem/filename-format
interpretation stays in C++; listing does not inspect content or validate a save.
Its probe preserves invalid UTF-8 as hex bytes with null readable text. Discovery
does not create a Lua context or grant path/I/O access to a pack.

M7a2 below exposes ordered rows and checked caption/field operations
through the selected behavior path. Default/custom rules share that API.
Names are user profile data, with an explicit legacy-to-UTF-8 boundary before UI;
they are not catalog entries. Tooltip and failure text belong in catalogs.
Selection must preserve native caption timing and what Proceed observes during
reveal. No new behavior/host feature, catalog, pack version, runtime tag or saved
schema is introduced by discovery. [Evidence](evidence/profile-discovery.md)
records the mechanism/policy split and the remaining work.

## Implemented M7a2a field mechanism

LoginInput can prepare owned Name/Code caption animation with an explicit pace.
Its retained FieldCaptions guard controls lifetime; stale cancellation does not
affect a replacement. Full targets validate before pending work changes. Updates
follow queued input, preserve live edits until the next prefix write and keep
empty targets from overwriting values. Existing input catalogs own rejection text.

This is UI mechanism only. M7a2b below creates the selected roster behavior through
ContentSet and retains its animation guard. No Lua export/host feature,
pack/runtime version, catalog or saved schema was introduced in M7a2a.
[Evidence](evidence/field-captions.md) records
native timing, edit ordering, Unicode/IME extensions and checks.

## Implemented M7a2b roster selection

Base `0.5.0` adds `org.hackerelite.base:login.select-agent`. Providers require
`catalogs-v1`, `behaviors-v1` and `login-roster-v1`, script API 1/Lua 5.5 and exactly
`select(name: string) -> nil`. The base declaration has null state schema; schemas
remain identity metadata, with no persistence transport yet. A replacement declares its
own behavior and maps this qualified base ID through `replacements`, as in the
[retired English/French example](evidence/login-roster.md). Current
examples depend exactly on base `0.21.0`; update older exact dependencies explicitly.
M7a2b introduced runtime tag v5; M7b2 below advances it to v6, with unchanged
Lua/numeric patches and script API. New features, declarations/scripts and runtime tag affect
gameplay fingerprints; catalogs alone remain outside them.

One game-owned VM is activated before row binding, including an empty roster.
Selection passes the clicked row's current caption, never Code or a path. Host
operations return nil:

| Operation | Contract |
| --- | --- |
| `animate_fields(name: string, code: string, pace: integer)` | Stage a checked Name/Code reveal pair; pace is milliseconds per grapheme, with existing field timing/range/empty-target behavior. |
| `show_message(title_id: string, body_id: string)` | Stage a plain catalog message; IDs must belong to the selected provider or its direct dependencies. |

Each `select` must return one explicit nil and may request zero or one effect.
Effects publish only after successful return. Zero requests suppress selection.
The default rule requests the supplied Name, literal PASSWORD and pace 50;
these choices live only in Lua. Custom content may change fields/pace or present
its own text. Module-time host calls, wrong exports/features, duplicate effects,
bad results/fields/pace, scope violations and budget errors fail explicitly.
Runtime failure discards the new effect and disables that context, with common
authored `ui.action.failed.title`/`.body`; the default never runs as fallback.
Cancellation produces no error box. Earlier accepted animation survives a later
suppressed or failed call. Owner cancellation/destruction stops its own guard.

Refresh retains transient Lua state and accepted animation, replaces owned row
registrations and preserves host listing order, duplicate and empty names. This
is not saved state or hot reload. Existing message boxes block mouse input and
are preserved on failure. Automatic diagnostics identify only the provider;
technical detail may contain a Name echoed by a script and is available only
through the explicit owned error result.

Live `--profiles ACTIVE_DIRECTORY` supplies an explicit read-only snapshot.
Absent option means empty rows with no implicit scan/create. Files stay opaque;
selection neither validates credentials nor loads a profile. Filename identity
is retained separately from Name. UTF-8 and font coverage validate before rows
bind; failure clears rows and shows authored `ui.roster.failed.title`/`.body`
without profile values. No legacy transcoding, normalization or partial omission
is guessed. A later valid refresh recovers. Names are user data, not catalog IDs.
Native ASCII wrapping/geometry is preserved; other text uses measured shaping,
RTL start alignment and explicit fallbacks within fixed-height clipped rows.

Copy/share the example's manifest, scripts, catalogs and license/provenance
notices as a directory; enable with `--pack` and restart to load edits. Its first
selection shows a localized message; after dismissal, another selection requests
CUSTOM Code and 30-ms pace. There is no ZIP/network distribution, persistent
example state or mission API yet. [Evidence](evidence/login-roster.md) maps the
recovered policy and default/custom checks. Retirement and loading remain M7b/M7c.

## Implemented M7b1 retirement storage boundary

ProfileRetirement supplies checked opaque bundle copies/removals in explicit
existing directories. Fixed file roles, session preservation, alias/type/name
validation and verified-copy deletion gates belong to C++ storage integrity.
Packs will not receive filesystem paths, arbitrary I/O or a way to skip those
gates. Optional companion failure does not gate the required profile, following
native storage behavior; existing session slots are a ScummVM-derived extension.

M7b2 below supplies selected base/custom retirement policy: fresh membership, prompt/
rejection selection through existing qualified catalog IDs, Yes/current-Name
reread, attempt and unconditional post-attempt refresh. This storage dependency
creates no Lua context, binding, behavior, host feature, string, pack/runtime
version or saved schema by itself. M7b2 binds Retire in the application.
The [evidence](evidence/profile-retirement.md) records the boundary, partial-file
failure outcomes and quiescent-storage requirement. No codec or save import is
implied by preserving raw bytes.

## Implemented M7b2 selected retirement

Base `0.6.0` adds `org.hackerelite.base:login.retire-agent`. Providers require
`catalogs-v1`, `behaviors-v1`, `login-retirement-v1`, script API 1/Lua 5.5 and
exactly `activate(name: string) -> nil` and `confirm(name: string) -> nil`.
Formatted catalogs additionally require `messageformat-v1`. Base state schema
is null; persistence remains M9. M7b2 introduced runtime contract v6; M7c2 below
advances it to v7. Lua/numeric patches and API 1 are unchanged.
Current examples pin base `0.21.0`; update older exact dependencies explicitly.

Default Lua chooses a nonempty Name prefix within 255 bytes, checks fresh exact
membership and requests native confirmation/rejection IDs. Unicode prefixes stay
at whole graphemes; ASCII matches native byte behavior. Yes closes the box before
calling `confirm` with full current Name. Default confirm skips empty Name;
otherwise it requests retirement then refresh even when storage fails. No/title
dismiss without invoking confirm. Fields, focus and accepted animation survive.
Code and filesystem paths are never passed to Lua.

| Host operation | Result and contract |
| --- | --- |
| `prefix(text: string, bytes: integer)` | String; largest whole-grapheme prefix within a nonnegative byte budget. |
| `agent_exists(name: string)` | Boolean; fresh exact discovery comparison; scan errors fail explicitly. |
| `retirement_available()` | Boolean; explicit directory/storage services are configured, without proving filesystem health. |
| `show_message(title_id: string, body_id: string)` | Nil; stage a plain Close box. |
| `show_prompt(title_id: string, body_id: string, agent: string)` | Nil; plain title and formatted Close body with named string argument `agent`. |
| `show_confirmation(title_id: string, body_id: string, agent: string)` | Nil; same formatting with Yes/No; Yes reaches the selected confirm export. |
| `retire_agent(name: string)` | Nil; stage one M7b1 checked bundle operation in selected directories. |
| `refresh_roster()` | Nil; stage one fresh snapshot, after retirement if paired. |

All hosts require an exported invocation; module-time use rejects. Each call
returns one explicit nil and stages either one dialog or a retirement/refresh
sequence. Zero effects suppress; one retirement, one refresh, or retirement then
refresh are valid. Duplicate, reversed or mixed requests reject. Effects publish
after successful return/cancellation checks. Script/type/scope/budget errors
discard staged work, disable the context and show common action-error feedback
without fallback. Committed synchronous storage is not rolled back or interrupted.

IDs must belong to the provider or a direct dependency. ContentSet::format shares
plain lookup's scope and existing ICU signature/type checks. Names remain literal
argument data. Existing `login.retire.title`, `.confirm` and `.impossible` own native
text. Authored `ui.retirement.unavailable.title`/`.body` cover missing selections;
supplied but unusable directories fail on the storage operation. Storage failures
produce stage/code results without an extra dialog or VM failure; default Lua still
requests refresh. Refresh scan/text errors use existing roster feedback. Automatic
logs omit Name and Lua detail that could echo it.

The VM and dialog/control identities belong to LoginRetirement. Teardown closes
only its own box; stale owners cannot follow replacement fields/bindings. Custom
state survives attempts; source bytes stay frozen with ContentSet. Cancellation
before commit produces no error box. There is no saved example state.

Custom rules may suppress, redirect Name, change messages, skip confirmation or
refresh independently while retaining C++ storage integrity. Direct retirement
from activate deliberately changes default policy. The
[retired English/French dry-run example](evidence/login-retirement.md)
replaces Yes with its own formatted message and never requests file work. Share
its directory with notices and restart to load edits; no ZIP/network distribution
or hot reload is added. [Evidence](evidence/login-retirement.md) records checks.
Read-only load feedback follows in M7c2 below; restoration remains M7c3. Smoke
never automatically retires files.

## Implemented M7c1 legacy record boundary

C++ reads the source-owned `UPLKONBD` v1 schema and validates its raw/gzip/zlib
transport, CRC, fields, filename identity and optional completion agreement.
The resulting owned values contain legacy registration bytes, gateway index/map
and stage. Parsing, filesystem checks and all-or-nothing output publication are
engine integrity mechanisms; they add no behavior provider, host call or text.
The probe reports structured errors and omits passwords. See the
[reader evidence](evidence/onboarding-reader.md) for schema and limits.

The legacy record contains no pack/provider identity, runtime contract or state
schema digest. Probe output therefore reports `gameplay_identity: null`.
A successful read must not start a gameplay session, select base providers or
bypass the planned compatibility checks. M7c2 below uses decoded stage only for
feedback about its unavailable destination. M8/M9 must define an explicit
legacy import or transition before restoring it, persist the resolved gameplay
identity for new saves and validate it before replacing live state. Catalog-only
changes must remain independent of gameplay compatibility.

M7c1 introduced no writer, migration, Lua API or application load consumer.
Its base `0.6.0` and runtime v6 checkpoint is extended by M7c2 below.

## Implemented M7c2 selected load feedback

Base `0.7.0` adds `org.hackerelite.base:login.load-feedback`. A replacement requires
`catalogs-v1`, `behaviors-v1`, `login-load-feedback-v1`, script API 1/Lua 5.5 and
exactly `report(status: string, stage: integer) -> nil`. State schema is null.
Runtime contract advances to `org.hackerelite.lua-5.5.1.v7` for the added host and
invocation contract; Lua/numeric patches and API 1 are unchanged.

The app consumes the selected Proceed's owned Name after dispatch. C++ reads the
explicitly selected directory afresh and validates the entire legacy record and
completion before invoking feedback. Code, fields and files remain untouched.
Only status and stage enter the VM:

| Status | Stage | Meaning |
| --- | --- | --- |
| `unavailable` | 0 | No explicit storage service was selected. |
| `ready` | 1 or 2 | The legacy record decoded as selected or connected. This does not authorize restoration. |
| `invalid_name` | 0 | The name cannot identify a supported profile file. |
| `io_error`, `not_regular` | 0 | Directory/file access or entry-type failure. |
| `unsupported_format`, `unsupported_version` | 0 | Unknown payload or version. |
| `encoded_size_limit`, `invalid_compression`, `invalid_size`, `checksum_mismatch`, `invalid_fields`, `name_mismatch`, `completion_mismatch` | 0 | Invalid, oversized or inconsistent record/companion. |

No Name, credential, path, gateway location or provider identity enters this API.
The single host `show_message(title_id: string, body_id: string) -> nil` stages
one plain Close box from provider/direct-dependency catalogs. All host calls
require an exported invocation. An explicit successful nil return publishes the
message; zero effects suppress it. Multiple messages, bad types/results, scope
violations and budget/script errors discard staged work, disable the context and
show common action-error feedback without default fallback. A healthy VM retains
local state between attempts. Filesystem outcomes remain separate from VM errors.

The consumer may replace or close its own dialog identity. It preserves unrelated
boxes, including during cancellation. Reads and feedback are synchronous; owner
cancellation before a call prevents it. Script diagnostics are explicit-only;
automatic logs identify the provider without entered values.

Default Lua maps these statuses to authored `ui.load.*` catalogs. It distinguishes
unconfigured storage, unusable names, unreadable files, unsupported formats,
future versions and corrupt/inconsistent data. `ready` reports that resuming the
decoded setup/session is not yet available. There is no fallback to a default
gameplay provider, saved-schema acceptance or live-state replacement. The old
blanket `ui.action.load-unavailable.body` is removed. M7c3 will bind restoration
after M8/M9 establish destinations and an explicit legacy/content transition.

A feedback replacement can keep successful records silent while changing errors:

```lua
return { report = function(status, stage)
  if status ~= "ready" then
    host.show_message("org.example.login:load.title", "org.example.login:load.body")
  end
  return nil
end }
```

Declare those plain catalog IDs, the feature and an exact dependency on current base
`0.24.0`, with explicit replacement of `org.hackerelite.base:login.load-feedback`.
This changes feedback only; C++ still validates every request. The
[evidence](evidence/login-loading.md) records default/native distinctions and
custom status/stage, localized catalog, suppression and failure checks.

## Implemented M7c3a login restoration

Base 0.22.0/runtime `org.hackerelite.lua-5.5.1.v22` extend the existing
`org.hackerelite.base:login.load-feedback` target with optional `login-restore-v1`.
That feature requires `login-load-feedback-v1`; the export remains exactly
`report(status: string, stage: integer) -> nil`. Declare both features and an
exact base 0.22.0 dependency to replace this behavior. The default state schema is
null. The new host changes gameplay identity; older v21 checkpoints fail explicitly
and require a matching installation or an explicit future migration. Wire versions,
script API 1, Lua and numeric patches are unchanged.

For providers with the new feature, `ready` means a decoded standalone checkpoint
has compatible canonical gameplay/SHA-256/schema identity and no required saved
provider state. Three additional statuses retain decoded stage 1 or 2:

| Status | Meaning |
| --- | --- |
| `legacy_import_required` | No saved gameplay identity; explicit conversion is required. |
| `gameplay_mismatch` | Saved gameplay, runtime or schema selection differs. |
| `unsupported_state` | The matching selection requires provider-state transport, which is not implemented. |

Codec/configuration errors retain the M7c2 codes and stage 0. Providers declaring
only login-load-feedback-v1 retain decode-only `ready` semantics and their message
host; they cannot request restoration. This avoids quietly changing old custom
feedback rules into restore rules.

`host.request_restore() -> nil` stages an owned candidate already validated by C++.
It accepts no Name, Code, path or bytes. It is available only during an eligible
`report` invocation. One report may stage one restore or one `show_message`, never
both. Wrong results, duplicate/mixed effects, module-time calls, script errors and
cancellation discard the entire effect. The engine never invokes default behavior
after a custom error or a silent report. A successful explicit nil publishes a
one-shot intent unless an unrelated dialog is visible. A healthy VM retains locals
between attempts and can show custom text before requesting a later restore:

```lua
local asked = false
return { report = function(status, stage)
  if status == "ready" and asked then
    host.request_restore()
  else
    asked = true
    host.show_message("org.example.login:load.title", "org.example.login:load.body")
  end
  return nil
end }
```

The default requests restoration on ready and maps every other status to authored
`ui.load.*` catalogs. New bodies are `legacy-import`, `gameplay-mismatch`,
`state-unavailable` and `destination-failed`. Engine preparation errors use fixed
base feedback, including the existing session.open.* messages. These messages are
localizable but are not recovered native captions.

C++ retains login/fields while preparing the destination. Stage 1 opens explanation
and can continue through connection into one saved session. Stage 2 restores an
existing unbooted session without initialization, or creates and publishes one
only when both slots are absent. Explicit Proceed retries retain a complete
candidate after failure. Fresh checkpoint checks gate publication; scripts cannot
choose a different agent, skip compatibility or write files. M7c3b below extends
restoration to booted sessions through the same guarded intent. No password
comparison, native save import, automatic conversion or persisted Lua locals are
provided. See [evidence](evidence/login-restore.md) for default/custom checks and
[architecture](../ARCHITECTURE.md#m7c3a-login-restoration) for ownership.

## Implemented M7c3b booted restoration

A compatible completed session now prepares Desktop through the existing
login.load-feedback request_restore intent. Its selected desktop.navigation
provider receives start("login"), while fresh boot continues to pass "started".
The default login page opens Links directly after acknowledgement. Replacements
receive the same scoped hosts and can choose another supported page or reject
preparation. A failed start keeps login and saved files; no base provider fallback
occurs. Login providers can still suppress/defer any restoration attempt.

Opening restores before mask/seed/creation/delivery, preserving supported saved
state except the existing disconnected/home active-route normalization. Preparation
and first-frame drawing precede a fresh saved-snapshot check and live publication.
Generation and file bytes/timestamps remain unchanged. Date/speed belong to saved
state; clock boundary and Lua locals remain transient. A failed destination retains
its candidate for explicit Proceed retry. Changed storage rejects stale publication;
selecting another agent or New User releases the pending owner.

Engine-owned session.open.desktop-failed explains destination failure through en
and en-xa. The earlier desktop-unavailable key remains in catalogs for existing
references but is no longer used for supported restoration. No behavior, VM host,
state schema or pack version changes. Base 0.29.0/runtime v29 records from the
preceding slice still restore; catalog-only contributions stay compatible. Wire
versions, API 1 and pins are unchanged. See [evidence](evidence/booted-restore.md).

## Implemented M8a1 screen lifetime

Live login adapters now belong to one app-owned LoginScreen. Destroying it cancels
its instances, pending field work and input session, releases dialogs/controls and
discards pending navigation. A fresh screen creates new VM instances from the
same frozen ContentSet and rereads the explicit roster directory. Screen-local
Lua flags do not persist across that boundary; saved gameplay persistence still
belongs to M9. Content selection and ICU/assets/storage outlive screens.

M8a1 introduced no rule, catalog, host operation or behavior contract change.
Its base 0.7.0/runtime v7 checkpoint is extended by M8a2 below, which replaces
the New User unavailable destination with selected initial-loading policy.
[Evidence](evidence/frontend-screen-lifetime.md) records the ownership boundary
and the independently recovered entry/timer contract.

## Implemented M8a2 initial-loading flow

M8a2 introduced `org.hackerelite.base:onboarding.initial-loading` in base `0.8.0`.
It requires feature `initial-loading-v1` and exactly `start() -> nil`/`advance() -> nil`.
State schema is null. M8a2 advanced the runtime contract to
`org.hackerelite.lua-5.5.1.v8` for the added invocation/host semantics; Lua/numeric
patches, API 1 and dependency pins are unchanged.

The selected New User navigation request creates this game-owned instance through
ContentSet::activate. Module execution is deferred until entry; declared sources
are still captured with the content snapshot. A valid candidate and its view are
prepared before login is removed. Constructor/module/start failure preserves
login and reports common feedback, without calling the default provider.

| Host operation | Contract |
| --- | --- |
| `wait(milliseconds: integer) -> nil` | Stage one next `advance`, delayed 0 through 2147483646 ms from the actual successful invocation time. |
| `reveal_status(id: string, milliseconds: integer) -> nil` | Stage one plain scoped caption over 0 through 2147483647 ms; zero uses CaptionReveal's 1-ms minimum. |

Both operations require an exported invocation. One of each may be staged in the
same call; duplicate requests throw. Caption lookup is restricted to the selected
provider/direct dependencies and validates UTF-8, glyphs and layout before commit.
Text is limited to 65536 bytes. No commands publish until explicit successful nil
return. Failed exported calls discard staged work, cancel that VM/timer and show
common failure feedback while retaining previously accepted visible state. No
default rule runs after custom failure.

C++ owns one screen-local timer. It dispatches only when elapsed time is strictly
greater than the delay, once per update. Late frames use actual dispatch time;
they do not backdate a caption or skip phases. Durations and observation gaps
must stay below 2^31 ms; elapsed checks support uint32 wrap. Cancellation and
screen destruction remove pending work without callbacks into a replacement.

Default Lua starts with `wait(2000)` and then reveals
`onboarding.loading.connecting` over 1500 ms. The caption is native Script30
wording. Reference English keeps the 370x20 status control at 654,738 and its
native wrap/baseline/clip. Localized/custom text uses measured Unicode layout and
the available 1004x20 footer at 10,738. Reveal never splits a grapheme; unusable
glyphs or layout fail explicitly.

Return to login is an engine-owned navigation control, using source extension
catalogs `onboarding.return.label`/`.tooltip`. It is available even after a
loading-provider failure and is not part of this behavior's host API. Like a
shared dialog's Close control, it guarantees a way out of a partial/error view.
Its wording is translatable through normal base-namespace contributions. Return
prepares fresh login controls/instances and rereads the roster, retaining shared
content/assets/storage. It writes no profile or first-time preference.

Custom loading rules can suppress the wait/caption, change timing, schedule
successive invocations and use their own catalogs:

```lua
return {
  start = function() host.wait(0); return nil end,
  advance = function()
    host.reveal_status("org.example.intro:connecting", 500)
    return nil
  end
}
```

Declare the feature, matching exports and a dependency on base `0.21.0`, with an
explicit replacement of `org.hackerelite.base:onboarding.initial-loading`.
There is no filesystem, arbitrary navigation, widget or world-generation API.
The [evidence](evidence/initial-loading.md) records native/default and custom checks.

M8a2 held its completed first caption until Return or window close. M8a3 below
adds diagrams/movement. Dialling/acknowledgement, public-server pages, first-time
policy, audio and profile/session persistence remain later slices. The old New User
unavailable body is removed; Options still has its temporary unavailable route.

## Implemented M8a3 loading scene

M8a3 introduced required feature `initial-loading-scene-v1`, which itself
requires `initial-loading-v1`. Base was `0.9.0` at introduction. It extends the
same selected behavior and exact start/advance exports. Runtime v9 records the added hosts; script API 1 and Lua
are unchanged. Custom providers without the scene feature keep the earlier
wait/caption API. No new strings or saved schema are introduced.

| Host operation | Contract |
| --- | --- |
| `show_image(id: string, asset: string, x: integer, y: integer, width: integer, height: integer) -> nil` | Stage a new image element using one allowed symbolic asset. Natural-size opaque RGB draw, clipped to the rectangle; no resampling. |
| `show_link(id: string, x: integer, y: integer, width: integer) -> nil` | Stage a horizontal connection with height 4 and width at least 2; passive input. |
| `move(id: string, x: integer, y: integer, milliseconds: integer) -> nil` | Stage linear movement of an existing or newly staged element, preserving dimensions. Duration 0..2147483647; zero uses 1 ms. |

IDs are screen-local, 1..64 bytes of lowercase ASCII letters, digits, underscore
or hyphen. C++ registers them as `loading.ID`; scripts cannot address login,
Return, status, tooltip or dialog controls through this API. Duplicate creation
or repeated movement for one ID in an invocation fails. An accepted later call
can retarget an element from its current sampled position. Coordinates are
0..4096; image extents are 1..2048, and link widths 2..2048. Clipping handles
right/bottom overflow. There are at most 64 elements and 64 scene commands per
exported invocation.

All three hosts require an exported call and stage against a candidate scene.
Validation and image decoding happen before publication. A failed exported call
discards its whole candidate together with staged wait/caption work, cancels
accepted movement at its previous visible position and shows common feedback.
It never calls a default provider. Successful calls publish registration order
and retain VM state. Return remains an engine control above custom scene elements
in both drawing and pointer dispatch, including overlapping art.

Allowed assets are `local-computer`, `key`, `public-server` and `lock`. They map
to the selected retail dataset's localhost_mac/localhost_linux, nonsecure,
publicaccessserver and secure TIFFs. They are resource identifiers, not localized
text or filesystem paths. Art loads lazily when requested; a replacement that
uses only captions/links needs no onboarding images. A missing/corrupt resource
fails the exported call without substituting a default image. Custom image
packaging is not implemented by this feature.

Default Lua reveals local-computer/key/link strictly after the caption's 1500-ms
wait, waits another 800 ms and creates the server/lock/link at their native
arrival positions. It moves all three left by 200 pixels over 500 ms. Coordinates
and order are in the base script, not duplicated in C++. C++ stores float rates,
truncates signed displacement and snaps at duration equality. It samples movement
after at most one eligible timer dispatch; late frames do not backdate new work.
M8a3 stopped after movement; M8a4 below adds dialling and acknowledgement. Audio
and first-time/profile/session writes remain absent.

```lua
return {
  start = function()
    host.show_image("computer", "local-computer", 230, 200, 64, 78)
    host.show_link("link", 287, 235, 42)
    host.move("computer", 330, 200, 500)
    return nil
  end,
  advance = function() return nil end
}
```

Declare both loading features, matching exports, dependency on base `0.21.0` and
an explicit replacement of `org.hackerelite.base:onboarding.initial-loading`.
[Evidence](evidence/loading-scene.md) records native/source mappings and checks.

## Implemented M8a4 dialler presentation

M8a4 introduced `initial-loading-dialler-v1` in base `0.10.0`, requiring
`initial-loading-scene-v1` and its existing prerequisites. The same selected
`onboarding.initial-loading` behavior still exports exactly start/advance() -> nil.
Runtime v10 records the added hosts/clock; script API 1 and Lua are unchanged.
Providers without this feature keep their earlier hosts. No saved schema is added.

| Host operation | Contract |
| --- | --- |
| `uptime() -> integer` | Read the caller-supplied uint32 millisecond tick for this exported invocation. No wall clock or filesystem access. |
| `show_dialler(x: integer, y: integer) -> nil` | Stage the fixed keypad/number widget. Origin 10..4096 on each axis. Repeated show while visible retains its geometry and caption. |
| `set_dialler(prefix: string, digit: integer) -> nil` | Stage displayed protocol text and key highlight. Prefix is at most 63 printable ASCII bytes; digit is 1..9. Requires a staged or accepted visible widget. |
| `hide_dialler() -> nil` | Stage removal of the widget's own eleven control identities. Hidden removal is harmless. |
| `show_diagonal(id: string, x: integer, y: integer, size: integer) -> nil` | Stage a square down-right connection, size 3..2048. Other scene ID/coordinate/count rules apply. |

All hosts require an exported invocation. Each show/set/hide operation may occur
once per invocation; they share the 64-command presentation limit with scene
operations. Commands validate and decode before successful explicit nil return
publishes effects. Any failed exported call discards the whole staged batch,
cancels its timer/caption/movement work and retains accepted widget state with
common feedback, without default fallback. Completion publishes accepted scene,
caption and timer before removing dialler controls. Return stays above both
widget and scene in drawing and input. Scripts cannot address its controls.

Dialler origin is the first 29x29 key; keys have 36-pixel spacing. The panel is
120x140 at origin-10,-10; the number is 101x15 at origin+0,+108. These are engine
widget geometry, not a general widget API. The eighteen symbolic key TIFFs load
lazily from the selected retail mount. Pressed/highlighted use the same `_h` art.
Keys and number retain native hover/press/release handling, without editing or
changing the scripted prefix. Highlight does not request a tooltip. Display uses
clipped, centered legacy protocol text, independently of locale; player-facing
acknowledgement text uses the usual catalogs/Unicode layout. Missing/corrupt art
or unusable prefix glyphs fail the exported call before controls are published.

Default Lua owns `234.773.0.666`, byte position, strict >109-ms pace and completion.
It scans skipped bytes until a digit 1..9 or end, includes punctuation/zeroes in
a valid digit's displayed prefix and selects one key. Repeated digits still
produce display operations. Trailing invalid bytes consume a pass without changing
the prefix; a following eligible pass completes. An empty number completes on its
first eligible pass. First eligibility is relative to uptime zero, matching native
DialNumber's reset; all later waits start at actual invocation time. A late frame
advances once. The host itself contains no digit scanning or pace constants.

On completion, Lua adds `start_link` at 354,244,104x104, reveals
`org.hackerelite.base:onboarding.loading.acknowledging` over 800 ms, schedules
900 ms and hides the widget. The catalog text follows native Script92. The
M8a4 continuation held the view. M8b1 below adds the public-server About handoff;
world generation, first-time/profile writes and audio remain pending.

Custom rules can compose these hosts with scene/wait/caption commands:

```lua
return {
  start = function()
    host.show_dialler(400, 170)
    host.set_dialler("123.0.4", 4)
    host.wait(500)
    return nil
  end,
  advance = function() host.hide_dialler(); return nil end
}
```

Declare all three loading features, the matching exports, dependency on base
`0.21.0` and explicit replacement of the base initial-loading behavior.
[Evidence](evidence/loading-dialler.md) separates recovered default behavior,
custom contracts, rendering and the pending destination/audio boundaries.

## Implemented M8b1 public-server About

Base `0.11.0` adds `initial-loading-handoff-v1`, requiring `initial-loading-v1`.
Its only new loading host is `request_public_server() -> nil`. One request may
stage per exported call alongside existing presentation/wait effects. Successful
explicit nil commits it. A failed call commits no new request; an earlier accepted
request remains pending until consumed or cancelled by its owner.
The frontend consumes it after the active loading update and prepares the new
page before replacement. Candidate failure keeps loading with common feedback
and Return; there is no base-provider fallback or automatic retry loop. Return
and reentry can retry after correcting content.

Default initial-loading Lua requests handoff after the strict 900-ms
acknowledgement timer. This follows the source engine's UI destination, not native
Script32's world generation. The About page needs no images, so the source's early
menu-art preload is deferred to the menu consumer. No world/profile is created.

The new behavior `org.hackerelite.base:onboarding.public-server-about` requires
`public-server-about-v1`, `behaviors-v1`, catalogs, script API 1/Lua 5.5 and exactly
`start() -> nil`/`activate() -> nil`. State schema is null. Runtime v11 records these
host/invocation contracts; Lua/numeric patches and script API 1 are unchanged.
Default/custom providers use the same activation/lookup path. Module execution
waits for actual handoff; source bytes remain frozen in the content snapshot.

| About host operation | Contract |
| --- | --- |
| `present(title_id: string, subtitle_id: string, body_id: string, ok_id: string, tooltip_id: string, milliseconds: integer) -> nil` | Stage a page using plain provider/direct-dependency catalog entries and a 0..2147483647-ms body reveal. Zero uses the 1-ms caption minimum. |
| `request_menu() -> nil` | Stage the next public-server menu intent. No arbitrary navigation or world operation. |
| `show_message(title_id: string, body_id: string) -> nil` | Stage one plain scoped Close box. |

At most one effect may stage in each exported call. Glyph/layout validation and
65536-byte text limits apply before a page publishes; tooltip preflight creates no
bar/animation. Failed calls discard effects, stop the instance/caption, preserve
accepted visible content and report common feedback without default fallback.
Healthy instances retain local Lua state. A custom start may suppress presentation;
activate can later present it, request the menu, show a message or do nothing.
Owner cancellation discards pending requests and cannot update another screen.

C++ supplies the fixed message-page geometry: title 80,60,350x25 with MenuText and
font 7; subtitle 80,80,350x20 with DefaultText/font 6; body 50,120,400x245; OK
300,370,40x20. Titles/body are passive. Reference English preserves native clip,
body wrapping/inset/15-pixel line step and heading/button baselines. Localized or
custom catalogs use measured Unicode/fallback and whole-grapheme reveal, rejecting
unusable layout. Body prefixes retain the selected catalog locale/provider and
accepted baseline. The engine-owned Return control reuses its existing catalog
IDs. Presentation/control geometry is not a general script widget API.

The default rule presents native `public-server.title`, `public-server.about.subtitle`,
`.body`, `.ok` and `.ok-tooltip`, with a 2000-ms reveal. Mouse-up, Return and keypad
Enter invoke selected activate immediately, even during reveal. Escape does
nothing. Default activate requests menu page 1. M8b1 reported that
destination as unavailable; M8b2 below now supplies it and removes the temporary
feedback entry. M8b3 below supplies membership.

```lua
return {
  start = function()
    host.present("org.example.about:title", "org.example.about:subtitle",
      "org.example.about:body", "org.example.about:ok", "org.example.about:tip", 500)
    return nil
  end,
  activate = function() host.request_menu(); return nil end
}
```

Declare the About feature, exact exports, dependency on base `0.21.0` and explicit
replacement of the base About behavior. Custom title/body/action text is scoped
to that provider and direct dependencies. [Evidence](evidence/public-server-about.md)
records native/default/custom checks, source provenance and remaining menu/world,
audio, localization and platform boundaries.

## Implemented M8b2 public-server menu

Base `0.12.0` adds `org.hackerelite.base:onboarding.public-server-menu` and
`public-server-menu-v1`, requiring `behaviors-v1`. Providers declare exactly
`start() -> nil` and `activate(action: string) -> nil`. Base state schema is null.
Runtime v12 records the new hosts; Lua/numeric patches and script API 1 are fixed.
Current examples and fixtures pin base `0.21.0`.

| Menu host | Contract |
| --- | --- |
| `present(title_id, subtitle_id, about_id, about_tooltip_id, register_id, register_tooltip_id: string, about_ms, register_ms: integer) -> nil` | Stage the two-row page, using plain scoped catalogs. Durations are 0..2147483647 ms, with a 1-ms minimum. Validate all text/tooltips and load three image states before publication. |
| `request_about() -> nil` | Stage the About destination. |
| `request_membership() -> nil` | Stage membership. M8b3 below supplies that page through selected providers. |
| `show_message(title_id: string, body_id: string) -> nil` | Stage a plain scoped Close box. |

One effect may stage per exported call. Explicit successful nil commits it;
errors discard candidate effects, stop the instance/movements and retain accepted
controls with common feedback. There is no default fallback. Requests remain
pending until consumed or owner cancellation. Custom start may suppress the page
or request a destination without loading menu images. Frontend processes start
intents on a later event/update pass, preventing recursive page construction.
Unused menu modules do not execute during ordinary login. Script bytes stay
frozen in the resolved content snapshot.

C++ owns fixed native rectangles: row i's icon begins at -350,120+30i,16x16 and
label at -300,115+30i,300x32; destinations are 100,130+30i and 140,125+30i. Lua
supplies durations and text, and receives `about`/`register` when either icon or
label is released. The default presents `public-server.title`, `.menu.subtitle`,
`.menu.about`, `.menu.about-tooltip`, `.menu.register` and `.menu.register-tooltip`,
with concurrent 500/1000-ms movements. Native labels draw MenuText/font 7 at y+20
without a border or hover color. Localized/custom text uses validated Unicode
layout. Negative-origin controls remain hidden until their top-left enters the
canvas, following the source renderer. Icons use shared normal/highlight/pressed
retail images with alpha prepared at 0.85 and opaque RGB drawing.

```lua
return {
  start = function()
    host.present("org.example.menu:title", "org.example.menu:subtitle",
      "org.example.menu:about", "org.example.menu:about-tip",
      "org.example.menu:register", "org.example.menu:register-tip", 500, 1000)
    return nil
  end,
  activate = function(action)
    if action == "about" then host.request_about()
    elseif action == "register" then host.request_membership() end
    return nil
  end
}
```

Declare these catalog entries, the feature, matching exports, dependency on base
`0.21.0` and explicit replacement of the base menu behavior. Scoping, byte limits,
layout rejection and engine-owned Return match About. Enter/keypad Enter/Escape
have no menu action. About/menu navigation works; M8b3 adds membership. Registration,
security filtering, general menu widgets, world creation and saved state remain
later work. [Evidence](evidence/public-server-menu.md) separates native defaults
from custom replacement and source rendering choices.

## Implemented M8b3 membership

Base `0.13.0` adds `org.hackerelite.base:onboarding.public-server-membership` and
`public-server-membership-v1`, requiring `behaviors-v1`. Providers declare exactly
`start() -> nil` and `activate(action: string) -> nil`. Base state schema is null.
Runtime v13 records the host surface; Lua/numeric patches and script API 1 stay fixed.
Current examples/fixtures pin base `0.21.0`.

| Membership host | Contract |
| --- | --- |
| `present(title_id, subtitle_id, body_id, cancel_id, cancel_tooltip_id, continue_id, continue_tooltip_id: string) -> nil` | Stage one immediate page using plain scoped catalogs. Validate all text/glyph/layout and tooltip presentation before publication. No caption timer or resource read. |
| `request_menu() -> nil` | Stage a fresh animated menu. Accepted CPU menu images survive page changes; Return to login releases that bundle. |
| `request_registration() -> nil` | Stage registration. M8b4b prepares the complete selected form before replacing membership. |
| `show_message(title_id: string, body_id: string) -> nil` | Stage a plain scoped Close box. |

One effect may stage per exported call; successful explicit nil commits it.
Failures discard candidates, stop the VM and retain accepted text/controls with
common feedback, without default fallback. Requests remain pending until consumed
or owner cancellation. Start may suppress the page or request another destination.
Start redirects are consumed on a later event/update pass, avoiding recursive
construction. Modules execute only when membership is requested; source bytes stay
frozen in the content snapshot. Text/tooltip byte limits and catalog scoping match
About. Custom/localized text uses validated Unicode layout and fallback fonts.

C++ supplies fixed native geometry: title 80,60,350x25, subtitle 80,80,350x20,
body 100,110,380x270, Cancel 160,380,100x20 and Continue 270,380,100x20. Body text
is passive and immediately complete, with native wrapping, x+10/y+10 baseline
and 15-pixel line step for reference English. The default selects
`public-server.title` and `.membership.subtitle`, `.body`, `.cancel`,
`.cancel-tooltip`, `.continue` and `.continue-tooltip`. The exact body includes
3000 credits as descriptive text. There is no loan creation or membership state
change in this page API.

Releasing an action passes `cancel` or `continue` to selected activate. Enter and
keypad Enter invoke the existing Continue mouse-up callback if that control exists;
they do not synthesize pointer events. Escape has no action. The engine-owned
Return control remains usable after failure. The default maps Cancel to menu and
Continue to registration. It never creates a profile or reports completed signup.

```lua
return {
  start = function()
    host.present("org.example.member:title", "org.example.member:subtitle",
      "org.example.member:body", "org.example.member:cancel",
      "org.example.member:cancel-tip", "org.example.member:continue",
      "org.example.member:continue-tip")
    return nil
  end,
  activate = function(action)
    if action == "cancel" then host.request_menu()
    elseif action == "continue" then host.request_registration() end
    return nil
  end
}
```

Declare these plain catalog entries, the feature, matching exports, dependency on
base `0.21.0` and explicit replacement of the base membership behavior. This API
presents membership and emits navigation intents; financial state remains separate.
[Evidence](evidence/public-server-membership.md) records native/default/custom
checks, source provenance and remaining registration/world/persistence boundaries.

## M8b4a registration input mechanism

The C++ input owner now supports configured field IDs, Text/Password roles and a
Done/Enter target, with the existing Unicode/IME and control-lifetime contracts.
This adds no script host, behavior, catalog entry or saved schema. Base `0.13.0`
and runtime v13 were unchanged in M8b4a. M8b4b below adds the live form, selected
validation and owned draft handoff. [Evidence](evidence/configured-input.md)
separates native password rendering from the inherited whole-grapheme masking extension.

## Implemented M8b4b registration

Base 0.14.0 and runtime `org.hackerelite.lua-5.5.1.v14` add `registration-v1`,
which requires behaviors-v1. The selected target is
`org.hackerelite.base:onboarding.registration`; require exactly `start() -> nil`
and `submit(name: string, password: string, confirmation: string) -> nil`.
State schema remains null. All hosts require an active exported invocation;
module-load calls fail. Source and VM state remain scoped to the screen.

| Host | Contract |
| --- | --- |
| `text(id: string) -> string` | Selected-provider/dependency-scoped plain catalog text. |
| `present(title, subtitle, body, done, done_tooltip: string) -> nil` | Five catalog IDs. Stage once during start at native fixed geometry; prepare glyphs/layout/tooltips before publication. |
| `field(slot: integer, label, label_tooltip, input_tooltip, initial: string) -> nil` | Slot 0/1/2 selects Name/password/confirmation. Three arguments are scoped catalog IDs; initial is a raw UTF-8 value. Each slot appears once during start. Name uses Text style; the others Password style. |
| `prefix(text: string, byte_limit: integer) -> string` | Nonnegative budget; longest whole-grapheme prefix within it. Native ASCII limits remain exact. |
| `already_registered() -> boolean` | Engine one-accept guard for this visit. |
| `check_name(name: string) -> string` | Fresh read-only preflight: available, invalid_name, duplicate or io. Missing explicit storage returns io. No reservation or write. |
| `accept(name, password: string) -> nil` | Stage an owned draft during submit. UTF-8/NUL, portable filename, 63/32-byte bounds, nonempty password, fresh preflight and one-accept checks are mandatory even for custom providers. |
| `show_message(title, body: string) -> nil` | Stage one scoped catalog message during submit; an existing message is retained. |

Start publishes either no form or exactly one page plus all three fields after
explicit nil. An incomplete form fails; the frontend retains membership. Fields
are registered in slot order, with no initial focus. Start does not accept drafts
or messages. Presentation cannot change after the editor is constructed. Submit
receives committed field values; IME confirmation runs before Enter submission.
Done/Enter invoke the retained button callback, not an independent policy path.
Each submit permits at most one message or acceptance; failed host/type/result/
budget checks discard effects and cancel the provider. Fields and prior accepted
data survive; engine Return remains independent. There is no default fallback.

Default Lua bounds values before the six native checks, using selected catalog
placeholder text. It then chooses feedback for the C++ preflight outcome or
requests acceptance. `registration.*` catalog IDs cover headings, field labels,
tooltips, placeholder, explanatory text, Done, six native errors and three source
storage errors. M8b5a replaces temporary registration destination feedback with
the live map.
Native wording is not re-licensed; provenance is recorded in
[registration evidence](evidence/registration.md).

Frontend owns the accepted draft until successful Return or shutdown. M8b5a
opens the selected map after acceptance; M8b5b publishes its chosen checkpoint.
There is no persisted Lua state, bank account, mail, mission or world session.
The writer repeats the advisory filename scan. Unicode normalization/legacy
conversion and identity-aware session restoration remain separate contracts.
[Evidence](evidence/registration.md) records native anchors and the deliberate
UTF-8/storage differences.

## Implemented M8b5a gateway map

Base 0.15.0/runtime `org.hackerelite.lua-5.5.1.v15` add `gateway-selection-v1`,
requiring behaviors-v1. Select `org.hackerelite.base:onboarding.gateway-selection`
through ContentSet. Require exactly start() -> nil and activate(index: integer)
-> nil; state_schema remains null. All hosts require an exported invocation,
including reads. Source bytes and VM state remain scoped to this page.

| Host | Contract |
| --- | --- |
| `defcon_map() -> boolean` | Explicit live map variant; defaults to DEFCON. Scripts cannot change resource paths or persisted settings. |
| `present(title_id, help_id: string, duration_ms: integer) -> nil` | Stage one map during start; duration is 0..2147483647 ms, with zero using the shared 1-ms minimum. Read selected catalog text and the variant's fixed retail image; prepare glyphs/layout and image before publication. |
| `location(index, x, y: integer, label_id, tooltip_id: string) -> nil` | Start-only, unique slot 0..7; x 0..594/y 0..315 project deterministically into the fixed map. Label is scoped plain text; tooltip is scoped MessageFormat with the named string argument city. Validate both before publication. |
| `request_gateway(index: integer) -> nil` | Stage one intent during activate; index must identify a currently presented location. Carries index and the fixed map variant, without writing or committing a choice. |
| `show_message(title_id, body_id: string) -> nil` | Stage one scoped plain message during activate. An existing box stays visible. |

Declare messageformat-v1 when supplying the formatted tooltip. Start may suppress
presentation; locations require a presented map but may be a subset of the eight
slots. One map plus all declared locations publish after explicit nil. Duplicate
slots/map, out-of-range coordinates, bad catalogs/layout/glyphs, missing images
or a script error discard the candidate. Live presentation is immutable. Each
activate permits one request/message; wrong results, host errors or exhausted
budgets discard staged effects, cancel the VM and retain accepted controls.
There is no default fallback. Return remains engine-owned. Owner cancellation
drops pending work; constructors do not dispatch recursive navigation.

Default Lua supplies the two recovered coordinate tables, native city order,
2000-ms help and request policy. C++ projects into map 23,50,978x519 on the fixed
1024 canvas. Labels use small white text at marker x-10/y+20; their drawing does
not expand the 7x7 hit region. Localized text uses measured Unicode layout and
help reveals whole graphemes. Custom coordinates change display positions;
requests carry canonical index/map variant. A new physical-location/save schema
has not been defined here. Enter/keypad Enter/Escape have no map action.

The `gateway.*` catalogs contain native title/help/cities and a formatted
location-tooltip. gateway.map.failed is authored destination-error feedback;
M8b5b below replaces temporary persistence feedback. The
[provenance](evidence/gateway-map.md)
records native sources and intentional differences; wording is not re-licensed.

Registration hands its owned draft to the map only after model/view preparation.
A rejected candidate preserves that form/draft; closing feedback retries the
same selected destination. Return discards the in-memory draft. M8b5b below
implements checked publication before committing the choice. Connection handoff
and native world mutation remain pending.
[Evidence](evidence/gateway-map.md) records the verification boundary.

## Strings and translation packs

Scripts use qualified string IDs and typed named arguments. Catalogs belong to
the content that defines those IDs. Validate placeholder types. A replacement
uses its provider's strings unless it
deliberately references a declared dependency's IDs.

Resolve the requested locale for that owner, then its declared default locale.
Missing keys after that are content errors with pack/key diagnostics. Do not
substitute unrelated default mission text for a missing custom string. M4a/M4b
implement the exact/default fallback and catalog selection above; formatting
and plurals are integrated through M4c2's typed formatting API.

A translation-only pack declares its target namespaces/dependencies and adds
locale entries without requiring a Lua VM. Replacing an existing locale/key
requires an explicit catalog replacement declaration. Resolve competing
providers as conflicts with the same explicit selection rule as behaviors.
Translation contributions do not replace rules or alter game identities.

## Implemented M8b5b onboarding checkpoints

A successful `request_gateway` remains a selected-provider intent. Frontend stages
registration, canonical slot/map and the immutable ContentSet identity, then asks
OnboardingProfiles to publish a complete standalone `.usr`. Failure commits no
choice and permits another activation after feedback closes. Success locks marker
activation and retains the checkpoint independently of request consumption. Return
drops live onboarding owners while keeping the file. M8b6/M8b7 below supply the connection consumer; this initial publication itself
creates no world or connected checkpoint.

`HEONBD01` records persist the full M5b2 canonical gameplay selection and SHA-256,
selected-provider state-schema versions, and release versions for diagnostics.
Custom and default providers use exactly that resolved identity. There is no
per-pack-digest shortcut. Catalog-only edits retain compatibility; missing/changed
gameplay providers, runtime contracts or schema versions do not. Diagnostic releases
and translation packs do not participate in the comparison. Selected Lua VM locals
are not serialized: schema metadata is not persisted rule state.

The C++ compatibility result is Compatible, LegacyImportRequired or GameplayMismatch.
It applies only to validated records and does not itself restore a session. Legacy
`UPLKONBD` records remain readable with null identity. They are never relabeled or
written as current standalone saves. M7c3/M9 must choose an explicit import policy,
validate the active snapshot before replacing live state, and implement supported
state transport/migrations. The current load-feedback behavior continues to report
only decoded stage and the pending destination.

New authored catalog IDs `gateway.selection.saved.title`, `gateway.selection.saved`
and `gateway.save.unavailable`/`.duplicate`/`.failed`/`.cleanup` replace temporary
`gateway.selection.unavailable`. English and pseudo-locale entries share signatures.
There is no new host/export/feature, Lua source change, runtime tag or base version.
Storage errors and duplicate-file protection are C++ integrity mechanisms; they
cannot call another provider. No entered text or credentials enter diagnostics.
[Publication evidence](evidence/gateway-publication.md) specifies the format,
limits, write protocol and tested boundaries.

## Implemented M8b6 gateway explanation

Base `0.16.0`/runtime `org.hackerelite.lua-5.5.1.v16` add gateway-explanation-v1,
requiring behaviors-v1. Select `org.hackerelite.base:onboarding.gateway-explanation`;
providers declare exactly `start() -> nil` and `activate() -> nil`. Base state schema
is null. Lua 5.5.1/numeric patches, script API 1 and dependency pins are unchanged.

| Host | Contract |
| --- | --- |
| `present(title, subtitle, body, done, done_tooltip: string, show_server: boolean) -> nil` | Start-only, one immediate page. Five plain catalog IDs use selected-provider/dependency lookup. Validate text/layout/tooltips and decode requested artwork before publication. A true flag selects the engine's fixed public-server image; false needs no resources. |
| `request_connection() -> nil` | Activate-only staged connection intent; no profile/world/completion operation. |
| `show_message(title, body: string) -> nil` | Activate-only staged scoped Close box. |

Each invocation accepts at most one effect after successful explicit nil. Start
may suppress the page; it cannot redirect, request connection or show a message.
Presentation cannot change after start. Failed host/type/result/budget calls discard
staged effects, stop the VM and retain accepted controls/text with common feedback.
There is no default fallback. Source bytes and VM locals remain scoped/frozen.
Cancellation drops pending work; engine Return stays independent.

C++ geometry is title 80,60,350x25; subtitle 80,80,350x20; body 100,130,380x270;
Done 270,380,100x20; optional server 490,320,100x100. Reference English preserves
native wrapping and complete immediate text, including the descriptive 300-credit
monthly rent. No charge/financial operation exists in this API. Body/art are
passive. Enter/keypad Enter invokes the retained Done callback for the matching
window; Escape has no route. Text/tooltip limits and Unicode validation reuse
RemoteText and ButtonManager.

Default Lua selects `gateway.explanation.title`/`.subtitle`/`.body`/`.done`/
`.done-tooltip`, requests server art and maps Done to request_connection. The source's
server-art restoration is implemented at this page; earlier public-server pages
still omit it. Only requested page artwork loads here. No custom filesystem path
or general image import is exposed.

```lua
return {
  start = function()
    host.present("org.example.page:title", "org.example.page:subtitle",
      "org.example.page:body", "org.example.page:done",
      "org.example.page:done-tip", false)
    return nil
  end,
  activate = function()
    host.request_connection()
    return nil
  end
}
```

Declare those plain entries, matching exports, the feature, dependency on base
`0.21.0` and explicit replacement of the base explanation behavior. Custom providers
may instead stage a scoped message or suppress presentation. All providers use
the same candidate-before-replace frontend consumer after checked publication.

The frontend retains the saved checkpoint and locked map on candidate failure.
Authored `gateway.explanation.failed` offers Yes to retry that destination and No
to return to login; neither rewrites the record. Successful replacement releases
map controls/textures. Return keeps the file but drops live onboarding state.
Temporary `gateway.selection.saved` and `gateway.selection.saved.title` feedback
is removed.
M8b7a below consumes Done with a prepared connection scene and removes the temporary
`gateway.connection.unavailable` entry. The checkpoint stays selected until a later
checked completion slice.

HEONBD01's format is unchanged, but v16's gameplay/runtime identity differs from
v15. There is no automatic migration or live restoration. M7c3/M9 must apply the
compatibility contract and define supported converters/state transport before
restoring those records. [Evidence](evidence/gateway-explanation.md) records native
strings/order, source provenance and default/custom checks.

## Implemented M8b7a gateway connection movement

Base `0.17.0` and runtime `org.hackerelite.lua-5.5.1.v17` add gateway-connection-v1,
requiring behaviors-v1. Select `org.hackerelite.base:onboarding.gateway-connection`.
Declare exactly `start() -> nil` and `advance() -> nil`; base state schema is null.
Lua/numeric patches and script API 1 stay fixed. Use an explicit replacement and
dependency on base `0.21.0` for a custom provider.

The shared LoadingSequence mechanism hosts initial and gateway rules separately.
Gateway instances expose wait, reveal_status, show_image, show_link and move with
the [initial-scene bounds](#implemented-m8a3-loading-scene). They add:

| Host | Contract |
| --- | --- |
| `cache_image(asset: string) -> nil` | Retain an allowlisted image without adding a control. Candidate startup uploads cached images before replacing explanation, including art needed later. |
| `bounds(id, field: string) -> integer` | Read a staged scene element's current x, y, width or height. No engine control or arbitrary object access. Movement targets do not change the current sample. |
| `remove(id: string) -> nil` | Remove an existing scene element and its movement. Removing and recreating its ID publishes a fresh control after success. |
| `send_to_back(id: string) -> nil` | Move an existing element behind the other scene elements; preserve accepted control identities. All scene art stays behind engine controls. |
| `show_diagonal(id: string, x, y, size: integer) -> nil` | Add the existing two-row diagonal pen. Coordinates are 0..4096; size is 3..2048. |

Gateway image roles are local-computer, key, public-server, lock and gateway-computer.
Only gateway instances accept the last role. No paths or general image imports
are exposed. Initial dialler feature flags do not enable gateway hosts. M8b7b below enables
the shared presentation through a gateway-specific feature; request_public_server
remains absent in gateway instances. The two behavior IDs remain
independent replacement targets.

Every host requires an exported invocation. Each invocation accepts at most 64 scene
commands, including cache, bounds and ordering calls; each element accepts one
movement per invocation. Existing 64-element, identifier, extent and time bounds apply.
wait and reveal_status each accept one staged value per call. A successful explicit
nil commits scene/removals/order, caption, delay and request together. Host, result
or budget failure drops staged work, stops accepted movement at its last sample,
cancels the rule and shows common feedback. Accepted controls and engine Return
remain available. There is no default fallback. Cancellation suppresses all pending
requests. Source bytes and VM locals remain frozen for the instance.

One update dispatches at most one strict timer before sampling movement. A delayed
phase begins at dispatch time. Base Lua preserves Script34's initially blank status,
800-ms disconnect and 600-ms pause, then Script35's 500-ms departure/arrival with
1000-ms phase delays. Departure reveals `gateway.connection.establishing` over
600 ms. Its position branch reads the previous movement sample: x<640 repeats
departure using the current lock position, x>640 replaces the server with the
gateway behind the links, and x=640 schedules nothing. These rules stay in Lua.

Frontend prepares the selected model and all default images/textures before
releasing explanation. `gateway.connection.failed` keeps Done retryable after
closing the error. A custom provider may suppress the scene or use only links
without retail assets. M8b7b below removes the temporary request_dialler host
and gateway.connection.dialler-unavailable entry, extending the terminal boundary
through acknowledgement. Return creates fresh login and drops live onboarding owners;
the selected checkpoint remains unchanged, with no `.tmp` completion companion.

HEONBD01's bytes/schema stay fixed. Runtime v17 and the selected gameplay digest
differ from v16; no automatic record conversion or playable restoration exists.
[Evidence](evidence/gateway-connection.md) records native branches, the source's
fixed-offset difference and separate default/custom checks. M8b7b below supplies
dialling; checked completion requires a subsequent slice.

## Implemented M8b7b gateway dialling

Base `0.18.0`/runtime `org.hackerelite.lua-5.5.1.v18` add
`gateway-connection-dialler-v1`, requiring gateway-connection-v1. The same selected
onboarding.gateway-connection behavior exports start/advance() -> nil with null
state schema. Declare both features, exact exports, dependency on base `0.21.0`
and explicit replacement for a custom rule. Lua/numeric patches and API 1 stay fixed.

This feature exposes the existing uptime, show_dialler, set_dialler and hide_dialler
[phone presentation contracts](#implemented-m8a4-dialler-presentation), plus:

| Host | Contract |
| --- | --- |
| `cache_dialler() -> nil` | Retain eighteen allowlisted keypad images without controls. Candidate view preparation uploads cached textures before replacing explanation. |
| `request_completion() -> nil` | Stage one gateway-completion intent per invocation. The M8b7c consumer below validates the saved agent/identity and publishes completion before live commit; it cannot start a session yet. |

The temporary v17 request_dialler host is removed. Scene-only gateway providers
need no phone feature or resources; calling a phone/completion host without its
feature fails. Initial-loading flags cannot enable gateway hosts. Each cache/show/set/hide
command is accepted once per invocation and counts toward the shared 64-command
limit; completion intent has its own once-per-invocation guard. Successful explicit nil publishes scene/caption/timer before dialler
removal, then completion intent. Failure discards staged changes, retains accepted
widget/control identities and stops selected work with common feedback. Return and
cancellation remain engine-owned; no default fallback or broader access is granted.

Base startup caches future gateway and keypad art. At arrival it shows the widget
at 400,170 and scans 127.0.0.1 in Lua. Visible prefixes are 1, 12, 127 and 127.0.0.1,
with highlighted keys one/two/seven/one. Normal uptime consumes the first digit in
the creation update. Uptime <=109 waits for >109; later digits use strict 109-ms
waits, one step per update, even after a stall. Zeroes/punctuation stay in the prefix
but do not select keys. Prefixes remain bounded ASCII protocol text, independent
of catalog translations.

The next eligible pass restores the diagonal from current key/lock geometry,
reveals `gateway.connection.acknowledging` over 700 ms, schedules a strict 3500-ms
wait and hides the dialler. It then requests completion once. The authored
`gateway.connection.completion-unavailable` message marked that boundary in M8b7b;
M8b7c below replaces it with checked completion and recovery feedback. Default
Lua owns all scanning, time/geometry choices and caption IDs; C++ owns presentation,
validation and scoped publication. No second digit clock or progression rule exists
in C++. The old pending-dialler catalog entry is removed.

HEONBD01's schema is unchanged. Runtime/gameplay identity differs from v17, with no
automatic conversion or playable restoration. [Evidence](evidence/gateway-dialling.md)
records exact native/source mappings and default/custom checks. M8b7c below supplies
checked completion/retry; startup and audio remain later work.

## Implemented M8b7c checked completion

request_completion remains a selected Lua intent, consumed after the callback/update.
The C++ consumer rereads the expected standalone checkpoint, compares registration,
slot/map and resolved canonical gameplay/hash/schema identity, then publishes a
stage-2 .tmp companion before advancing live state. Existing matching connected
state is idempotent. Diagnostic releases/catalog packs do not change compatibility.
The saved record supplies the completion payload; .usr is unchanged. Missing,
malformed, legacy, nonregular or mismatching records do not authorize publication.
No provider can bypass those integrity checks or invoke a default fallback.

The common initial/completion writer publishes a closed file without replacing an
existing name, then removes only owned staging data. A concurrent matching completion
may also succeed idempotently. Existing incompatible companions are preserved for
explicit recovery. Hard-link support and a quiescent selected checkpoint are required;
there is no power-loss durability or multi-file mutation protection. Cleanup errors
are separate from publication success. [Storage evidence](evidence/gateway-completion.md)
records the tested boundaries and untested write/close/cleanup faults.

Failure freezes remaining rule/timer/movement work and keeps accepted scene controls.
Engine-owned Retry remains after Close; Enter/keypad Enter invokes the same retained
callback for the matching window. It stages one storage attempt after event dispatch,
without replaying Lua or dialling. Updates never retry automatically. Cancellation
suppresses queued retry work. Success commits the prepared in-memory stage only
after storage, removes scene/status/dialler/retry controls and retains Return while
session startup is pending.

New base English/pseudo entries are gateway.completion.retry, .retry-tooltip, .failed,
.mismatch, .saved-title and .startup-unavailable. Retry wording is source-engine text;
other feedback is authored. These controls/strings implement integrity and recovery,
not a second game rule. The old pending-completion entry is removed. Base 0.18.1
identifies the required UI catalog update. No Lua/export/host/feature/runtime or
HEONBD01 schema changes are introduced. Runtime v18 gameplay identity
remains compatible; catalog-only changes stay outside it.
Lua VM locals remain transient. M9 must supply real session state/persistence before
startup or M7c3 restoration can replace a live screen.

## Implemented M9a1 game calendar

Base 0.18.2 adds presentation entries for the native 30-day-month calendar.
There is no new behavior, host operation or script state schema. API 1 and runtime
v18 remain fixed. Future rules will choose session dates through checked engine
operations; this slice supplies only the value/conversion and formatting boundary.

| Qualified base key (prefix `org.hackerelite.base:`) | Format and arguments |
| --- | --- |
| `calendar.short` | ICU MF1; integer `hour`, `minute`, `day`, `month`, `year`. |
| `calendar.long` | ICU MF1; integer `hour`, `minute`, `second`, `day`, `year`; string `month_name`. |
| `calendar.month.january` through `calendar.month.december` | Twelve plain entries, using the month form required inside `calendar.long`. |

The English patterns reproduce `08:06, 24-3-2010` and
`08:06.05, 24 March 2010`. Fields are Uplink calendar values, never Unix timestamps.
Do not introduce Gregorian normalization, host timezones or ICU date/time formats.
Use `number,::precision-integer group-off` for ungrouped fields and append
` integer-width/*00` for a minimum two-digit clock field. The asterisk preserves
longer values; an exact-width skeleton is unsupported. Translators may reorder
arguments and change presentation while preserving names/types. Numeric arguments
remain integers, even when a translation chooses an unstyled placeholder.

Month and patterns resolve independently using normal namespace contributions and
per-key fallback. A French long pattern can therefore contain an English month if
that month is missing. Supply all twelve names for a complete translation. The
date probe returns each selected provider, locale and fallback flag so this remains
visible. It also exercises authored `en-xa` content; this is not a rendered-language
or live-clock guarantee.

`GameDate` keeps uint32 serial seconds from logical 1970-01-01 in a 360-day year.
Its epoch/range are source-engine conventions, not the native field layout or a
new save schema. Catalog edits/translation contributions do not change those
values or resolved gameplay identity. No Lua rule, C++ gameplay fallback or mission
API is introduced. See [evidence](evidence/game-calendar.md).

## Implemented M9a2 session starting date

Base 0.19.0 declares `org.hackerelite.base:session.start-date`, requiring
`session-start-date-v1` and behaviors-v1. It exports exactly `choose() -> integer`
with null base state_schema. A custom pack declares the same public export and
explicitly replaces the base target. Current examples/fixtures pin base 0.21.0.
This is synchronous candidate construction, not a timer or live clock API.

| Host operation | Contract |
| --- | --- |
| `random(minimum: integer, maximum: integer) -> integer` | Inclusive int32 bounds. Reversed/out-of-range inputs fail without a draw. A singleton interval consumes one draw. Uses the owned portable session generator, never Lua math.random or host time. |
| `date(year, month, day, hour, minute, second: integer) -> integer` | Full year, one-based month/day and the checked M9a1 360-day calendar. Arguments must fit int32; invalid/unrepresentable dates fail. No timezone or Gregorian conversion. |

Hosts are available only during choose, not module loading. C++ works from a copy
of the supplied generator. It accepts only a nonzero uint32 serial result and
returns the checked date and final RNG state together. Provider failures, bad
results, limits or cancellation return no candidate and do not advance caller state.
No default-provider fallback or automatic retry occurs. Future creation passes the
generator after earlier world draws and commits these results with the complete
session; this slice does not create, save or activate one.

The default starts at 24 February 2010 and repeatedly adds a day plus -6..5 hours
then 0..59 minutes until at least 24 March. Dates, order and termination live only
in Lua. This preserves the supported source subset, which omits native world
updates, mission generation and extra random draws. It does not claim the native
RNG stream or exact timestamp. A custom policy can choose a different date:

```lua
return {
  choose = function()
    return host.date(2010, 2, 30, 0, 0, 0) + host.random(0, 59) * 60
  end
}
```

Declare the feature, matching export, dependency on base `0.21.0` and explicit
replacement of `org.hackerelite.base:session.start-date`. This needs no display
catalog entry. Numeric results and RNG are independent of language; date rendering
continues through the existing selected calendar catalogs.

The portable generator uses the source Common xorshift state transition and wrapped
multiply/modulo mapping. State is the scrambled value before multiplication. A zero
input constructor seed becomes one; future saved-state validation must reject zero
rather than silently reseeding. Signed width is computed in 64 bits, including the
full int32 range. The mapping retains source modulo bias. The host exposes no raw
state/reseed operation; persist the engine-owned result through future session saves.

Runtime `org.hackerelite.lua-5.5.1.v19` records these game-visible semantics. API 1,
Lua/numeric patches and HEONBD01 stay fixed. New behavior/runtime changes gameplay
identity, so v18 checkpoints need explicit compatibility/migration handling in M9b.
Catalog-only contributions remain compatible. See
[evidence](evidence/session-start-date.md).

## Implemented M9a3 session creation

Historical initialization host inventory. [T7a2](#gateway-file-bank-contract)
replaces software with gateway_file; T7a3 adds initialize_files under
session-initialize-v3. [T10b4b](#raw-sender-facts) adds the current v4 sender query.

Base 0.20.0/runtime v20 add gateway-locations-v1 and session-initialize-v1. Each
requires behaviors-v1. Base state schemas are null; locals are transient and the
engine owns the produced values. API 1, Lua/numeric patches, HEONBD01 and pinned
dependencies stay fixed. The new behaviors/hosts change gameplay identity, so older
checkpoints require explicit migration. Current examples/fixtures pin base 0.21.0.

`org.hackerelite.base:world.gateway-locations` exports exactly
`coordinate(index: integer, defcon: boolean, axis: string) -> integer`.
It receives no hosts, RNG, locale or time. The engine queries x/y for indices 0..7,
checks x 0..593/y 0..314 and caches the values for the consumer. The default two
native tables now live only in this behavior. Both the map and candidate creation
resolve it through ContentSet::activate. Custom providers must return deterministic
coordinates for a given snapshot; there is no fallback on errors. Changing physical
slot meaning requires replacing this behavior. Custom map presentation remains a
separate gateway-selection-v1 concern.

The map context adds `coordinate(index: integer, axis: string) -> integer`, using
its current variant and the shared resolver. Existing start/activate exports and
location/presentation hosts are unchanged. The default map script queries this
operation rather than duplicating coordinate tables.

`org.hackerelite.base:session.initialize` exports exactly initialize/deliver() -> nil.
The sequence is initialize, selected session.start-date, then deliver. Initialize
and deliver share one VM; the date rule uses its own instance. All three phases
share one copied session RNG. Returned values
are fully checked before publication to the caller; no live state or files change.
The engine resets initial connection to localhost and retains boot-incomplete,
generation-zero and empty-draft lifecycle values. Rules supply all player/hardware/
account defaults explicitly. Limits/ranges/counts are engine integrity constraints,
not replaceable defaults.

| Host | Phase and contract |
| --- | --- |
| `random(minimum, maximum: integer) -> integer` | Both callbacks; M9a2 inclusive int32 sequence. No reseeding or global Lua RNG. |
| `land_count() -> integer` | Initialize; nonzero-red points in row-major x 0..592/y 0..313 order. Empty masks fail before activation. |
| `land_coordinate(index: integer, axis: string) -> integer` | Initialize; zero-based land index, x/y axis. No sampling or RNG is hidden here. |
| `gateway_coordinate(axis: string) -> integer` | Initialize; x/y for the checkpoint's selected slot/variant from shared data. Initial localhost must match it. |
| `occupied(x, y, margin: integer) -> boolean` | Initialize; checks existing candidate hosts within the supplied square margin. Point bounds are 594x315; margin 0..594. |
| `has_host(address: string) -> boolean` | Initialize; exact game-address identity membership. Addresses are not host-network endpoints. |
| `stats(age, uplink, neuromancer, credit, speed: integer) -> nil` | Initialize, once. Age 0..150, ratings 0..65535, speed 0..4. |
| `hardware(definition: string, modem, memory: integer) -> nil` | Initialize, once. Definition is a resource identifier, not translated text. Modem 1..100000, memory 1..65536. |
| `cpu(speed: integer) -> nil` | Initialize; append up to 32 CPUs, speed 1..100000. |
| `software(title: string, slot, size: integer, version: number) -> nil` (retired in T7a2) | Initialize; append bounded inventory. Title is a data identifier; slot 0..65535, size 1..65536, version finite (0,1000], converted to binary32. Final validation rejects overlap/out-of-memory placement. |
| `add_host(address, name_key, owner_key: string, x, y: integer, listed: boolean, display: integer) -> nil` | Initialize; unique address, x 0..593/y 0..314 and display 0..2. Keys resolve through the selected initialization provider. |
| `account(bank: string, number, balance, loan: integer) -> nil` | Initialize, once. Number/loan 0..INT32_MAX; balance int32. Bank must reference a host. Amounts are final fields, not a cash-plus-loan operation. |
| `code(address, role: string) -> nil` | Initialize; role agent/account derives opaque credentials from the accepted profile. Account requires the current bank. No credential value or password is returned to Lua. |
| `link(address: string) -> nil` | Initialize; append in explicit desired order. Final validation rejects unknown/duplicate references. |
| `world_date() -> integer` | Deliver; chosen current serial date. |
| `message(id: integer, to, from_key, subject_key, body_key: string) -> nil` | Deliver; create message at the chosen date. Recipient is a mailbox identity; display keys have no arguments. |
| `message_link(id: integer, address: string, credentials: boolean) -> nil` | Deliver; append link and optionally copy already known credentials into the message. |
| `mission(id, type, difficulty, payment: integer, employer_key, contact, description_key, details_key, target, data, display_file: string) -> nil` | Deliver; supported types 1/2, difficulty 0..65535, payment int32. Target is a host identity; contact/data are protocol values. Details requires string arguments target_file/contact, filled from display_file/contact. |
| `mission_link(id: integer, address: string) -> nil` | Deliver; append a known host reference. |

IDs are nonzero uint32. Collections are bounded to 256 except CPUs. Game addresses
are nonempty UTF-8 values up to 23 bytes, not restricted to ordinary IPv4 octets.
Definition/identifier/credential bounds follow the supported source model. Duplicate
IDs/references, invalid UTF-8/NUL, missing required fields, bad inventory or catalog
authority/signatures reject the entire candidate. Hosts are callable only during
their declared phases; module-loading host calls remain prohibited.

The default has a 1024-host-call budget per callback so its five placement loops can
each exhaust the source's 33 attempts. It preserves resulting six-host/one-account
state, 3000 balance/loan, source inventory and final link order. Native full world
updates, record generation and intervening RNG draws are omitted as in the source
subset. See [evidence](evidence/session-creation.md) for exact defaults and differences.

Initial display values retain an engine-stamped producer target, qualified catalog
key and typed arguments. Creation stamps session.initialize; rendering authorizes
through that target's frozen provider/dependencies. Future mission producers can
retain their own authority instead of borrowing initialization permissions. Keys
session.host.*, session.owner.*, session.mail.welcome.* and session.mission.test.* belong to the
base pack. Mission details has target_file/contact string arguments; these values
are inserted without translation. Rendering at another locale does not regenerate
state or change RNG. User draft text, mailbox PLAYER, resource/data IDs and opaque
codes remain values. No arbitrary persisted Lua state, mission execution, tutorial,
mail sending or full-world simulation is introduced by this creation API.

For custom starting content, replace session.initialize with the same two exports
and declare session-initialize-v1 plus an exact base dependency. Use owned keys or
direct dependency namespaces; declare matching formatter signatures. Replace the
shared coordinate/date behaviors separately when changing those rules. A failed
custom provider never invokes a default initializer or publishes a partial model.

## Implemented M9b1 session records

Historical version-1 codec. [The current security contract](#saved-counters-and-transient-tracing) writes
version 6 and reads versions 1/2/3/4/5. Pure decoding remains separate from the
one-time file upgrade during session preparation.

HESESS01 carries the supported SessionState independently of Lua VM instances.
The root version-1 UTF-8 JSON object has version, encoding, profile and state,
preceded by the eight-byte magic and followed by little-endian CRC32 over all
preceding bytes. Total size is at most 4 MiB. The nested profile is the existing
HEONBD01 JSON body and retains canonical resolved gameplay identity/SHA-256,
selected schema metadata and diagnostic release versions. It uses that codec's
validation and 256-KiB limit. Unknown fields/versions, duplicate keys, depth over
32, invalid UTF-8/NUL or narrowing numeric conversions reject the whole record.
No native/ScummVM save import or automatic migration is provided.

State preserves all supported fields and requires nonzero generation and RNG.
It stores each text reference's behavior, key and typed arguments, never rendered
English. An argument is an object with type string/integer/number and value;
integer-valued doubles retain number type. References allow at most 64 named
arguments, 255-byte argument names and 32768-byte strings. Existing formatter
signatures/numeric limits apply. Software versions represent their exact binary32
value as JSON numbers. No implicit rounding is accepted on decode.

Restore validates the saved and expected connected agent/gateway against the
frozen selection before returning a candidate. Gameplay/provider/schema changes
fail explicitly. Catalog-only contributions, catalog bytes and diagnostic releases
do not change compatibility, but referenced keys, authority and signatures must
still resolve. Restore runs no initializer, date rule or delivery callback and
retains saved RNG/date, mail/mission, route and boot values. Later live-open policy
may disconnect/reset the connection; decoding itself does not.

The initial provider VMs have transient locals. Nonempty required state-schema
metadata is rejected as unsupported-provider-state until persistent provider state
has a public export/import contract. Do not claim schema metadata saves Lua locals.
Future mission persistence must extend that contract explicitly. No new script
host, feature, text or base/runtime version is introduced here: base 0.20.0/runtime
v20, API 1 and Lua/numeric patches remain fixed.

This codec and the installed --restore probe are read-only with respect to profile
storage. They do not select slots, publish files, advance generation, regenerate
content or install live state. M9b2 adds generation-checked two-slot publication and
retry. Record bytes contain credentials; inspection JSON omits their values. See
[evidence](evidence/session-record.md) for source/native boundaries and checks.

## Implemented M9b2 session storage

SessionStorage publishes HESESS01 to the connected profile's NAME.state0/state1.
It rereads .usr/.tmp and checks exact agent/gateway plus frozen gameplay/schema
identity before every operation and again before publication. The greatest valid
nonzero generation wins; equal generations conflict. Only two absent slots mean
no state. UINT32_MAX can load but cannot save again. Onboarding files are unchanged.

Recognized checksum, truncated-frame or size-limit damage can recover from a valid
peer, reported explicitly without repairing on load. Unknown formats, versions,
agent/gameplay/schema incompatibility, valid-checksum semantic/text failures,
nonregular/aliased files and I/O errors are hard failures. Never treat them as
missing state, regenerate content or silently fall back to an older provider.
Both damaged or otherwise unusable slots also fail. This is stricter than the
source engine's general invalid-slot fallback, to preserve content compatibility.

Save requires the caller's generation to match the latest slot. It encodes a copy
at generation + 1, writes, flushes and closes a staging file below the selected root,
rechecks checkpoint and slot snapshots, then renames to the other slot. The
previously selected record is untouched. Only success advances caller generation.
All other fields, typed text, RNG/date and deliveries are preserved. A caller
retries the same candidate; it must not acquire another seed or rerun rules.
Cleanup errors after publication are warnings, not permission to repeat delivery.

This is a C++ transport/storage mechanism, with no Lua filesystem capability or new
host, behavior, feature, catalog, provider-state schema or runtime version. Base
0.20.0/runtime v20, API 1, HESESS01/HEONBD01 and dependency/toolchain pins remain fixed.
Required persistent Lua state stays explicitly unsupported pending its public API.

The directory must exist and be quiescent; snapshot checks are not cross-process
locking. Symbolic/nonregular entries, multiple hard links and ASCII case aliases
are rejected. POSIX files/staging use 0600/0700; Windows inherits the directory ACL.
No ACL management, fsync/power-loss or concurrent-writer guarantee is claimed.
See [storage evidence](evidence/session-storage.md) for publication guidance,
source/native differences and checks. Live owner/clock, boot and restoration routing
remain subsequent slices; the developer probe alone does not activate a session.

## Implemented M9c1 session opening

prepareSession first loads compatible storage. It invokes a synchronous engine-owned
creation factory only for absent slots, not on corruption/incompatibility. Existing
state needs no mask, seed acquisition or initialization/date/delivery execution.
New factory output must have generation zero, boot incomplete and the requested
agent/gateway/stage, then pass full selected-content validation. Diagnostic releases
do not affect identity. No factory is retained.

A move-only SessionOpening owns the pending model, original saved-state baseline
and selected store path. It resets connected/active route to disconnected localhost,
while preserving savedRoute, boot, date/RNG and all other fields. It does not save or
replace live state. The frontend can inspect its const candidate to prepare a
complete destination and retain the same preparation across explicit save retry.

GameSession publication rechecks a restored canonical snapshot or saves a new
candidate before transferring live ownership. Restore rejects changed saved state,
including same-generation field edits, and performs no writes. New publication
advances generation through storage only. Failure preserves pending and old live
state; success consumes the preparation once. No allocation or validation follows
a successful first save. Reset releases memory and preserves files.

This is a C++ ownership/open mechanism, not a new scripting capability. Starting
policy/text still uses the selected base/custom behaviors; restore never falls back
to a default rule. The disconnected home route is the native/source open invariant.
No new host, feature, catalog, provider state, base/runtime tag or wire version is
introduced: base 0.20.0/runtime v20, API 1, HESESS01/HEONBD01 and dependency/toolchain
pins remain fixed. Persistent provider state is still explicitly unsupported.

Cancellation applies before commit; a completed save is not reported cancelled.
Storage remains quiescent. Main-thread callers prepare their destination before
publish and install it through a nonthrowing handoff afterward. The installed --open
probe exercises the owner, with lazy mask/seed arguments and redacted output. The
application's boot destination/routing remains M9c2. See
[evidence](evidence/session-opening.md) for native/source findings and exact scope.

## Implemented M9c2a gateway boot

Base 0.21.0/runtime `org.hackerelite.lua-5.5.1.v21` add `gateway-boot-v1`.
`org.hackerelite.base:session.boot` exports exactly `start() -> nil` and
`advance() -> nil`, with null persistent state. A custom provider declares that
feature, behaviors-v1, the matching exports, an exact base 0.21.0 dependency and
an explicit replacement of the target. Defaults and replacements use ContentSet
activation and the same hosts. There is no fallback after provider failure.

| Host | Contract |
| --- | --- |
| `wait(milliseconds: integer) -> nil` | Schedule one advance strictly after 1..600000 ms, relative to the accepted invocation time. One wait per invocation; no completion in the same call. |
| `begin_download(title: string, tooltip: string, percent: string, milliseconds: integer) -> nil` | Blank-page only. Prepare owned title/tooltip keys, format the percent key with integer percent=0 for the passive tooltip, and resize a 0x15 bar to 200x15 over 1..600000 ms. Initial percent caption is empty and package caption is one structural space. |
| `download_width() -> integer` | Read the accepted bar's previous-frame integer width, 0..200. Fails without a download. |
| `progress(percent: integer, percent_key: string, package_key: string) -> nil` | Require a download and percent 0..100; format the key with named integer percent. Empty package_key retains the accepted package caption, otherwise resolve its owned/dependency plain key. Does not resize the bar. |
| `check(caption: string, ok: string) -> nil` | The first row removes download controls. Later rows acknowledge only their preceding row, then append the selected caption. The fixed canvas fits at most 28 rows; the default rule uses fourteen. |
| `request_completion() -> nil` | Sole effect in the invocation. Freeze script/timer/resize work and emit one consumable intent, retaining rows until the session owner persists completion. No session or filesystem access. |

Each invocation accepts one presentation or completion effect, plus an optional
wait for presentation. Catalog resolution, formatting and layout prepare before
publication. Script errors, wrong results, invalid arguments and budget failures
discard staged changes, stop timers/resize and leave the last accepted frame with
Return and ordinary error feedback. Module initialization cannot call these hosts.
Cancellation or destruction revokes callbacks and pending intents. Return does not
skip boot; engine-only Return to login emits navigation intent.

C++ owns fixed geometry, float32 resize velocity with truncated displacement,
previous-frame sampling, drawing, control lifetime and validation. Lua owns the
initial 100-ms delay, 5000-ms download, package thresholds, fourteen literal check
captions, 500-ms transition and 250-ms check/final delays. Timers run one due step
per update before resize, with no catch-up. The 100% sample retains the last package;
there is no OK for the final row. Recovered text lives under `boot.*`, including
the typed percent pattern. No boot phase is serialized and no session RNG/date,
hardware, initial delivery or saved flag is modified by the screen.

This slice supplies the screen and drawing contract, exercised without retail
assets. M9c2b below connects frontend ownership/startup; save/retry of bootComplete and
desktop handoff remain M9c2c/later work. done.wav remains M10. No provider state
import/export API is introduced.
HEONBD01/HESESS01 versions remain fixed, but the added behavior/VM contract changes
gameplay identity. Earlier v20 checkpoints require an explicit migration or are
rejected; they are never reset or silently initialized. Catalog-only changes remain
compatible. Current examples and fixtures pin base 0.21.0. See the
[evidence](evidence/gateway-boot.md) and
[provenance](evidence/cpp-gateway-boot.md).

## Implemented M9c2b frontend session startup

A successful gateway-connection completion now starts the selected session.boot
screen after checked session publication. C++ owns the saved-checkpoint and
session-integrity boundary. There is no additional Lua export or host: new-world
creation still uses the selected initialize/start-date/deliver providers, and boot
uses the same gateway-boot-v1 API for base and custom packs.

The frontend binds its session store to the explicit --profiles root and owns
GameSession independently of screens. Preparation reads first; only absent state
loads the saved variant's mask, acquires randomness and runs creation rules. It
retains the complete candidate across destination/save failure. The selected boot
VM and first frame prepare before publication; after a successful save or restored
snapshot recheck, ownership transfers and UI clocks rebase without another Lua call.
An existing record needs no mask, seed or initialization/delivery execution.

Checkpoint completion freezes connection rules while retaining their accepted
scene. Startup failure adds explicit Retry/Enter with engine-owned feedback; no
per-frame retry, acknowledgement replay, checkpoint rewrite or default-rule
fallback. Retry after publication failure uses the retained model. Return prepares
login before discarding pending/live ownership and never deletes saved records.
Required saved provider state remains unsupported with distinct feedback; changed,
foreign or incompatible records never become a missing-session fallback.

The frontend consumes boot's completion intent once. M11a3c/M9c2c below now prepare
Desktop and save bootComplete before handoff, retaining unfinished rows on failure.
M7c3b now restores stored bootComplete sessions directly through prepared Desktop
entry without rewriting them. Selected/connected restoration and
the selected clock are implemented; M9e1 below adds autosave. Audio remains later work.

New session.open.* and session.boot.* entries are authored engine feedback, with
matching en-xa entries. The earlier gateway-completion pending popup is no longer
used by the frontend. Boot's recovered strings and selected API remain unchanged.
Base 0.21.0/runtime v21, API 1, both wire versions, Lua/numeric patches and pinned
dependencies stay fixed; catalog-only additions keep the M9c2a gameplay digest.
See [evidence](evidence/session-startup.md).

## Saves and compatibility

Standalone records retain their original gameplay selection, SHA-256 and
release metadata for diagnostics. Restore validates that metadata within each
record and checks the format, version, checksum, agent and gateway. A different
fingerprint in the current installation is allowed. Login leaves the records
intact, and subsequent saves use the normal two-slot publication path.

Current pack resolution selects the providers for the live session. Known saved
world values are restored without rerunning initialization or delivery. Structural
conversion accepts bodies 1..20 and normal saves emit body 21. Bodies 9/10 require
a nonzero uint32 loan_interest_next; older bodies retain unknown until preparation.
Body 11 adds the [ordered event queue](#scheduled-world-events), with that same
nonzero field only when the queue is unknown. Known queues encode the compatibility
field as null and derive it from the canonical interest event on decode. Body 12
adds the typed offer-expiry event; body 11 rejects that tag. Pure decoding leaves
missing expiry unknown. Selected opening preparation adds it without reseeding
known events or changing their insertion IDs. Body 13 adds optional Contact terms
and player-conviction facts as described below; older records leave them unknown.
Body 14 admits types 1/2 on assignments/offers without new fields. Bodies 1..13
remain type-1-only; see [named deletion storage](#named-file-deletion-missions).
Body 15 replaces typed computer accounts with [record banks](#computer-record-banks).
Body 16 adds [generated-person facts](#generated-person-and-service-storage) and
permits explicitly absent company services.
Body 17 adds [typed record-change objectives](#record-change-objective-storage)
for type-4 assignments/offers; it retains the other body-16 fields.
Body 18 adds the independent [social-security preparation fact](#social-security-role-storage).
Body 19 adds the typed [security-reset event](#scheduled-security-resets).
Body 18 rejects the tag. Pure older decoding does not seed its phase or change
credentials/RNG; selected opening preparation supplies only missing scheduling.
Body 20 adds the independent [initialized-computer preparation fact](#initialized-computer-role-storage).
Body 21 adds the independent [criminal role and cypher metadata](#criminal-database-role-and-cypher-storage).
Selected session preparation may initialize explicitly missing domain facts,
including the board and [interest schedule](#l3b2-persisted-loan-interest-schedule),
in memory; codec/storage inspection invokes no rules and writes nothing. Any
referenced catalog entry still needs to resolve with the expected arguments and producer
authority. A missing pack matters when it leaves a required reference unresolved.
Required saved or selected provider state still rejects because the current
record format cannot transport that state. Legacy records require explicit import.

The gameplay fingerprint covers scripts, gameplay data, relevant manifest/API
contracts and resolved providers/dependencies. Catalog bytes, chosen locale,
display metadata and translation-only packs are tracked separately. The live
session uses a fixed gameplay selection. Pack edits take effect on the next open.

### Contact and criminal record storage

Body 13 requires `contact_terms` on every assigned mission and every embedded
available-offer mission. The value is null for unknown/not yet supplied, or an
object with exactly these fields:

```text
maximum_payment: int32
money_reason: SessionText | null
target_information: SessionText | null
security_information: SessionText | null
```

C++ SessionMissionContact stores these values with the canonical mission. A known
object with maximum_payment zero and three absent answers differs from unknown.
Each null answer represents an absent native information string; a present
producer-authorized reference rendering an empty string remains present. Text
uses the existing named-argument/reference/authority contract. C++ validates
format/reference integrity, without selecting fallback answers or imposing a
relationship between maximum_payment and current payment. Native SetPayment
accepts independent signed values; negotiation eligibility belongs in Lua.

Body 13 also requires `player_convictions`, null for unknown or a raw UTF-8,
NUL-free string of at most 32,768 bytes. Known empty, None, CR/LF and other field
bytes round-trip without trimming, normalization or C++ conviction counting. The
size bound is a standalone storage limit, not a recovered native gameplay rule.
The value is game record data, distinct from a translated UI caption. Missing
facts never imply a clean history. Native registration explicitly creates the
Convictions field with None; selected preparation must establish new-world data
before Contact can consume it.

Bodies 1..12 decode both domains as unknown. New fields under an older body
version reject, and missing fields in body 13 or later reject rather than being silently
reinterpreted as legacy data. Pure codec/storage inspection runs no Lua, fills no
terms/record, consumes no RNG and writes nothing. The read-only probes report
player_convictions and each assigned mission's contact_terms using their existing
compact text/argument/rendered inspection form; that output is not a wire schema.

MS7a1 adds storage/validation; [selected preparation](#contact-fact-preparation)
now supplies new/missing Lua facts. [Selected negotiation](#contact-eligibility-and-negotiation)
prepares game outcomes around checked C++ operations; the
[C++ controller](#contact-presentation) presents them. Storage adds no competing rule or
provider-state schema. Base 0.151.0/runtime v145 and the 30 behaviors/60 exports
remain current. See
[native facts and scope](evidence/ordinary-missions.md#ms7a1-contact-fact-storage).

### Company and computer facts

Body 10 requires `company_world`, either null for unknown/not generated or an
object with ordered `companies` and `computers` arrays. A known-empty object is
distinct from null. Bodies 1..9 retain unknown state without generation, RNG
draws, Lua calls or writes. The selected generation API below prepares missing
facts separately from decoding. The same company fields remain in bodies 11..16.

Each company stores raw `name`, `mailbox`, `public_host`, signed 32-bit `type`,
`size`, `growth`, `alignment`, and boolean `mailbox_targetable`. Each computer
stores `address`, raw `name`, owner `company`, booleans `running` and
`externally_open`, nonnegative `login_difficulty`, a [record bank](#computer-record-banks)
and `security`. Bodies 10..14 instead hold ordered typed `accounts` with raw
`name`, `password` and nonnegative integer `security`. Computer security holds
integer `type`, `speed`, `action` and ordered `systems` with `type`, `level`,
`enabled`. Temporary system bypass is excluded.
Computer targetability remains the existing `SessionHost.targetable` fact and
must be known for every computer. File banks remain owned by SessionHost.

C++ validates UTF-8/NUL exclusion, identities, references and bounds on both
encode and decode. Companies are limited to 256; computers must reference
distinct existing hosts and have unique raw names/addresses. Localhost requires
the explicit initialized gateway role under body 20. Every owner must exist; a
present company public host must be its own type-1 computer or the explicitly
referenced initialized uplink-public computer. The exception follows the role,
not an inferred computer type. Body 16 permits an empty public_host or mailbox
as explicit absence.
An empty mailbox requires mailbox_targetable=false and contributes no routing
entry; multiple personal owners can have absent services. Bodies 10..15 still
require nonempty service identities. Company/computer names and passwords are
at most 63 bytes; mailbox and account names are at most 127 bytes. Mailboxes are unique and cannot shadow
PLAYER or the current agent. Accounts are unique per computer and limited to
256. Security allows at most 64 systems and action bits 0..31; types, levels,
company size/type and account security are nonnegative. These are standalone
integrity limits, not recovered population or generation policy. Credentials
belong in the private record and must not appear in diagnostics.

### Criminal-database role and cypher storage

HESESS01 body 21 requires `state.criminal`. Null means preparation is unknown.
An object with exactly `host` means prepared. A null host means known absent;
a string references one canonical computer in company_world. Known absence
needs no generated company world. A present role cannot alias academic, social
or any initialized role, including gateway. C++ checks references and UTF-8/NUL
integrity, without requiring a fixed address, raw name, owner, TYPE or record
contents. It owns no duplicate bank, accounts or fields.

Every body-21 canonical computer also requires `cypher_difficulty`, null for
unknown setup or a nonnegative signed-32 integer. Zero is a known value. This
field is separate from login_difficulty, which continues to describe password
work. A known criminal role does not imply known cypher configuration, completed
challenges or an authentication grant. Saved challenge levels will have a
separate authority contract before playable entry is enabled.

Bodies 1..20 decode both additions as unknown. They never infer the role from
Global Criminal Database, a retail address, Convictions fields or password
difficulty. New keys under older versions, missing keys in body 21, wrong types,
negative/overflow difficulties and dangling/aliased roles reject. Pure decoding
runs no Lua, consumes no RNG and writes nothing. Normal explicit saves write
body 21 with the unchanged envelope/checksum, preserving banks, stable IDs,
raw fields and other world values. Older engines reject this version. Read-only
probes expose only the role reference; private record and credential payloads
remain excluded.

This storage-only slice adds no provider, VM host, catalog or gameplay identity
change. Runtime v157/base 0.164.0 and null schemas remain unchanged. The existing
player_convictions carrier still round-trips independently. The next selected
world/authority slice must resolve its relationship to canonical registered
history before activating criminal gameplay. No world generation, password-only
entry, cypher cells/task, editing or criminal offer is enabled here.
[Native mapping and checks](evidence/criminal-records.md#ms8e3a-role-and-cypher-storage).

### Initialized-computer role storage

HESESS01 body 20 requires `state.initialized_world`. Null means that this
preparation is unknown. An object with exactly `roles` means prepared; roles is
an object mapping these stable identities to existing canonical computer addresses:
`gateway`, `internic`, `uplink-public`, `uplink-internal`, `uplink-test`,
`player-bank`. An empty roles object is prepared-empty; an omitted individual role
is known absent. This phase is independent of company/population/social generation.
Prepared-empty can coexist with an unknown company world. Nonempty roles require
canonical computers in company_world and never create or mark that world generated.

C++ rejects unknown role keys, wrong shapes/types, duplicate keys or addresses,
missing canonical references and aliases with academic/social/criminal database roles.
Only gateway can reference 127.0.0.1, and gateway must reference that local address.
A local canonical computer requires that reference. player-bank must reference the
existing SessionAccount bank address. Other remote addresses and all raw names,
owners, types, systems and record fields remain selected game data. A company
public_host may reference its own uplink-public role even when its TYPE is not 1.
No other TYPE-0 computer gains that exception merely from its type or raw name.

The map owns no credentials, banks, systems, files or financial data. Each address
retains its single SessionComputer/RecordBank; local physical files remain in
SessionGateway, with no localhost SessionHost file bank. Existing stable record
IDs, deleted-ID gaps, field order/bytes, flags and RNG survive unchanged. Storage
never creates a missing Created field or substitutes the restore date.

Bodies 1..19 decode preparation as unknown without Lua, resource reads, inference,
RNG or writes. The new field under an older body and a missing field under body 20
reject. Normal saves emit body 21 with the existing envelope/checksum; older
engines reject this version. Read-only probes expose only the preparation/role
references, without record/password payloads. No provider, VM host, catalog entry
or gameplay fingerprint changes in this storage-only checkpoint.

Selected initialization prepares these candidates through the API below.
Opening activation and authority/reset/UI-role publication are subsequent work.
Persistence alone does not enable initialized Proxy targets. [Native mapping and checks](evidence/initialized-computers.md#ms8d3b2b1-role-storage).

### Selected initialized-computer candidates

`org.hackerelite.base:world.initialized-computers` uses initialized-computers-v1,
behaviors-v1, API 1/Lua 5.5, null state_schema and the sole export
`initialize(new_world: boolean) -> nil`. Base 0.158.0/runtime v152 add this provider
and its host contract. The selection now has 34 behaviors/modules, 69 exports and
36 runtime files. All state schemas remain null; body 20 and the 1289 English
messages are unchanged. Numeric/RNG semantics are unchanged. The new selection
has SHA-256 `d54d12413f913a306c1f940ba3398876e33fcfbf6617d838b4fdd6f896fcc963`.

[prepareInitializedComputers](../src/game/initialized_computers.cpp) validates and
copies captured session state, activates the selected provider through ContentSet,
and returns a complete checked candidate plus staged RNG. It never publishes,
saves or falls back after a provider failure. Known preparation, including an
empty role map, skips activation and source access even under a changed provider.
An observed cancellation rejects, including before a known-fact return. Module-time
host calls reject; all domain hosts are scoped to the one initialize invocation.
Private script errors are suppressed at this owner. Limits are the selected
manifest's existing bounded VM/instruction/host-call budgets.

```text
has_world() -> boolean
agent_name(), agent_code(), bank_address() -> string
account_number() -> integer
date_part(part: string) -> integer
host_exists(address), has_computer(address), has_company(name: string) -> boolean
resource(key: string) -> string
random(minimum, maximum: integer), random31() -> integer
company(name, mailbox, public_host: string, type, size, growth, alignment: integer,
        mailbox_targetable: boolean) -> nil
computer(address, raw_name, company: string, type, trace_speed, trace_action,
         login_difficulty: integer, running, externally_open, targetable: boolean) -> nil
system(address: string, type, level: integer, enabled: boolean) -> nil
account(address, name, password: string, security: integer) -> nil
account_field(address, account_name, key, value: string) -> nil
role(role, address: string) -> nil
```

Profile/account/date observations read the captured state. date_part admits year,
month, day, hour, minute and second using the existing game calendar. Exposing
these values supplies no clock mutation or inferred registration date. Host
existence reads captured physical hosts; company/computer existence includes
candidate declarations. company requires known company_world and adds a distinct
owner without replacing existing metadata. computer adds canonical metadata to an
existing physical host, never creates a physical host or file bank, and rejects a duplicate
canonical address or conflicting known targetability. It fills unknown
targetability with the declared boolean while retaining all other host data.

system/account/account_field can write only computers newly created in this
invocation. account_field locates a Password-bearing record by exact Name;
RecordBank field/identity bounds and final credential validation still apply.
Existing computer banks, IDs, credentials, flags, companies, files, finances,
missions and queue phases are preserved. role accepts only the six stored role
identities, once each, and can reference a later declaration; the complete
candidate must satisfy the role/storage constraints. Returning nil with no
roles explicitly prepares known absence. A custom empty rule need not create a
company world; declarations into an unknown company world reject.

resource uses the caller's synchronous mounted-data reader. Lua chooses every
relative data/ key, parses bytes and creates names/passwords. Absolute, traversal,
dot, empty, colon-containing and over-127-byte keys reject; at most eight distinct
keys of at most 65,536 bytes are cached for one invocation. C++ has no name/password
pool, retail path or fallback. random uses inclusive signed-32 bounds and staged
SessionRandom, drawing even for a fixed range. random31 draws 0..INT32_MAX.
There are no physical-file, financial, navigation or presentation hosts.

Default Lua requires known ordinary company preparation. It preserves existing
Player/Government/Uplink companies and adds missing owners/service identities
with zero type/size/growth/alignment. It declares the supported Gateway, InterNIC,
Uplink public/Internal/test and player-bank roles in that order for existing
hosts, retaining any already canonical computers without writes or RNG. New
canonical fields/systems/accounts follow the recovered six-host table. Only the
Internal admin requires the recovered complex-password draws from the selected
Lua data/wordlist.txt path. The distinct member uses the registered name/password,
Security 5 and existing account number; new_world=true adds native long-date
Created, while older unknown historical data remains absent. The bank customer
uses decimal account number as Name and Account Number, registered Password and
Security 3. No Guest/admin bank account is invented.

InterNIC and bank admin PasswordScreen secrets remain unmodeled, distinct from
these record-backed accounts. InterNIC has no customer UserID and retains
login_difficulty zero. The bank customer UserID uses native difficulty 100; it
does not substitute for admin PasswordScreen difficulty 300. Neither canonical
field supplies the separate PasswordScreen secrets or InterNIC difficulty 70.
Raw names/owners, password resources, initial metadata, role declarations and
Created formatting are Lua policy. Display recipes remain the existing C++/catalog
owners; local files and customer finances retain their existing owners.

The supported declaration order appends fixed computers after existing ordinary/
population facts and consumes only included rule draws. This is deterministic
standalone generation, not full native startup/RNG parity. Session opening now
calls this initializer after the other world phases, with canonical authentication,
security/reset authority and C++ role routing enabled. Known phases remain unchanged
under selected-provider replacement. [Candidate evidence and checks](evidence/initialized-computers.md#ms8d3b2b2-selected-initialized-candidates)
and [opening integration](#initialized-opening-and-local-tool-routing) describe
the separate preparation and live-use boundaries.

### Computer record banks

Body 15 replaces each computer's `accounts` array with `records`, an object
containing exactly `next_id` and ordered `entries`. Each entry has exactly `id`
and `fields`, an object mapping raw field keys to raw string values. IDs and the
next ID are uint64, nonzero; entry IDs are unique and less than next_id. Removal
never reuses an ID. All fields, order and the counter persist. A known computer
has one bank for both login and other data records, with no second credential
owner. File banks remain separate.

C++ RecordBank owns append, insertion before the first greater sort value, exact
case-sensitive field/value lookup, field replacement/creation, field removal and
record removal. It preserves duplicate data names and empty field values. It
never trims, folds case, sanitizes semicolons or evaluates a native query string.
Missing differs from present empty. A sorted insertion checks each encountered
sort field, preserves equal-value order and does not sort existing entries.
Failures preserve the bank and next ID.

Standalone integrity limits are 4,096 records per bank, 64 fields per record,
nonempty keys of at most 127 bytes and values of at most 32,768 bytes. Keys and
values must be UTF-8 without NUL. The session envelope still has a 4-MiB bound.
These limits and stable IDs are adaptations, not recovered population rules.

Existing account observations are a typed projection of records containing
Password. Those records must also contain Name and Security. Name/password retain
the preceding nonempty 127/63-byte bounds; Security must be canonical decimal
text for a nonnegative int32. At most 256 such records may exist, with unique
account names. Other records may use the same Name without Password. Security
alone does not make a record an account. Invalid account-shaped records reject
session validation and authentication preparation. The frozen authentication
owner derives its query observations from its copied bank; changing the bank
invalidates the preceding authority through the existing world comparison.

Bodies 10..14 require their original accounts layout and convert it in order to
records with Name, Password and decimal Security, IDs 1..N and next_id N+1. Empty
accounts become an empty bank with next_id 1. Decode performs no generation,
Lua, RNG or writes. It establishes no academic-population completion marker.
Bodies 1..9 still leave company_world unknown. New records under an old body,
old accounts under body 15, duplicate/zero IDs, counters not above all IDs,
non-string fields and malformed account records reject.

This is a C++ storage mechanism. Lua still chooses world content and game
outcomes. Existing company-generation/account and authentication hosts retain
their signatures and observations. Base 0.151.0/runtime v145 now provide
30 behaviors/60 exports with null schemas.
The selected academic candidate API below adds no live bank host, academic
edit UI or type-4 mission rule. Selected population preparation follows below.
See [native evidence and remaining work](evidence/academic-records.md).

### Generated-person and service storage

Body 16 requires `state.population`, null for unknown or an object with exactly
`next_person_id`, `people` and `academic_host`. A known empty people list differs
from unknown. academic_host is null for no academic role or a nonempty address
of an existing canonical SessionComputer. The role is independent of a display
caption or fixed retail address. This storage slice supplies no role-driven UI.

Each ordered person entry has exactly:

```text
id: uint32
name, local_host, remote_host, phone: string
age, photo, voice: int32
targetable: boolean
agent: {handle: string, uplink_rating: int32} | null
```

IDs are nonzero, unique and below nonzero uint32 next_person_id. Order, retired
ID gaps and the counter persist; decoding never fills gaps or resets an exhausted
counter. The C++ population producer allocates monotonically and
rejects exhaustion. Raw names are nonempty UTF-8/NUL-free, unique in this generated
cohort and at most 127 bytes. PLAYER is reserved for the existing player owner.
All three address fields must reference existing SessionHosts; local and remote
may differ, and a phone identifier is not parsed as an IPv4 address. The existing
host bounds provide their 23-byte UTF-8/NUL limits. A known agent has a nonempty
UTF-8/NUL-free handle of at most 63 bytes. Aliases are facts, not stable IDs; C++
does not require distinct handles. Null agent denotes an ordinary generated
person, without inventing an alias or rank.

Standalone integrity bounds are 256 generated people, age 0..150 and nonnegative
photo, voice and agent rank within int32. These are supported storage limits,
not recovered qualification, lifespan or picture-selection rules. Lua must supply
population counts, names/resources, ages, indices, ranks and targetability. C++
contains no person generator. The registered player's profile/ratings and the
employer-mail adapters retain their existing owners. Population entries do not
create a second player or duplicate canonical credentials.

Company mailbox/public_host fields keep their existing wire keys. Body 16 allows
either to be empty for known absence; no dummy host or recipient is generated.
Present services retain uniqueness/reference checks. The existing company-world-v1
API still requires both services, with unchanged default/custom behavior. A
selected population API below declares personal owners. Storage itself adds no
provider or persistent Lua state.

Bodies 1..15 decode population as unknown without generation, RNG or writes.
Their company-service requirements remain unchanged. New population fields under
an older version, absent body-16 population, invalid IDs/counters/types, broken
host/academic references and malformed agent facts reject. The normal envelope
still has its 4-MiB bound. Mail transport omits absent company mailboxes and keeps
canonical employer routing; it does not activate personal-human mail delivery.
Checked world/mail publication includes population in its captured record, so a
changed person cannot be overwritten by an older prepared candidate.

Opening prepares missing person/host facts and selected academic records through
the population API below. No academic edit screen, type-4 mission or NPC simulation is enabled.
See [native references and limits](evidence/academic-records.md#ms8c2b1-person-and-owner-storage).

### Social-security role storage

Body 18 requires `state.social_security`, either null for not yet prepared or
an object containing exactly `host`. An object with host=null means preparation
deliberately supplied no database. A nonempty host identifies an existing
canonical SessionComputer by address. It must differ from a known academic role,
so connected controller selection remains unambiguous. These are standalone
reference/integrity rules; the codec imposes no retail name, address, owner,
computer type, status vocabulary or record-generation policy.

C++ SessionSocialSecurity stores that fact independently of SessionPopulation.
Adding a social database later must not require regenerating known people or
academic fields. Accounts and personal data remain in the referenced computer's
single RecordBank, with its existing stable IDs/order/counter, field bytes and
security state. No bank, credentials or provider state is duplicated in the role.
Known absence remains distinct from unknown through inspection and explicit saves.

Bodies 1..17 retain unknown social preparation without examining raw computer
names or generating records. The new field under an older body, a missing field
in body 18, wrong object/key/value types, unknown or localhost-only references,
an academic-role alias and extra keys reject. Decoding runs no Lua, reads no
resources and writes nothing. Normal saves write body 20 under the unchanged
HESESS01 envelope/checksum; older engines reject that body version.

The read-only session/storage probes expose social_security with the same three
states and no record/password payload. This storage slice does not connect a
world initializer, create a social computer or enable edit/mission UI. Base
0.153.0/runtime v147, the 31 providers/62 exports, English messages, numeric
patches and resolved gameplay identity remain unchanged. See
[the storage checks](evidence/social-security.md#ms8d2b1-social-role-storage).

### Selected academic record generation

`org.hackerelite.base:records.academic` uses academic-record-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. It first shipped in base 0.146.0/runtime v141
with two nil-returning exports:

```text
generate(name: string, age: integer) -> nil
registered(name: string) -> nil
```

[AcademicRecordRule](../src/game/academic_record.h) takes the captured person name
and a nonzero uint32 session RNG seed. generate also requires age 0..150. Names
are nonempty UTF-8, NUL-free and at most 127 bytes. These are standalone input
bounds. Invalid caller input does not retire a healthy rule. Each query activates
a fresh selected instance through ContentSet::activate. There is no default
fallback after a provider error, malformed candidate, budget or cancellation.
Failure retires the owner and returns no record/RNG candidate.

The hosts are scoped to the export, with no module-time access:

```text
field(key: string, value: string) -> nil
random(minimum, maximum: integer) -> integer
random31() -> integer
```

field declares one distinct key/value pair; repeated keys reject. The completed
record must contain exactly the captured Name value. C++ validates RecordBank
field bounds, UTF-8 and identity, without requiring IQ/College/University/Other
or imposing native qualification rules on a replacement. Empty values and
custom fields remain legal. random uses inclusive signed-32 bounds and the
staged session RNG; a fixed range consumes a draw. random31 draws 0..INT32_MAX.
The existing eleven binary80/binary32 math hosts are also available, with
invocation-local handles and unchanged numeric semantics. The default limit is
1 MiB heap, 100,000 instructions and 2,048 host calls.

Success returns AcademicRecordCandidate with owned fields and final randomSeed.
It does not insert into a bank, mutate a session, allocate a durable ID or save.
Population preparation must stage these fields and RNG together with the host,
person and other records, then publish that complete candidate. Known records
must not be regenerated on reopening. That integration is still pending. Body
16 can persist the resulting fields once inserted;
there is no serialized Lua heap or provider state.

The default generate retains the recovered ability draw, age/ability gates,
subject selection without replacement, grade truncation/clamp, degree class,
professional qualification, raw spacing/newlines and conditional draw order.
registered emits the fixed native registration record without RNG. The raw
qualification values are game record data used by mission predicates, separate
from catalog-owned screen labels. A custom provider may change qualification
content, criteria and random consumption while preserving the input identity.
C++ contains no second qualification generator. Default numeric checks and
custom replacement checks are separate; see [the evidence](evidence/academic-records.md#ms8c2a-selected-record-rules).

### Selected social-security record generation

`org.hackerelite.base:records.social-security` uses social-security-record-v1,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Base 0.153.0/runtime v147 add
this provider for 31 modules/behaviors and 62 exports, with unchanged numeric
patches and English catalog. The independent social-role storage uses body 18.
Its exports are:

```text
generate(name: string, age: integer) -> nil
registered(name: string) -> nil
```

[SocialSecurityRecordRule](../src/game/social_security_record.h) accepts a captured
name, age 0..150 for generate and a nonzero uint32 session RNG seed. Names use the
same nonempty UTF-8/NUL-free 127-byte limit as academic records. Invalid caller
inputs do not retire a healthy owner. Every query activates the selected target
through ContentSet::activate with a fresh VM and requires an explicit nil return.
There is no fallback after a provider, contract, budget or cancellation failure.

The domain hosts, available only during the export, are:

```text
field(key: string, value: string) -> nil
random(minimum, maximum: integer) -> integer
```

field declares a distinct key/value pair. C++ requires exactly the captured Name
value and applies RecordBank's field count, UTF-8/NUL and key/value bounds. It
does not require the other default fields or validate dates, social numbers or
status vocabularies. Empty values and additional fields remain legal. random
uses inclusive signed-32 bounds and the staged session RNG, consuming a draw
even for a fixed range. random31, extended math, resource, bank and UI hosts are
not exposed. Common host.debug retains its usual contract. Default limits are
1 MiB heap, 100,000 instructions and 128 host calls.

The default Lua provider emits the five recovered fields. It draws month, day,
social number, marital status and personal status in that order, keeps the fixed
2010-minus-age birth year and raw legacy status spellings, and permits nine-digit
social numbers. registered emits the fixed registration values without RNG.
Replacement scripts may change values, pools, date rules and draw consumption.
All of these choices live in Lua, independently of catalog-owned screen text.

Success returns SocialSecurityRecordCandidate with owned fields and final
randomSeed. [PersonRecordRule](../src/game/person_record.h) shares the name-bound
validation, fresh export and failure/cancellation mechanism with AcademicRecordRule;
the academic API and its numeric hosts are unchanged. Neither owner inserts a
bank record, allocates a durable ID, mutates a session or saves. The selected
[social preparation owner](#selected-social-world-preparation) now stages these
fields/RNG with the canonical role and the rest of world preparation. Proxy work,
record screens and generated social missions remain separate. See
[native evidence and checks](evidence/social-security.md#ms8d2a-selected-record-rules).

### Selected criminal-record generation

`org.hackerelite.base:records.criminal` uses criminal-record-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Base 0.164.0/runtime v157 adds this provider
and the rating input to the shared person-record mechanism. It exposes exactly:

| Export | Arguments | Result |
| --- | --- | --- |
| generate | name: string, age: integer, uplink_rating: integer | nil |
| registered | name: string | nil |

[CriminalRecordRule](../src/game/criminal_record.h) transports one captured name,
age 0..150, nonnegative signed-32 Uplink rating and a nonzero session RNG seed.
The caller supplies zero for the native ordinary-person rating. C++ treats these
as inputs; selected Lua decides their effect. The C++ result is owned fields plus
the final RNG seed. It does not allocate a durable record ID, insert into a bank,
prepare a criminal role, mutate a session or save. World insertion remains a later slice.

Each operation activates the selected provider through ContentSet::activate with
a fresh VM. Hosts are field(key,value), inclusive signed-32 random(low,high),
random31() and the same eleven extended-math bindings as academic records.
Field/RNG declarations require the active export; module-time calls reject.
C++ requires the exact captured Name, distinct field keys and RecordBank's
UTF-8/NUL/count/key/value limits. Convictions is optional for custom candidates;
C++ imposes no conviction strings, table, probability or count policy. No resource,
bank, credentials, clock or UI host is exposed. Limits are 1 MiB heap, 100,000
instructions and 2,048 host calls, plus the existing numeric-node bound.

The default follows [the native record contract](evidence/criminal-records.md#records).
Rating zero uses the 20% ordinary branch and age/count draws; nonzero rating uses
the 40% agent branch. Each conviction attempt consumes twelve normal draws,
including IDs 4..7 that append nothing. Successful rows retain trailing newlines;
no rows produce exact None. Raw lists, legacy spellings and all decisions live
in Lua. Rating plus its extra draw wraps as native signed 32-bit before the
positive-count guard. A very large positive count can exceed invocation budgets;
it fails without a candidate rather than silently truncating the list. registered
emits the supplied Name and Convictions=None without RNG. Replacements may change
both exports and lists.

Invalid features/signatures/schema, provider errors, invalid fields/RNG, budgets
or cancellation reject the candidate and retire a failed invocation owner. No
fallback is called. Invalid caller age/rating/name/seed rejects before invocation.
Academic/social signatures and behavior remain unchanged; all share candidate
validation and fresh-VM lifetime. There is no persisted provider state, new save
field or catalog message. Body 20 and the 1352-message shipped catalog remain
unchanged. The base has 36 Lua providers/scripts, 72 exports and 38 runtime pack
files including manifest/catalog. [Mapping and checks](evidence/criminal-records.md#ms8e2-selected-criminal-record-rules)
keep this candidate API separate from criminal access/editing and offer generation.

### Academic edit permissions and publication

`org.hackerelite.base:records.academic-access` uses academic-access-v1,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its one export is
`permits(operation: string, security: integer, proxy_running: boolean) -> string`.
The operation is edit or commit. Results are allowed, access-denied or
proxy-denied, semantic outcomes for the C++ owner rather than display text.
[academicAccess](../src/game/academic_access.h) activates through ContentSet for
each fresh query, exposing no domain hosts, bank, credentials, RNG or clock.
Limits are 256 KiB heap, 4,096 instructions and eight host calls. Invalid
signatures/features/results, errors, budgets and cancellation reject without
fallback; private script error text stays out of diagnostics.

Default Lua permits editing below security 3 and rejects commit while a Proxy is
running. Edit visibility and commit permission are separate queries: a Proxy
does not hide Commit. C++ observes Proxy in the live selected security description
as any type-1 system that is enabled and not bypassed. Canonical saved systems do
not store transient bypass flags. Lua decides the consequence. Separately,
world.authentication.permits allows records.read at security <=3 and logs.read
at <=1 for canonical type-0 computers. Those are native menu admission rules;
they do not create screens for other databases. A custom permission provider can
change edit and Proxy outcomes. Changing search/login admission uses the existing
world.authentication replacement, without adding an academic UI rule.

[GameSession](../src/game/academic_edit.cpp) binds academic access to the current
canonical population.academic_host, connected route, accepted principal and
active gameplay selection.
academicEditAccess evaluates edit/commit policy only after the existing selected
records.read permission. prepareAcademicEdit takes one stable RecordId and an
AcademicQualifications value with college, university and other strings. The
record must exist, have Name and contain no Password field. That last constraint
protects credential records from this data-edit mechanism; it is an explicit
standalone integrity boundary. C++ changes only College, University and Other in
a copied bank, preserving Name, IQ, unknown fields, record IDs/order/counter,
credentials and unrelated world state. Missing qualification fields are added,
matching native ChangeField. Raw UTF-8/NUL/field bounds remain RecordBank's.

SessionAcademicEdit owns an outcome, complete preview and captured encoded world.
Preparation changes no live state and writes nothing. The controller must
preflight the outcome and presentation before commitAcademicEdit. Commit checks
owner, session/access and live-security epochs, cancellation, active login and the
complete captured world, then swaps one validated record bank without throwing.
Denied, foreign, moved, consumed, disconnected or stale edits cannot publish. A changed record,
replacement with the same name, bank, role, date or credentials invalidates an
older preparation. No time/RNG, payment, logs or mission consequence is invented.
Normal explicit save persists the accepted fields; read-only restore runs no
academic-access query and restores no transient authentication.

WorldAuthentication now compares company/computer metadata, security and the
projected Name/Password/Security accounts when checking its captured authority.
Noncredential data-record fields and IDs/counters do not revoke login, tracing or
password authority. Account projection changes and malformed credentials still
invalidate them. Whole-world transaction snapshots continue to include all data,
so this does not weaken stale effect/record-publication checks.

Base 0.151.0/runtime v145 include the provider/export among 30 behaviors/60 exports,
all null schemas. Numeric patches and the academic bank/edit fields are unchanged.
The academic screens below use this kernel; type-4 claims and generation remain
separate work. See [the evidence](evidence/academic-records.md#ms8c3a-academic-edit-kernel).

### Social-security edit permissions and publication

org.hackerelite.base:records.social-security-access uses social-security-access-v1,
behaviors-v1, API 1/Lua 5.5, null state_schema and exactly
permits(operation: string, security: integer, proxy_running: boolean) -> string.
Operations edit/commit return allowed, access-denied or proxy-denied. The edit
query controls eligibility for Commit; it does not prevent local draft editing.
Default Lua allows security below 3 and rejects commit while any live type-1
system is enabled and not bypassed. A Proxy does not hide the Commit control.
Selected world.authentication still owns records.read menu admission separately.

[socialSecurityAccess](../src/game/social_security_access.h) and academicAccess
share the fresh query mechanism in [recordEditAccess](../src/game/record_edit_access.cpp).
Targets and providers remain independently replaceable. No domain hosts, bank,
credentials, RNG or clock are exposed. Limits are 256 KiB heap, 4096 instructions
and eight host calls. Invalid feature/schema/signature/result, error, exhaustion
or cancellation rejects without default fallback or private script error text.

[GameSession](../src/game/social_security_edit.cpp) binds the operation to the
canonical social_security.host, connected route, accepted principal, selected
records.read permission and active gameplay selection. prepareSocialSecurityEdit
accepts a stable RecordId and SocialSecurityFields containing number, dateOfBirth,
maritalStatus and personalStatus. It changes only Social Security, D.O.B,
Marital Status and Personal Status in a copied bank. Missing fields are added.
Name, other fields/records, IDs/order/counter, credentials, time/RNG, finances and
missions remain unchanged. There is no numeric/date/status-vocabulary validation
or re-sorting; RecordBank's UTF-8/NUL and field bounds apply. A record needs Name
and must contain no Password field, preserving the existing credential boundary.

SessionSocialSecurityEdit owns the semantic outcome, complete preview, captured
record and session/access/live-security epochs. Presentation must preflight before
commitSocialSecurityEdit swaps the validated bank. Foreign, moved, consumed,
stale, denied, disconnected or cancelled commands reject. Data edits preserve the
canonical bank object and valid authentication/security authority. Explicit saves
retain fields under body 20; restore activates no access provider and restores no
transient grant. Academic edits now also bind live security and its epoch, so a
transient bypass is observed without adding it to saved canonical systems.

Base 0.162.0/runtime v155 add this provider/export: 35 modules/behaviors, 70 exports,
37 runtime files and null schemas. English inventory 1308 and body 20 are unchanged.
Numeric patches and existing export signatures are unchanged. Gameplay SHA-256 is
469d7dbd0e13e7e44f6c04bebcbd94a32183da7a459b89b0dfd47c1a8ced4490.
These are kernel/API contracts; social search/edit screens and generated jobs
remain separate. [Native mapping and checks](evidence/social-security.md#ms8d4a-edit-permissions-and-checked-publication).

### Social-security screens

The C++ [PersonRecordPage](../src/app/person_record_page.h) shares the academic
search/scan and checked result owner with a SocialSecurity kind. Desktop resolves
the saved social_security.host role, including custom Lua addresses and raw
names, through RemoteComputerPage welcome, UserID and the two-option menu.
The social screen title is catalog text, independently of raw computer identity.
View Logs and the separate generic Records screen remain unavailable.

The bank-order scan, strict over-100-ms presentation gate, ASCII-only comparison,
127-byte whole-grapheme query capture and unknown-person photo0 fallback follow
the academic contract above. The two native interface clocks remain independent. Photos resolve to the
default-theme graphics/photos/imageN.tif resource keys, matching native
button_assignbitmap through Options::ThemeFilename.
A detached or retired frame does not scan. Fields are Social Security, D.O.B,
Marital Status and Personal Status, with the native ss_* control identities.
All four drafts remain editable regardless of Commit permission. They use
LoginInput BoxedText: single-line text, permanent borders, existing Tab/grapheme/
IME ownership and no newline insertion. Name is a passive bordered caption.
The shared single-line renderer rejects control characters and unavailable glyphs
without replacing fields or changing the bank; the raw record kernel does not
introduce date, number or status validation.

Selected records.social-security-access supplies Commit eligibility and live
Proxy outcomes. C++ preflights every row and result before checked publication.
Done or unfocused Escape discards drafts; focused Escape clears a field.
Only accepted raw record bytes persist. Reopen starts disconnected and recreates
search/fields from the canonical saved bank, without storing scan/focus/drafts.
The 36 remote.social-security.* English entries own captions, headings, tooltips
and results. value uses one named string argument value; title is plain.
English inventory is 1344. Base 0.162.0, runtime v155, 35 providers/70 exports,
37 runtime files, null schemas and body 20 remain unchanged. Catalog-only changes
do not change the gameplay fingerprint. The recovered Log in button is 80 pixels
wide in both academic and social welcome screens. Test Machine retains its
160-pixel Start the test button. [Evidence](evidence/social-security.md#ms8d4b-social-screens)
records native mappings and the local verification scope.

### Record-change objective storage

MS8c4a adds C++ SessionRecordChange, owned by an assignment or available offer.
It contains raw record and field names plus firstFragment and secondFragment.
The existing mission target is the completion computer's address. This is a
storage contract; it does not expose a new Lua host, decide a predicate or enable
generation. Selected Lua authoring and claim evaluation follow in MS8c4b.

Record body 17 admits mission type 4 with exactly one additional mission key,
record_change. It is an object with exactly record, field, first_fragment and
second_fragment, all UTF-8 strings without NUL. Each has a 63-byte limit matching
the native completion slots. Record and field names must be nonempty as a
standalone integrity constraint. Either fragment may be empty; bytes, casing,
semicolons and CR/LF remain unchanged during save/load. The codec performs no
lookup, ASCII folding, query sanitation or substring comparison.

Type-4 data and display_file must be empty. Their details retain the common
contact argument, but no target_file argument is required. Other authorized
catalog arguments remain allowed. File types 1/2 retain their target_file and
contact checks and reject record_change. Their wire fields are unchanged.
Assignments and offers use the same typed objective and validation; Contact
terms, payment status, ID allocation and captured mail claims keep their existing
owners. A target must identify a saved host. Storage does not require that its
canonical computer, named record or field currently exists; the later evaluator
must handle unavailable facts explicitly rather than silently reporting success.

Bodies 1..13 remain type-1-only and bodies 14..16 admit types 1/2 only. Body-16
inspection leaves recordChange absent and preserves known state/RNG without
invoking Lua or writing files. Subsequent explicit saves use body 20. Malformed,
missing, wrongly typed, extra or cross-family fields reject, without partial
state publication. Required provider state remains unsupported.

Storage adds no Lua export or catalog message. The selected evaluator below uses
these existing objective fields without a new save schema. Default mail dispatch
now evaluates type-4 claims through the selected predicate; generation retains
its supported file families until MS8c5. See
[native/storage evidence](evidence/academic-records.md#ms8c4a-record-objective-storage).

### Selected record-change predicate

`org.hackerelite.base:missions.record-change` uses record-change-mission-v1,
behaviors-v1, API 1/Lua 5.5 and null state_schema. This provider was introduced
in base 0.150.0/runtime v144. Current base 0.151.0/runtime v145 retain
30 behaviors/60 exports. Its one export is:

```text
evaluate(recipient, body, contact, description, record, field, first, second: string) -> string
```

The C++ [evaluateRecordChange](../src/game/record_change_mission.h) function
requires a type-4 mission/objective and matching captured claim ID. It activates
the selected provider through ContentSet::activate for each query. The supplied
optional RecordBank is a captured computer observation: absent means unavailable;
present and empty means a known empty bank. C++ validates input/field bounds and
scopes reads to that bank and the objective's exact field name. It implements no
name correction, claim matching, casing or required-fragment policy.

| Host | Contract during evaluate |
| --- | --- |
| computer_known() -> boolean | Whether the captured bank is present. |
| record_exists(name: string) -> boolean | Exact Name lookup, returning the first bank-order duplicate. No correction or trimming. Missing bank/record returns false. |
| field_present(name: string) -> boolean | Whether that first record has the objective's exact field key. Missing and empty remain distinct. |
| field_value(name: string) -> string | Read that field, up to 32768 bytes. Missing bank/record/field rejects the query. No other computer or field argument is accepted. |
| contains(value, needle: string) -> boolean | Exact byte substring. An empty needle matches. Both strings have the existing 32768-byte UTF-8/no-NUL bound. |

Name arguments are bounded UTF-8/no-NUL strings of at most 63 bytes. Hosts reject
at module load or outside evaluate. There is no edit, RNG, time, live session,
queue, payment, response or UI host. Each query uses a fresh VM;
locals and returned outcomes are not saved. Default limits are 1 MiB heap,
1,000,000 instructions and 32 host calls, including valid maximum-length fields.

Results are unmatched, unchanged, completed, rejected or unsupported. They are
semantic candidates only. Errors, invalid results/features/signatures, non-null
schemas, exhausted budgets and cancellation reject without a default fallback.
The explicit custom provider may change the predicate, including accepting an
unavailable bank. It uses the same activation path and cannot mutate the snapshot.

The default Lua rule first checks exact recipient/contact and a case-sensitive
captured description substring in the body. It replaces semicolons with periods
in the record name, selects the first exact Name match and reads the exact field.
A missing computer/record returns unsupported as an explicit adaptation of native
assert/abort paths. A missing field returns unchanged. It folds only ASCII A..Z
in the field and both fragments, requiring both literal substrings regardless
of order, adjacency or overlap. Empty fragments retain native substring semantics.
Names and field keys are not folded or trimmed; UTF-8 receives no Unicode case
folding or normalization. This policy lives only in the selected Lua provider.

This query changes no record body, English catalog, numeric patch or UI. Runtime
v144 introduced this VM host set; current v145 retains it unchanged. Body 17
retains its existing fields and saved gameplay fingerprints remain diagnostic.
MS8c4b2 below connects Lua authoring, deferred observations, incomplete replies,
rewards and checked removal. Generation follows in MS8c5. See [the evidence](evidence/academic-records.md#ms8c4b1-selected-record-predicate).

### Authored and delivered record missions

MS8c4b2 uses session-initialize-v6, mission-board-v3 and world-mail-v6 under
base 0.151.0/runtime v145. These replace initializer v5, board v2 and mail v5;
older requirements reject at load. Existing exports and prior host signatures
are unchanged, for 30 behaviors/60 exports with null schemas. Numeric patches
and record body 17 are unchanged. The new hosts declare or evaluate typed world
facts; none controls navigation, focus, presentation timing or UI audio.

The existing mission and offer constructors now accept type 4 alongside types
1/2. A type-4 declaration uses empty data/display_file values and an already
declared target host. Its details begin with the contact argument only. Declare
exactly one record objective before the initializer returns. Validation rejects
missing, duplicated, cross-family or malformed objectives and publishes no partial
candidate. Unknown targets cannot name a host that will be generated later;
academic generation uses the separate world-aware missions.generate API after
population preparation, as implemented in MS8c5b.

Only session.initialize's deliver export receives these additional hosts:

```text
mission_record(id: integer, record, field, first, second: string) -> nil
mission_detail_text(id: integer, argument, value: string) -> nil
mission_contact(id, maximum_payment: integer,
                money_reason_id, target_information_id, security_information_id: string) -> nil
```

mission_record requires a declared type-4 assignment and retains the four raw
63-byte objective values without correction. mission_detail_text adds one named
string argument to its existing details recipe. Keys are unique across literal
and reference arguments, nonempty and at most 64 bytes, with at most 64 total.
It cannot overwrite contact or an existing argument.

mission_contact emits known Contact facts once for a declared assignment. The
maximum is signed int32. Each answer is a qualified catalog ID needing no arguments; empty means
known absence. C++ stamps these recipes with the session.initialize producer and
validates provider authority and formatting with the completed candidate. The
selected missing-fact provider does not rerun for known terms. Initializer errors,
including late failures, discard the candidate and never invoke default content.

Only missions.board's initialize export receives the analogous operations:

```text
offer_record(id: integer, record, field, first, second: string) -> nil
offer_contact(id, maximum_payment: integer,
              money_reason_id, target_information_id, security_information_id: string) -> nil
```

They use the existing allocated offer ID and the same one-objective/one-terms
rules. Answer recipes belong to the missions.board producer. Existing offer_text,
offer_integer and offer_reference also accept details as a recipe field. For
record jobs, offer_text(id, "details", argument, value) can supply person or other
named display arguments without inventing file metadata. Default admission now
accepts type 4 under its existing rank/upfront-payment rules. Contact uses the
existing selected eligibility, answer, negotiation and agreement owners. Authors
can supply terms through these hosts or a selected fact provider. Unresolved
type-4 terms remain unknown; the default fact provider does not guess subtype
answers, and Contact remains unsupported for such an offer. Automatic admission
is a separate policy and does not fabricate those answers.

world.mail gains record_result(index: integer) -> string during process. It
requires a remaining type-4 assignment and captured claim. C++ snapshots canonical
record banks once per completion address when preparing recipient delivery,
preserving a known empty bank separately from an unavailable computer. The
selected missions.record-change evaluator sees these captured facts. Send does
not inspect the record or promise completion. Accepted edits made between Send
and delivery are therefore observed at delivery.

The default handles unchanged with mail.incomplete.not-changed and retains the
assignment for retry, consuming only the processed queued message. Completed
uses shared full/half/already-paid handling, Uplink difficulty points and a
Neuromancer change of -5 with signed-32 wrapping. Rank-change replies precede
link hiding/removal as in the existing mail rule. Type 4 has no additional native
consequence branch. Abandonment uses the existing -2*difficulty Uplink penalty
without refund, Neuromancer change or record editing. Custom predicates/reward
providers can change these outcomes through the same public selection path.

C++ preflights and validates the compound candidate before existing full-world,
queue, session and access guards publish it. Dropping or failing a candidate
does not publish replies, payment or removal. Changed records invalidate prepared
completion; repeat delivery after removal cannot pay again. Invalid/unsupported
facts or failed providers retain the queued claim without default fallback.
Only explicit saves write canonical data and pending queues. Restoring known
objectives, terms and claims runs no authoring rule and resumes no connection or
Contact conversation; deferred completion uses the current selected providers.

The one new plain English key, mail.incomplete.not-changed, preserves the native
incomplete sentence and automated-response suffix. At this authoring checkpoint the catalog has 1268
messages, 1166 plain and 102 ICU. There is no new UI controller, runtime module,
export or saved field. MS8c5b adds generated academic offers; the paid
UI/recurring journey is checked in MS8c5c. See [native and local evidence](evidence/academic-records.md#ms8c4b2-authored-and-delivered-claims)
and [paid acceptance](evidence/academic-records.md#ms8c5c-paid-academic-journey).

### Academic screens and text areas

The C++ [PersonRecordPage](../src/app/person_record_page.h) owns search, the timed record
scan, editable qualification fields, photos, focus and result presentation.
[RemoteComputerPage](../src/app/remote_computer.cpp) supplies the welcome/UserID
and two-option menu. Desktop identifies the saved population.academic_host role,
including a custom address, then uses the existing dial, login and checked
screen-replacement owners. Lua does not choose pages, focus or presentation time.
Search admission still uses selected world.authentication. View Logs remains an
explicit unavailable operation until the log mechanism is implemented.

The search dialog captures at most 127 bytes at a whole grapheme boundary for
UTF-8 safety. It folds ASCII A..Z only and walks the existing bank order. Exact
Name values admin, readwrite and readonly are skipped, matching native search.
One record is presented only when elapsed presentation time is strictly over
100 ms; it stops on a case-insensitive exact match. Desktop retains the scan tick
across screen replacement. No time/RNG or qualifications are generated by entry.
No match retains the last shown captions and disables effective commit through
an absent current record. Unknown people select photo0 without replacing field
captions, preserving the recovered branch. Current record IDs follow the native
scan cursor, independently of rendered row indices.

The three qualification fields remain editable even without Commit permission.
Typing alone is transient. Default selected edit policy controls Commit visibility;
commit policy returns success, access or Proxy outcomes. The C++ controller
preflights the message and draw before publishing the kernel's prepared bank.
A changed captured bank or invalidated access rejects the old form. Failed field,
photo, catalog, permission or modal preparation publishes no partial data and
uses the existing generic action-error presentation. Done and unfocused Escape
return to the menu without committing. Focused Escape clears the field first.

LoginInput adds a C++ TextArea style for these multiline values. It shares the
existing highlighted-field focus, Tab order, grapheme Backspace and IME owner.
Editing and commit remain available without resuming a paused game.
Return appends LF while a text area has focus; IME confirmation remains with
composition until committed text arrives. Raw CR/LF and UTF-8 values are retained,
wrapped and clipped to their field. Caption replacement validates all fields and
glyphs before publication. Single-line callers retain their control-character
rejection and submit behavior. A text area's border uses the native academic
highlighted details style; presentation/caret state is not persisted or scripted.

The English remote.academic.* entries own headings, instructions, tooltips and
result messages. title and value take named string arguments computer and value.
Raw computer/person names and qualifications remain game data. Base 0.149.0 adds
34 catalog entries for 1267 messages, 1165 plain and 102 ICU. The current runtime
v145 has 30 behaviors/60 exports with unchanged numeric patches. Body 17 retains only the
existing accepted field bytes, without scan, focus, IME, draft edits or a
resumed connection. Type-4 claims and mission generation remain separate work.
[Native evidence](evidence/academic-records.md#ms8c3b-academic-screens) records the
UI contract, scoped differences and verification.

### Selected academic population

`org.hackerelite.base:world.population` uses world-population-v2, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Its exports are
`initialize(registered_name: string) -> nil` for people/academic preparation and
`social_security(registered_name: string) -> nil` for the independent social domain
below. Base 0.154.0/runtime v148 have 31 behaviors and 63 exports. The retired
world-population-v1 requirement rejects; replacements must declare both exports.
Numeric patches and body 18 are unchanged.
The English catalog retains `org.hackerelite.base:world.population.identity`, an
ICU message with the named string argument value. It displays Lua-authored raw
identity data without using a caption as that identity.

[preparePopulation](../src/game/world_population.h) validates the input, requires
known company facts and appends only when population is unknown. A known empty
population skips activation and source reads. Application opening prepares company
facts, then population, then social data before initial mission attempts. Restores
prepare missing population once, without rerunning initial offers or writing inspected files.
Explicit save persists the prepared facts; new-world publication saves them with
the existing first-save transaction. Pure decoding and tools without a dataset
source still leave missing population unknown.

All providers use ContentSet::activate with one copied session candidate. The
provider calls world once and returns explicit nil. The company-generation hosts
below are available with the same resource cache, mask, RNG, numeric operations
and bounds. Differences are explicit:

- company permits empty public/mailbox values for personal owners.
- computer name_id and owner_id each require one string argument value, supplied
  from raw_name and company respectively. The producer is world.population.
- system, account and bank can modify only computers created by this invocation.
  Existing companies, hosts, files and computer banks are read-only.

Additional hosts during initialize are:

```text
person(name: string, age: integer, local_host, remote_host, phone: string,
       photo, voice: integer, targetable: boolean) -> integer
agent(person_id: integer, handle: string, uplink_rating: integer) -> nil
academic(address: string) -> nil
academic_record(person_id: integer) -> nil
registered_record() -> nil
```

person allocates a new stable C++ ID. agent adds facts once to a person created
by this invocation. academic selects one newly created canonical computer.
academic_record reads that person's canonical name/age and invokes the selected
records.academic.generate with the current staged RNG. registered_record uses
the captured registration handle and selected records.academic.registered.
Each inserts the returned fields before the first greater Name, preserving bank
IDs/order, then advances only the candidate RNG. Neither chooses qualifications
or supplies missing fields. The selected nested provider may replace all content.
The initialized bank may also contain account records; it is one canonical bank.

Conflicting identities, invalid references, exhausted IDs/budgets, provider errors
and cancellation reject the complete candidate, including nested records and RNG.
There is no partial publication or default fallback. Module-time hosts reject;
private script error text is absent from population failure diagnostics. Provider
limits are 4 MiB heap, 1,000,000 instructions and 32,768 host calls.

The default Lua provider selects fornames.txt, surnames.txt, agentaliases.txt and
wordlist.txt under data/. Lua owns parsing, final-token removal, surname/alias
consumption/reload, composed names and device suffixes. It declares a Government
public/internal pair, the International Academic Database with three login
accounts, 50 ordinary humans, 30 agents and two devices per human. It invokes
selected qualifications per person and adds the registered handle record.
The increment is 81 companies, 163 hosts/computers, 80 people and 84 academic
bank records including accounts. Custom providers may choose other pools, paths,
counts, attributes, owners and academic locations, or declare an empty population.
C++ contains none of these names, paths or cohort constants.

This is the supported academic subset. Seven native banks, other fixed databases,
central/LAN computers, criminal/financial predecessor records and RNG draws,
full startup order, warm-up and active NPC simulation remain unfinished. Portable
session RNG and those omissions preclude native seeded-world parity. Academic
search/edit and type-4 missions follow separately. See
[the native contract and checks](evidence/academic-records.md#ms8c2b-selected-population).

### Selected social world preparation

[prepareSocialSecurity](../src/game/world_population.h) invokes the same selected
world.population provider's social_security export only when the body-18 fact is
unknown. Missing preparation requires known company and population facts. Known
roles and known absence skip activation and source reads. Opening invokes it after
person preparation, before initial mission attempts and authentication/security
construction. Tools without a world source leave the fact unknown. Restored
preparation writes nothing until explicit save; a new world uses the existing
first-save publication. A failed phase discards the whole opening candidate.

The common company/population creation, resource, RNG and numeric hosts remain
available. They can append companies/computers and modify only newly created
computers. Existing people, academic records, credentials, hosts and files are
read-only. A map is loaded/validated on the first land observation in this phase;
an empty or fixed-coordinate provider needs no map read. Additional hosts are:

```text
company_exists(name: string) -> boolean
person_count() -> integer
person_id(index: integer) -> integer
person_name(person_id: integer) -> string
person_age(person_id: integer) -> integer
social(address: string) -> nil
account_field(address, account_name, key, value: string) -> nil
social_record(person_id: integer, sort_field: string) -> nil
social_registered_record(sort_field: string) -> nil
```

Queries observe captured existing company/person facts. person_id uses a zero-based
index and returns the stable ID; name/age and record generation resolve that ID,
not an index or caption. social binds one newly created canonical computer. The
role is optional, so world() followed by nil explicitly prepares known absence.
account_field writes a raw field on an existing Password-bearing account with
that exact Name on a newly created computer. Personal records with the same Name
are not accounts. RecordBank bounds and final account validation still apply.

social_record invokes selected records.social-security.generate for the captured
person name/age and current staged RNG. social_registered_record invokes its
registered export for the registration handle. Both insert into the new social
bank before the first greater caller-selected sort field and then advance only
the candidate RNG. Missing sort fields reject; C++ supplies no native values or
fallback record. Person/agent/academic creation hosts are unavailable in this
phase, and the social hosts are unavailable during initialize. Module-time calls,
stale/foreign object references, errors, budget exhaustion and cancellation reject
the candidate. Existing world/population limits and private-error suppression apply.

The default Lua export creates no role if Government is absent, consuming no RNG
or source reads. Otherwise it chooses data/wordlist.txt, a valid map position,
the native social name/address, type 0, trace 15/action 5, login difficulty 120,
enabled level-1 Proxy/Monitor and admin/readwrite/readonly accounts at 1/2/4.
It adds each account's Social Security=-1 field, binds the protected role, generates
each captured person in saved order with Social Security sorting, then inserts
the registered record using Name. A default 80-person world adds one host/computer
and 84 bank records, with no company/person/academic replacement.

Custom replacements may choose other identities, sources, systems/accounts,
people/filters, sort keys and nested social record providers, including known
absence. These declarations and data remain Lua policy. C++ validates references,
identity/field integrity, ordering and atomic publication. No public sample pack,
catalog entry, saved field or provider-state schema is added by this API slice.

This supported sequence appends social generation after the known academic
population; it does not replay existing academic draws on old worlds. Native full
startup creates fixed services earlier and interleaves record families. Omitted
families, warm-up and portable RNG still preclude native seeded-world parity.
Social mission generation remains gated on Proxy/tool/edit mechanisms. See
[native mapping and default/custom checks](evidence/social-security.md#ms8d2b2-selected-world-preparation).

### Selected criminal world preparation

`org.hackerelite.base:world.criminal` uses criminal-world-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Its sole export is
`initialize(registered_name: string) -> nil`. It is independent of the existing
world.population exports. Numeric/RNG semantics and body 21 are unchanged.

[prepareCriminalWorld](../src/game/company_world.cpp) validates/copies a session
and activates the selected provider only when criminal preparation is unknown.
Missing preparation requires known company and population facts. Known absence
or a known role skips activation and source access. The candidate appends new
companies/hosts/computers; existing people, banks, IDs, roles, files, missions and
fields remain read-only. RNG publishes only with a valid complete candidate.
Provider errors, malformed output, budgets and cancellation fail without fallback
or caller mutation. Session opening does not call this API until canonical history
and authentication ownership are connected.

Call world once before declarations and return explicit nil. The company-generation
resource, numeric, RNG, land/occupied and new-object creation hosts retain their
bounds and resource precedence. These additional hosts exist during initialize:

```text
company_exists(name: string) -> boolean
person_count() -> integer
person_id(index: integer) -> integer
person_name(id: integer) -> string
person_age(id: integer) -> integer
person_rating(id: integer) -> integer
criminal(address: string) -> nil
cypher(address: string, difficulty: integer) -> nil
account_field(address, account, field, value: string) -> nil
criminal_record(id: integer, sort_field: string) -> integer
criminal_registered_record(sort_field: string) -> integer
record_field(address: string, record: integer, field, value: string) -> nil
legacy_convictions_known() -> boolean
legacy_convictions() -> string
```

Queries observe captured pre-invocation facts. Person indices are zero-based;
IDs are stable saved PersonId values. person_rating returns captured agent rating
or zero for an ordinary person, independently of targetability. Lua owns cohort
filtering/order and sort keys. criminal declares one role referencing a computer
created by this invocation. cypher sets that new computer's optional nonnegative
int32 difficulty once, independently of password difficulty. Omitting it leaves
unknown setup. Neither declaration grants access or completes a challenge.

The record hosts activate selected records.criminal for the captured person or
registered handle with staged RNG. Its Name-bound fields are inserted into the
new role's bank with the supplied sort field, returning the stable new RecordId.
Existing records must contain that field; equal values retain order.
account_field addresses a new Password-bearing account by Name. record_field
patches a field by ID only in a computer created by this invocation. Final
record/session validation applies. No raw containers or pointers are exposed.

legacy_convictions_known distinguishes an unknown compatibility carrier from
known empty/raw bytes. legacy_convictions rejects unknown. Default Lua copies
known legacy bytes into the new registered Convictions field, leaving the carrier
unchanged. Canonical bank authority and missing-field behavior precede opening
activation; this candidate provider is not a second active history initializer.

Default Lua chooses Government, retail endpoint/name/security, independent
password/cypher difficulties and the wordlist path. It creates admin/readwrite
complex passwords, then a simple readonly password, ordinary records in captured
person order and the registered record, sorted by Name. Missing Government yields
prepared absence without mask/resource access or RNG. Sources, password algorithms
and cohort/order are replaceable; custom providers may use Lua tables alone.
The supported phase follows existing population/social preparation instead of
interleaving all native record families, so it does not claim full startup RNG
parity. [Native mapping and candidate checks](evidence/criminal-records.md#ms8e3b-selected-criminal-world-candidates)
cover defaults, replacements, legacy history, rollback and fresh-process retention.
No criminal login, cypher task, editing or offer is enabled here.

### Selected company generation

`org.hackerelite.base:world.companies` uses company-world-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. Base 0.127.0/runtime v126 add this nineteenth
provider and its sole export `initialize() -> nil`. Numeric patches are unchanged.
Every default/replacement uses ContentSet::activate; there is no fallback after
an invalid result, script error, budget exhaustion or cancellation.

[prepareCompanyWorld](../src/game/company_world.cpp) validates and copies the
world, then activates generation only when company_world is unknown. The
application supplies a synchronous CompanyWorldSource for the mounted dataset
and selected 594x315 mask during session opening. Tools without a dataset can
leave this domain unknown. Known facts, including a known-empty world, skip
provider activation and resource access. Missing facts generate once in the
opening candidate; restoring/publishing that candidate writes nothing until an
explicit save. New-world publication uses the existing checked first save.

The hosts below exist only during initialize. Call world once before declarations,
emit an ordered candidate and return explicit nil. C++ validates every resulting
identity, text recipe, file bank and reference before returning it together with
the final RNG. The original state is untouched on success or failure. A declaration
can reference a company/public computer emitted later in the same candidate.

```text
world() -> nil
resource(key: string) -> string
random(minimum, maximum: integer) -> integer
random31() -> integer
land(x, y: integer) -> boolean
occupied(x, y, margin: integer) -> boolean
company(name, mailbox, public_host: string, type, size, growth, alignment: integer,
        mailbox_targetable: boolean) -> nil
computer(address, raw_name, company, name_id, owner_id: string, x, y: integer,
         listed: boolean, display: integer, targetable: boolean,
         type, trace_speed, trace_action, login_difficulty: integer,
         running, externally_open: boolean) -> nil
system(address: string, type, level: integer, enabled: boolean) -> nil
account(address, name, password: string, security: integer) -> nil
bank(address: string, capacity: integer) -> nil
```

resource reads only relative mounted `data/` keys, normalized by the resource
owner. Absolute/traversal/dot/empty components reject before reading. Each of at
most eight distinct keys returns at most 65,536 raw bytes, cached for the one
invocation. It grants no filesystem access or pack-directory override. Retail
precedence remains the Resources contract. Lua chooses every path, parses the
bytes, composes identities and decides token reuse. A provider can instead use
Lua tables without calling resource; the C++ owner has no retail name/password
path or fallback pool. Final raw identities/credentials still require valid UTF-8.

random uses inclusive signed-32 bounds and the staged session RNG, including a
draw for a fixed range. random31 draws 0..INT32_MAX. Both publish RNG only with a
valid complete candidate. The eleven existing extended-math/binary32 hosts are
also available, with invocation-local handles and their existing limits. land
reads the mask's red channel; occupied checks the inclusive square margin around
the candidate's host coordinates. Coordinates are x 0..593/y 0..314, margin
0..594. These observations do not choose placement attempts or consume RNG.

computer adds a distinct new host plus canonical computer facts. name_id and
owner_id are qualified, selected-provider-authorized catalog IDs with exactly
the string argument `company`. Raw names/owners remain independent of these
recipes. The default uses `world.computer.public`, `world.computer.internal` and
`world.company.name` in org.hackerelite.base. display is 0..2. system/account/bank
can change only computers created by this invocation; bank creates one empty
FileBank with capacity 0..65536. All body-10 limits above apply, and the whole
session remains limited to 256 hosts. No file-placement or navigation host exists.

The default Lua provider creates 30 ordinary type-2 companies and each company's
public/type-1 and internal/type-2 hosts. It chooses `data/companya.txt`,
`data/companyb.txt` and `data/wordlist.txt`, consumes the first composed name and
keeps the second, retains the recovered token-pool/normal-number/security rules,
and emits one admin record per internal host. Other computer families, background
files/logs, stock history, other people/agents and native warm-up are not generated.
Internal banks begin empty for later mission placement. Omitted native draws mean
this supported population has its own deterministic sequence, not full native
startup RNG parity. MS2b1 implements canonical authentication/security. Ordinary
type-2 host UI routing and canonical employer-mail dispatch are implemented.
Initial ordinary offer generation remains MS3.
The [evidence](evidence/ordinary-missions.md#selected-company-population)
records these differences and the independent arithmetic/name-order vectors.

## Implemented M9d session clock

Selected `org.hackerelite.base:session.clock` uses session-clock-v2, API 1/Lua 5.5
and null state_schema. Its sole export is
`advance(speed, elapsed, date, head_date: integer) -> nil`. The head is zero when
no event queue is available. Host `step(seconds: integer, shift_head: boolean,
force_world: boolean) -> nil` declares at most one candidate. No declaration or a
zero step suppresses advancement without consuming elapsed time. A zero step
cannot shift the head or force the world. Seconds are 0..UINT32_MAX. A positive
step consumes now even at the date limit; date addition saturates at UINT32_MAX.

C++ creates one clock instance before session publication and invokes it only
after boot completion. Speed is 0..4; elapsed wraps as uint32 milliseconds from
the last positive step, initially zero. Date/speed persist; elapsed and VM locals
reset on open. A candidate head shift requires a real, incrementable head and
changes that exact event by one second without sorting. force_world requires a
world cursor and a nonzero resulting date, and sets the cursor to date-1.
Date, head, interest view and cursor publish together after validation. Errors,
wrong types/ranges, budgets or cancellation preserve all these facts and retire
the clock. There is no fallback after custom failure or suppression.

The default preserves strict elapsed >1000 at speed 1 and >150 at speeds 2..4,
with steps 1/303/3903/86583. Pause declares no step. Normal speed ignores events.
Fast speed takes its full step unless the head is strictly before the proposed
saturated date. An already overdue head gives a one-second step and forces the
world. Otherwise it shifts the pending head by one and advances to its original
date+2, then forces the world. At equality it takes the full step without a
shift/force; strict dispatch leaves that event pending. This reproduces the
native mutable-head pointer, including recurrence phase changes.

A custom slower clock uses the same interface:

```lua
return {advance=function(speed, elapsed, date, head)
  if speed > 0 and elapsed > 2000 then host.step(1, false, false) end
  return nil
end}
```

This is a game-clock command, not a general tick callback or UI presentation
host. No clock step itself delivers mail, creates jobs or writes storage. The
[scheduled-event evidence](evidence/ordinary-missions.md#ms5a-scheduled-generation)
extends the earlier [no-event clock checks](evidence/session-clock.md).

## Implemented M11a1 HUD header

Base 0.24.0/runtime org.hackerelite.lua-5.5.1.v24 add the replaceable target
`org.hackerelite.base:desktop.header`. Declare catalogs-v1, behaviors-v1,
desktop-header-v1, API 1/Lua 5.5, an exact base 0.24.0 dependency and precisely
select(integer), resume() and logoff(), all returning nil. State schema is null.
The new execution contract changes gameplay identity; v23 records fail unchanged.
Wire formats, Lua/numeric patches and toolchain/dependency pins stay fixed.

The desktop owns the stable session, shared controls and dialogs. This component
prepares labels/images before publication and borrows live state only for actions
and refresh. The four visible buttons call select with 0..3. Their selected image
reflects live speed, including a saved speed zero without opening a new dialog.
Speed 4 is supported state but has no button. The header never advances time.

| Host | Scope and effect |
| --- | --- |
| set_speed(integer) -> nil | Select/resume only; stage one value in 0..4. A successful resume closes this header's own pause dialog before setting speed. |
| pause(title_id, body_id) -> nil | Select only; stage a modal with selected-provider/dependency text. Successful publication sets speed zero after dialog preparation. Both title and Close invoke resume. |
| show_message(title_id, body_id) -> nil | Select/logoff only; stage a scoped plain message, allowing custom feedback or deferred logoff. |
| request_logoff() -> nil | Logoff only; stage a one-shot intent for the desktop consumer. No save, disconnect or screen switch occurs in this component. |

One invocation may stage one effect or suppress with zero effects. Hosts require
an active permitted export. Explicit successful nil is required; wrong types/ranges,
module-time calls, duplicate effects, scope/budget/script errors and cancellation
publish nothing. A failed context is disabled without default fallback. An unrelated
modal blocks actions; cancellation closes/removes only the component's own dialog
and controls. Resume suppression retains the pause modal. Script details remain
separate from automatic diagnostics.

Default Lua pauses when select receives zero, otherwise selects that speed. Resume
sets speed one; logoff requests its owned intent. Pause does not reset the session
clock boundary, and Return does not dismiss it. A custom rule may choose speed four,
change pause text/resume speed, suppress a click or defer logoff with a message.
Defaults and custom rules share exactly these hosts and failure boundaries.

Native header tooltips and pause wording live under hud.* in base catalogs, including
en-xa. Date presentation reuses calendar.*; route addresses remain protocol values.
Fixed tooltips use resolved base catalogs independently of behavior selection and
can be translated/replaced through the existing catalog contract. Non-English
fields shape complete UTF-8 lines but retain native horizontal clipping. This does
not establish full-language header layout. No CPU/task, toolbar, notification, map,
remote/local page, audio or save-before-logoff implementation is added yet. See
[evidence](evidence/hud-header.md) for native/source mappings and checks.

## Implemented M11a2a HUD toolbar

Base 0.25.0/runtime org.hackerelite.lua-5.5.1.v25 add the replaceable target
`org.hackerelite.base:desktop.toolbar`. A gameplay replacement requires
`behaviors-v1`, `desktop-toolbar-v1`, API 1/Lua 5.5, an exact base 0.25.0 dependency
and precisely these exports, with state_schema null:

| Export | Meaning |
| --- | --- |
| duration(integer) -> integer | Called once for each toolbar index 0..4 during preparation. Return 0..2147483647 UI milliseconds; zero normalizes to one. Default is 200 + index*100. No hosts are allowed here or at module load. |
| activate(string, string) -> nil | Clicked action and acknowledged selected local action. Default closes an already selected pane, otherwise requests the clicked destination. Software independently requests its menu toggle. |

Actions are stable untranslated values `none`, `hardware`, `memory`, `status`,
`finance`, `send-mail` and `software`. The clicked value is one of the six visible
controls; selected is none or a local pane, never software. This API does not expose
native numeric screen IDs or promise that their destinations are implemented yet.

| Host, valid only during activate | Outcome |
| --- | --- |
| navigate(string) -> nil | Stage one action from the values above. None requests local close; software requests its independent menu toggle. |
| show_message(string, string) -> nil | Stage title/body catalog selections scoped to the selected provider and its declared translation contributions. |

Exactly zero or one effect is accepted. Successful explicit nil publishes it.
Suppression does nothing; an error, wrong result, invalid action/scope, duplicate
effect, instruction budget or cancellation publishes no staged action and invokes
no default fallback. Runtime failure disables this instance with common action
feedback and one explicit diagnostic. VM locals survive valid activations; they
are transient and have no save schema. A visible shared modal blocks activation.
A pending intent is consumed once and cannot be overwritten. The future owner
opens/prepares its destination before acknowledging setSelection; a failed
navigation leaves the existing selection intact. Software is rejected by that
acknowledgement API. Cancellation discards pending work and removes only owned
controls/dialogs.

Geometry/images remain mechanisms: software at 3,height-70,53x53; five controls
start at 60,height-42,24x24 and move to x=60+27*index. Stored binary32 rates and
truncated displacement reproduce recovered integer movement boundaries. UI
animation runs independently of session speed/modal state, snaps at duration
equality or when disabled, and uses wrapping uint32 milliseconds with a signed
half-range prestart guard. Before first update the owner can rebase the start
without Lua/allocation. Selected images use normal/highlight/click indices 2/2/0;
unselected use 0/1/2. Drawing copies RGB opaquely within control bounds and restores
the caller's clip. Shared dialogs/tooltips are serviced and drawn once by the owner.

Native labels/tooltips use base `hud.toolbar.{action}.label` and `.tooltip` keys;
software has only a tooltip. Catalog translations do not change gameplay identity.
Labels are metadata; these controls draw images only. Retail TIFF paths remain
resource identifiers, separate from packs/localization. No assets are bundled.
This component does not yet implement panes, software launcher contents,
notifications, CPU/tasks, desktop entry, save/logoff or audio. See
[evidence](evidence/hud-toolbar.md) for native and custom-provider boundaries.

## Implemented M11a2b HUD notifications

Base 0.26.0/runtime org.hackerelite.lua-5.5.1.v26 add the replaceable target
`org.hackerelite.base:desktop.notifications`. Replacements require behaviors-v1,
desktop-notifications-v1, API 1/Lua 5.5, current exact base 0.30.0 and these exports with
state_schema null:

| Export | Contract |
| --- | --- |
| duration(string, string) -> integer | Kind message/mission, phase arrival/reflow. Return 0..2147483647 UI milliseconds; zero normalizes to one. Default arrival is 1000, reflow 300. No host calls at module load or during duration. |
| activate(string, integer, integer, boolean) -> nil | Clicked kind, zero-based index, persisted nonzero ID and whether that identity is selected. Default requests close when selected, otherwise open. |

| Host, only during activate | Effect |
| --- | --- |
| open() -> nil | Stage opening the clicked identity, without changing selection. |
| close() -> nil | Stage local close, retaining clicked identity for freshness validation. |
| show_message(string, string) -> nil | Stage plain title/body selections through the selected provider's catalog authority. |

One successful explicit nil publishes zero or one effect. Silence suppresses.
Duplicate effects, errors, bad result/type/scope, instruction budget and
cancellation publish no action and invoke no default fallback. Runtime failures
disable the instance, discard outstanding intents and report common action feedback
with one explicit diagnostic.
Valid VM locals persist across clicks but are transient and have no save schema.
A shared modal blocks activation; one outstanding request cannot be overwritten.
No arbitrary target, save, session mutation or message-body access host is exposed.

Identity is kind/index/persisted ID within the bound GameSession publication.
Since M11a3a, start() binds a transient publication revision after successful live
publication; prepared callbacks are inactive before start. RNG state and storage
generations are independent. Successful publication/reset retires old views and
requests even when agent/item IDs match; canceled publication preserves validity.
Callbacks recheck live identity before invocation; pending requests recheck before
consumption. Stale callbacks remove only their own registration and report once,
without a player modal or provider disable. The owner prepares the destination
before acknowledging setSelection and cancels components before another session
publication. It must revalidate identity at consumption and clear toolbar versus
notification selection when replacing a local pane. SessionText values retain
their own producer authority. Dynamic hover resolves current subject/sender or
mission description without holding vector references. Base keys are
hud.notification.message.tooltip, .mission.tooltip and .message.hover. The last
uses ICU string arguments subject/sender with the native quoted pattern. Captions,
not keys/action IDs or resource paths, are translated.

Rows begin at 222,height-41,24x24. Mail targets width-30-index*30 and existing slots
do not move on compaction. Missions follow mail at width-30-(mailCount+index)*30;
existing missions reflow only when no movement is active. New rows use arrival,
existing mission moves use reflow. Refresh is gated by positive speed; queued UI
movement runs independently. Stored binary32 rates, truncation before origin,
deadline snapping, disabled-animation snapping and wrapping uint32 UI milliseconds
follow the existing movement adapter. Before first update, rebaseClock changes
only scalar starts, without Lua/allocation. Missing expected controls are recreated;
foreign registrations are rejected. Cancellation discards pending intents and
removes only owned controls/modal. Image states use native 0/1/2 or selected 2/2/0,
copy RGB opaquely and restore caller clip. Shared overlays are handled once by the
owner. Retail email/mission TIFFs remain external resources.

This is a prepared component, not a mail/mission reader or a completed desktop.
New-mail sound, CPU/tasks, detail actions, mission execution, map/Links and startup
completion remain pending. See [evidence](evidence/hud-notifications.md).

## Implemented M11a2c CPU labels

The passive CPU display reads base hud.cpu.title and hud.cpu.scale as plain,
single-line catalog text. English defaults are CPU usage and the recovered
0/50/100 dotted legend. Translations use normal catalog contributions and explicit
replacement declarations. Empty captions are allowed; multiline captions fail
before controls register. Technical svb_* control IDs are not display strings.

The title and scale retain fixed 100-pixel widths and native small-font baselines.
Reference English keeps unclipped glyphs; other providers/locales shape complete
UTF-8 lines, clip horizontally to the control width and preserve full vertical
ink. The five-pixel scale bounds do not crop glyph height. Long translations may
clip; no string is shortened or stored in a save. Both labels remain white and
the scale uses the fixed blue opposed-corner gradient, independent of theme or
locale. The mask/title do not clear their backgrounds. All controls are passive;
there is no task column, utilization value, script entry point or host operation.

Base 0.26.0/runtime org.hackerelite.lua-5.5.1.v26, gameplay identity and save schemas
remain unchanged. This slice adds rendering/catalogs and therefore does not bump
the Lua contract or invalidate preceding v26 sessions. See
[evidence](evidence/hud-cpu.md) for native/source mapping and compatibility checks.

## Implemented M11a3a compact map

Base 0.27.0/runtime org.hackerelite.lua-5.5.1.v27 add the replaceable target
org.hackerelite.base:desktop.compact-map. Require behaviors-v1,
desktop-compact-map-v1, API 1/Lua 5.5 and exact base 0.27.0. The exports are exactly:

| Export | Result | Input |
| --- | --- | --- |
| advance(elapsed: integer) | boolean | Unsigned 32-bit wrapping wall-clock milliseconds since the last accepted phase step. Called only while live and speed is positive. |
| activate(action: string, connected: boolean) | nil | expand for the bitmap/corner; disconnect for the connected strip. Current connection state is explicit. |

state_schema is null. The selected VM is retained until cancellation; locals are
transient. Default advance returns elapsed > 100. A true result advances one of
eight renderer-owned phases and replaces the boundary; false retains it. Pause
retains the boundary and no catch-up loop runs. Initial phase/boundary are zero.
Custom providers may intentionally change timing or suppress activation.

| Host, available only during activate | Effect |
| --- | --- |
| expand() -> nil | Stage an expansion intent. |
| disconnect() -> nil | Stage a disconnect intent; a live connected route is required. |
| show_message(title_id, body_id: string) -> nil | Stage a message resolved through this selected behavior's catalog authority. |

At most one effect is staged. A successful explicit nil publishes it; no effect
suppresses the action. Duplicate effects, bad types/results/scope, script errors,
budget exhaustion or cancellation publish nothing and invoke no default fallback.
A runtime failure disables the instance, clears pending intents and freezes its
script animation, with one diagnostic and common action feedback. Shared modals
block activation, and an outstanding request cannot be overwritten.

The prepared candidate can draw before start but cannot act. After preflight and
live publication, start() binds the transient GameSession revision once, without
Lua/allocation. Live reads also match agent and saved gateway; requests capture and
recheck route/connection state. RNG changes preserve validity, successful publication
or reset retires it, and canceled publication preserves it. C++ owns that integrity
boundary, not Lua. Notifications now use the same revision/start contract without
changing their exports. The revision is never serialized.

C++ retains native geometry, selected small bitmap, virtual 594x315 projection,
conditional input and renderer primitives. Text is map.compact.tooltip,
map.disconnect.label and map.disconnect.tooltip in the base namespace. Translation
contributions do not alter gameplay identity. The selected bitmap is required;
there is no fallback to the other variant. Disconnected planned hops stay hidden.

This component emits intents only: no expanded screen, actual disconnect, route
editing, trace/revelation, upgrades, audio, session save or frontend desktop entry.
The future desktop must consume intents and define phase/VM handoff across map
modes. Preceding v26 gameplay records reject unchanged; API 1 and wire versions
remain fixed. See [evidence](evidence/compact-map.md) and
[provenance](evidence/cpp-compact-map.md).

## Implemented M11a3b initial Links

Historical mixed API, retired by [L2b](#l2b-link-permission-and-c-links-view).

Base 0.28.0/runtime org.hackerelite.lua-5.5.1.v28 add the replaceable target
org.hackerelite.base:desktop.links. Require behaviors-v1, desktop-links-v1,
API 1/Lua 5.5 and exact base 0.28.0. Export exactly
activate(action: string, address: string, display: integer) -> nil, state_schema
null. Actions are connect/remove/display; address is the clicked saved identity,
not a network endpoint. display is the current host flag 0..2. VM locals persist
until cancellation but are transient and never serialized.

| Host, only during a current activate call | Effect |
| --- | --- |
| request_connect() -> nil | Stage an index/address-bearing quick-connect request. No connection or route changes occur here. |
| remove() -> nil | Stage removal of only the clicked saved address, preserving host, route, codes and flags. |
| set_display(value: integer) -> nil | Stage the clicked host's display flag, 0 hidden / 1 normal / 2 coloured. |
| show_message(title_id, body_id: string) -> nil | Stage a message through this selected behavior's catalog authority. |

At most one effect is allowed. Successful explicit nil publishes it; silence
suppresses. Duplicate effects, bad types/ranges/results/scope, script errors,
budget exhaustion and cancellation commit nothing. No default fallback runs.
Runtime failure disables the instance, drops pending requests and shows common
action feedback with one diagnostic. Shared modals block input; one outstanding
connection request cannot be overwritten. Expanded-map presence blocks actions.

Default policy requests quick-connect, protects 458.615.48.651 from removal and
cycles display (value+1)%3. A replacement may intentionally change that protection
or redirect a clicked action. Hosts cannot target arbitrary other addresses.
C++ owns ownership/range/reference integrity and rendering. Candidate preparation
cannot mutate live state; scalar-only start() binds the publication revision after
preflight/publication. Callbacks and consumed requests recheck index/address and
revision. RNG draws and storage generations are independent; successful replacement/
reset retires old requests/views, while canceled publication preserves them.

Base catalogs own links.title, links.subtitle, links.connect.tooltip,
links.remove.tooltip and links.display.hidden/normal/coloured.tooltip. Host names
resolve saved SessionText through their original producer, independently of the
Links action provider. Translation-only contributions keep gameplay identity.
Reference English names retain the native 63-byte cap; localized names retain
complete UTF-8 and clip horizontally at the native baseline, without storing
resolved text in the session.

M11b4b2 below supersedes this section's threshold and export boundary.
M11a3b implemented gateway type 2 below the native filter/scroll threshold.
At 768px height, all 33 slots exist and the initial five rows need no headers,
filter, scrollbar or Close target. Counts >= capacity reject explicitly before
registration. Filtering/scrolling, other list types, expired hosts and storing new
links remain later work. Mutations do not save implicitly; existing save fields
carry them when the owner explicitly saves. Quick-connect consumption, real desktop
entry, dialling, audio and unavailable-destination feedback belong to later owners.
API 1 and wire versions stay fixed; preceding v27 gameplay records reject unchanged.
See [evidence](evidence/links.md) and
[provenance](evidence/world-link-policy.md).

## Downloaded code and failure handling

Load Lua source only. Expose allowlisted host operations and pack-local module
loading; omit unrestricted I/O, OS, debug and native-module access. Apply
execution and memory budgets to callbacks and any supported coroutines. Bound
host operations too: an instruction hook cannot interrupt arbitrary native
work. Protected calls catch script errors but do not impose resource limits.
Lua documents allocator control through
[`lua_newstate`](https://www.lua.org/manual/5.4/manual.html#pdf-lua_newstate)
and instruction-count hooks through
[`lua_sethook`](https://www.lua.org/manual/5.4/manual.html#pdf-lua_sethook).
These are implementation tools, not a claim that a sandbox already exists.

Report pack ID, behavior ID and script location on failure. Preserve a defined
session state, cancel affected pending work and present an explicit recovery
or stop outcome. Do not hide errors by switching providers or granting broader
access. Test limits and failure policy before advertising downloaded-code
support. Packages carry authorship/license notices and exclude retail inputs;
retain the provenance requirements in [NOTICE](../NOTICE).

## Mapping recovered behavior into packs

For each Ghidra-backed slice, record the mapping in the Uplink architecture or
a linked `docs/evidence/` record:

| Record | Required detail |
| --- | --- |
| Native contract | Exact binary identity, qualified functions/addresses, trigger, branches, state reads/writes, timing, resource use and error paths. |
| Ownership | Policy in the default pack, mechanism/validation in C++, declarative data in the pack, display text in its catalogs. Explain temporary C++ policy. |
| Public identity | Pack ID, behavior/mission ID, script entry/module, host operations/events and persistent-state schema if applicable. |
| Text | Qualified string IDs, original use/encoding and named arguments. Keep resource paths and protocol constants separate. |
| Verification | Checks and revision, default-pack native comparison, extension checks, intentional differences and unresolved evidence. |

There need not be one Lua function per native function. Choose a complete
observable behavior with explicit inputs/outcomes. Preserve verified branch,
numeric, RNG and callback order in the default provider. Keep reference tests
able to identify that provider. Custom variants remain explicitly custom.

## Implemented M11a3c desktop navigation

Historical navigation API, retired by [L1d16](#l1d16-c-desktop-navigation).

Base 0.29.0/runtime `org.hackerelite.lua-5.5.1.v29` add the target
`org.hackerelite.base:desktop.navigation`. A replacement declares catalogs-v1,
behaviors-v1, desktop-navigation-v1, API 1/Lua 5.5 and exact base 0.29.0. Export
exactly `start(string) -> nil` and `request(string,string) -> nil`, with
`state_schema: null`. Locals last for this Desktop owner, not across save/reload.

The frontend passes `started` after fresh boot and `login` for completed restoration.
The default selects Started -> Setup -> Links for fresh boot, or Login -> Links
for restoration.
A replacement may choose another supported first page or Links directly. Start
must prepare a page; silence or a message alone rejects entry before session
publication. Fresh completion is saved only after successful destination preflight.
Requests may suppress a transition by returning nil without a host call.

| Host | Effect |
| --- | --- |
| `show_gateway(kind,title,subtitle,body,first_label,first_tip,second_label,second_tip) -> nil` | Eight strings. Kind is started/setup/login; all other nonempty strings are provider-authorized plain catalog IDs. Setup requires a second label and resolving tip. The other kinds pass an empty second label and ignore the second tip. Title/subtitle/body/first label/first tip must resolve. Use a catalog entry containing a space for a blank heading. Geometry and internal control IDs remain C++ mechanisms. |
| `show_links(notice_title,notice_body) -> nil` | Prepare the selected initial Links component/view. Both IDs empty means no notice; otherwise both must resolve through navigation-provider authority. Commits the page plus optional notice as one effect. Rejects while Links is already active. |
| `show_message(title,body) -> nil` | Prepare a plain provider-authorized shared modal. Not accepted during start, which must supply a remote page. |

Hosts are available only during the selected exported call while the owner is
live, or while its initial candidate is being prepared. At most one effect is
accepted per call. Resolve text, build the next page and prepare drawing before
replacing current controls. Wrong result types, errors, duplicate effects,
unowned text, illegal module calls and exhausted budgets discard staged ownership.
Failed requests cancel navigation and report one common error; they never call
the base provider. Header, clock and other HUD providers keep their own scopes.
C++ allocation failure during final control registration is not a tested rollback
contract. A selected behavior is not granted raw session or filesystem access.

| Source argument | Action argument |
| --- | --- |
| gateway | continue for Started/Login; tutorial or skip for Setup |
| toolbar | none, hardware, memory, status, finance, send-mail, software |
| notification | mail, mission, close |
| map | expand, disconnect |
| links | connect |

The default reports unavailable destinations through its catalogs. It does not
change route/connection, mark mail read, execute missions or create placeholder
panes. Tutorial Yes opens Links with explicit unavailable feedback. Notification
close and toolbar none produce no message. This API currently passes destination
categories, not mail IDs, clicked addresses or a general mission callback API;
those consumers need separately recovered contracts.

`desktop.gateway.*` owns recovered native prompts/tooltips plus authored tutorial
feedback. `desktop.unavailable.*` is authored base-policy text. Engine-owned
`session.boot.desktop-failed`, `desktop.logoff.failed` and `desktop.clock.failed`
explain storage/clock failures through the base catalog. Both en and en-xa carry
the entries. IDs, geometry and protocol values do not depend on translations.

M9c2c completion prepares a completed candidate and Desktop before saving. Failure
retains the candidate, prepared destination and unfinished boot rows for explicit
Yes/No retry. A nil result is not itself proof of save success. Checked logoff saves
a disconnected copy before owner retirement; failure preserves live state and
requires another explicit logoff. The frontend alone advances the clock and the
shared manager alone dispatches each input event. These mechanisms grant no new
Lua persistence capability. Required provider state remains unsupported.

The manifest now accepts at most 64 required features because the base uses 33;
unknown/duplicate flags and names longer than 32 bytes still reject. This is a
bounded loader capacity change, not an unknown-feature opt-in. Runtime v29 changes
gameplay identity and rejects v28 records unchanged. Catalog-only contributions
stay compatible; API 1, wire versions and dependency pins remain fixed. See
[desktop evidence](evidence/desktop.md) and [provenance](evidence/cpp-desktop-navigation.md).

## Implemented M9e1 session autosave

Historical timing API, retired by [L1d17](#l1d17-c-autosave-scheduling).

Base 0.30.0/runtime org.hackerelite.lua-5.5.1.v30 add
`org.hackerelite.base:session.autosave`. Replacements declare catalogs-v1,
behaviors-v1, session-autosave-v1, API 1/Lua 5.5 and exact base 0.30.0. The single
export is `due(elapsed: integer) -> boolean`, with state_schema null and no hosts.
It cannot access files, credentials, game speed or raw session state. Use the
current exact base dependency; earlier sections retain their introduction versions.

Elapsed counts whole real-time seconds since session publication or the completed
last attempt, preserving the publication/attempt millisecond phase. The default
returns elapsed > 60. False suppresses saving; true asks C++ to save the current
supported state once through SessionStorage. A delayed update never catches up
multiple intervals. The rule can be queried every frontend update, so use elapsed
rather than treating call count as a clock. A healthy instance retains locals;
locals and the timer are not saved. A custom provider can use a different interval
or suppress all saves. Wrong results, errors, cancellation or instruction exhaustion
stop that provider and publish one engine-owned failure message, without fallback.
Invalid module initialization or feature/export declarations reject preparation.

SessionOpening prepares the VM before publication. Scalar-only start begins its
timer after publication. Both completed and unfinished boot sessions autosave,
independently of speed or modals, after UI updates. Every attempted write consumes
the interval including I/O time, even on failure. Storage failure preserves live
state and selected files; the next selected interval can retry. It does not disable
the rule or silently regenerate state. Engine-owned session.autosave.failed and
session.autosave.stopped explain these distinct outcomes through en/en-xa. Feedback
waits for an existing modal to close; a later successful save clears obsolete queued
write feedback. Reset, successful logoff or session replacement retires
the timer and queued feedback.

In-session saves advance only transport generation, preserving the session's live
publication revision and view bindings. A retained boot completion compares all
semantic state and its revision while allowing this local generation change, then
rebases its candidate before checked completion save. External/stale storage still
rejects. There is no new save field or native save import.

The SDL loop retains 16ms UI wakes while animating. An otherwise idle live session
wakes at the next whole-second boundary to service autosave; a failed provider
stops these idle wakes. uint32 tick wrap preserves elapsed phase. Timestamps just
before a rebased start are ignored; intervals must be observed within half a tick
cycle. These monotonic-clock conventions replace native wall-clock adjustments.

Runtime v30 changes gameplay identity; preceding v29 records reject unchanged.
Catalog-only contributions remain compatible. API 1, wire formats, Lua/numeric
patches and dependency/toolchain pins stay fixed. Manual/exit saving remains M9e2.
See [evidence](evidence/session-autosave.md) and
[provenance](evidence/cpp-autosave.md).

## Implemented M9e2 checked shutdown

The selected login.exit activate()->nil rule and staged request_close host keep
their existing contract. A published request now joins the frontend's checked
shutdown consumer. OS quit/window close and global F12 are platform commands that
use the same consumer; they do not invoke or grant new script hosts. F12 means
save-and-quit, matching native/source behavior, rather than a new save-only action.

The consumer saves active supported state before accepting close, preserving
connection/route rather than applying logoff disconnection. Failure preserves
live state and files and waits for another explicit quit request. Engine-owned
session.exit.failed uses en/en-xa and queues behind existing modals. No-session
close performs no storage work; unpublished restore/create candidates remain
unpublished. Accepted close stops later event/update dispatch before owner teardown.

This is C++ platform/lifecycle and storage-integrity work. Custom login Exit rules
can still suppress, defer or fail without default fallback, while platform close
commands remain available. No Lua API, behavior source, state schema, pack version,
wire version or runtime contract changes. Base 0.30.0/runtime v30 compatibility and
gameplay SHA-256 remain unchanged. See [evidence](evidence/session-exit.md).

## Implemented M8c1 preference transport

The application preference store is C++ platform state, outside content packs and
agent/session gameplay identities. Its only current field is optional boolean
game_firsttime; absent and false differ. The installed probe can inspect/set it
with checked replacement. Invalid files reject without a default or rewrite.
No script reads/writes preferences in this slice and no new host is granted.

M8c2 must map recovered startup choice to selected policy and document exactly when
screen transitions request flag changes. Packs must not receive arbitrary config
paths or file I/O. Native roster bootstrap, version handling and the source's
Return/resume differences are recorded in [evidence](evidence/firsttime-preferences.md).
This transport slice kept the frontend at login and preserved base 0.30.0/runtime
v30 identity. M8c2 below connects startup while keeping the storage format.

## Implemented M8c2 startup routing

Base 0.31.0/runtime org.hackerelite.lua-5.5.1.v31 add
org.hackerelite.base:onboarding.startup, requiring onboarding-startup-v1 and
behaviors-v1. Declare exactly these exports with state_schema=null:

| Export | Inputs and result |
| --- | --- |
| choose(integer saved, integer roster_count) -> boolean | saved is -1 for unset, otherwise 0/1. When unset, count is the freshly observed nonnegative active roster size; otherwise count is -1 and no startup bootstrap scan is needed. True selects initial loading, false selects login. |
| after(string event) -> boolean | Returns the flag to persist after a successful transition. Events are new-user, return-to-login, resume, gateway-connected, gateway-booted and logoff. |

Each call activates through ContentSet in a fresh transient context with no hosts.
There is no file access, preference-path argument, persistent Lua state or automatic
fallback. Cancellation, wrong results, module/budget failures and invalid contracts
reject. Default choose uses count==0 only when saved==-1, otherwise saved==1.
Default after returns true for new-user and false for the remaining known events.
Custom replacements can change both decisions through the same contracts. Native
patch/version conversion is not implied by this API.

Configured automatic startup invokes choose after a checked flag read and, if
needed, successful roster discovery. A startup error retains login; Yes retries
selection from current disk/roster, No stays at login without writing a flag.
--startup login is an explicit developer override that does not invoke choose or
write a startup flag. Other selected navigation providers retain their normal roles.

C++ publishes the destination first, then calls after and writes through Preferences.
The rule runs only for a completed transition, not failed screen preparation or
failed required session storage. An I/O failure retains its already computed bool;
Yes retries that write without rerunning after or recreating the world/screen.
A rule failure retains the event for explicit selected-rule retry. No dismisses
feedback; a later transition supersedes pending intent. A process restart may use
the older flag if a failed update was never saved. This is an explicit separate-file
consistency boundary, not a rollback of a committed session or boot completion.

Engine-owned preferences.startup.failed and preferences.update.failed captions
have English and en-xa entries; they queue behind unrelated dialogs. Global
F12/quit still uses checked session saving and does not silently retry preferences.
See [evidence](evidence/startup-routing.md).
Runtime v31 changes gameplay identity: v30 session/checkpoint records reject
unchanged. API 1, preference/record wire schemas, Lua/numeric patches and pins stay
fixed; catalog-only changes still preserve gameplay identity.

## M8/M9 accepted persistence boundary

The [local requirement audit](evidence/onboarding-session-audit.md) verifies the
implemented onboarding and engine-created SessionState contracts, including
fresh-process frontend restoration. Resolved gameplay/provider/schema identity
is persisted and checked. This does not serialize Lua locals: all default
schemas are null, and nonempty required provider state rejects explicitly.
Persistent mission state still needs a public export/import and migration API.
Legacy/native and incompatible gameplay records are preserved without conversion;
catalog-only changes remain independent of gameplay. Audio and other-platform
acceptance remain separate. Base 0.31.0/runtime v31 and all wire/API versions stay
fixed in this test/documentation audit.

## M10a audio mechanism boundary

The UN05 decoder is a C++ mechanism with no new host operation, behavior, catalog,
manifest field or persistent state. The device-free probe does not activate a
provider. Base 0.31.0, runtime v31 and resolved gameplay identity remain fixed.
The [decoder evidence](evidence/un05-decoder.md) maps native stop/free-before-load
to owned C++ module lifetime; input decoding and PCM production stay outside Lua.

Future audio slices must recover playlist ordering, requests and gain/mute before
assigning stable behavior IDs. Default and custom rules will use the same validated
host operations, without direct MikMod/device access. Native outer looping is not
a decoder policy. Retail archive lookup remains separate from pack selection.
No music-path contribution schema or custom playlist API is implied by this probe.

## M10b effect mechanism boundary

WAV decoding, immutable sample ownership and the shared 15-voice budget live in
C++. Generational voice handles and cache limits protect lifetime/resource state;
they are internal to the audio owner and are not pack authoring APIs. The decoder
and sound probe do not activate a behavior, expose a host call or select an asset.
Base 0.31.0/runtime v31 and resolved gameplay identity remain unchanged.

[Effect evidence](evidence/wav-effects.md) separates native/source decode/cache
contracts from later sound requests and gain/mute. Reads currently use unity gain.
Native quarter sample gain and a game action's sound request must map to selected
base/custom policy through validated host operations during integration. Asset
lookup stays in Resources, independent of pack selection; internal cache keys are
not translated labels. No custom sound-path or audio contribution schema is added.

## M10c audio execution mechanism

AudioOutput owns SDL playback and consumes prepared C++ effect/music input. Its
control-thread update refills bounded streams; SDL's audio thread never invokes
Lua, resource lookup or game state. Effect handles remain occupied until queued
output drains. Internal gain inputs are finite 0..1, independent for effects and
music, and apply to active/new streams. Gain zero advances playback silently.
Native effect gain and player-volume/enabled/playlist defaults remain selected
policy work. The current mechanism plays one pass and never chooses a track.

The installed probe uses C++ directly to validate device mechanics; it is not a
second default game rule. No host operation, behavior, catalog, state schema or
manifest field is added. Base 0.31.0/runtime v31 and gameplay identity stay fixed.
Future base/custom audio providers must dispatch through ContentSet::activate,
use the same validated host operations and expose explicit failure rather than
silently falling back. Frontend wake scheduling must call the audio owner often
enough without turning device time into the session clock. See
[output evidence](evidence/audio-output.md) for native/source ownership and the
remaining live/audible boundaries.

## Implemented M10d1 menu music

Historical music API, retired by [L1d18](#l1d18-c-menu-music).

Feature menu-music-v1 requires behaviors-v1. Target org.hackerelite.base:menu.music
uses one transient selected VM with null state_schema. Base 0.32.0/runtime v32
adds these exact public exports; each returns one explicit nil value:

| Export | Inputs | Result |
| --- | --- | --- |
| request | none | nil |
| enabled | boolean | nil |
| update | ready boolean, finished boolean | nil |

The executor grants only these host operations:

| Host | Inputs | Result and validation |
| --- | --- | --- |
| music_start | resource string, gain number, repeat boolean | nil; canonical relative resource key up to 1,024 bytes, finite gain 0..1, explicit once/forever choice |
| music_stop | none | nil; stops owned music without changing effects |

A canonical key uses lowercase ASCII where applicable and forward slashes, with
no NUL, absolute/drive path, empty, dot or parent component. The key addresses
Resources, including its loose/archive precedence. It is not a pack-relative
asset contribution. Gain uses the Lua float kind, such as 0.5 or 85 / 128; integer
1 has a different host kind. No implicit coercion occurs. Repeat=true rewinds
owned decoded input in the existing SDL stream and never chooses another track.

An invocation may stage zero or one command. Module-time calls, a second command,
wrong types/results, invalid path/gain, budget errors or cancellation discard it.
Only a successful export return/cancellation check permits C++ execution. An
execution/resource/device error cancels the owner and stops music once. It never
calls the default after a custom failure or retries every frame. Retry creates a
fresh owner. Providers/engine audio stay on the control thread; no Lua runs from
an audio callback. Selection is published only after playback setup succeeds.

Default Lua owns the six native main tracks, request/enabled/index state and
85/128 repeat choice. Disabled pending intent follows the source model; repeated
main requests or enabled sync preserve playback. Unready/active updates emit no
start. Custom providers may intentionally differ. For example, a replacement
with the same exports can request a different existing resource at half gain:

```lua
local requested = false
return {
  request = function() requested = true; return nil end,
  enabled = function(value)
    if not value then requested = false; host.music_stop() end
    return nil
  end,
  update = function(ready, finished)
    if requested and ready and finished then
      host.music_start("music/serenity.uni", 0.5, true)
    end
    return nil
  end
}
```

Declare feature menu-music-v1, depend on the current org.hackerelite.base version
0.45.0 and
explicitly replace org.hackerelite.base:menu.music with the local behavior ID.
All exports/host calls use the same contract as the default. A custom silent
provider can emit no commands; errors still fail explicitly. The example's
request/enabled behavior differs deliberately from native/source defaults.

No display strings or persisted provider state are added. Music VM locals reset
with a new owner; there is no state-schema/transport promise. Runtime v32 changes
gameplay identity and rejects preceding records read-only, while catalog-only
edits remain compatible. Native/source/default comparisons and independent custom
replacement checks are in [evidence](evidence/menu-music.md). The probe exercises
execution. M10d2 uses the same selected instance throughout the live frontend;
startup requests once, login/loading/Load coalesce pending intent, and updates
pump at a 16-ms wake target even while idle or paused. Accepted close cancels
after saving; initialization/runtime errors end the run without fallback. No
additional hosts/exports, content bytes or gameplay identity change. Effects
and saved audio settings remain later slices. See [frontend evidence](evidence/frontend-music.md).

## Implemented M10d3 shared-control click

Historical click API, retired by [L1d19](#l1d19-c-click-feedback).

Feature ui-click-v1 requires behaviors-v1. The target
org.hackerelite.base:ui.click uses configure() -> nil with no arguments and null
state_schema. It grants only click_sound(resource string, gain number) -> nil.
Configure runs once per frontend and its VM is then released. Stage zero or one
command; every successful export explicitly returns nil. Zero commands select
silence. No per-press script operation, clock/RNG input or persisted state is added.

The resource uses the same canonical bounded key contract as menu music. Gain
must be a finite Lua float within 0..1, such as 0.25 or 1.0; integer 1 is a
different kind. Module calls, multiple commands, invalid inputs/results, budget
failure and cancellation reject before I/O. They never select default content.
A valid missing/corrupt resource is Unavailable, with one frontend diagnostic and
no per-press retry. A new frontend owner is required to try again. Silence and
unavailability are distinct outcomes for default and custom providers.

Default Lua configures sounds/mouseclick.wav at native 32/128 gain. C++ caches
that completed selection, routes valid press feedback and plays one shot in the
shared fifteen-voice pool. The sample gain multiplies the independent effects
master; it never changes music or another voice's sample gain. Repeated press
requests another voice; hover, release, activate/Return, editing and passive
controls do not request clicks. Accepted close stops effects after saving.

A replacement declares ui-click-v1, depends on base 0.45.0 and explicitly replaces
org.hackerelite.base:ui.click. For example, this configures another Resources key
at half gain through the same API:

```lua
return {
  configure = function()
    host.click_sound("sounds/done.wav", 0.5)
    return nil
  end
}
```

Base 0.33.0/runtime v33 change gameplay identity; older records reject read-only.
API 1, wire schemas and catalog compatibility remain fixed. No new display text
or pack-relative audio contribution format is introduced. [Click evidence](evidence/click-sound.md)
records native/source differences and independent replacement checks. Onboarding
effect timing/consumers and saved audio settings remain later slices.

## Implemented M10d4a initial connection sounds

Feature initial-loading-sounds-v1 requires initial-loading-v1. The selected
org.hackerelite.base:onboarding.initial-loading context retains transient
start/advance() -> nil exports and gains these hosts:

| Host | Inputs | Result |
| --- | --- | --- |
| cache_sound | canonical resource string | nil; stage preparation of one shared sample |
| play_sound | canonical resource string, gain number | nil; stage one-shot playback |

Keys use the existing audio contract: at most 1,024 bytes, relative canonical
components, no NUL, absolute/drive path, dot or parent components. Gain must be
a finite Lua float 0..1, such as 0.25 or 1.0; integer 1 is a different kind.
At most 16 sound commands may be staged per invocation and 64 accepted commands
may remain undrained. Export results must explicitly return nil. The queue is
transient and has no persisted-state promise.

Only successful invocations/presentation publication append commands. Invalid
inputs/results, feature denial, budget/queue failures and cancellation publish
no new audio. Failure/cancel drops undrained commands. Gateway contexts do not
receive these grants merely because the containing pack declares the feature.
No audio I/O runs within Lua. Frontend consumes requests before initial handoff;
Return drops stale queued requests and active one-shots may finish across screens.

Default Lua preloads newmail, ringout, pickup and digits 1..9 on initial entry.
It requests native quarter gain on server arrival, each accepted digit, ringout
at acknowledgement and pickup before the public-server request. This preserves
the existing strict timer/no-catchup model. Default scripts and custom replacements
use the same public hosts; custom sources without the feature cannot call them.
For example, an initial replacement can prepare and request another existing key:

```lua
return {
  start = function()
    host.cache_sound("sounds/done.wav")
    host.play_sound("sounds/done.wav", 0.5)
    return nil
  end,
  advance = function() return nil end
}
```

The shared executor attempts at most 256 distinct keys, reuses already cached
samples and skips full voices without stealing. Missing/corrupt samples stay
unavailable for that owner, with a summary for newly unavailable keys. A new
owner can retry. Custom play without preload prepares on first use; default
preloads avoid that I/O during digit/phase playback. Valid commands are independent
of music and use the existing sample/master gain product.

Base 0.34.0/runtime v34 change gameplay identity; current replacements pin base
0.35.0. API 1, save wire and catalog compatibility stay fixed. No new display text,
retail resource contribution format or persistent Lua state is added. [Evidence](evidence/loading-sounds.md)
records native/source differences, default cues and independent replacement tests.
Gateway/boot and other UI sound consumers and saved audio options remain later work.

## Implemented M10d4b gateway and boot sounds

Base 0.35.0/runtime v35 add gateway-connection-sounds-v1, requiring
gateway-connection-v1, and gateway-boot-sounds-v1, requiring gateway-boot-v1.
The selected onboarding.gateway-connection and session.boot contexts keep
start/advance() -> nil exports with null state_schema. Each sound feature grants
cache_sound(string) -> nil and play_sound(string, number) -> nil in its own
context. Initial-loading sound requirements alone grant neither context access.

The [initial sound contract](#implemented-m10d4a-initial-connection-sounds) defines
canonical keys, finite float gains, 16 commands per invocation, 64 pending
commands, transactional publication and shared execution. These rules apply to
all three contexts. Sound commands may accompany a successful boot presentation
or completion request; they do not consume its one-presentation-effect allowance.
A replacement may choose another existing Resources key/gain or request nothing.
It never calls the default rule implicitly after failure or silence.

Default gateway entry preloads reverse/newmail and digits 1..9. Lua requests
reverse for each departure dispatch, newmail for arrival and digits 1,2,7,1.
Acknowledgement/completion are silent. Default boot preloads done and requests it
once for each of fourteen check rows, with no download/terminal beep. All default
cues use native quarter gain and preserve the existing strict timer/order model.
Resource precedence remains independent of provider selection.

Frontend discards queued requests on Return before executing them. It drains the
installed screen before completion/save handling. Prepared boot requests wait
through preflight drawing and session save, then execute on the installed boot's
next service pass. Failed candidates produce no audio. A completed provider does
not rerun on save retry; draining consumes commands once. Already playing voices
may finish across handoff. Loading completion/failure also clears undrained
requests. Missing samples skip through the existing once-per-owner preparation
cache; runtime device failures remain checked errors.

Current replacements pin base 0.45.0. API 1, save wire versions and catalog
compatibility stay fixed. There is no persisted sound/provider state or new
retail audio contribution format. [Evidence](evidence/gateway-sounds.md) separates
native cue contracts from the new extension API and publication behavior.
Other UI sound consumers, saved volume/mute and audible acceptance remain later work.

## M10d5 audio settings boundary

Application audio settings are C++ preferences, independent of content packs and
session identity. Source defaults are music/effects volume 192 out of 256, global
mute false and music enabled true. A missing record or valid v1 record supplies
these defaults; invalid records reject. V2 preserves audio and nullable first-time
state through independent field updates. See [storage/application evidence](evidence/audio-settings.md).

No new Lua host or export is added. Existing menu-music-v1 enabled(boolean)
receives changes to music enable. Default Lua stops/resets on disable, while
custom differences remain the provider's policy. C++ also zeros the music master
when disabled, so ignoring the notification cannot make a custom track audible.
Global mute changes masters only and does not send enabled(false).

music_start gain is a track gain multiplied by the user music master. Sound
commands retain sample gain multiplied by the effects master. Selected providers
cannot overwrite either master. User volume/mute choices are outside gameplay
digests and provider state; base/runtime v35 and save compatibility remain fixed.
A shared authored application-settings error caption changes without a new ID.
Options UI remains unsupported; the probe configures next-launch settings and the
frontend exposes checked persistence/application for future controls.

## M11b1a expanded viewport boundary

The prepared [viewport](../src/ui/world_map_viewport.h) owns UI camera geometry,
projection, zoom limits, edge-pan mechanics and selected bitmap rendering in C++.
Its pan clock is transient SDL/source wall time and consumes no gameplay RNG.
It has no session ownership or content activation and is not yet used by Desktop.
The owner must preserve its camera across modes and call pan only while active
and unpaused. Candidate texture preparation precedes camera publication.

No new behavior ID, Lua export/host, catalog key or persistent schema is added.
The selected desktop.compact-map and desktop.navigation instances retain their
existing APIs; expansion still reaches the current unavailable destination.
Subsequent locations/controls and mode-handoff slices must route actions through
the selected provider and map text to catalogs, with custom suppression/error
checks. They must share map phase/VM ownership explicitly, without a second
active default or a fallback after provider failure.

Base 0.35.0/runtime org.hackerelite.lua-5.5.1.v35, API 1, Lua/numeric patches,
wire versions and resolved gameplay identity remain fixed. Camera and render
caches do not become persisted gameplay state. See
[evidence](evidence/expanded-viewport.md) for the native/source mapping and limits.

## M11b1b1 label placement boundary

[WorldMapLayout](../src/ui/world_map_layout.h) is a C++ UI mechanism. It receives
measured widths and base coordinates rather than reading session text or choosing
which hosts appear. Its owned UI RNG, occupancy, candidates, temperature and
partial work are transient render data. They are not provider state, save fields
or part of gameplay identity. The native/source random sequences differ from the
explicitly seeded standalone sequence; no session RNG draw is consumed.

No Lua surface or catalog key changes. The following map consumer must resolve
host names/owners through their existing producer-scoped SessionText, put new
hover/control wording in catalogs and route recovered actions/presentation policy
through a selected content instance. Native byte truncation must not cut a new
UTF-8 caption. The placement API accepts dimensions only and does not truncate
text. Base 0.35.0/runtime v35, API 1 and save compatibility stay fixed. See
[evidence](evidence/map-label-layout.md).

## Implemented M11b1b2 expanded map

Historical API, retired by [L1d5](#l1d5-c-desktop-expanded-map).

The prepared [ExpandedMap](../src/ui/expanded_map.h) activates exactly one selected
`org.hackerelite.base:desktop.expanded-map`. A replacement declares behaviors-v1,
desktop-expanded-map-v1, API 1/Lua 5.5 and exact base dependency 0.36.0. Declare
state_schema null and exactly these exports:

| Export | Arguments | Result |
| --- | --- | --- |
| present | integer display, boolean saved, boolean routed, boolean localhost, boolean referenced | string |
| advance | integer elapsed_ms | boolean |
| activate | string action, string address, boolean connected, integer hops, number proposed_zoom | nil |

present returns hidden, white, orange or green. It is an input query called during
preparation and when host inputs change, in route/remaining-links/remaining-host
order. Results are cached. Do not use it as a clock. No host operations are available
during present, advance or module evaluation. Default visibility is localhost,
routed or saved-and-display>0; referenced green takes priority over display=2 orange,
otherwise white. A replacement may hide these or expose other supported hosts.
The route strip remains model-owned even when markers are hidden. Names/owners
resolve through their existing producer-scoped SessionText.

advance receives wrapping UI elapsed time since the last accepted phase. Returning
true advances once and resets that boundary; there is no catch-up. Default Lua
uses strictly >200ms. It is called only while started, live and unpaused.
This wall clock and the separately seeded layout RNG are transient UI mechanisms.
They do not consume session RNG or advance the simulation clock.

activate actions are save, load, zoom-out, zoom, zoom-in, cancel, connect, close
and location. Only location supplies a nonempty protocol address; localhost has
no activation. hops includes localhost. proposed_zoom is the current camera zoom
or the native float proposal for the activated slider/step control. A custom
provider can suppress an action by returning nil without a host call or redirect
it through one of these hosts:

| Host | Arguments | Result and constraints |
| --- | --- | --- |
| request | string action, string address | nil; stage close/save/load/reset/edit/connect/disconnect. Only edit accepts an address, which must equal the clicked non-localhost input. |
| set_zoom | number zoom | nil; finite value, clamped to 1..4 and stored as float. C++ prepares the texture before publishing camera/control positions. |
| status | string qualified_plain_id, integer ms_per_grapheme | nil; resolve selected-provider/direct-dependency text, preflight glyphs/layout and stage reveal. |

Hosts require a live activate invocation and accept at most one effect total.
A second host call, wrong result, runtime/budget error or stale input discards the
staged effect. Connected edit/load/reset, disconnected disconnect and connected
connect requests reject in C++. Other requests require an empty address. The owner
also rechecks route/connection, savedRoute for Load, clicked inputs for Edit and
the session publication revision before delivery. No request mutates the model
or storage; the future consumer must validate again before applying it.

status requires a nonempty plain single-line caption and rate 1..60000, with total
grapheme duration below 2^31ms. The fixed field supports measured wrapping and
clipping. The shared reveal uses stored float rate; 50ms/unit first reveals at
51ms. Reveal continues while paused. A provider may use its own catalog or direct
dependency text, subject to existing lookup grants. Arbitrary text injection and
formatted status arguments are not part of this host API.

Default Lua maps zoom to set_zoom, disconnected location/load to edit/load,
connected location/load to map.expanded.cannot-modify at 50ms/grapheme, gateway
Cancel to reset for a planned multi-hop route and close otherwise, connect to
connect/disconnect, and save/close to matching requests. Successful save/load/edit
captions and close/addlink sounds wait for actual consumers. Provider failure
freezes the owner, reports once and uses existing ui.action.failed feedback;
no default fallback or retry occurs.

New base keys map.expanded.* and map.location.* hold control/status/hover wording.
Hover IP/owner templates use named address/owner arguments. Protocol addresses,
resource paths and control IDs remain untranslated. English base ASCII payloads
retain source 63-byte limits; localized names remain UTF-8 with measured dimensions,
clipping and whole-grapheme reveal. Labels too large to fit are omitted while
markers remain. Independent font coverage is still required for the chosen locale.

Base 0.36.0/runtime org.hackerelite.lua-5.5.1.v36 record the new execution contract.
API 1, Lua 5.5.1/numeric patches and save wire formats remain fixed. No persisted
provider state or session field is added. Older gameplay identities reject read-only;
translation-only changes remain outside gameplay identity. Existing example/fixture
exact base dependencies are updated to 0.36.0.

Desktop expansion still reports unavailable. Mode handoff must retain camera/phase
and define selected VM suspension/lifetime and prepared control replacement; the
current compact/expanded owners cannot share their colliding live IDs. Route
mutation/snapshots, dialling and map audio remain later slices. See
[evidence](evidence/expanded-map.md) and
[provenance](evidence/cpp-expanded-map.md).

## Implemented M11b1c Desktop map handoff

Desktop now routes compact Expand and expanded Close through the same selected
org.hackerelite.base:desktop.navigation instance that owns remote navigation.
Its existing start(string)/request(string,string) -> nil exports and transient
state_schema null remain fixed. Opt-in feature desktop-map-v1 requires
desktop-navigation-v1, behaviors-v1, API 1/Lua 5.5 and exact base 0.37.0.
It grants these additional hosts:

| Host | Arguments | Contract |
| --- | --- | --- |
| set_map | string mode | nil; stage compact or expanded as the invocation's single presentation effect. Live request only; unavailable during start/module evaluation. |
| play_sound | string canonical_resource, number gain | nil; requires set_map already staged in that same live invocation. Finite gain 0..1, stored as float. Existing resource-key validation and bounded sound queue apply. |

set_map cannot share a call with show_message/show_gateway/show_links or another
set_map. At most 16 sound commands may be staged per invocation and 64 may remain
pending. Commands publish only after a successful nil result and prepared mode
handoff, with capacity reserved first. A wrong result, duplicate effect, host/
script/budget/asset failure discards the candidate and its cues. Failure retains
the active map/remote view, reports once through existing action-failed feedback
and cancels navigation without fallback or automatic retry. A new Desktop is
required to recreate a failed navigation owner.

Request events use source map and actions expand/close for the implemented mode
consumers. Default Lua selects expanded/compact and plays sounds/close.wav at 0.25.
A custom navigation provider may suppress by returning nil, redirect the mode,
or choose another canonical resource/gain. A sound-only request is invalid.
Remote page publication collapses an active expanded map in C++ without inventing
a sound. M11b2a/b below implement Save/load/reset/edit, and M11b3a implements disconnect.
M11b3b2 below implements map Connect/current-route completion; quick-link/account
consumers remain future work.

The compact and expanded behavior instances retain their VM locals for the
Desktop lifetime, with only the visible map updating or accepting actions.
Expansion lazily prepares the selected large image. Reopening uses owned caches,
refreshes current host inputs, retains camera and label placement, and clears the
removed status caption. The shared phase and last accepted boundary transfer
between mode-specific cadence rules; hidden time is not reset or caught up.
Presentation queries may run during reentry preparation when inputs change, but
hosts remain unavailable outside activate. The UI layout seed is first-expansion
event time, independent of gameplay RNG.

Local selection clears on expansion; the remote page remains underneath the
large overlay. It is not a modal screen. Links' large-map guards block its own
callbacks while expanded. Session publication revision, agent/gateway checks and
shared modal ownership still apply. Registration replacement retains manager
identity/order and clears stale pointer/highlight/press/tooltip interaction on
successful publication. Pending cues cannot survive session retirement.

Base 0.37.0/runtime org.hackerelite.lua-5.5.1.v37 record the added host contract.
API 1, Lua 5.5.1/numeric patches and checkpoint/session wire formats stay fixed.
No catalog key, persisted provider state or gameplay field is added; map camera,
phase/layout and VM locals remain transient. The Desktop renderer separates queued
preflight work from frame clears for the pinned Metal backend; this changes no
provider API or rule outcome. Older identities reject read-only;
translation-only changes remain outside gameplay identity. At this checkpoint,
replacement examples/fixtures pinned 0.37.0. See [evidence](evidence/map-handoff.md).

## Implemented M11b2a route snapshot

Historical API, retired by [L1d5](#l1d5-c-desktop-expanded-map).

The selected desktop.expanded-map provider can opt into
`desktop-route-snapshot-v1`, which requires desktop-expanded-map-v1. Current
replacements depend on base **0.45.0**, API 1/Lua 5.5. Its three existing exports
and transient state_schema null stay unchanged.

| Host | Arguments | Result and constraints |
| --- | --- | --- |
| save_route | none | nil; stage an independent copy of the live ordered route, including localhost, as savedRoute. Available only during live activate, whether connected or disconnected. |

One optional status(id, ms_per_grapheme) may follow save_route in the same
invocation. It uses the existing provider/dependency catalog grants, glyph/layout
preflight and timing limits. No other effect may accompany it; status before
save_route, duplicate status/snapshot, or a request/zoom alongside the snapshot
rejects the invocation. A typed nil return, fresh session/route/connection and
validated candidate are required before either snapshot or feedback publishes.
Errors discard both, cancel once and use existing action-failed feedback without
retry or default fallback. Preparation, present, advance and hidden/cancelled
owners cannot call save_route.

The default Save handler is:

```lua
host.save_route()
host.status("org.hackerelite.base:map.expanded.connection-saved", 50)
return nil
```

A custom provider can omit the caption, use its own plain catalog ID, suppress
Save with no host call, or redirect another live action to this operation. It
cannot inject addresses or edit the live route through save_route. Caption
reveal continues while paused and uses whole graphemes. English "Connection
saved" is native wording; en-xa is authored. No success sound is added. Omitting
status leaves any existing caption/reveal unchanged.

The snapshot is independent of subsequent route changes. This operation writes
no file; existing checked session-save triggers persist the existing savedRoute
field. No new session field or provider-state schema is introduced. Legacy
request("save", "") remains an intent with an unavailable Desktop consumer;
the default uses only save_route for Save. M11b2b below implements edit/reset/load
and addlink feedback; connection/dialling remain M11b3.

Base 0.38.0/runtime org.hackerelite.lua-5.5.1.v38 record the new host operations.
API 1, Lua/numeric patches and save wire versions stay fixed. Older gameplay
identities reject read-only; catalog-only changes do not change gameplay identity.
At this checkpoint examples/fixtures pinned 0.38.0. See [evidence](evidence/route-snapshot.md)
and [provenance](evidence/cpp-expanded-map.md).

## Implemented M11b2b route edits and loading

Historical API, retired by [L1d5](#l1d5-c-desktop-expanded-map).

A selected desktop.expanded-map provider may declare `desktop-route-edit-v1`,
which requires desktop-expanded-map-v1. Current replacements pin base 0.45.0,
API 1/Lua 5.5; the same three transient exports remain required.

| Host | Arguments | Result and constraints |
| --- | --- | --- |
| route_contains | string address | boolean; read membership of the captured clicked non-localhost address before staging an effect. Available during live activate only. |
| change_route | string operation, string address | nil; stage append/remove/reset/load while disconnected. Append/remove require the clicked address and reject already-present/missing hops respectively. Reset/load require an empty address. |
| play_sound | string canonical_resource, number gain | nil; only after a staged live-route change, finite gain 0..1, stored as float. Save snapshots and standalone status/zoom/requests cannot carry these cues. |

Default location policy is:

```lua
host.change_route(host.route_contains(address) and "remove" or "append", address)
host.play_sound("sounds/addlink.wav", 0.25)
return nil
```

Reset produces localhost. Load copies the captured saved order, with localhost
for an empty snapshot. Both preserve the saved snapshot and emit no default
success caption/cue. Connected location/load uses map.expanded.cannot-modify at
50 ms/grapheme. Cancel resets a disconnected planned route while retaining the
map, or requests Close when connected/localhost-only. M11b3a below implements
disconnection; M11b3b2 adds map connection. Legacy request edit/reset/load
still emits intents; the default uses only change_route for these mutations.

One optional status may follow change_route, just as for save_route. It retains
provider/dependency catalog grants and layout/timing validation. One mutation is
allowed per invocation; request/zoom/another mutation cannot accompany it. Custom
providers may suppress or redirect actions, add their own status/cues or omit
feedback. Arbitrary hop arrays and unrelated addresses are not exposed.

C++ rechecks the session publication, route/connection, clicked input and saved
snapshot for Load. Candidate integrity, selected presentation, controls/layout,
caption and sound capacity prepare before publication. Wrong returns, duplicate
operations, runtime/budget errors and failed preparation discard state/cues and
retain the previous view. Failed providers cancel once without fallback/retry.
Temporary controls capture addresses independently of translated captions and
reused numeric IDs. Surviving controls and localhost targets retain identity.

Each map sound queue allows 16 commands per invocation and 64 pending. Desktop
combines at most 64 navigation and 64 map commands; its caller drains after each
event/update. Cancellation, failure, hidden delivery and reopening discard stale
map cues. Frontend executes accepted commands through its existing shared output.
Unavailable sample feedback skips playback after mutation; invalid host keys/gain
or queue overflow reject before publication. There is no retail audio in a pack.

Base 0.39.0/runtime org.hackerelite.lua-5.5.1.v39 record the added hosts. API 1,
Lua/numeric patches, wire formats and session/provider schemas stay fixed. No new
catalog key is added. Older gameplay identities reject read-only, while catalog-
only changes remain compatible. See [evidence](evidence/route-edits.md) and
[provenance](evidence/cpp-expanded-map.md).

## Implemented M11b3a map disconnection

A selected desktop.navigation replacement may declare `desktop-disconnect-v1`,
which requires desktop-navigation-v1. Current replacements pin base **0.45.0**.
Existing start/request exports and map/disconnect and gateway/continue intents
remain unchanged. The feature adds:

```lua
host.disconnect(title_id, subtitle_id, message_id, ok_id, tooltip_id, duration_ms) -- nil
```

All five strings are qualified catalog IDs resolved through the selected provider;
the nonempty message and full localized layout/drawing prepare before publication.
Duration is an integer in 1..2^31-1 ms. The call requires a live connected session
inside request, cannot run at startup and stages the invocation's single effect.
A second effect, wrong export result, invalid key/layout/duration, script error or
budget failure discards preparation. show_gateway's three existing page kinds do
not provide a bypass for disconnected. play_sound still requires a staged map-mode
change and cannot accompany this host.

The default selects existing desktop.gateway.blank/ok, new
`org.hackerelite.base:desktop.gateway.disconnected.body` and
`org.hackerelite.base:desktop.gateway.disconnected.tooltip`, and 2000 ms. English
body is Connection terminated by Gateway; tooltip is Click to close this screen.
Default Lua handles subsequent gateway/continue by showing Links. A custom
provider can supply its own notice, redirect or suppress the original request
through the same public hosts. It must handle acknowledgement explicitly; errors
never fall back to the base rule.

Accepted disconnect sets connected=false, resets live route to localhost and
refreshes HUD location immediately without another clock tick. It retains the
saved route and all other session identity/clock/RNG fields. C++ prepares the
notice controls and selected expanded-map present/layout before publication;
failed preparation retains old state, registrations and map mode. Expanded mode
survives the notice with its camera/phase/VM, then normal remote acknowledgement
collapses it silently. Reveal progresses on real UI time, including pause, through
whole graphemes. Return/keypad Enter acknowledges only when unpaused; mouse OK
works while paused. There is no additional disconnect cue or profile write.

Base 0.40.0/runtime org.hackerelite.lua-5.5.1.v40 change gameplay identity; prior
records reject read-only. API 1, Lua/numeric patches, save wire formats and provider
state declarations remain unchanged. Catalog-only changes remain compatible.
M11b3b2 below adds normal map connection. Native log/security/trace/LAN/account-
revocation work remains unsupported. Tests seed a valid authored connected state
and check custom replacement separately. See [evidence](evidence/desktop-disconnect.md).

## Implemented M11b3b1 gameplay dialler

Historical API, retired by [L1d6](#l1d6-c-desktop-dialler).

The prepared [DesktopDialler](../src/ui/desktop_dialler.h) activates
`org.hackerelite.base:desktop.dialler` through
ContentSet. Replacements pin current base **0.45.0**, declare desktop-dialler-v1
(which requires behaviors-v1), and use state_schema null. Exactly two exports are
required: start(string number) -> nil and advance(integer now_ms) -> nil. Protocol
input is at most 63 printable ASCII bytes, including an empty string. It is not
localized display text. The caller supplies uint32 UI milliseconds and gates
advance while simulation is paused. Use one monotonic wrapping UI clock; elapsed
full wraps cannot be inferred.

| Host | Result and constraints |
| --- | --- |
| show(x,y) | nil; start only, exactly once, integer origin 10..4096. Prepares the shared native keypad images. |
| display(prefix,digit) | nil; visible keypad, printable ASCII prefix up to 63 bytes, integer digit 1..9. One display or completion per invocation. |
| complete() | nil; one display or completion per invocation. Publishes one completion intent without removing controls. |
| cache_sound(resource) | nil; start only, canonical Resources key. |
| play_sound(resource,gain) | nil; after that invocation's display, canonical Resources key and finite gain 0..1. |

For example, a replacement can finish the keypad immediately:

```lua
return {
    start = function() host.show(100, 100); host.complete(); return nil end,
    advance = function() error("must not advance") end
}
```

Declare this as local behavior dialler with the exports above and an explicit
replacement of org.hackerelite.base:desktop.dialler. The instant
[authoring fixture](../tests/desktop_dialler.py) checks this path; completion does
not itself connect a host.

Start must show the keypad; it may also display or immediately complete. Default
Lua caches digits 1..9, shows at (100,100), and begins its time boundary at zero.
Each eligible advance has elapsed >109 ms, scans to one byte 1..9, reveals its
prefix/highlight and requests the matching quarter-gain digit WAV. Other bytes,
including zero, are skipped. Completion occurs on a subsequent eligible update;
a trailing invalid run uses its own update before completion. No catch-up, ringout,
pickup or acknowledgement stage is added. uint32 elapsed wrap follows the source
adapter; fractional native timing/overflow is not claimed.

Successful typed nil returns precede presentation/command publication. The standard
queue bounds are 16 commands per invocation and 64 pending. Failure discards the
attempt, freezes accepted presentation, cancels the VM and clears undrained cues;
there is no automatic retry or base fallback. Foreign registration conflicts reject
construction without changing siblings. Cancellation/retirement removes only owned
controls and discards completion. Completion retains controls until the caller
finishes routing, then retires the owner. Delivery rechecks ownership and discards
the intent if controls disappeared. It cannot replay on another update.

This component is integrated by M11b3b2 below, including normal map Connect,
connection publication, replacement and frontend sound delivery. No new string/session/
provider-state schema is added. Base 0.41.0/runtime org.hackerelite.lua-5.5.1.v41
record the new surface; API 1, Lua/numeric patches and wire versions remain.
Older gameplay identities reject read-only; translation-only edits stay compatible.
See [evidence](evidence/desktop-dialler.md) and
[provenance](evidence/cpp-desktop-dialler.md).

## Implemented M11b3b2 live map connection

Current replacements pin base **0.45.0**. The existing desktop.navigation
start(string)/request(string,string) -> nil exports and transient schema remain.
`desktop-connection-v1` requires desktop-navigation-v1 and adds these hosts:

| Host | Result and constraints |
| --- | --- |
| destination() | gateway, public-server or unavailable from the current last hop and engine capabilities; live exported call, not startup. This does not claim that unsupported native hosts cannot connect. |
| dial_map() | nil; live disconnected supported route. One staged effect; preserves hops and old remote, prepares/replaces the selected keypad, collapses expanded mode silently. |
| connect_route(page) | nil; only during a delivered dialler completion. Links requires localhost; about/menu/membership requires the public server. Uses/rechecks the current live route. |
| show_public(page) | nil; connected public server, page about/menu/membership. Prepares a remote replacement and collapses expanded mode silently. |

Page values and event names are semantic protocol IDs. They are independent of
catalog captions. Native/default request policy is:

- map/connect queries destination, reports unavailable or requests dial_map.
- connection/complete queries again, then chooses Links for gateway or About for
  the public server. An unsupported new last hop retains the current remote/route.
- public-server/about, menu and membership request that page. Registration reports
  the explicit standalone boundary rather than creating another agent.

Public-server page requests use source public-server. Existing requests and export
shapes remain unchanged; the engine delivers the new connection/complete event
while the completed keypad is still owned. It bypasses input-modal gating so a
pending connection can finish underneath a Desktop-owned error. Pause still gates
progression and completion delivery. Public reveal/movement uses independent UI
time; Return is pause-gated, mouse controls are not.

Default Lua owns root-page choice and these new catalog IDs:
`desktop.destination.unavailable.title`, `.body`, and
`desktop.public.registration.unavailable.title`, `.body`, qualified by
org.hackerelite.base. Their wording is an authored implementation boundary, not
new retail text. The existing public catalogs/providers are reused.

The selected onboarding.public-server-about/menu/membership providers also serve
Desktop. Embedded providers declare `desktop-public-server-v1` (requires
behaviors-v1), their existing page feature, and state_schema null. Start must
produce one valid present effect; silence, messages, navigation, bad results or
errors reject preparation without publishing shared UI. Runtime bindings remain
the same. Standalone onboarding retains its Return control; embedded presentation
omits it and borrows Desktop's manager/dialogs, which must outlive the page.
Page-owned dialogs cancel with their page, while unrelated Desktop errors survive.
No shared input or overlays dispatch twice. Accepted menu CPU images cache for the Desktop lifetime.

Custom navigation may suppress/redirect the dial, choose another supported public
root, suppress completion or redial. Custom diallers retain their own cadence/cues;
their prefix cannot choose a gameplay address. Only validated current-route
connection publication changes connected. A successful typed nil result precedes
candidate/page/registration preparation and publication. Errors discard attempts
without base fallback; navigation failure cancels pending dialling. A failed keypad
owner reports once and retires without automatically retrying. Ordinary remote
page replacement keeps pending dialling; successful logoff/destruction cancels it,
while failed logoff retains it.

Frontend drains navigation/map/dialler queues through shared playback, at most
192 commands combined. Each owner keeps its 16-per-invocation/64-pending limits.
Default connect/callback adds no close, ringout or pickup cue beyond digit playback
and ordinary shared press feedback. No persistent field/schema, wire change or
immediate save is added. Base 0.42.0/runtime org.hackerelite.lua-5.5.1.v42 record the
new hosts and embedded bindings; API 1, Lua/numeric patches and dependencies remain.
Older gameplay identities reject read-only; catalog-only changes stay compatible.

Quick-link routing is implemented below; account routing and native world/remote
effects remain unsupported.
Default native-backed checks and deliberate custom root/suppression/redial cases
are separate in the [authoring fixtures](../tests/desktop_connection.py). See
[evidence](evidence/desktop-connection.md).

## Implemented M11b3c quick-link connection

Current replacements pin base **0.45.0**. Feature `desktop-quick-link-v1` requires
`desktop-connection-v1`, including its desktop-navigation-v1 prerequisite. Existing
transient start(string)/request(string,string) -> nil exports remain unchanged.
The engine retains the validated LinkRequest for the links/connect invocation.

| Host | Result and constraints |
| --- | --- |
| link_address() | string; only during delivered links/connect or connection/quick-complete. The released row is checked by index/address; completion returns the pending original target independently of the current Links list. |
| link_destination(address) | gateway, public-server or unavailable; live exported call, not startup. Queries known engine capability without changing route/state. |
| dial_link(address) | nil; one staged effect. Requires the released/completing address and supported capability. Can start while connected. Rechecks identity, prepares a fresh keypad and reset candidate, then publishes disconnected localhost/header/caption while retaining the old remote. |
| connect_link(page) | nil; only during quick-link completion. Prepares a reset route plus the retained target once, validates it, then publishes Links for localhost or about/menu/membership for the public server. |

Default links/connect queries its address/capability and requests dial_link, or
shows the existing destination-unavailable message. Default connection/quick-complete
queries again, then chooses Links or About. Its target never comes from the keypad
caption or edited route. The existing connection/complete event and connect_route
remain map-only; connect_route and connect_link reject the other pending mode.

Custom providers can suppress, provide feedback, choose another supported public
root or redial the same completing link. A different released/completing address
passed to dial_link rejects. Quick/map replacement uses one keypad owner and sets
its own mode/target. Selected Lua errors or bad results do not invoke base policy.
Unsupported rows report unavailable before reset/replacement; preparation errors
retain the prior model/page but cancel uncertain navigation/pending work. Accepted
start resets remain if a later completion fails. Ordinary page changes retain the
pending dial; checked logoff, pause and cancellation reuse the preceding contracts.

No catalog key, persistent field/schema, save wire change or immediate write is
added. Existing destination-unavailable IDs retain their authored provenance.
Base 0.43.0/runtime org.hackerelite.lua-5.5.1.v43 record the new hosts and scopes;
API 1, Lua/numeric patches and dependencies remain. Older gameplay identities reject
read-only; catalog-only changes remain compatible. Account routing and native world
side effects remain unsupported. See [evidence](evidence/quick-link.md),
[provenance](evidence/quick-link.md) and the
[custom fixtures](../tests/desktop_quick_link.py).

## Implementation checkpoints

| Stage | Work and acceptance |
| --- | --- |
| Before M4 | This contract selects default-pack ownership, IDs, replacement, text ownership and save separation. Runtime support remains unimplemented. |
| M4 | Complete locally for catalog/Unicode contracts and the static login preview: native English reference, expanded LTR pseudo/custom text, explicit fallback fonts, hard-line composition and themed replacements for English panel art. Whole-language/input/timing and other platform execution remain unverified. |
| M5 | M5a supplies bounded execution. M5b1 adds declared source candidates and local digests; M5b2 resolves providers, fingerprints gameplay selections and activates typed instances. M5c2 runs/replaces native help through the UI with timing/failure checks; M5c3 supplies the shared message-box response/teardown mechanism. |
| M8 | Onboarding, first-time preferences and supported restart are accepted locally by the linked audit. Audio/platform gates remain separate; extend mission APIs only when their mechanics land. |
| M9 | Complete candidates, compatible storage and prepared ownership are implemented through M9c1; M9c2b connects frontend publication and real boot. Compatible selected/connected restoration and selected no-event clock are implemented through M7c3a/M9d. M11a3c/M9c2c add desktop composition and checked completion/logoff; M7c3b adds compatible booted restoration; autosave and checked shutdown complete through M9e1/e2. Local source-model acceptance is recorded by the linked audit; provider-state transport/conversion and full event simulation remain unsupported. |
| M14 | Exercise installed base/custom packs, portability, notices and distribution validation. Record actual results; broad mission gameplay remains later work. |

Keep this contract current when each slice lands. Add a tested authoring example
once the API exists; until then, describe examples as designs. Add tests for
observable resolution, lifecycle and compatibility contracts, not documentation
wording or trivial manifest accessors.

## Implemented M11b3d1 financial local pane

Historical Finance provider API, retired by [L1d14](#l1d14-c-finance-pane).
Desktop local/account navigation remains pending retirement.

Current replacements depend on base **0.45.0**. `desktop-local-v1` requires
`desktop-navigation-v1`; `desktop-finance-v1` requires `behaviors-v1` and
`messageformat-v1`. Resolve and activate providers through ContentSet, including
the base provider. No private base-only UI or fallback rule exists.

Navigation adds `set_local(page: string) -> nil`, live requests only, page finance,
hardware or none. M12a1b below documents the hardware extension. It stages one
local selection. Existing `play_sound(resource, gain)` is
available with either desktop-map-v1 or desktop-local-v1 and requires a staged
map/local change in the same live invocation. It uses existing canonical paths,
finite gain 0..1 and bounded post-publication commands. Start/preparation cannot
play sound. Failed calls or failed UI preparation discard both selection and cues.

Default toolbar/finance opens finance; toolbar/none and finance/close select none
and request close.wav at 0.25 gain. Finance/account now uses the account dial described below. Opening finance preserves the remote and expanded
map. Expansion closes the pane with the existing map cue. Remote replacement and
pending dialling preserve it. Closing a pane never cancels its sibling dialler.

`org.hackerelite.base:desktop.finance` has null state_schema and exactly these
exports: `start() -> nil`, `advance(now_ms: integer) -> nil`, and
`activate(action: string) -> nil`. Actions are close and account. The owner borrows
Desktop's session, controls/dialogs and fonts, all of which must outlive it.
Advance is delivered once per positive-speed Desktop update, using unscaled UI
milliseconds. Every invocation sees one copied current account snapshot.

| Finance host | Contract |
| --- | --- |
| present(title, close_tooltip, heading_number, heading_bank, heading_balance, loading, account_tooltip: string) -> nil | Start only; seven qualified plain catalog IDs. Exactly one valid presentation is required. Text/font/tooltips are prepared before registrations publish. |
| balance() -> integer | Advance only; read the captured signed 32-bit balance, without mutating state. |
| update(total, number, bank, amount, delta: string, change: integer) -> nil | Advance only; prepare a replacement view. First four IDs format typed snapshot fields. An empty delta ID suppresses that column. Otherwise format change with the selected delta ID. |
| request(action: string) -> nil | Activate only; close/account intent for selected Desktop navigation. No direct bank/session mutation. |
| show_message(title, body: string) -> nil | Advance/activate only; scoped plain catalog selections, delivered after successful return. |

The formatter argument contracts are `balance: integer` for total/amount,
`number: integer`, `bank: string`, and `change: integer` for delta. Semantic keys
under `org.hackerelite.base:desktop.finance.` are title, close.tooltip,
heading.number/bank/balance, loading, account.tooltip, total,
account.number/bank/balance and delta.positive/negative. Native strings/context
are recorded in [provenance](evidence/cpp-finance-pane.md).
Custom providers can own all keys or explicitly request accessible base IDs;
missing custom text never selects an unrelated default.

There is one effect per invocation. Reads may accompany an update; conflicting
page/request/message effects reject. Typed nil must succeed before publication.
Runtime errors cancel once, keep the accepted view, discard pending requests and
show scoped action-failed feedback. They never resume default policy. Independent
toolbar navigation can close a failed pane. Retirement removes only owned
registrations and dialogs. A foreign control conflict rejects preparation without
removing that control. Silent runtime calls suppress polling/actions; a silent
start rejects because it cannot supply a valid initial pane.

Default Lua polls immediately, then strictly after five integral seconds,
remembers previous balance, suppresses the -1 sentinel/equal delta and emulates
native signed 32-bit subtraction. Translated/custom initial loading remains a
whole message. Captions are diagnostic presentation, never account/state identity.
Custom rules can alter cadence/patterns/actions within the read-only host contract.

Base 0.44.0/runtime org.hackerelite.lua-5.5.1.v44 record the new hosts, scopes and
behavior. API 1, Lua 5.5.1/numeric patches, save wire formats and session fields
remain unchanged. Older gameplay identities reject read-only. Catalog-only edits
remain compatible. No persisted pane/Lua state, extra accounts, transactions or
interest are implemented. Account dial and the bank menu are implemented below. See [evidence](evidence/finance.md) and
[custom fixtures](../tests/finance.py).

## Implemented M11b3d2 account dial and bank menu

The menu provider described here is historical and retired by
[L1d15](#l1d15-c-bank-menu). Desktop account navigation remains pending retirement.

Current replacements pin base **0.45.0**. desktop-account-v1 requires
desktop-connection-v1; desktop-bank-menu-v1 requires behaviors-v1 and
messageformat-v1. Default and custom providers activate through ContentSet.

The existing desktop.navigation exports remain start(string)/request(string,string)
-> nil, transient. Account bindings are live exported calls only:

| Host | Contract |
| --- | --- |
| account_available() -> boolean | Current modeled account has a supported host distinct from physical localhost. During account completion its retained agent/bank/number must still match. This query is capability discovery, not an authentication grant. |
| dial_account() -> nil | Stage reset/disconnected feedback and the current account's bank/number/agent identity with the shared keypad. Old remote/local owners survive pending dial. A later failure discards the attempt before publication. |
| connect_account(page: string) -> nil | Account-mode completion only; page menu. Recheck retained identity, reset again to localhost plus bank and prepare menu/headers/controls before publishing connected state and a transient one-account grant. |
| bank_available() -> boolean | True only with the installed bank page, accepted grant, unchanged identity and live connected bank route. A saved connected route alone never grants access. |

Default finance/account invokes dial_account after the availability check.
Engine delivery connection/account-complete invokes connect_account(menu).
Map/Link/Account completions have distinct guards; neither bank address nor
account number comes from a translated caption. Route edits cannot change the
retained bank target. Closing finance preserves pending dial, while failed
navigation cancels it without fallback. Pause gates progression/completion;
accepted bank remote publication collapses expanded mode while preserving local.
Account dial itself keeps an expanded map visible and refreshes its reset state.

`org.hackerelite.base:desktop.bank-menu` has null state_schema and exactly
`start() -> nil` and `activate(action: string) -> nil`. It borrows Desktop's
single button manager/dialogs, fonts/content and selected resources, which must
outlive it. It uses the existing shared menu images and remote text renderer.

| Bank menu host | Contract |
| --- | --- |
| present(title, subtitle: string) -> nil | Start only, once. Begin a staged page. Title is formatted with bank:string resolved from the current bank's producer-owned SessionText company; subtitle is a plain qualified ID. |
| option(action, caption, tooltip: string, duration: integer) -> nil | Start only after present. Append a unique action row; duration 0..INT32_MAX, clamped to at least one millisecond. All five known actions must be declared before successful start returns. |
| request(action: string) -> nil | Activate only; one pending intent for selected desktop.navigation. Known actions are account, statement, transfer, loans, done. |
| show_message(title, body: string) -> nil | Activate only; one scoped plain-catalog message instead of a request. |

One presentation effect comprises present plus its five options; no partial page
publishes. The selected module owns row order and duration. Default order matches
the action list above, with 200/400/600/800/1000 ms movement. Both icon and text
bind the semantic action. UI time advances movement independently of pause;
Return/Escape have no assigned bank-menu action. Runtime errors retain the last
accepted page, cancel once, discard attempted requests and show scoped failure
feedback. Silent actions suppress default policy; silent/partial starts reject.
Foreign controls are preserved on failed preparation. Bank-origin navigation
messages also belong to that page; pending completion can retire them beneath
the new page. Desktop-owned failures keep their independent lifetime. Retirement
removes only owned controls/dialogs, including during gateway/Links replacement.

Default bank/action uses bank_available and selected unavailable-page feedback.
All five destinations currently remain on the menu; account overview follows in
M11b3d3. The other pages, arbitrary bank login and account mutation remain unsupported.
A custom provider can replace strings, row order/durations, action intents or
suppress them through this same bounded API. It cannot assign credentials or
claim authentication without an accepted current-account callback.

New keys under org.hackerelite.base:desktop.bank.menu. are title, subtitle and
account/statement/transfer/loans/done.label/.tooltip. Title has typed bank:string;
all others are plain. desktop.bank.unavailable.title/.body are authored engine
boundary text. Company, control IDs, page/action IDs and resource names remain
independent of translations. [Provenance](evidence/cpp-bank-menu.md)
maps native use sites and contextualized keys.

Base 0.45.0/runtime org.hackerelite.lua-5.5.1.v45 record these bindings and the
explicit dial modes. No new persistent field, script schema, immediate write or
wire version is added; API 1 and Lua/numeric patches stay fixed. Old gameplay
identities reject read-only. Catalog-only compatibility is unchanged. The transient
grant models only the source's current account; native RecordBank/security/world
simulation remains unsupported. See [evidence](evidence/bank-menu.md) and
[custom fixtures](../tests/bank.py).

## Implemented M11b3d3 account overview

Historical mixed API, retired by [L2a](#l2a-bank-loan-terms-and-c-account-view).

Current replacement examples pin base **0.46.0**. desktop-bank-pages-v1 requires
desktop-account-v1. desktop-bank-account-v1 requires behaviors-v1 and
messageformat-v1. Both default and custom providers activate through ContentSet.

The navigation grant adds show_bank(page:string) -> nil in an active live call,
with one effect, no pending completion and a valid current-account grant. Pages
are account/menu. Default bank/account opens overview; bank/menu returns to its
management menu. Preparation validates the same agent/bank/number and connected
route. Errors cannot publish partial controls, revoke accepted access or alter
route/local state. Ordinary bank entry, other destinations and mutation remain
unsupported. A saved connected route cannot authorize this host.

`org.hackerelite.base:desktop.bank-account` has null state_schema and exactly
start() -> nil, advance(now:integer) -> nil and activate(action:string) -> nil.
The host captures human owner/number at creation and snapshots balance/loan for
each call. Desktop supplies unsigned UI milliseconds, gates later polling/input
on positive speed and services shared controls/dialogs once.

| Account host | Contract |
| --- | --- |
| present(title,subtitle,owner,number,close,close_tooltip,loading:string) -> nil | Start only, once. Qualified patterns have bank:string, owner:string and number:integer respectively. Company text comes from the bank's producer-owned SessionText. Remaining IDs are plain. Loading initially fills balance/loan; APR starts empty. |
| field(field,label,tooltip:string) -> nil | Start only after present. Declare each unique field owner/number/balance/loan exactly once; plain IDs. Fields retain fixed source geometry, independent of translated captions. |
| balance()/loan() -> integer | Advance only. Read signed 32-bit values from this call's snapshot. No account writes. |
| update(balance,loan,apr:string,rate:integer) -> nil | Advance only, one effect. Format all three patterns with balance:integer, loan:integer and rate:integer and stage one replacement. Rate is a whole percent chosen by Lua, without implicit division. |
| request(destination:string) -> nil | Activate only, one effect. Destination menu emits a navigation intent. OK and Escape both deliver action close. |
| show_message(title,body:string) -> nil | Advance/Activate only, one effect, plain IDs. Messages belong to the page. During initial preparation a message rejects the page rather than publishing a dialog before acceptance. |

Start must stage a complete presentation/four fields. The owner invokes the first
advance immediately before registration. Failure in either call rejects the
whole candidate. Silent later polls/actions suppress default policy. Runtime
errors retain accepted text, cancel once, discard attempted intents and report
scoped failure. Cancellation removes only owned controls/dialogs; foreign
registrations survive rollback. Page change reactivates the selected provider.

Default first poll is immediate, later unsigned whole-second differences must
exceed five. Loan <=3000/<=7000/<=10000/greater yields 20/40/70/100 percent.
No interest accrual is performed. The source uptime adaptation, UI tick wrap and
native epoch distinction are documented in [evidence](evidence/bank-account.md).
Custom rules may alter cadence, APR and patterns, or suppress menu return within
these read-only operations. Tests use a deliberate 17% custom APR independently
of native/default comparisons. Actions cannot assign account credentials/grants.

Eighteen new contextualized keys under desktop.bank.account. are title/subtitle,
owner/number/balance/loan/apr, loading, close/close.tooltip, and
owner/number/balance/loan.label/.tooltip. Typed signatures above are mandatory.
Base English uses ungrouped decimal values and ({rate}% apr) presentation, without
currency suffixes for balance/loan. Protocol number, button IDs and page IDs stay
independent of translations. English/en-xa and custom catalogs are checked;
this does not establish whole-language or RTL coverage.

Base 0.46.0/runtime org.hackerelite.lua-5.5.1.v46 record the new hosts/behavior.
API 1, Lua/numeric patches, dependencies, persisted fields, schemas and wire
formats remain fixed. Earlier gameplay identities reject unchanged; catalog-only
compatibility remains. See [provenance](evidence/bank-loan-terms.md)
and [custom fixtures](../tests/bank_account.py).

## M11b4a scrollbar prerequisite

The C++ ScrollBar/ScrollBarView mechanism is prepared for live Links filtering and
scrolling in M11b4b. It owns no game rule, Lua exports or catalog namespace. The
caller supplies preloaded shared images and tooltip text already resolved through
its selected catalog provider. Control identities never become translated text.
List/filter decisions and row publication remain for that consumer's pack contract;
the current live Links threshold rejection is unchanged.

Base 0.46.0/runtime org.hackerelite.lua-5.5.1.v46, API 1, scripts/catalogs and save
contracts remain unchanged. [Evidence](evidence/scroll-bar.md) separates native
scroll mechanics from source setter/empty-list and SDL ownership adaptations.

## Implemented M11b4b2 Links filtering and scrolling

Historical mixed API, retired by [L2b](#l2b-link-permission-and-c-links-view).

Base **0.47.0**, runtime **org.hackerelite.lua-5.5.1.v47** extend
org.hackerelite.base:desktop.links. Require desktop-links-filter-v1 in addition to
desktop-links-v1 and behaviors-v1; the loader rejects the filter feature without
the Links feature. API 1 and Lua 5.5 remain unchanged. Declare exactly these
exports with state_schema null:

| Export | Contract |
| --- | --- |
| activate(action:string,address:string,display:integer) -> nil | Existing connect/remove/display requests for the clicked saved address. The visible row number is not passed as a saved index. Existing hosts and one-effect rules remain. |
| filter(pattern:string) -> nil | Explicit Filter button or Return request. Stage apply_filter to apply; return explicit nil without an effect to suppress. The caption is UTF-8 input data, not a catalog ID. |
| matches(name:string,pattern:string) -> boolean | Test each full producer-localized computer name in saved order. No host operation is permitted. Return an actual boolean without coercion. VM locals remain transient; custom stateful matching is an intentional difference. |

The new host apply_filter() -> nil is legal only during filter and stages at most
one effect. Row hosts are legal only during activate, and every host is forbidden
during matches or module activation. A successful explicit nil authorizes the
staged request; duplicate effects, wrong phases/results, errors, exhausted budgets
and cancellation publish no attempted filter or saved-list mutation. No fallback
or automatic retry runs after provider failure. Recreate the page to obtain a new
instance. The typed caption remains separate from the last accepted filter.

Initial preparation calls matches with an empty pattern. Explicit application
matches the current caption; deletion after an accepted remove matches first
with empty text and then the current typed caption, including unapplied edits.
Those refreshes do not call filter. An external saved-list change matches the
last accepted pattern. Ordinary frame updates and scrolling reuse the filtered
addresses and do not rerun matching. Each invocation has the provider's ordinary
instruction/heap/cancellation limits. A failing candidate list preserves the prior
rows and session; the failed instance is canceled. Empty/large input is still
subject to those limits and the existing 65536-byte text bound.

Default filter requests apply unconditionally. Default matches returns true for
empty text, folds bytes A-Z only, and checks a literal substring of the full name.
It does not match addresses, expand wildcards or use Unicode case folding. The
implementation uses byte/sub/table operations so the existing Lua pattern-library
restrictions and instruction accounting remain intact. Custom providers can
suppress, replace the predicate or change row action policy through this same API.
The authored tests separately check those extension outcomes against default
native behavior. Address identity/range/known-host checks remain C++ invariants.

C++ owns viewport geometry, ordered address storage, shaping, the shared editor
and scrollbar. At full count >= row capacity, it creates controls and keeps them
until the page retires, even after shrinking below the threshold. Row offset and
thumb index are intentionally separate. Applying resets the row offset; a thumb
clamp can change it. Deletion restores the prior offset after both refreshes while
retaining the clamped thumb. These are transient view semantics, not save fields.

New base catalog IDs are links.header.address.label/tooltip,
links.header.name.label/tooltip, links.filter.label/tooltip and
links.filter.input.tooltip. Translation contributions use the normal namespace,
locale/fallback and explicit replacement contracts. Host names keep their original
SessionText producer authority. New catalogs do not rename controls or addresses,
and catalog-only contributions leave gameplay identity unchanged.

Base/runtime v47 change gameplay identity; old v46 records require explicit
migration and must not be stamped with the new selection. Persisted fields,
schema/wire versions and API 1 are unchanged. Filters/offsets/VM locals are not
serialized. Other list types, expired hosts and adding saved links remain separate.
See [evidence](evidence/links-filter.md) and
[provenance](evidence/world-link-policy.md).

## Implemented M12a1b hardware inspection

Historical API, retired by [L1d8](#l1d8-c-hardware-pane).

Base 0.48.0/runtime org.hackerelite.lua-5.5.1.v48 add
`org.hackerelite.base:desktop.hardware`. Replacements declare desktop-hardware-v1,
behaviors-v1, catalogs-v1 and messageformat-v1, API 1/Lua 5.5, and exact base
0.48.0. The hardware feature requires behaviors-v1 and messageformat-v1.
Use null state_schema and exactly `start() -> nil`, `activate(action: string) -> nil`.
Actions are close/layout. No advance export or persistent provider state is added.

The C++ owner captures installed CPU speeds, modem/memory and ordered saved labels
on entry, borrowing the selected gateway definition for its bandwidth limit.
Its ICU data, session, definition, content, fonts and shared controls/dialogs must
outlive it. Default Lua sums CPUs, caps modem by definition bandwidth and assembles lists
in saved order. Empty devices use None, empty upgrades use None plus newline;
nonempty lists append a newline after each label. Saved labels remain verbatim;
native item identity/HUD bitfield conversion remains outside this adapter.

| Host | Contract |
| --- | --- |
| present(title, close_tooltip, hardware_heading, upgrade_heading, layout_label, layout_tooltip: string) -> nil | Start only. Six provider-authorized plain catalog IDs. Exactly one presentation is required before caption hosts. |
| value(field: string) -> integer | Start only. Raw snapshot fields cpu-count, modem, memory, device-count, upgrade-count, or selected-definition bandwidth-limit. |
| cpu(index: integer) -> integer | Start only. Raw saved CPU speed at a checked 1-based index. |
| item(kind: string, index: integer) -> string | Start only. Saved label from devices or upgrades at a checked 1-based index. |
| text(id: string) -> string | Start only. Provider-authorized plain catalog text, used by the default empty-list rule. |
| stat(slot, id: string, value, rate, duration: integer) -> nil | Start only. Slot cpu/bandwidth/memory formats id with the corresponding named integer argument speed/bandwidth/memory. Exactly once per slot. |
| list(slot, id, items: string, rate, duration: integer) -> nil | Start only. Slot devices/upgrades formats id with named string items. Exactly once per slot. |
| request(action: string) -> nil | Activate only. At most one checked close/layout intent. Publishes only after a successful typed return and owner check. |

Start must supply the presentation and all five captions. Each caption supplies
exactly one positive rate or duration; the other is zero. Rate is milliseconds per
Unicode grapheme in the fully formatted text; duration is fixed milliseconds.
Both are bounded below 2^31 and the computed duration must fit that bound. An empty
formatted target gives the shared CaptionReveal minimum of 1 ms. Default stat and
upgrade rate is 50; devices use fixed duration 1000. This preserves native ASCII
timing and extends it to complete graphemes. All targets/fonts/tooltips prepare
before controls publish. Animation uses the wrapping UI clock even during game
pause. It does not reread saved hardware until a new pane is created.

The base declaration uses the standard 8 MiB heap and 100000-instruction budget,
with 1024 host calls per invocation to cover the existing 32 CPU and two 256-label
model limits. Replacements inherit only their own declared budgets; the engine
does not silently increase a custom budget. New strings under
org.hackerelite.base:desktop.hardware. have semantic IDs title, close.tooltip,
heading.hardware/upgrades, cpu/bandwidth/memory, devices, upgrades, none, layout,
layout.tooltip and layout.unavailable.title/body. Typed patterns and their named
arguments remain independent of control/action IDs and resource paths.

Host calls are unavailable during module evaluation and outside their specified
export. Duplicate presentation/captions/requests, malformed timing, wrong types,
missing text and budget errors reject. A failed start leaves the previous local
pane intact through Desktop's existing navigation failure path. Runtime failure
cancels once, preserves displayed captions, discards pending intents and reports
an owned action-failed dialog. It never executes a default provider. An activation
may return nil without a request to suppress the action. Prefix preparation is
batched before publication; cancellation/retirement cannot update new controls
that reuse an old ID.

The existing desktop-local-v1 navigation host now accepts set_local(hardware) as
well as finance/none. Default toolbar hardware opens it; repeated selection or
hardware/close selects none with quarter-gain close.wav after publication. Opening
preserves remote/expanded-map/dialler siblings. Map expansion retires the pane.
Hardware/layout now opens the separate M12a2 overlay below. Custom navigation may
suppress these requests. Defaults use the same lookup and activation path as
custom packs.

No saved fields, state schema or wire versions change. The new selected behavior,
base version and runtime contract change gameplay identity; v47 records require
their old execution/content contract and are not converted here. Translation-only
changes retain the new gameplay digest. [Evidence](evidence/hardware-pane.md),
[source comparison](source-revisions/2026-11-06-hardware-pane.json) and
[provenance](evidence/cpp-hardware-pane.md) record
native/source/extension boundaries and the default-versus-custom checks.

## Implemented M12a2 gateway layout

Historical API, retired by [L1d7](#l1d7-c-desktop-gateway-layout).

Base 0.49.0/runtime org.hackerelite.lua-5.5.1.v49 add selected
`org.hackerelite.base:desktop.gateway-layout`. Replacements declare
desktop-gateway-layout-v1, behaviors-v1, catalogs-v1 and messageformat-v1, API 1,
Lua 5.5 and exact base 0.49.0. The layout feature requires behaviors-v1 and
messageformat-v1. Use null state_schema and exactly `start() -> nil` and
`activate(action: string) -> nil`. The only action is close. There is no advance
export or saved provider state.

The owner captures gateway hardware on entry and borrows its exact definition.
Renderer, content, fonts, controls/dialogs, session and definition outlive it.
The ICU runtime handle is retained by value. C++ owns bounded geometry and image
selection; Lua chooses occupancy and all tooltip IDs/arguments.

| Host | Contract |
| --- | --- |
| present(title: string) -> nil | Start only, once before place. Provider-authorized plain catalog ID. |
| count(kind: string) -> integer | Start only. Definition slot count for cpu/memory/security; modem/power each return 1. |
| value(field: string) -> integer | Start only. Snapshot cpu-count, security-count, memory, modem, or definition bandwidth-limit. |
| cpu(index: integer) -> integer | Start only. Raw installed speed, checked 1-based index. |
| security(index: integer) -> string | Start only. Raw saved label, checked 1-based index. |
| place(kind: string, index: integer, filled: boolean, tooltip: string, number: integer, label: string) -> nil | Start only. Exactly once per definition slot, checked 1-based index. Geometry remains host-owned. |
| request_close() -> nil | Activate only, at most once. Publishes after a successful typed return and live-owner check. |

Place formats filled cpu/modem tooltips with named integer speed/bandwidth, filled
security with named string label, and all others as plain text. Unused number
must be zero and unused label empty. IDs use provider-authorized lookup/format;
tooltips validate before publication. Start requires the title and every slot.
Default Lua fills the first installed-count CPU/security slots and the first
memory // 8 memory slots, and always fills modem/power. It caps displayed modem bandwidth by
the definition. No host mutates hardware or responds to slot releases.

The base declaration has an 8 MiB heap, 100000 instructions and 4096 host calls
per invocation, covering the parser's maximum 64 CPU, 1024 memory, 64 security
and two fixed slots. Replacements use their declared budgets. New IDs under
org.hackerelite.base:gateway.layout. are title, cpu, empty.cpu, memory,
empty.memory, security, empty.security, modem and power. Numeric templates have
named arguments; the security template preserves a saved label verbatim.

The desktop-layout-v1 extension requires desktop-navigation-v1. It grants
`layout_open() -> boolean` before staging an effect, and
`set_layout(mode: string) -> nil` for open/closed, mutually exclusive with other
navigation effects. After staging layout, play_sound uses the existing checked
sound boundary. Default hardware/layout checks layout_open before opening and
stages one quarter-gain close cue. Gateway-layout/close selects closed with the
same cue. Successful entry retires the local pane and hides map controls;
successful close restores compact controls, preserving independent local/remote
siblings. Repeated default entry is a no-op. Hidden map updates/requests/drawing
are suspended. Overlay controls remain above siblings and below the dialler.

All images, text and controls prepare before publication. Required resource or
provider start errors restore previous registrations and discard staged audio.
Runtime close errors cancel once, retain the overlay, discard intent and show an
owned failure dialog. A provider may suppress close by returning nil without a
request. There is no fallback provider. Cancellation cannot remove replacement
controls that reuse an ID. Teardown restores no map and emits no close cue.

No saved fields, schema or wire versions change. New hosts and selected behavior
change gameplay identity, so v48 records need their previous content/runtime.
Translation-only changes retain gameplay identity. Historical hardware layout
unavailable IDs remain unused. [Evidence](evidence/gateway-layout.md),
[source comparison](source-revisions/2026-11-06-gateway-layout.json) and
[provenance](evidence/cpp-gateway-layout.md) separate
native behavior, source adapters and extension contracts. Memory, purchases,
dynamic definitions, slot actions and native pixel/audio parity remain separate.

## Implemented M12a3 memory inspection

Historical API, retired by [L1d9](#l1d9-c-memory-pane).

Base 0.50.0/runtime org.hackerelite.lua-5.5.1.v50 add selected
`org.hackerelite.base:desktop.memory`. Replacements declare desktop-memory-v1,
behaviors-v1, catalogs-v1 and messageformat-v1, API 1, Lua 5.5 and exact base
0.50.0. The memory feature requires behaviors-v1 and messageformat-v1. Use null
state_schema and exactly `start() -> nil`, `refresh() -> nil` and
`activate(action: string, row: integer) -> nil`. Actions are close with row 0,
or hover with a checked 1-based visible row. There is no per-frame/clock export.

C++ captures source-model capacity and software fields. Start prepares one
presentation; refresh must replace capacity and every one of the 48 visible rows.
Running updates refresh on inventory changes; scrolling refreshes from the live
model even while paused. Hover uses the accepted snapshot and remains live during
pause. Release/focus-loss observations end a scrollbar grab even beneath a modal
dialog. All host calls require an active exported call and a live owner. Renderer,
content, fonts, controls/dialogs and session outlive the pane; its ICU handle is
retained by value. Start failures preserve the previous local pane.

| Host | Contract |
| --- | --- |
| present(title, close_tooltip, scroll_up, scroll_track, scroll_down: string) -> nil | Start only, once. Five provider-authorized plain catalog IDs. |
| value(field: string) -> integer | Any export. Snapshot capacity, software-count, rows or requested offset. Offset is zero-based in 0..max(capacity-48,0). |
| software_slot(index: integer) / software_size(index: integer) -> integer | Any export. Raw source-model fields at checked 1-based software index. |
| software_title(index: integer) -> string | Any export. Saved UTF-8 file title. |
| software_version(index: integer) -> number | Any export. Saved float promoted exactly to double. |
| capacity(id: string, memory: integer) -> nil | Start/refresh, once. Formats id with named integer memory. |
| row(row: integer, style: string, group: integer, first, last: boolean, number_id: string, slot: integer) -> nil | Start/refresh, once per checked 1-based visible row. See styles and arguments below. |
| label(row: integer, title_id, title, version_id: string, version: number) -> nil | Start/refresh, at most once after a visible row. Formats title_id with named string title; optional version_id with named number version. Empty version_id requires zero version. |
| notice(row: integer, id: string) -> nil | Start/refresh. Supplies one row with plain text and no bar/slot number. Mutually exclusive with row. |
| highlight(group: integer) -> nil | Activate only, one intent. Group 0..256. |
| request_close() -> nil | Activate only, one intent, mutually exclusive with highlight. |

Visible row styles empty/data/program/other select the recovered four palettes.
They format number_id with named integer slot in 0..65535. Nonzero group IDs
1..256 select presentation groups; 0 means no outline. First/last control the
top/bottom edges when that group is highlighted. The hidden style requires group
0, false edges, empty number_id and zero slot. Every row must be supplied through
row or notice. Geometry remains host-owned. A custom provider can change palettes,
grouping and captions or suppress hover/close; it cannot mutate files or target tasks.

Default Lua maps each slot to the first nonoverlapping source software interval,
uses 1-based software indices as group IDs, program/empty palettes and actual
adjacent-slot boundaries. It emits a title/version only at the real first slot,
including when scrolling. Out-of-capacity rows hide except the native capacity*5
notice. C++ does not implement a second grouping rule. Saved titles remain
verbatim; native file types/catalog identity and task highlighting are deferred.

The base declaration uses 8 MiB, 1000000 instructions and 2048 host calls per
invocation for the existing 256-file/65536-slot model bounds. Replacements use
their own declared budgets. Ten IDs under org.hackerelite.base:desktop.memory.
are title, close.tooltip, scroll.up/track/down, capacity, slot, file, version and
ruined. The formatter now accepts exactly
`::precision-integer group-off integer-width/*000` and
`::.0 rounding-mode-half-even group-off` in addition to earlier styles. The
three-digit minimum never truncates; versions retain one fractional digit.

Refresh stages all rows, formatting and capacity before publication. Failure
cancels once, retains the accepted page and offset/thumb, discards intents and
reports an owned dialog. Further scrollbar input cannot move the frozen thumb.
There is no retry or default fallback. Poll-failure dialogs use current UI update
time. Cancellation retires only owned controls.
Desktop retains offset/hover group between local views, independent of saved
session state. Remote, map, layout and pending-dialler lifetimes remain separate;
expansion/layout entry retires memory. Selected title/repeated-toolbar close
requests local none and one quarter-gain close cue after success.

No saved fields, state schema or wire versions change. New hosts, formatting
contract and selected behavior change gameplay identity; v49 sessions need their
previous content/runtime. Translation-only changes retain identity. See
[evidence](evidence/memory-pane.md),
[source comparison](source-revisions/2026-11-06-memory-pane.json) and
[provenance](evidence/cpp-memory-pane.md).

## Implemented M12b status inspection

Historical API, retired by [L1d10](#l1d10-c-status-pane).

Base 0.51.0/runtime org.hackerelite.lua-5.5.1.v51 add selected
`org.hackerelite.base:desktop.status`. Replacements declare desktop-status-v1,
behaviors-v1, catalogs-v1 and messageformat-v1, API 1, Lua 5.5 and exact base
0.51.0. The status feature requires behaviors-v1 and messageformat-v1. Use null
state_schema and exactly `start() -> nil`, `activate(action: string) -> nil`.
The action is close; there is no advance export or saved provider state.

C++ snapshots the existing saved rating indices on entry. Default Lua maps
Uplink 0..16 and Neuromancer 0..10 to separately resolved plain labels, computes
grade 17-index and selects initial legal None. Native Status Update does nothing;
reopening takes a new snapshot. C++ does not duplicate tables/grade/range rules.
The source model has no criminal records or award flags. No hosts fabricate that
state or simulate rating progression. Custom providers may define presentation
for the source model's wider validated index range.

| Host | Contract |
| --- | --- |
| present(title, close_tooltip, ratings_heading, criminal_heading: string) -> nil | Start only, once before captions. Four provider-authorized plain catalog IDs. |
| value(field: string) -> integer | Start only. Raw entry snapshot uplink-rating or neuromancer-rating. |
| text(id: string) -> string | Start only. Provider-authorized plain text, used by default label lookup. |
| caption(slot, id: string, grade: integer, rating: string, rate: integer) -> nil | Start only, once per slot. See formatting/timing below. |
| request_close() -> nil | Activate only, at most once. Publishes after a successful typed return and live-owner check. |

Caption slot uplink formats id with named integer grade and string rating;
neuromancer formats named string rating and requires zero grade; legal resolves
plain text and requires zero grade/empty rating. Each slot requires a positive
rate below 2^31 milliseconds per grapheme. Total duration must fit that bound;
empty text uses the existing 1 ms minimum. Default rate is 50, matching native
ASCII strlen*50 duration and stored-float prefix truncation. Unicode reveals
whole graphemes. Start must supply presentation and all three captions. Renderer,
ICU data, content, fonts, session and shared controls/dialogs outlive their owners.

All targets/fonts/tooltips prepare before publication. Animation uses UI time
even during pause or modal dialogs and batches every changed prefix before
publishing. Runtime failure cancels once, freezes accepted captions, discards
intent and reports an owned action-failed dialog. Wrong phases/types, missing
text, duplicate presentation/captions/close, invalid timing and budget errors
reject. Activation may return nil without a request to suppress close. There is
no default fallback. Cancellation cannot remove new controls that reuse an ID.

The base declaration uses 8 MiB, 100000 instructions and 128 host calls per
invocation; replacements use their declared budgets. Thirty-five IDs under
org.hackerelite.base:desktop.status. cover title, close.tooltip,
heading.ratings/criminal, none, uplink/neuromancer patterns and 28 labels under
rating.uplink.* / rating.neuromancer.*. Semantic veteran preserves native English
Veteren. [Provenance](evidence/cpp-status-pane.md)
maps every label index/native string address to its ID. Translation-only label
or template changes do not alter gameplay identity.

The existing desktop-local-v1 navigation host accepts set_local(status).
Default toolbar/status opens it; repeated selection or status/close selects none
with one quarter-gain close cue after publication. Opening preserves remote,
expanded-map, gateway-layout and dialler siblings. Expansion/layout entry retires
status; closing does not cancel siblings. Defaults use the public selection API.

New hosts/behavior and base/runtime versions change gameplay identity without
saved fields, schemas or wire changes. v50 sessions need their previous
execution/content; no conversion is added. See
[evidence](evidence/status-pane.md) and
[source comparison](source-revisions/2026-11-06-status-pane.json). Native
convictions, awards, progression and visual/audio parity remain separate.

## M12c1 launcher input prerequisite

Shared hover now retains the native current-control name independently of visible
highlight. Map, link and notification callbacks use this mechanism after their
existing validation. Memory groups and dialler animations retain highlight-only
feedback. Blank/passive motion and live name lookup now support the launcher's
future delayed version menu. The shared inclusive hit query also becomes public
for its future blank-release observer.

These are C++ input mechanisms, with no script hosts, behavior replacements,
catalog IDs, persistent state or pack changes. Base 0.51.0/runtime v51 and gameplay
identity remain fixed. M12c2 will define the selected category/program/version
policy and task-launch boundary from [native evidence](evidence/launcher-input.md).

## Implemented M12c2 software launcher

Historical launcher provider, retired by [L1d11](#l1d11-c-software-launcher).
The Desktop navigation hosts remain pending retirement.

Base 0.52.0/runtime org.hackerelite.lua-5.5.1.v52 add selected
`org.hackerelite.base:desktop.software`. Replacements use API 1, Lua 5.5, exact
base 0.52.0, null state_schema and required catalogs-v1, behaviors-v1,
messageformat-v1 and desktop-software-v1. The software feature requires behaviors
and MessageFormat. Exactly these transient exports return nil:

| Export | Inputs and trigger |
| --- | --- |
| start() | One call when opening a fresh launcher. Must supply a nonempty category menu or a catalogue notice. |
| browse(kind: string, key: integer, title: string) | Validated category/program hover. Category key is its declared ID and title is empty; program key is its zero-based row and title is its retained raw identity. |
| advance(elapsed: integer, is_current: boolean, title: string) | Each unpaused update while watching a program. Elapsed is UI milliseconds since anchor(..., true), below 2^31; title is the retained raw program identity. is_current checks the live retained hover-name registration. |
| activate(title: string, version: number) | Program/version release. Raw title and canonical one-decimal float selection are independent of translated captions. |
| dismiss(reason: string) | Blank left release in the same renderer window. The reason is blank. Registered passive controls prevent this event. |

Each call reads a checked application snapshot in ascending memory-slot order.
The selected provider owns grouping, availability, presentation and intent. Hosts
are primitive and valid only during an exported call, including snapshot reads:

| Host | Contract |
| --- | --- |
| count() -> integer | Snapshot length, at most 256. |
| title(index: integer) -> string | Raw saved title at zero-based snapshot index. |
| version(index: integer) -> number | Saved float promoted exactly to double. |
| menu(kind: string) -> nil | Once per call. category in start; program in category browse; version in program browse or advance. An empty program menu clears programs/versions; an empty version menu clears versions. |
| category(id: integer, label_id, tooltip_id, press_mode: string, duration: integer) -> nil | Append to a staged category menu. Unique ID 1..65535, at most seven rows. Both text IDs are provider-authorized plain catalogs. no-press suppresses down feedback; click retains it. All category up callbacks are null. |
| entry(index: integer, label_id, version_id, tooltip_id: string, duration: integer) -> nil | Append to the staged program/version menu, at most 256 rows. Capture raw title/version from the snapshot index. Resolve a plain display label/tooltip and format version_id with named number version. |
| select_category(id: integer) -> nil | Once after menu(program) during category browse. Select a registered category ID, or zero to clear. Required even for an empty replacement program menu. Selection is independent of row presence. |
| anchor(row: integer, watch: boolean) -> nil | Once in browse/advance. Retain a registered program row for text opacity; -1 clears it and requires false. true starts a new watch at the call's UI time; false stops watching. A replacement program menu must clear its old anchor. |
| close() -> nil | Once in activate/dismiss. Stage menu retirement, without a cue. |
| notice(title_id, body_id, program: string) -> nil | Start only, instead of a menu. Resolve title and format body with named string program for an unmapped saved title. |
| unavailable(title: string, version: number, label_id, title_id, body_id: string) -> nil | Activate only. Require a live installed exact title/version, resolve display label/title and format body with named program/version. Stage notice and menu close; no task, save or run cue occurs. |
| play_sound(resource: string, gain: number) -> nil | Require a staged menu, normalized WAV key and finite gain 0..1. Publish bounded commands after presentation; existing EffectPlayback loads/caches on demand. |

Motion duration is 0..2147483647 ms; zero is immediate. C++ supplies native
1024x768 category/program/version geometry and stored-float vertical motion.
Reference English uses native overflow and baseline; shaped translations must
fit the title/version regions. ICU, renderer, fonts, content, controls/dialogs and
session outlive the launcher. No transient view state is saved.

Default Lua maps File_Copier/File_Deleter to category 1 and Tutorial to 10,
rejecting an unmapped starting inventory with a notice before controls publish.
It retains entry availability, groups by first slot occurrence and highest
version, and lists every matching version copy in slot order. A different program
starts a one-shot strict >1000 ms check. Blank/passive motion can retain its name;
ordinary hover elsewhere prevents that check from opening versions. Animation
continues during pause; the deadline rule resumes with elapsed UI time.

An available category whose inventory later becomes empty still selects itself
and plays its opening cue. Native submenu visibility also requires a first
program row, so repeated hover rescans/replays. Hovering an unavailable category
in that state retains the old category selection. Default Lua owns these native
branches; C++ does not infer selection or suppress cues from row count.
Retirement/reopening starts fresh provider/view state, following the source
adapter rather than retaining a native static empty-menu category marker.

Canonical selection formats the saved float to one decimal in fixed English
with half-even rounding, then converts ASCII tenths back to float. This engine
protocol never parses translated display text. Default Lua compares the result
with live installed versions; unmatched/removed selections close silently.
A match reports the source adapter's unavailable-task notice. Custom providers
may change grouping, labels, watch policy, sounds or suppress selection; they
cannot fabricate a live launch match or directly mutate the session.

All targets, layout, tooltip and duration checks precede a reversible control
publication. Successful typed return and live ownership precede effects/cues.
Errors cancel once, retain accepted rows, freeze motion, stop watches and discard
new intents/cues, without default fallback. The independently selected Desktop
navigation provider can retire the failed launcher through a toolbar toggle.
Its desktop-software-v1 hosts are software_open() -> boolean and
set_software(open: boolean) -> nil, valid only in a live exported request. Software
is independent of local/remote/map/layout/dialler owners. Modal registrations
remain above HUD overlays; cancellation removes only owned controls/dialogs.

Default budgets are 8 MiB, 1000000 instructions and 4096 host calls per invocation.
Twenty-three catalog IDs under desktop.software. cover seven category labels and
tooltips, three starting display labels, run.tooltip, version and two pairs of
boundary notices. [Provenance](evidence/cpp-software-launcher.md)
maps their source/native uses. New hosts/behavior/base/runtime change gameplay
identity without saved fields/schema/wire changes. v51 sessions require their
previous runtime/content; translations retain gameplay identity. See
[evidence](evidence/software-launcher.md) and
[source comparison](source-revisions/2026-11-06-software-launcher.json). Arbitrary
catalogue metadata, purchases, tasks, native visual/audio and other-platform
acceptance remain separate.

## Implemented M13a mail reader

Historical reader provider, retired by [L1d12](#l1d12-c-mail-reader). The shared
Desktop navigation flag remains.

Base 0.53.0/runtime org.hackerelite.lua-5.5.1.v53 add the transient
`org.hackerelite.base:desktop.mail` behavior. Replacements use API 1, Lua 5.5,
exact base 0.53.0 and catalogs-v1, behaviors-v1, messageformat-v1, desktop-mail-v1.
The mail feature requires behaviors and MessageFormat. All exports return nil:

| Export | Trigger |
| --- | --- |
| start() | Prepare one captured message. Supply presentation, sender/date/subject captions and body. |
| activate(action: string, current: boolean) | close, reply or delete release. current compares the captured slot/ID with the live message list. |
| poll(seconds: integer, current: boolean) | Each unpaused update, with integral UI seconds. Default Lua polls immediately, then only when unsigned seconds-last exceeds one. |

Hosts are valid only during an active export. Snapshot reads and presentation
are start-only; text/format lookups may also run during other exports.

| Host | Contract |
| --- | --- |
| value(field: string) -> string | Resolve captured sender, subject or body through its saved SessionText producer authority. |
| text(id: string) -> string | Provider-authorized plain catalog lookup. |
| format(id, value: string) -> string | Provider-authorized MessageFormat with one named string value. |
| date(id: string) -> string | Format captured game date with integer hour, minute, day, month and year. Default reuses calendar.short. |
| count(kind: string) -> integer | Captured links/codes length, at most 256. |
| address(kind: string, index: integer) -> string | Captured links/codes address, zero-based. |
| code(index: integer) -> string | Captured code value, zero-based. |
| has_host(address: string) -> boolean | Whether the captured host list contains the address. |
| host_name(address: string) -> string | Resolve a captured host's SessionText name, or return empty if absent. has_host distinguishes absence from an empty name. |
| present(title_id, title_tip, close_id, close_tip, reply_id, reply_tip, delete_id, delete_tip, up_tip, track_tip, down_tip: string) -> nil | Once in start. Resolve four labels and seven tooltips before controls publish. |
| caption(slot, id, value: string, duration: integer) -> nil | Once per sender/date/subject slot. Format id with named value and prepare the complete header before starting its reveal. Duration 1..2147483647 ms; reveal preserves graphemes. |
| body(id, value: string) -> nil | Once in start. Format with named value; prepare a read-only scrolling body, at most 65536 bytes. |
| close() -> nil | Once in activate/poll. Request local-pane retirement without deleting mail. |
| erase() -> nil | Once in activate, only for the live captured slot/ID. Stage removal of that entry and a close request. |
| unavailable(title_id, body_id: string) -> nil | Once in activate, instead of close/erase. Stage a plain-catalog notice. |

Default Lua owns body headings/framing, link order, address-sorted codes, 100 ms
header reveals, strict poll interval and Close/Delete intent. Address sorting
compares raw bytes independently of host locale. An absent/shifted
entry closes safely. Stable IDs replace native pointer equality. C++ captures
values and validates ownership, prepares geometry/text/controls and applies
removal only after a successful typed return and another identity check.
Accepted failures cancel once, freeze headers/polling, retain the pane and discard
staged mutation/close/notice. No fallback or automatic retry occurs.

Desktop navigation gets open_mail() -> nil when its selected provider requires
desktop-mail-v1. It is valid only during a live notification request carrying a
current mail identity; it takes no script-supplied index. Selection is acknowledged
after the reader and its first draw prepare. Mail is a local pane: opening another
local pane, map expansion or gateway layout retires it. Remote pages, software
menus and dialler remain independent. The navigation provider handles mail/close
through the existing set_local(none) path. Shared input dispatch runs once.

Reference English retains native body wrapping, fixed scrollbar range, 15-pixel
baselines and clipping. Shaped text uses measured line spacing and its actual
wrapped range; unbreakable horizontal overflow rejects preparation. Headers allow
clipped overflow. View state is transient. Existing saved messages keep producer
catalog references; no read/unread field, saved schema or wire version changes.
Delete changes the in-memory list and existing serialization, with no unsolicited
save. Translation-only changes preserve gameplay identity; v52 records need their
previous content/runtime.

Custom providers can replace framing, polling or action policy, including
suppressing deletion or closing instead. They cannot delete another entry. Default
budgets are 8 MiB, 1000000 instructions and 16384 host calls per invocation,
covering bounded code sorting plus link/code formatting. Twenty-three new IDs
under desktop.mail. hold controls, headers/body framing and the temporary reply
notice; calendar.short is reused. [Provenance](evidence/cpp-mail-reader.md)
and [evidence](evidence/mail-reader.md) separate native contracts from adapters.
Reply reports the pending composer without changing the retained draft. Composer,
pickers, incoming attached data and sending remain later work.

## Implemented M13b1 retained composer

Historical composer provider API, retired by [L1d13](#l1d13-c-mail-composer).

Base 0.54.0/runtime org.hackerelite.lua-5.5.1.v54 add the transient
org.hackerelite.base:desktop.compose behavior. Replacements use API 1, Lua 5.5,
exact base 0.54.0 and catalogs-v1, behaviors-v1, messageformat-v1,
desktop-compose-v1. The composer feature requires behaviors and MessageFormat.
start() and activate(action: string) return nil. Actions are close, to, file,
clear and send; the title control dispatches close. No poll or saved provider state is
introduced. Budgets are 8 MiB, 1000000 instructions and 4096 host calls per export.

Hosts require their live export and current session owner:

| Host | Contract |
| --- | --- |
| value(field: string) -> string | Start-only captured initial to, subject or body. Raw user text, not a catalog lookup. |
| attachment() -> string | Start-only title covering the retained gateway slot, or empty if absent. No data access/transfer. |
| label(slot, id, tooltip_id: string) -> nil | Start-only, once per title/to/subject/close/clear/send/file slot. Provider-authorized plain catalog IDs. Empty tooltip_id means no tooltip. |
| file(id, value, tooltip_id: string) -> nil | Start-only alternative for the file slot. Format id with named string value. Empty tooltip_id is allowed. |
| field(slot, value, tooltip_id: string) -> nil | Start-only, once per to/subject/body. Raw valid UTF-8 bounded to 127/127/32768 bytes. Empty tooltip_id is allowed. |
| scroll(up_id, track_id, down_id: string) -> nil | Start-only, once. Supply the three scrollbar tooltips. |
| replace(to, subject, body: string, clear_attachment: boolean) -> nil | Activate-only, one action effect. Stage validated raw values for all three fields. False retains attachment metadata; true requires attachment_label. |
| attachment_label(id: string) -> nil | Once after replace with clear_attachment=true. Stage the plain catalog file caption for the reset. |
| close() -> nil | Activate-only action effect. Request local-none through navigation. |
| unavailable(title_id, body_id: string) -> nil | Activate-only action effect, instead of replace/close. Stage an authorized plain-catalog notice. |

Start requires every label, field and scrollbar tooltip. Controls publish only
after preparation. Action replacement prepares text before publishing fields and
retained metadata after a successful typed return. Wrong results, script errors,
budget exhaustion or missing reset labels discard staged effects, retain accepted
committed text and stop editing/provider calls. The engine scrollbar remains a
read-only mechanism. No default fallback or automatic provider retry occurs.
Custom providers may change initial presentation, suppress Clear, or replace raw
fields while retaining the attachment; they cannot set arbitrary attachment slots
or send messages through this API.

Default Lua restores the captured draft, supplies 23 new desktop.compose. IDs,
clears all fields to a single space and clears the attachment. Send and To/File
pickers report unavailable without changing draft text. Desktop navigation gets
composer_open() -> boolean and open_composer() -> nil when its selected provider
requires desktop-compose-v1. The former reports current local ownership; the
latter stages one composer-opening effect. New Mail toggles it, and composer/close
uses set_local(none) with the existing close cue.

C++ owns append-only editing, UTF-8/grapheme bounds, IME previews, focus/window
routing, prepared wrapping and scoped input lifetime. Preview text never changes
committed captions or the retained draft. Ordinary committed edits enter
SessionDraft before local/mail/map/layout replacement and before frontend
saving. Explicit scripted replacements update fields and draft together. No
unsolicited save, new saved field/schema or wire version is added. Translation-only
packs retain gameplay identity; v53 records require their previous runtime/content.

[Evidence](evidence/mail-composer.md), [source comparison](source-revisions/2026-11-06-mail-composer.json)
and [provenance](evidence/cpp-mail-composer.md)
record native triggers and adapters. Reply prefill remains M13b2; pickers remain
M13c. Sending and attached-data transfer are unsupported.

## Implemented M13b2 reply prefill

L1d12 retires the reader Lua side and [L1d13](#l1d13-c-mail-composer) retires
the composer API. Desktop navigation remains pending retirement.

Base 0.55.0/runtime org.hackerelite.lua-5.5.1.v55 extend desktop.mail,
desktop.navigation and desktop.compose under their existing feature declarations.
Custom replacements depend on exact base 0.55.0 and the same required features.
The composer now requires start(), activate(string) and
prefill(to: string, subject: string, body: string), all returning nil. Prefill is
called once during reply construction, after start has supplied the controls;
ordinary New Mail does not call it.

| Owner and host | Contract |
| --- | --- |
| desktop.mail value(field: string) -> string | Now allowed in start and activate. Resolve captured sender/subject/body under their saved producer authority. |
| desktop.mail reply(to, subject, body: string) -> nil | Activate-only, one action effect instead of close/erase/unavailable. Require the live captured entry. Copy strict UTF-8 fields, each at most 65536 bytes; validate identity again after typed return. No draft mutation or mail deletion. |
| desktop.navigation open_reply() -> nil | Requires desktop-compose-v1 and the current captured mail/reply request. Stage composer opening; identity is checked again before publication. No script-supplied message index. |
| desktop.compose fit(field, value: string) -> string | Prefill-only. Validate input at most 65536 bytes and return its whole-grapheme prefix within the field's byte limit. Default Lua uses the bounded subject to calculate duration. |
| desktop.compose animate(field, value: string, duration: integer) -> nil | Prefill-only, at most once per to/subject/body. Bound input to 65536 bytes, then truncate at whole graphemes within 127/127/32768 bytes. Validate target layouts and duration 0..2147483647 ms; zero becomes 1 ms. Stage work until typed return. |

Existing reader and composer budgets apply. A prefill export may omit fields,
including every field, to suppress replacement. Duplicate fields, invalid UTF-8,
invalid durations, wrong typed results, script errors and budget exhaustion
reject preparation. Composer start/prefill and the first draw must succeed before
the reader retires. A failed reader/navigation/composer phase retains accepted
state and reports its selected-provider error without default fallback.

Default reader Lua supplies sender plus new catalog IDs desktop.mail.reply.subject
and desktop.mail.reply.body. The subject is RE your email; the body contains that
opening, the original subject in literal single quotes and two newlines. It does
not quote the original body. The body formatter takes named string value.
Existing unavailable-reply IDs remain available to custom providers; default
Reply no longer uses them.

Default composer Lua schedules To at 1 ms, Subject at bounded byte count times 50 ms and
Body at 1000 ms. Unicode reveals and truncation retain whole graphemes. Initial
values/focus remain until update. Typing does not cancel a pending reveal and the
next update may overwrite edits. Completion stops future overwrites. Empty
targets never assign text. Clear/explicit replacement, failure and retirement
cancel pending work. Overwriting a composing field cancels preedit. Reveals run
while the session is paused, independently of game-time advancement.

SessionDraft remains the saved owner. Storage/retirement captures visible
committed prefixes, without completing targets, changing attachment metadata or
saving automatically. Reopening does not restart the reveal. Draft values are
editable raw text in their original composition language, not catalog references
or recipient routing identities. No saved fields/schema/wire version changes.
Translation-only packs retain gameplay identity; v54 records require their prior
runtime/content. Pickers, recipient routing, sending and data transfer remain
unsupported. [Evidence](evidence/mail-reply.md), [source comparison](source-revisions/2026-11-06-mail-reply.json)
and [provenance](evidence/cpp-mail-composer.md) record
native behavior and adapters.

## Implemented M13c1 address picker

Historical composer provider API, retired by [L1d13](#l1d13-c-mail-composer).

Base 0.56.0/runtime org.hackerelite.lua-5.5.1.v56 extend desktop.compose under
existing desktop-compose-v1. Replacements require API 1, Lua 5.5, exact base
0.56.0, behaviors-v1, catalogs-v1, messageformat-v1 and desktop-compose-v1.
The transient provider now requires choose_contact(index: integer) -> nil alongside
start, activate and prefill. The index identifies the clicked captured contact,
not its display position. Existing 8 MiB/1000000-instruction/4096-host-call budgets
apply per export.

| Host | Contract |
| --- | --- |
| addresses_open() -> boolean | Activate-only current picker ownership. |
| contact_count() -> integer | Activate-only length of the current action's copied mission contact list, at most 256. Preserve source order/duplicates. |
| contact(index: integer) -> string | Activate reads the current action snapshot; choose_contact reads the accepted opening snapshot. Zero-based indices, strict bounds. Values are raw recipient text. |
| address_row(index: integer, label_id, tooltip_id: string, duration: integer) -> nil | Activate-only. Stage one row for a captured contact. Unique indices, at most 256 rows, in caller order. Format label_id with named string value; lookup the plain tooltip. Movement duration 0..2147483647 ms, zero becomes 1 ms. |
| address_empty(label_id: string) -> nil | Activate-only alternative to contact rows. Stage one passive catalog label with no tooltip. Cannot mix with address_row. Custom policy may hide a nonempty list this way. |
| close_addresses() -> nil | Once in activate or choose_contact. Stage picker closure; choose_contact may combine it with To animation. |

Row staging/closure excludes ordinary close/replace/unavailable effects during
activate. Rows and the first draw prepare before replacing accepted controls.
Every host requires its live selected export. Errors, wrong results or budget
exhaustion discard staged work, retain accepted fields/rows and report failure.
Provider calls, editing and row movement stop; default policy is never retried.

fit and animate are now valid in prefill or choose_contact. Selection can animate
only To and leaves Subject/Body work unchanged. It can animate To without closing,
close without animating, or emit no effects. Default Lua fits contact(index),
schedules its bounded byte count times 50 ms, and closes the picker after typed
return. UTF-8 fitting/reveal retains whole graphemes; empty targets preserve the
existing zero-rate behavior. Selection does not send mail or change attachment
metadata.

Default To toggles the list. Nonempty rows preserve mission order/duplicates and
use index*floor(500/count) ms movement; empty lists show No contacts. Geometry is
an engine layout mechanism: anchor 578,210, 140x15 rows, 20-pixel target spacing.
Movement follows the existing float-velocity/truncated-displacement mechanism.
Rows are not clamped or scrolled; long lists can extend beyond the viewport.
Clear cancels pending text work and leaves rows open. Retiring the pane removes
the list and stores only visible committed draft text. No new saved fields,
state schema, wire version or automatic save is introduced.

New desktop.compose.address.empty/.contact/.tooltip IDs hold presentation.
Contact labels use named string value; changing their framing cannot change raw
selection. Custom providers may reorder/subset rows, suppress selection or choose
replacement To text. The snapshot remains valid if missions later change;
reopening refreshes it. Indices are transient and must not be persisted. These
hosts expose text selection, not recipient routing authority or mission logic.
The file-unavailable notice now describes only pending file selection.

Translation-only contributions retain gameplay identity; v55 records require
prior runtime/content. [Evidence](evidence/mail-address-book.md),
[source comparison](source-revisions/2026-11-06-mail-address-book.json) and
[provenance](evidence/cpp-mail-composer.md)
record native/source adapters. File selection, sending and transfer remain
unsupported.

## Implemented M13c2 file picker

Historical composer provider API, retired by [L1d13](#l1d13-c-mail-composer).

Base 0.57.0/runtime org.hackerelite.lua-5.5.1.v57 extend desktop.compose under
existing desktop-compose-v1. Replacements require API 1, Lua 5.5, exact base
0.57.0, behaviors-v1, catalogs-v1, messageformat-v1 and desktop-compose-v1.
The provider requires choose_file(index: integer) -> nil alongside start,
activate, prefill and choose_contact. The index identifies a captured inventory
entry, not a display position, native file index or persistent content identity.
Existing 8 MiB/1000000-instruction/4096-host-call budgets apply per export.

| Host | Contract |
| --- | --- |
| files_open() -> boolean | Activate-only current file picker ownership. |
| file_count() -> integer | Activate-only length of the current action's copied inventory, at most 256. The snapshot preserves model vector order. |
| file_title(index: integer) -> string | Activate reads the current action snapshot; choose_file reads the accepted opening snapshot. Zero-based strict bounds; raw title. |
| file_slot(index: integer) -> integer | Same phases/snapshots as file_title; memory start slot. |
| live_file_count() -> integer | Choose_file-only current invocation snapshot length. |
| live_file_title(index: integer) -> string | Choose_file-only raw title from the current invocation snapshot; strict bounds. |
| live_file_slot(index: integer) -> integer | Choose_file-only start slot from that snapshot; strict bounds. |
| file_row(index: integer, label_id, tooltip_id: string, duration: integer) -> nil | Activate-only. Stage unique captured entries in caller order, at most 256 rows. Format label_id with named string value from raw title; lookup a plain tooltip. Duration 0..2147483647 ms, zero becomes 1 ms. |
| file_empty(label_id: string) -> nil | Activate-only alternative to file rows. One passive plain label without tooltip. Cannot mix with file_row. Custom policy may hide nonempty inventory. |
| close_files() -> nil | Once in activate or choose_file. Stage closure; choose_file may combine it with attach_file. |
| attach_file(slot: integer, attached_id, none_id: string) -> nil | Choose_file-only, once. Slot -1 clears metadata; otherwise require a current file start slot. Format attached_id with named string value from current title, or look up plain none_id. Stage slot/caption together. |

Activate permits one menu/close/replace/unavailable effect family. File and address
menu effects cannot mix in one invocation, though accepted lists may coexist.
Rows and first draw prepare before replacing accepted controls. choose_file can
attach without closing, close without attaching, or emit no effects. It cannot
animate text fields. Typed-result errors, host failures and budget exhaustion
discard staged work, retain accepted fields/rows and report failure. Provider
calls, editing and motion stop; default policy is never retried.

Default File toggles the list. Lua sorts source-model entries by memory start
slot, preserving duplicate titles/versions, and uses position*floor(500/count) ms.
File layout is C++ geometry: 598,683 anchor, 120x15 rows, -17 spacing. Empty lists
show No files without a selection callback or tooltip. Positions are unclamped
and unscrolled. The latest opened picker draws last, matching control order.
Each toggle closes only its own list; Clear leaves both open and detaches.
Retiring the composer removes both lists.

Default choose_file reads the captured raw title, scans current titles and picks
the lowest matching slot, or -1 when missing. Label translation cannot change
selection. Custom policy may reorder/subset rows, suppress selection or select
another current file. C++ rechecks the chosen title/slot/size/version before
publication and rejects interior memory slots as new selections. Existing saved
attachment metadata still resolves an occupied range when displaying a draft.
Selection captures visible committed To/Subject/body; pending reveals keep their
deadlines and IME preview is excluded. There is no automatic save.

The source model has no native sparse file index. Slot order and a missing-title
reset are explicit source adapters: native uses file-array order, copies Data
and retains the previous attachment on a missing match. These hosts expose
metadata selection, not Data copying, file mutation, mission authority or mail
dispatch. Native identity/copy support remains later work.

New desktop.compose.files.empty/.title/.tooltip IDs hold presentation. The two
picker-unavailable IDs remain available for custom policy but default File no
longer uses them. No saved fields/schema or wire version change. Translation-only
contributions retain gameplay identity; v56 records require prior content/runtime.
[Evidence](evidence/mail-files.md), [source comparison](source-revisions/2026-11-06-mail-files.json)
and [provenance](evidence/cpp-mail-composer.md) record
native/source distinctions. Sending and attached-data transfer stay unsupported.

## Implemented M10d6 notification arrival sounds

Base 0.58.0/runtime org.hackerelite.lua-5.5.1.v58 extend desktop.notifications with
desktop-notifications-sounds-v1 alongside desktop-notifications-v1. Replacements
require both capabilities, exact base 0.58.0, API 1/Lua 5.5 and transient schemas.
They must declare duration, activate and arrive; old two-export declarations are
incompatible. Existing duration/activation hosts and budgets stay fixed.

| Export or host | Contract |
| --- | --- |
| arrive(kind: string, index: integer, id: integer) -> nil | One exported invocation per newly registered control. Kind is message/mission; index is its zero-based list slot and id is the captured nonzero persisted ID. Mail entries precede missions. No call for retained/rebound controls or mission reflow. |
| play_sound(resource: string, gain: number) -> nil | Arrive-only, once per invocation. Stage a canonical audio key and finite floating Number gain in 0..1. Module load, duration and activate cannot call it. Arrive cannot use open/close/show_message. No call means silence. |

Default arrive requests sounds/newmail.wav at 0.25 sample gain. The resource name
is a value, not a catalog ID. Custom providers can choose a different cue/gain or
silence; the engine never calls the default after provider failure.

A refresh prepares every new row, text, duration and arrival before publishing
controls/commands. Wrong results, errors, budget exhaustion and rejected host
arguments publish no partial refresh. Failure retains accepted rows, stops future
provider calls and clears pending cues; already accepted UI movement may finish.
Prepared cues stay queued until successful session publication/start. Boot-save
retry retains that queue and does not rerun arrival. Fresh restoration creates
new controls and requests cues again; ordinary refresh/compaction/reflow does not.
Cancellation or retired owner discards undrained requests.

The notification queue accepts at most 512 pending commands, one per control in
the two bounded 256-entry lists. Owners drain between refreshes. A full undrained
queue rejects a further arrival before its control publishes. Existing scene
16/64 queue limits do not change. Frontend consumes accepted Desktop commands
through EffectPlayback and the shared SDL output. Missing assets are attempted
once per key; a full voice pool skips without retry or stealing. These mechanism
limits do not expose audio-device or session pointers to scripts.

The valid base now declares 65 required features. Requirements have no separate
64-entry count cap; the finite known-feature whitelist, uniqueness, 32-byte names
and 1 MiB manifest bound remain. Unknown/duplicate features still fail, and the
new sound capability requires desktop-notifications-v1. No dependency, Lua patch,
saved field/schema/wire or catalog changes. v57 records need prior content/runtime;
translation-only contributions remain compatible. See
[evidence](evidence/notification-sounds.md) and
[provenance](evidence/cpp-hud-notifications.md).

## Internal Services Help

T12a2a's [native evidence](evidence/internal-services-help.md) and
[content ledger](evidence/internal-services-help-pages.json) recover the complete
five-menu/24-document Help tree. These are C++ UX and localizable explanatory
content, governed by the existing selected ReadHelp permission. T12a2b implements
the tree in C++ `HelpPage`; the evidence ledger is not a runtime pack input.
Add no Lua UI behavior or presentation host. Help descriptions do not implement
the gameplay they explain.

Catalogs use the qualified `org.hackerelite.base:remote.help.` prefix. Each ledger
page's semantic ID owns `.title` and `.subtitle`; documents add `.body` and
`.return`. Menus own `.option.<destination-id>.label` and `.tooltip`, with
`main-menu` for the external return. Shared `mail.label`/`mail.tooltip` retain
native wording. T12a2c retires the earlier unsupported-receipt feedback. English
and en-xa now contain 174 Help entries. Native text hashes and attribution are in
[the provenance](evidence/internal-services-help.md).

Translation packs can replace these catalog entries through the existing catalog
selection API. Reference base English uses native geometry. A translated entry,
non-English locale or forced localized mode selects the measured layout for its
whole page: wider headings/menu rows, a 640-pixel body region up to 480 pixels
high and measured footer widths below the accepted body. Invalid glyphs or a page
that cannot fit fail before replacing the previous page. Revealed prefixes remain
valid UTF-8. Catalog selection affects neither the graph nor saved gameplay state.
The route uses current selected ReadHelp access and rejects stale callbacks. No
new behavior, feature, host, export or persistent state is introduced by the tree.

### Help document receipts

T12a2c connects pages 42..47 to `GameSession::prepareDocumentMail(subject_key,
body_key)`. This C++ API requires the current connected principal's ReadHelp
permission. HelpPage supplies complete document catalog IDs, never the partial
caption. The candidate uses the current date, a new monotonic inbox ID, To=PLAYER,
the source host's existing From recipe and empty links/codes. Each accepted click
appends another message. Draft/attachment/claims, queue/cursor, RNG, ratings,
balances and missions are preserved; the Help page and reveal keep running.

C++ stamps Subject/Body SessionText references with the source name's initializer
producer target. Existing selected-provider/dependency namespace authorization
governs their catalogs; document text is not returned by a Lua UI behavior. The
same selected session.initialize-v4 message_sender query receives the new inbox
ID, From key and Subject key in a fresh host-free context. The default's added
host.internal mapping returns the recovered raw Uplink Internal Services System.
Custom initializers can supply distinct canonical data through the same query.
Empty/invalid output or provider failure rejects the receipt without fallback.
Known saved identities are not queried again. Display names remain localizable.

Existing selected world.mail routing must resolve PLAYER to PLAYER. Other results
are explicitly unsupported here; a server-authored receipt is not silently
converted to a queued player draft or bounce. Bounds and catalog validation run
before publishing. The SessionMailSend handle is one-shot/move-only and binds the
complete original world plus remote principal/access epoch. No rules rerun at
commit. Changes in world, access, session or cancellation reject stale candidates.
The existing save-generation exception remains: a storage-only generation advance
does not invalidate an otherwise unchanged candidate.

Desktop preflights the proposed notification controls/tooltip glyphs and prepares
the arrival sound command before commit. Playback retains the existing audio
device/cache failure contract. Preparation failure retains the page/reveal/draft and consumes
no inbox identity or cue. Success publishes the notification alongside the inbox;
there is no additional receipt-success sound. Body/Subject remain qualified
references through body-8 save/reload and locale/catalog changes. Raw sender stays
the captured fact used by Reply, independently of the rendered From caption.

Base 0.119.0 versions the default canonical-data addition; examples and fixture
dependencies advance together. All Lua exports/hosts, numeric/VM contracts, sixteen
providers and body 8 are unchanged, so scriptRuntimeContract remains v118. No new
state field or compatibility conversion is needed. See
[receipt provenance](evidence/internal-services-help.md).

## Gateway catalogue recovery

T12a3a's [native contract](evidence/gateway-catalogue.md) and
[resource ledger](evidence/gateway-catalogue.json) establish the page, ordered
definitions, current-gateway lookup, price and description behavior. T12a3b1 now
retains costs, upgrade capacities and raw legacy descriptions in the C++ resource
catalogue/probe. It preserves source order, resource precedence and image indices;
it performs no semantic description correction, quote or catalogue admission.
The same-line description is bounded to 255 bytes, independently of translations.
There is no new pack API, catalog entry, saved field or provider in that slice.
Base 0.119.0/runtime v118, sixteen providers and body 8 stay unchanged.

### Gateway catalogue contract

T12a3b2 introduces gateway-catalogue-v1 and the stateless selected target
org.hackerelite.base:gateway.catalogue. It uses ContentSet::activate for defaults
and explicit replacements. It declares exactly these exports:

| Export | Arguments | Result |
| --- | --- | --- |
| catalogue | none | nil |
| quote | candidate source index, current source index, both integers | integer credits |

Each export returns exactly one primitive value. catalogue must explicitly
return nil, as in the existing script execution contract.

The C++ GatewayCatalogue owner copies the parsed definitions before activating
the provider. The snapshot stays fixed if the original resource owner reloads.
Lua source indices are one-based declaration indices, independent of sorted row,
translated text and the attached source image index. There is no VM or catalogue
cursor in a save. An unloaded resource catalogue rejects before activation.

| Host | Contract |
| --- | --- |
| count() | Number of source definitions, 1..128. |
| name(index) | Exact legacy name bytes, including padding; never a translated caption. |
| description(index) | Raw legacy description bytes, before correction or localization. |
| value(index, field) | Integer metadata. Fields are cost, cpus, memory, upgrades, security, bandwidth, width and height. Memory is the slot count, not Gq. |
| offer(index, nameId, descriptionId) | Append one catalogue row referring to the source definition and qualified plain-text catalog IDs. Only valid during catalogue. |

Read hosts work only inside either export, never at module load. Indices must
identify a source definition; unknown fields reject. Each source may be offered
once. Offered definitions require positive CPU/memory capacity and bandwidth as
an engine integrity constraint. Empty offer lists are allowed. Both text IDs
must resolve in English through the selected provider's own namespace or direct
dependencies, using normal catalog authorization. Other locales resolve when
the C++ view presents them. No filesystem, presentation, mutation, RNG or clock
host is provided.

C++ quote callers identify an offered row and the current exact legacy name.
The current definition must exist and be usable, even when a custom provider
does not offer it. Missing/invalid references reject; they never yield a fake
zero quote. Lua receives the two source indices and may query the frozen data.
Its integer result must fit signed 32-bit credits, including negative values.
Quote is a read-only query; authors must return the same result for the same
source pair within the frozen snapshot. It must not advance a gameplay rule.
Provider error, wrong result, exhausted budget or cancellation retires that
owner without retrying the default. Calling offer during quote rejects. Quotes
do not debit, grant, schedule or authorize an exchange.

The default provider skips unusable definitions and sorts by cost, then unsigned
legacy name bytes as native strcmp does. Each row keeps its source definition
and image identity. Its quote is candidate cost minus current cost times three
integer-divided by four. The bounded nonnegative resource costs make this exact
for the recovered x87 expression, including truncation; no binary32 store or
new numeric host is introduced.

Known default names map to `gateway.catalogue.definition.<id>.name/description`
catalog entries. English preserves native name padding and corrected description
text, including VIRTUANET. Catalogs own display text independently of retail
resource precedence. Replacing a raw description alone does not replace its
catalog entry. An unknown usable name requires a selected provider with explicit
text mappings; the default rejects rather than inventing a translation or hiding
the row. Custom providers can read raw bytes and declare their own localized
entries. Dynamic data/gateways discovery remains unsupported.

The feature requires behaviors-v1. Base 0.120.0/runtime v119 version this new
five-host surface and seventeenth provider; body 8 and numeric patches remain
unchanged. Saved gameplay fingerprints stay diagnostic. The frozen rule is
transient and never mutates saved state. T12a3c binds the authenticated C++
page below; chapter-three semantic observation and progression remain T12b.

Default availability/order/quote data belong in the base pack; the view, reveal,
scrolling, input and localization layout belong in C++. Native description
correction must map to default data/catalogs, with raw external bytes retained
separately. Legacy names and image indices remain resource identity, independent
of translations and sorted rows. Defaults/custom providers must use the same
ContentSet::activate path and reject unsupported identities/errors without
silently calling defaults. Viewing/quotes do not authorize or complete an exchange.
Dynamic definition discovery and multiple-account economics remain separate gaps.
The evidence ledger is not a runtime input. Full native exchange and multiple-
account charging need separate contracts and checks.

### Gateway catalogue presentation

T12a3c binds the selected catalogue to the authenticated C++
[GatewayCataloguePage](../src/app/gateway_catalogue_page.h). Gateway upgrades
opens the real view on Internal Services. The current principal, connection
route, access epoch, session revision and registration scope its controls.
Preparing a page or selection validates captions and images before publishing;
failure retains the previous menu or selected details. A failed rule owner has
no default fallback. Closing the page retires its controls.

Ten fixed row slots consume selected offers and quotes. Names/descriptions come
from each offer's authorized catalog references, while source definition/image
indices remain untranslated. Current-model selection uses the exact raw name,
including padding. Selecting an empty slot retains the preceding details and
thumbnail. Scrolling changes visible rows without changing details; its offset
survives page/session replacement within the process and is never saved.

C++ owns the three independent caption reveals, source-sized clipped thumbnails,
affordability colors, input and return to the same host menu. Stats reveal over
formatted UTF-8 byte length times 50 ms; descriptions use 1500 ms. Native English
retains recovered geometry. Other catalog providers/locales use measured name,
quote and row sizes, a separate detail column and full-text preflight. Text that
cannot fit or lacks glyphs rejects preparation without publishing partial text.
Reveals advance whole graphemes. Return is inert; positive-speed Escape returns
when no modal is open. Pointer Close works while paused.

Seventeen `gateway.catalogue.ui.*` keys own headings, tooltips, actions, numeric
formats, initial accessing text, shared scrollbar wording and authored feedback.
`price` takes integer cost; `stats.left` takes integer cpus/memory, and
`stats.right` takes integer security/bandwidth. Their ICU ungrouped-integer
formats preserve reference numbers and allow independent translation. Memory is
presented as eight Gq per slot. Catalog-only changes do not change gameplay
identity, base 0.120.0/runtime v119, seventeen providers or body 8.

Upgrade explicitly reports that purchases are unimplemented. It does not debit,
schedule or fabricate an exchange, including for negative/affordable quotes.
Actual exchange and dynamic definition discovery remain separate work. The page
alone implements no progression; T12b supplies
[the chapter-three observations and rule](#chapter-three-progression). This transient read-only view does not satisfy L3 recurring
rule/save/reload acceptance.

### Chapter-three progression

T12b extends tutorial.progression under tutorial-progression-v6, base 0.121.0 and
runtime v120. select-future starts chapter three through the same selected
advance export. v1/v2/v3/v4/v5 requirements are retired; enabled examples and
fixtures update their exact base pins. Host/export signatures, seventeen game
providers, numeric patches and body 8 remain unchanged. Gameplay identity changes;
saved fingerprints remain diagnostic and loaded sessions bind current providers.
There is no saved chapter or VM state.

Default Lua owns 28 narrated entries and the final menu return, inherited Next/
latch values and all objective predicates from
[the native contract](evidence/tutorial-chapter-three.md). Existing invocation
snapshots gain five semantic page tags. HelpPage's committed root/category/
document kind supplies Help tags independently of translations. For native
ComputerScreen type 33, Lua accepts main-menu, help-root or help-menu at Internal
Services. The exact Help/ gate accepts only help-root; the exact Internal
Services Main Menu gate accepts only main-menu. Mission-board and gateway-
catalogue gates require those actual pages at the correct host. The accepted
empty mission bank needs no fabricated offer to progress.

C++ owns chapter-picker input, the existing speed-control hints and the five
1000-ms reveals; other chapter-three captions use 3000 ms. Next may latch during
reveal, and each eligible task Tick advances once. Menu entry, Skip, cancellation
and Close retain owned-hint cleanup. Both chapter-three labels dispatch the
public select-future event; the custom Finance provider replaces its objective
and narrative through that same API. Temporary unsupported-chapter intent,
request and catalog feedback are removed.

Twenty-eight tutorial.future.* English/pseudo entries retain native text and
[provenance](evidence/tutorial-chapter-three.md).
Descriptions of pay, ratings, gateway exchange and security remain narration.
The tutorial cannot grant software, generate/accept a mission, debit a gateway,
change ratings or alter RNG. Restore/recreation starts fresh chapter one.
T13's whole-plan acceptance and L3's recurring-rule save/restart proof remain
separate gates.
