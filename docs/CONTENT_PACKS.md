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
The tracing component is accepted from runtime org.hackerelite.lua-5.5.1.v170
through the existing debug-log-v1 binding; no new feature or host is required.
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

The runtime inventory identifies current providers and features. C++ owns
presentation and navigation; add no UX Lua behavior or presentation host.
[Saves and compatibility](#saves-and-compatibility) defines current restore policy.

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
providers or establish physical-input, audible or full native gameplay parity.

## Mail routing and result candidates

T10b2b introduced `org.hackerelite.base:world.mail` under world-mail-v1.
The current provider requires world-mail-v8, behaviors-v1 and
null state_schema. MS2c added canonical company mailbox observations during route;
MS6a adds captured assigned-mission failure outcomes during process.
The [MailRule](../src/game/mail_rule.h) owner activates this provider and the
independently selected missions.file-copy, missions.file-delete, missions.record-change
and missions.financial-query queries through ContentSet::activate.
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
| financial_result(index: integer) -> string | Requires a captured type-3 claim; query selected missions.financial-query with delivery-time account values. |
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
untouched. C++ validates the captured world when the cursor changes, before
recipient/event processing begins; those dispatch candidates retain the complete
captured-world guard above. SessionSecurityChange::dispatchesWorld identifies
which preview may be used for world presentation. Desktop refreshes world views
and notifications only for that preview, while retaining normal trace/UI updates
on idle frames. Dispatch permission and owner-liveness checks remain in effect
for every prepareWorldUpdate command. This avoids repeated save encoding on
idle frames with a populated world and does not move scheduling policy into C++.
Desktop uses GameSession::updateWorld to commit scoped ordinary security progress
without copying world collections. Lua is invoked once; a changed cursor or caught
effect creates full snapshots and returns a candidate for presentation preflight.
Explicit prepareWorldUpdate callers still receive an owned preview.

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
text. The template uses exactly {value}; braces/apostrophes inside the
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
recipients, rollback, explicit retry and duplicate clicks. Captured reply text remains valid after its catalog provider is removed. Installed-content frontend drivers check default/custom queued and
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

world-mail-v3/v4/v5/v6 are retired. v4 added failure, employer_name and mission_description
hosts; v5 extended file_result to the selected deletion predicate and its copied
target-bank observation. v6 added record_result for typed record-change objectives
and delivery-time bank snapshots. Current v7 adds financial_result for delivery-time
Balance/Loan queries. Four exports and null state_schema remain. These mail operations use the current [record layout](#saves-and-compatibility).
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

Selected `org.hackerelite.base:missions.contact` uses mission-contact-v2,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its stateless commands are:

```text
eligible(rank, minimum: integer, convictions_known: boolean, convictions: string,
         type: integer, captured_hacker: string) -> string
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
unsupported/denied. Type-6 PLAYER targets return denied before rank; other type-6
targets currently return unsupported because their player workflow is unfinished.
For supported types, the default first applies the Contact minimum-rank check,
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
copies the input. Without a present canonical criminal role, an unknown legacy
player_convictions carrier invokes convictions once. A present role suppresses
that initializer even when the canonical record/field is missing. It then invokes
mission for each unknown assigned mission in stored order,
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

Selected `org.hackerelite.base:missions.generate` uses mission-generation-v10,
behaviors-v1, API 1/Lua 5.5 and null state_schema.
Its exports are `initialize(date, rank: integer) -> nil`,
`generate(date, rank: integer, connected_address: string) -> nil`,
`computer_hacked(date, computer: integer, captured_hacker: string) -> string` and
`next_deadline(date: integer, initial: boolean) -> integer`. Initial population
and live attempts use the same validated hosts below. The cadence query has no
domain hosts. These are stateless command activations; VM locals are not a saved
cursor. The investigation export has the separate context below; it does not
receive financial hosts. Retired generation features reject without fallback.

### Breach investigation admission

The existing security-reset sweep invokes computer_hacked on its private world.
Computer is the existing one-based canonical computer index. The default increments
the target's two int32 recent-hack counters with wrapping addition, then applies
the numeric trace-action gate, actor lookup, conditional NPC chance and pending
type-6 duplicate scan. It does not compare a duplicate's date or assigned jobs.
Native eligibility, draw order, casts and factory text are recorded in
[the evidence](evidence/access-log-tracing.md#investigation-admission).

The result is exactly created, trace-action, chance, duplicate or declined.
Created requires exactly one new type-6 offer for this target and captured hacker.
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

Trace offers use the ordinary board's 256-offer and uint32-ID limits, existing
rating/payment/date/text validation, a captured canonical hacker name of at most
63 UTF-8 bytes, and the target as their first link. New-offer setters cannot edit
existing offers. Codes require known hosts, distinct pairs and the existing
bounded UserID protocol. Date references supply integer hour/minute/day/month/year
arguments through GameDate; Lua chooses their authorized catalog ID. Default text
uses missions.trace.*, calendar.short and the existing rank/company catalog IDs.
Credentials and captured names never appear in tracing diagnostics.

SessionSecurity applies staged reset prefixes before nested admission, shares the
resulting RNG with the remaining sweep and returns all changed log banks once.
Checked world publication adopts accounts, counters, board, logs and RNG together.
Dropped/stale/failed candidates publish none of them. Hacked-computer news, separate
completed-ALL-file admission, NPC uptake/attempts and legal outcomes remain unsupported.

### Ordinary generation context

The default supports ordinary file theft/deletion and academic, social-security
and criminal record offers, plus financial Balance/Loan jobs.
[Financial generation evidence](evidence/financial-missions.md#selected-financial-mission-generation)
defines the supported financial branches. Generation v7 and earlier reject at load;
no compatibility fallback remains.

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

For type 4, Lua consumes the native three-way family draw: academic at 0, social
at 1 and criminal at 2. An unknown/absent role returns no offer without retry,
before difficulty draws. This is an explicit
adapter-world difference from native's required named computer/assertion. With a
known academic role, Lua preserves its four subtype filters, conditional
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

mission-generation-v10 retains criminal_computer and the ordinary generation exports,
adding financial trace construction and NPC settlement composition. Replacements
must declare v10 explicitly. Retired features reject at load; invalid host calls discard the candidate without
fallback. Known saved offers, Data, IDs, RNG and schedules restore without
replaying initialization; selected live attempts use the current rules. The
runtime inventory owns current version/count/schema information.

For social-security offers, an unknown/absent role returns no offer before
family-specific draws.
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
field/status identities remain Lua data. Existing type-4 deferred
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
and mail rewards. [The focused generation check](../tests/criminal_mission_generation.py)
compares independent default numeric/RNG/filter/text vectors and selected custom
terms, scoped failures and candidate rollback. The
[paid criminal journey](evidence/criminal-records.md#paid-missions-and-saved-continuation)
checks earned rank/purchases, actual two-part tool entry, Proxy/Add/Clear,
retry/rewards and recurring assignments. Default/custom saved history, complete
records and controlled world/RNG/queue continuations survive process restart.
Changed catalogs and a reselected fifteen-minute rule with a different UTF-8
objective/payment reach the existing C++ UI. Known facts skip initialization,
and profile files remain unchanged during inspections. Retail-asset saved views
are checked locally on macOS; this does not establish native execution, physical
input or audio parity.

Financial type-3 Balance/Loan/TraceTransfer offers use the existing
[financial world](#financial-world-storage), [customer views](#customer-bank-pages)
and [deferred claim contract](#financial-mission-objectives-and-claims).
The financial generation observations/publication and default policy are defined below.
TraceTransfer stages its silent credit and selected NPC settlement with the offer
and RNG. The current-account alternative still binds the existing player account
without copying money or logs; general Player transfers remain unavailable.

Custom providers use the same activation and hosts to choose names, templates,
terms, placement and initial population. A provider may emit no offers; that is
distinct from failure. Invalid references/data, module/export errors, budgets or
cancellation discard all file, capacity, placement, offer, ID and RNG changes.
No default is invoked after custom failure. Generator and cadence failures expose
bounded provider messages; typed Lua limit/cancellation reasons remain available
to their callers without forwarding raw error payloads. Saved file/offer facts and text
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

### Financial generation policy

mission-generation-v10 observes canonical financial banks and stages NPC financial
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
financial_owner returns the canonical NPC name or registered handle for a current
tag. Unknown banks/accounts and invalid indices reject the other reads. They do
not select Finance or reveal passwords, credit or raw logs.

financial_player_account compares the complete bank/account reference with the
canonical current Player account, independently of owner text. Additional Player
accounts remain unsupported by the world model. financial_person returns an owned
NPC account's canonical PersonId; current-account tags reject. financial_credit
silently adds a signed-32 amount with signed wrapping to an owned balance. It
preserves loans, account order/cursors and both log copies. It creates no log,
account or player money. Zero/negative credits are valid mechanism inputs; Lua
owns when and how much to credit.

financial_transfer resolves canonical computer/account references and a positive
uint32 actor ID, then invokes the selected [bank.transfer](#npc-bank-transfer-candidates)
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
link. Trace names use the [objective bound](#financial-mission-objectives-and-claims).
The trace constructor does not require a prior transfer; custom generation owns
that policy through the same public API. Module-load calls reject. Exports and
null provider-state schemas remain unchanged; older generation features reject.

Default attempts use the existing rank-weighted type draw and the TYPE-8 mask,
running/targetable/Government filters. Externally open is not a filter. Saved
computer order is the standalone
adaptation of native computer-index traversal. An empty pool does not fabricate a
bank; a selected undeclared financial bank stops that branch after its target draw.
An empty declared account bank rejects the candidate.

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
that replace the result with current time. Initial offers retain it; insertion
remains newest-first/stable-equal. The two trace catalog IDs join the seven existing
missions.financial.* IDs. Briefs expose the source owner/account, without revealing
the captured receiver or creating a credential/code grant. No due date is added.

C++ validates the complete financial/offer/RNG candidate before publication. Any
later host/text/reference failure discards every effect, including a pre-credit
and successful earlier settlement. Known saved offers/schedules and account/log
values restore without generation; current providers own later attempts. Body 26
and query/board/mail contracts are unchanged. [Independent checks](evidence/financial-missions.md#selected-financial-mission-generation)
cover default initial/live outcomes, wrapping balances, paired logs/originals,
custom credit/settlement/offer composition, replacement refusal and failures.
The [paid trace journey](evidence/financial-missions.md#default-paid-financial-journey)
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
ordered candidate because C++ does not impose game-policy sorting. Types 1/2/3/4
are supported. Type 3 requires offer_financial before initialization returns. Creation dates are 1..UINT32_MAX;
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
first, then excludes type 6 whose captured hacker is PLAYER, then compares Uplink rank to
accept_rating inclusively. Viewing rank is not an admission requirement. The
default admits supported type-1/2/3/4 payloads; ALL-file and other type-6 targets
return unsupported. Trace missions are generated through the investigation export,
not the board initializer. Mission-owned codes survive storage and are granted
through the existing checked automatic/Contact assignment mechanism.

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
and file-delete for type 2. Current mail retains this dispatch, with separate
record_result and financial_result hosts. The default handles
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
world-security-v9 under base 0.180.0/runtime v174, with null state_schema.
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
log_target_allowed() -> boolean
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

Events are connect, password-target, log-target, login, update, end-trace,
disconnect, trace-request and systems-changed. The latter two accompany checked
system publication below. Replacements must declare world-security-v9, provide
all six exports and handle both remote and singleton local contexts.
Earlier security feature tags reject; the default uses the same policy for both.
The session prepares login only for a validated authentication outcome and target
only for validated Password Breaker or admitted Log Deleter setup. The default
log permission rejects an enabled, unbypassed Proxy (type 1), while file permission
checks Firewall (type 2). Neither query can mutate state or draw RNG. Log-target
uses the same running-Monitor (type 4) BeginTrace policy as password-target.
Each trigger publishes with its grant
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
| initialized_known() -> boolean; computer_role() -> string | describe only; captured preparation and role. A supplied role requires known preparation and canonical facts. Empty role is distinguished by initialized_known. These observations are unavailable during evaluation/target checks/module load. |
| computer_type(), trace_speed(), trace_action(), system_count() -> integer | describe with known canonical facts, evaluate or either target-permission export; immutable captured computer. |
| route_size() -> integer | evaluate only; captured route length, including one for local trace-request/systems-changed. |
| system_type(index), system_level(index: integer) -> integer; system_enabled(index), system_bypassed(index) -> boolean | describe with known canonical facts, evaluate or either target-permission export; zero-based bounds-checked system lookup. |
| account(index: integer) -> integer | evaluate only; zero-based captured route facts, not account authority. |
| random31() -> integer | evaluate only; one copied RNG draw in 0..INT32_MAX. |
| publish(tracing: boolean, cursor, deadline, monitor, index, monitor_deadline, flagged, next_update: integer, caught: boolean, remaining: integer) -> nil | evaluate only, exactly once. All state extents/dates must be valid; remaining is nonnegative int32. Caught requires an active terminal cursor. Final RNG includes any later successful draws. |
| caught(recent, current_period, previous_period: integer, outcome: string) -> nil | caught only, exactly once. Counters are signed int32 with native wrapping; outcome is none, disconnect or unsupported. No RNG, context or numeric hosts are available in this phase. |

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
one with signed 32-bit wrapping, preserves previous_period, and returns none for action 0, disconnect for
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

`org.hackerelite.base:world.security-reset` requires security-reset-v2 and
behaviors-v1, with API 1/Lua 5.5 and null state_schema. Its four exports are:

```text
sweep() -> nil
check(computer: integer) -> nil
disconnect(cursor: integer) -> nil
next_deadline(date: integer, initial: boolean) -> integer
```

[SecurityResetRule](../src/game/security_reset.h) prepares owned password,
system-enable, lost-login, log-bank, admission-observation and final-RNG candidates
from captured facts. Every query uses a fresh ContentSet::activate VM. No live bank, session, grant, connection
or saved queue changes in this rule owner. The checked C++ publisher below binds
runtime resources and applies these candidates. During sweep, check_computer(i)
activates a fresh selected check VM restricted to computer i. Each computer can be
checked once; the child has no check_computer host. Module-load calls fail, and
nested failure/cancellation categories survive the host bridge. The parent owns
traversal; shared copied facts, resources, descriptors and RNG preserve order.

Sweep/check also expose these zero-based captured queries and operations:

```text
check_computer(i: integer) -> nil                 # sweep parent only
logs_known(i: integer) -> boolean
logs_unavailable(i: integer) -> nil
log_extent(i: integer) -> integer
log_populated(i, slot: integer) -> boolean
log_suspicion(i, slot: integer) -> integer
log_owner(i, slot: integer) -> string
log_set_suspicion(i, slot, value: integer, copies: string) -> nil
hacked(i, slot: integer) -> nil
player_mission_count() -> integer
player_mission_type(mission: integer) -> integer
player_mission_target(mission: integer) -> string
```

Known banks retain physical holes and originals. Unknown banks produce one
unavailable observation and skip log scanning, while other supported reset work
continues. Slot reads require captured banks and populated visible entries where
appropriate. Writes require a writable computer and copies exactly visible or
paired, returning ordered flag observations only for meaningful changes. Hacked
requires a populated slot, at most once per slot, and calls the selected admission
callback with the current RNG and staged reset prefix. Held player missions are
read-only facts. The default applies native paired 1→2 and 2→3 transitions and
clears only visible suspicion for the held-player-type-6 exemption. A newly detected
1 cannot be admitted during the same scan. Only newly detected evidence or disabled
systems requests credential reset. The native 480-minute saved event remains the
only breach clock. Offline recovery, deleted-file news and hacked-computer news
remain explicitly unsupported.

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
complete-world value guard without encoding a save record.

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
current_period and previous_period. All three are signed int32; native additions wrap. Versions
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

## Decypher work candidates

org.hackerelite.base:tasks.decypher requires decypher-v1, behaviors-v1 and null
state_schema. Runtime v162/base 0.169.0 add this API without changing numeric
patches, the English catalogue or record body 22:

~~~text
target(difficulty: integer, monitor_running: boolean) -> nil
advance(required: integer, completed: integer, units: integer,
        version: number, locked: integer) -> nil
~~~

[DecypherRule](../src/game/decypher.h) activates a fresh selected VM for each
query. Target receives a nonnegative signed-32 difficulty and a copied session
RNG. Its domain hosts are random31() -> integer and
required(work: integer, trace: boolean) -> nil. Required must be called exactly
once; further random draws after it reject. Its owned result includes the final
RNG candidate. Neither the input RNG nor a live session changes on preparation,
failure or discard. The default multiplies difficulty by 42, truncates to signed
32 bits, then evaluates native fifteen-percent variance with twelve ordered
draws. The selected trace request defaults to the captured Monitor observation.

Advance has no RNG host. publish(completed: integer, outcome: string,
locked: integer) -> nil supplies exactly one progress or complete candidate.
Required/completed and their results retain the full signed-32 range, including
native overflow and integer-indefinite conversions. Units are 0..INT32_MAX;
version is the installed finite binary32 value greater than zero and at most
1000. Locked is a count in 0..420 and publication cannot reduce the captured
count. C++ checks these mechanism bounds without choosing completion or imposing
the default work/lock formula. A custom complete result can retain fewer cells;
the separate selected cypher authentication still observes the actual grid.

The default adds truncate(units * version) with signed-32 wrapping. Reaching
required work requests all cells and completion. Otherwise it uses the native
truncated percent and inclusive locked*100/420 comparison, including one locked
cell at zero percent. Zero-denominator conversion retains native integer
indefinite. Negative-work arithmetic that leaves an incomplete percentage at or
above 100 would loop forever in native code after locking all cells. The default
provider explicitly rejects that unsupported case without publishing work/cells.

Both queries expose the existing scoped binary80 helpers and explicit binary32
store. The default implements integer-indefinite conversion in Lua; the shared
ext_truncate host remains strict. Domain/numeric hosts are unavailable at module
load; target and advance cannot call each other's publication hosts. Wrong signatures/results, duplicate
publication, phase violations, provider errors, budget exhaustion and observed
cancellation retire the rule without fallback or accepted effects. The base
limits each VM to 256 KiB heap, 50,000 instructions and 4,096 host calls.

These are rule candidates. C++ owns visibility/admission, task phases,
current-page resolution, cell coordinates/UI randomness, movement, progress
geometry, text/audio and checked live publication. No task, launcher, UI host,
saved provider state, grant or forced save is introduced by the rule API.
The task/controller integration below consumes these candidates.
[Normal opening](#criminal-session-opening) prepares their canonical targets.
[Native arithmetic and checks](evidence/criminal-authentication.md#selected-decypher-candidates).

### Decypher task and current-page publication

GameSession admits the canonical installed Decypher title and exact binary32
version through runInstalledSoftware. C++ owns Idle/Work/Finished phases, the
weakly attached DecypherPresentation and shared CPU dispatch. Targeting requires
the selected task, a visible window and a live configured cypher page. A running
task ignores another target without resetting its work, then drops selection,
matching the native target manager. File targets are ignored and also drop
selection. Neither operation grants access.

The target operation captures canonical difficulty and Monitor state. Selected
Decypher RNG/required-work/trace candidates run first; requested tracing then
uses selected world.security with that candidate RNG. Window/caption preparation
and source/world/lifetime checks precede combined publication. Target failure
accepts no work, RNG, trace or movement. Targeting does not reset existing cells.

Each visible admitted work tick resolves the current DecypherGrid anew. The
task retains its required/completed work, not its original endpoint or page.
Another live cypher can therefore receive the old work, while a non-cypher page
retires a working task. Hidden ticks defer both work and retirement. Finished
tasks retire on the next visible admitted tick. C++ performs no movement wait;
the one-second window movement and caption reveal use presentation time.

CPU-row Show recreates missing Decypher controls with the native initial
Select target caption and width 120, retaining task phase/work and the current
grid. Showing a visible task leaves its controls intact. Recreated work updates
the width on its next admitted tick without inventing a new working caption.
Page navigation reveals hidden tasks before the next admitted tick; normal
connection installation does not. Removing controls alone hides the task;
Close removes it. No extra player-facing hide control is added.

Work prepares selected progress/count, cloned grid cells/UI RNG and the window
packet before publication. Guards cover registry/session/task/access/security
epochs, original controls, current-grid identity, canonical authority and the
prepared cell/window revisions. Targeting also rechecks the complete world.
Work changes only transient task/cell/view state and takes no complete-world
copy. Publication uses checked no-fail cell/view commits after the final guards;
errors retire the task without accepting its candidate or calling a default
provider. Already accepted external changes remain intact.

HighSecurityPage supplies a weak grid proxy; retaining it cannot retain a retired
page or renderer. The task owns no raw grid pointer across calls. Completion
does not imply authentication: Proceed still asks the selected authentication
rule about the actual locked cells, and the parent owns final aggregation/score.

DecypherWindow and Desktop own launcher/CPU integration, the native four controls,
selection/following, independent per-control movement, clipping and caption
shaping. The base catalog IDs are decypher.ui.icon.tooltip,
decypher.ui.status.target, decypher.ui.status.working,
decypher.ui.progress.tooltip and decypher.ui.close.tooltip. Catalog replacement
uses ordinary translation contributions; no Lua UX behavior or host is exposed.
Cell/work/window state is transient. Reopening restores disconnected, with no
task, cells or grant, while canonical challenge levels and the score retain
their existing save contract.

## High-security challenge policy

org.hackerelite.base:world.high-security requires high-security-v2, behaviors-v1
and null state_schema. API 1/Lua 5.5 declares exactly:

~~~text
initialize(cypher_known: boolean) -> nil
review(returned_kind: string, security: integer, monitor_running: boolean) -> nil
finish() -> nil
satisfied(kind: string, security: integer) -> boolean
~~~

[The C++ query owner](../src/game/high_security.h) activates a fresh selected VM
for every call. It returns an owned outcome without modifying a session,
computer, score, connection or UI. Module load cannot use domain hosts.
No clock, RNG, credentials, files, raw record bank or navigation hosts exist.
The manifest bounds each VM to 256 KiB heap, 10,000 instructions and 256 host
calls. Public functions validate caller input before activation; provider errors,
budget failures and cancellation discard the candidate without fallback. Error
messages identify the provider without exposing its arbitrary error payload.

`satisfied` observes one supported kind and nonnegative signed-32 level. Its
invocation cannot use any domain host, including count/kind/security. It returns
a strict boolean for the rule's per-requirement satisfaction predicate. C++
receives that fact for status caption/bitmap selection without choosing a threshold.
The default returns security != 10, matching native parent status and its
completed-row trace condition. It uses the same Lua function for both.
Custom providers own consistency between satisfaction, capture, tracing and final
aggregation; the host never derives a grant or a write from this boolean.
No result is persisted. Known levels stay intact under reselection, and a later
observation uses the active provider. This query has no UI navigation or timing
inputs. Provider errors, bad signatures/results, host use and cancellation fail
without a native fallback.

high-security-v1 providers are rejected. A replacement declares v2 and all four
exports. Base 0.168.0/runtime v161 expose this contract; authentication v6, the
body-22 schema, English inventory and numeric patches are unchanged.

Initialization exposes only:

~~~text
require(kind: string, security: integer) -> nil
~~~

Declarations append supported password/cypher requirements in provider order,
at most once per kind. Levels are nonnegative signed-32 integers. A cypher
declaration requires the captured cypher_known input. Returning without a
declaration deliberately prepares an empty set. The default requires known
cypher metadata and declares password/10 followed by cypher/10. It neither
invents difficulty nor supplies a password-only fallback.

Review and finish receive an owned copy of known requirements and expose
zero-based candidate observations:

~~~text
count() -> integer
kind(index: integer) -> string
security(index: integer) -> integer
level(index: integer, security: integer) -> nil
~~~

Reads observe earlier candidate writes in the same query. Writes preserve
requirement identity/order and may update each level at most once. Review may
write only the returned child's matching requirement. Empty returned_kind means
no returning child. C++ validates this binding from a supported kind; it does
not decide whether a level completes that challenge. The default captures
returned levels below 10, preserving older completion on Guest/10 reentry.

Review additionally exposes trace(index: integer) -> nil, once per requirement.
The result retains the request count for later checked world publication.
Default review requests tracing for every level unequal to 10 while Monitor is
running, including previously completed rows on reconnect. These are game trace
requests, not UI cues. Custom rules may change capture thresholds and trace
conditions within the same supported-operation bounds.

Finish instead requires exactly one grant(name: string, security: integer) -> nil
or deny() -> nil. Names are nonempty UTF-8/NUL-free up to 127 bytes. Levels
retain the nonnegative signed-32 bound. Finish can stage level changes on either
outcome; it cannot change the requirement set or request tracing. The default
computes max(1, all levels), denies at or above 10 without changing levels, and
otherwise grants Valid/aggregate and resets every level to 10. A custom rule may
choose different aggregation, principal and reset levels.

The [body-22 storage contract](#high-security-challenge-and-score-storage) owns
durable requirements/levels and the independent optional score. These queries
do not initialize or increment that score. Known saved facts are supplied to
review/finish directly; neither operation calls initialize. GameSession publishes
these candidates through the checked C++ mechanism below. The
[entry controller](#criminal-entry-presentation) presents those outcomes.
[Normal opening](#criminal-session-opening) prepares canonical criminal roles.
[Native control flow and adaptations](evidence/criminal-authentication.md).

### Checked high-security publication

GameSession::prepareHighSecurityReview takes a live HighSecurityPresentation and
the actual previous child from C++ navigation. It passes the retained remote
identity's level, or Guest/10, and the current selected Monitor state to review.
Identity origin does not restrict which previous child can capture that level.
Each requested trace evaluates selected world.security in order against the
preceding candidate progress/RNG. Zero requests run no security event. Levels,
trace state and any selected RNG/schedule changes publish together.

prepareHighSecurityReturn consumes one fresh SessionAuthentication from a
password/cypher child and the live source page's HighSecurityPresentation. It
stages that child identity, parent capture and tracing in one command. Password
returns retain the child's prepared Login security effects before parent trace
requests; cypher returns retain their original page/count proof and add no Login
event. The child kind comes from this fresh operation. The separate review API
still captures retained identity from the actual previous page without requiring
a new same-kind login.

The child result is consumed even if return preparation fails. Ordinary full
authentication and stale/foreign child results are rejected. The command's
authentication() preview remains partial; it cannot authorize an operation.
The controller prepares its parent from the candidate state and selected
satisfaction facts while keeping the source child and its original controls
registered. Failure or discarded preflight publishes neither the identity nor
its levels, Login/trace progress or RNG. commitHighSecurity rechecks the source
page, child proof and captured authority before publishing them together. Only
then may the controller retire the source page. Accepted partial identities
release the child proof so they survive the return. Score counting remains final
Proceed's responsibility.

prepareHighSecurityFinish returns a SessionHighSecurityChange containing final
levels and an optional full SessionAuthentication for permission/view preflight.
A custom deny may still edit levels. A grant stages exactly one C++ score
increment when the historical total is known, with native signed-32 wrap;
unknown totals stay unknown. Newly created players start at zero. Child success,
review, denial, reconnect and credential reset do not increment this count.

These preparations capture the complete canonical world, account authority,
connection, registration and access/security epochs. The page's active predicate
must check its original registrations, including replacement and retirement.
commitHighSecurity rechecks the page and captured facts, then publishes by moves
and swaps without Lua or further draws. Closed/expired views, cancellation and
stale, foreign, moved or consumed commands cannot publish. Observed retirement
and cancellation remain latched. Failed preparation/preflight leaves accepted
levels, score, trace and access unchanged. Record/file bank objects retain their
addresses. Final grants become full operation authority only at publication.

Save/reopen retains levels and score, restores disconnected and recreates no
grant. Known requirements skip initialization even under a replacement provider;
subsequent review/finish use the active selection. These operations add no Lua
hosts or saved fields. The satisfaction query above supplies a separate rule
observation for status presentation. C++ owns the entry presentation below;
the [purchased task](#decypher-task-and-current-page-publication) consumes the selected work rule.

### Criminal entry presentation

Desktop routes a canonical criminal role through RemoteComputerPage's welcome,
HighSecurityPage's parent, UserID or cypher child, and the criminal menu. Names,
addresses and computer types do not infer this role. The parent keeps selected
requirement order and calls satisfied for each row. Status, row shading and menu
permissions observe the active providers. They do not authorize operations.
Known-empty custom requirements still show Proceed so the selected finish rule
can run. Native Create registers Proceed inside its option loop; default
requirements are nonempty and retain its ordinary controls.

Child and final returns prepare and draw their destination before checked
publication, retaining original source registrations until commit. Provider,
catalog, font or drawing errors keep the source page and accepted world. Denied
final outcomes publish their selected level changes and prepared status together.
After success, old callbacks and weak page proofs retire. Remote transitions
reveal task windows before subsequent task dispatch, using the existing C++
window owner and ordering.

The cypher matrix uses CypherGrid's independent presentation stream and accurate
UI clock. Reopening creates fresh cells without clearing captured canonical
challenge levels. Grid clicks only request targeting; they cannot lock cells.
The C++ tool mechanism can lock cells on the current live page. It grants no
authority. CypherGrid prepares owned cell/RNG snapshots before lock publication.
Discarded or failed preparations leave accepted cells and UI randomness intact;
animation, direct locking, another publication or source destruction retires an
older snapshot. Commit rejects foreign, stale or consumed commands before
swapping cells/RNG without allocation. Moving transfers the proof to the new
command. Preparation preserves the animation clock.
Only seed-constructed grids own clonable random state. The injected callable
constructor keeps direct animation/locking but explicitly rejects staged locks,
because its captures may borrow mutable services. These operations are confined
to the UI thread. Proceed authenticates the actual current count through the
selected rule. There are no added Back, Cancel or free bypass controls.

The English remote.criminal.* entry IDs cover title, welcome, child/parent/menu
captions, status, tooltips and explicit denied/unavailable feedback. The title
takes a named computer argument. Reference English uses retail status/Proceed
bitmaps; changed captions use the existing text renderer. Lua gains no UI hosts,
providers, exports or saved fields. Catalog-only changes retain gameplay identity.
Search Records uses the [criminal controller](#criminal-record-presentation).
View Logs uses the [shared computer view](#remote-computer-logs); Security remains
explicitly unavailable. Normal opening prepares
the canonical criminal role; the purchased
Decypher uses the task contract above.
[Native mapping and checks](evidence/criminal-authentication.md#entry-navigation).

## Remote authentication and permissions

`org.hackerelite.base:world.authentication` requires behaviors-v1,
world-authentication-v9 and null state_schema. It exports exactly:

```text
authenticate(address, name, code, registered_name, registered_code: string) -> nil
permits(address: string, name: string, security: integer, operation: string) -> boolean
credential(address, name, registered_name, registered_code: string) -> nil
connection(address, source_address, company, source_company: string,
           running, externally_open: boolean) -> string
cypher(unlocked: integer) -> nil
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

grant is available during authenticate or cypher. deny is available during
authenticate, credential or cypher. Neither is available during module load,
permits or connection.
Names must be nonempty UTF-8, at most 127 bytes, without NUL. Security is an
integer in 0..INT32_MAX. Input strings are UTF-8/NUL-free and bounded by 65536
bytes, with addresses at most 23 bytes. These are engine bounds. Default Lua
preserves native input truncation to 127/63 bytes and semicolon-to-period
sanitization before case-sensitive comparison. It grants the registered agent
level 5 on 128.185.0.8. At 128.185.0.4 the fixed admin/rosebud account receives
level 1; the agent's credentials do not apply there. Ordinary canonical accounts
use their stored passwords/security and the computer's login difficulty.
Remote login logs remain unsupported.

The credential query shares the same account function as authentication.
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
world-authentication-v1/v2/v3/v4/v5/v6/v7/v8 are rejected; examples and checks use v9. Existing standalone saves remain structurally compatible
under the current diagnostic-fingerprint policy.

### Customer bank account authority

The v9 operation vocabulary includes `bank.account.read`, `bank.account.manage`
and `bank.statement.read` without changing exports, hosts or state_schema.
Default Lua permits each at security <=10 on the PlayerBank role and on otherwise unassigned canonical TYPE-8
computers. Manage controls management-menu navigation independently of account
reads and statement reads. Other bank operations remain unsupported. Numeric
customer names/passwords use the canonical account/credential queries and each bank's login difficulty. Human owner text is
not a login identity. A replacement may change the permission threshold or deny it.

[GameSession::remoteBankAccount](../src/game/game_session.cpp) queries that selected
permission under a current full remote principal. It then requires a declared
canonical financial bank at the connected endpoint, looks up the principal's
exact Record Name, and resolves its matching Account Number as a canonical signed-32 decimal
key in that bank. TYPE alone, a remembered code, a public connection, an unpublished
login or a custom principal without a matching account record supplies no account.
Unknown/empty financial domains return no result, without an implicit player-account
fallback. Partial, stale, disconnected or retired authentication supplies no result.
Permission errors retire the grant and propagate a sanitized failure without fallback.

The returned RemoteBankAccount owns a reference, raw human owner/company and current
signed balance/loan values. It is a read snapshot, not an access token. Controllers
must keep their page/session/access lifetime and requery for later polls. Subsequent
queries see current values; existing returned strings/numbers do not alias mutable
world storage. Equal account numbers at different banks remain distinct. A current
account tag reads SessionAccount; it never duplicates or selects a second money
owner. This query changes no Finance selection, account, RNG, route, log or save.
The selected bank.loan-terms query remains the APR authority for the observed loan.

### Customer bank statement authority

[GameSession::remoteBankStatement](../src/game/game_session.cpp) uses the same
canonical account lookup under the independent `bank.statement.read` permission.
Read Account or Manage permission alone grants no statement access. Lua owns the
default security <=10 decision; replacements may deny it or allow a higher level.
The query requires the current full principal and connection/credential scope,
with no fallback to Finance's account or a remembered password.

RemoteBankStatement owns the exact bank/account reference, raw company name and
a variant of `AccessLogBank` or `std::vector<SessionAccountLog>`. Owned accounts return
complete sparse visible/original pairs, including original-only slots and null
versus allocated-empty data values. The current-account tag copies its existing
immutable purchase-log recipes instead of creating another raw log bank or
formatting catalog text in the game layer. A prepared empty statement returns an
empty value; unavailable financial data or authority returns no snapshot.

Snapshots are observations, not access grants or editing targets. Controllers
must retain their own page/access lifetime and requery for later observations.
Queries consume no RNG and change no account, log, route, Finance selection or
saved file. Permission errors retire authority and propagate a sanitized failure.
Body 25 is unchanged. Log-task targeting remains unimplemented.
[Native binding](evidence/financial-missions.md#account-statement-binding-and-presentation)
and the [access check](../tests/financial_access.py) cover this boundary.

### Customer bank pages

C++ Desktop routes declared financial banks through PublicServicePage's public
menu, RemoteComputerPage's UserID form, BankMenu and BankAccountPage. Canonical
bank/company names come from the prepared world. The new catalog ID
`org.hackerelite.base:public-service.bank.userid.subtitle` owns the login subtitle;
the pages reuse existing UserID and bank catalog IDs. No Lua UI behavior is added.
The existing password task can target the numeric customer form using selected
credentials, work and security rules. Discovering a password supplies no grant.

Successful login prepares the menu and its selected account-read, statement-read
and manage permissions before
publishing authentication. Manage permits all five navigation rows; View Account
also requires account Read and View Statement requires statement Read. Disabled rows use dimmed text/icons and have no callbacks.
Default thresholds match the native five-row menu. Custom providers may deny Read
while allowing Done, or admit security levels above the default threshold.

The customer menu and account page capture the session revision, connection endpoint,
access epoch and full principal. Account polls requery the authenticated reference
and selected APR after the existing strict five-second interval. Closing Account
returns to management; Done returns to the public menu on the same connection,
preserving authentication. Disconnect/reconnect retires that authority. View
preparation failure retains the source page; a provider failure still retires its
authority according to the authentication contract. No customer navigation selects
or changes Finance's current account. The Finance shortcut keeps its existing
current-account adapter and behavior.

View Statement opens the shared C++ LogScreenPage with a captured canonical
account reference. It retains the same fifteen physical rows, sparse raw values,
scroll behavior and catalog descriptions as the [computer view](#remote-computer-logs).
Current-account vectors stay as SessionAccountLog recipes; only visible rows
format the selected catalog recipe as data1 before applying the generic From
description. No raw bank or original copy is fabricated for that immutable subset.
`remote.logs.statement.subtitle` owns Account Statement; the title is the raw
canonical bank company. Transfer rows never display data3 receiver names.

Close/Escape returns to the same authenticated customer menu. Updates requery the
captured bank/account under live authority, and compound world changes preflight
their new rows before publication. Failed entry keeps the source menu and world;
retired callbacks cannot act after a connection/grant changes. The Finance
shortcut's legacy adapter does not supply this new canonical read authority.
Log-task targeting and current-account editing remain unavailable.

Known financial worlds restore disconnected without grants or tasks. Reauthentication
and inspection do not rewrite profiles or regenerate saved financial facts.
Transfers, loans, account creation/closure and admin
authentication remain unsupported. Computer login logs use the separate
[access-log rule](#computer-access-log-storage). [Evidence](evidence/financial-missions.md#customer-account-access)
records native destinations, thresholds, binding and lifetime; the
[customer UI check](../tests/financial_customer.py) covers supported default/custom
flows and failure preservation on the local macOS host.

### Criminal and cypher child authority

A present canonical criminal role reports computer_role as criminal, independently
of address, raw name, owner or TYPE. criminal_known observes its preparation
phase. Unknown and known-absent roles stay distinct; neither invents a role from
cypher metadata or a retail address. Role edits, cypher-difficulty edits and
challenge configuration/level edits invalidate captured authentication authority.
Default criminal permissions use records.read at level 10 and logs.read/host.admin
at level 1. Other operations deny. This corrects the generic TYPE-0 threshold
without changing academic/social permissions.

During cypher only, cypher_known() reports captured metadata presence and
cypher_difficulty() returns its nonnegative signed-32 value or rejects unknown
metadata. Account/credential hosts are unavailable. The cypher export receives
an integer count in 0..420 and must emit exactly one grant or denial. Default Lua
grants Admin/1 only with known metadata and zero unlocked cells. Custom rules may
choose another count condition, identity or level. Errors retire the owner with
no fallback; activation preserves typed VM-limit reasons while hiding arbitrary
provider error text.

[prepareHighSecurityFacts](../src/game/high_security.h) initializes only missing
requirements on the present canonical criminal computer, through selected
world.high-security. Known-empty and known populated requirements skip activation,
even under an erroring initializer. Unknown/absent roles do not initialize a
computer from its address or metadata. Preparation validates the candidate and
preserves banks, score, time and RNG. Normal session opening prepares this fact
before capturing authentication. It does not activate criminal world generation.

[C++ cypher page tokens](../src/game/cypher_target.h) bind the owning session,
revision, route, registration, access epoch and weak current presentation.
Closing the token or retiring/replacing the page invalidates pending results.
The presentation active predicate includes current visibility and the original
control registrations.
GameSession::prepareCypherAuthentication reads the real presentation count and
rechecks its lifetime and unchanged count at publication. Accepted identities
release the page proof, so the child identity can survive return to its parent.
No Lua host opens a page or sets a cell.

GameSession marks successful password and cypher identities on configured
high-security computers as partial. A canonical criminal role also requires
this boundary when configuration is missing; it never falls back to ordinary
account access. Password authentication requires a configured password child.
A child identity is observable through remoteIdentity. remotePrincipal supplies
full authority only, so record/mail/file helpers and both live/prepared
permitsRemote reject child access until final aggregation. These
identities do not update requirements or the high-security score. Cypher identity
publication emits no UserID Login event; parent review owns its trace requests.
Connection/session changes, modified metadata, closed views and cancellation
reject stale publication. Restore recreates no partial or full grant.

The C++ CypherGrid owns transient digit/lock animation and samples the accurate
presentation clock twice for an admitted cycle. Its UI random stream is separate
from saved gameplay RNG. It exposes no pack API or serialized state. Native
navigation, draw order and timing are recorded in the
[cypher evidence](evidence/criminal-authentication.md#grid-and-presentation);
page drawing and entry-controller wiring remain pending.

The selected reset rule receives the criminal role, so relocated TYPE-0 criminal
computers rotate admin/readwrite/readonly with the same native password draws.
Reset publication preserves challenge levels and score, and invalidates exposed
account identities. Existing fixed-address reset compatibility remains unchanged.
[Checked parent/final publication](#checked-high-security-publication) supplies
the final authority boundary. C++ entry screens remain pending; these mechanisms
do not yet enable playable criminal entry.

### Initialized authority and known absence

WorldAuthentication copies initialized_world and the independent criminal role
with its canonical computer/account snapshot, including cypher metadata and
high-security requirements/levels. Its initialized_known and computer_role hosts observe only captured
facts during authenticate/credential/permits/connection/cypher, never module load.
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
welcome/menu. Desktop selects banks by canonical financial declaration or initialized
role, and InterNIC by initialized role, preserving
fixed-address compatibility only for unknown preparation. Known absence suppresses
that fallback. Selected world.authentication connection admission remains in force.
Entry adds no Guest record, authentication grant or financial identity.

The bank title formats the canonical computer.company through
org.hackerelite.base:public-service.bank.title with company:string. Lua supplies
that raw name through the existing initialized-computer API. Unknown legacy
computers use the host's existing owner text. The controller never infers a company
from its displayed caption. The ordinary company generator's name-token sources
also remain selected Lua policy.

Catalog IDs under public-service.internic and public-service.bank own
welcome/menu captions, login subtitle and tooltips. C++ owns reveal,
row motion, icon hover art, Return/OK navigation and callback/dialog lifetime.
Connection and page publication preflight text/images/rendering before retiring
the old view. Manage opens customer UserID for a declared financial bank. Without
that declaration, Manage remains unavailable. Bank About/Create/Admin and InterNIC
Browse/Admin give explicit unavailable feedback and retain the public page. Finance
retains its separate current-account route. Full bank/InterNIC task/reset/reopen acceptance
now passes through the preceding initialized-service checks.

These C++ controllers add no UI Lua behavior, host or saved fact. Customer
permissions use the selected authentication contract above. The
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
an entry and removes its callbacks. Record/link pages remain unsupported and
show explicit unavailable feedback when an allowed entry is used.

Admin opens the company administration menu under the existing host.admin
permission. It retains the company title, Admin menu subtitle and native ordered
View logs/page 3, Security/page 5, Console/page 8 and Exit/page 1 identities.
The first three rows use selected logs.read, host.admin and console.open
permissions, respectively. Exit is C++ navigation to the authenticated main menu;
it grants no operation. Security and Console retain explicit unavailable feedback.
RemoteComputerPage captures the grant epoch for this submenu, so replacement
authentication with the same principal still retires its actions.

View logs opens the shared LogScreenPage over the canonical computer bank.
Its title is the company name, rather than the computer's longer raw name.
Close/Escape preflights the administration menu and its current child permissions;
Exit then preflights the main menu. Navigation changes no grant, evidence, RNG or
storage. Failed text, image or renderer preparation preserves the preceding page.
The existing live Log Deleter runs through these rows without a separate tool
implementation. remote.company.admin.* owns the submenu text. This C++ UI
mapping adds no Lua export, feature, provider state or saved field.
Uplink's cypher-gated administration and InterNIC/bank PasswordScreens remain
separate native contracts. [Evidence](evidence/access-log-tracing.md#company-administration).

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
mail variant, with English and authored Unicode fixture text. The default rule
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
separately authored Unicode fixture text. C++ owns their recovered reveal durations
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
The normal encoder rejects an unprepared unknown deadline and writes body 28.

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

## Document ownership

[ARCHITECTURE.md](../ARCHITECTURE.md) owns engine boundaries and library choices.
[UPLINK-ARCHITECTURE.md](../UPLINK-ARCHITECTURE.md) owns native findings and their
implementation mappings. This file owns pack structure, selection, script APIs,
text ownership and compatibility. [The runtime inventory](runtime-inventory.md)
identifies active providers and hosts; [STATUS](STATUS.md) records remaining
acceptance and future work. Maintain current contracts in place; Git retains
retired APIs, release history and per-slice checks.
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

Selected/formatted catalog text uses this layout/drawing path while retaining
the selected entry's locale. Font/coverage errors never switch catalog/provider.
[Drawing evidence](evidence/unicode-drawing.md) records pixel/lifetime checks and
limits. Explicit text inspection uses the developer shape/wrap probes.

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

The live login resolves the selected catalog directly. Static application
previews and their temporary developer text input are retired.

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
Native retail save import is unsupported. See the current save contract for standalone conversions.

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

## Saves and compatibility

Standalone records retain their original gameplay selection, SHA-256 and
release metadata for diagnostics. Restore validates that metadata within each
record and checks the format, version, checksum, agent and gateway. A different
fingerprint in the current installation is allowed. Login leaves the records
intact, and subsequent saves use the normal two-slot publication path.

Current pack resolution selects the providers for the live session. Known saved
world values are restored without rerunning initialization or delivery. Structural
conversion accepts bodies 1..29 and normal saves emit body 30. Bodies 9/10 require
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
Body 22 adds [high-security requirements, partial levels and score](#high-security-challenge-and-score-storage).
Body 23 adds the independent [financial world](#financial-world-storage).
Body 24 adds [typed financial objectives](#financial-mission-objectives-and-claims)
for type-3 assignments/offers. Older bodies retain their existing families.
Body 25 adds optional [computer access-log banks](#computer-access-log-storage);
bodies 1..24 leave those banks unknown.
Body 26 adds the optional captured receiver to type-3 TraceTransfer objectives.
Body 27 admits type-6 assigned/pending missions with required trace_hacker, a
nonempty UTF-8 name of at most 63 bytes identifying PLAYER or a captured person.
Their target is a canonical computer, data/display_file are empty and the first
link equals that target. Other types reject trace_hacker. Bodies 1..26 reject
type 6 without running rules.

Body 27 also permits mission-owned codes and npc_priority on any mission.
Omission means empty codes/false priority, matching the native constructor.
Nonempty codes use the existing known-host, UTF-8/protocol and distinct-pair
bounds; normal encoding omits empty codes and false priority. Decoding does not
grant codes, create accounts, draw RNG, admit work or schedule attempts. Checked
automatic/Contact assignment grants mission-owned codes through rememberCode.
Recent-hack values retain signed int32 wrapping, including negative results.
Body 28 adds optional [NPC status, queues, grants and named attempt events](#npc-status-queues-and-attempt-storage).
Older records leave these facts unknown. Decoding never initializes status or
assigns a pending mission.
Body 29 adds [typed account-change objectives](#account-change-objective-storage)
for type-7 player assignments, offers and NPC queues. Earlier bodies reject type 7;
their existing mission families decode without inventing an objective.
Body 30 adds [captured password-only challenges](#password-only-challenge-storage).
Earlier bodies retain unknown challenge facts without generating a secret.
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

### NPC status, queues and attempt storage

Body 28 optionally carries `npc_world`. Missing or null means unknown; normal
encoding omits unknown state. A known object has signed int32 `player_status`
and `people`, with exactly one unique entry for every canonical population person.
Each entry contains `person`, signed int32 `status`, ordered `links`, remembered
`codes` and ordered `missions`. Person IDs resolve the existing population; this
is not another identity/name/rating owner. An empty cohort requires known-empty
population. Status values are raw captured facts, not a newly defined enum.

Links are distinct known hosts, at most 256. Codes retain host/value order and use
the existing parsed access-code account key, with no duplicate host/key or exact
pair. NPC code values are valid UTF-8, at most 127 bytes, parseable and free of
control bytes. Standalone decoding rejects malformed codes rather than applying
native Agent::Load's destructive cleanup. Each person has at most 256 queued
missions, using the same typed payloads and catalog authority as player jobs.
Queue order survives decoding without payment, grants, RNG or mission execution.
Nonempty NPC queues require a known mission board. IDs are unique across player
assignments, pending offers and every NPC queue, below its shared next_mission_id.
Player draft/pending-mail claims cannot reserve an NPC-owned mission ID.

The canonical world queue gains `npc-dispatch` and `npc-attempt`. Dispatch has
only the existing kind/date/sequence fields, at most one recurring entry, and
requires known NPC facts. An attempt additionally requires `agent`, a nonempty
UTF-8/NUL-free canonical population name of at most 127 bytes with captured NPC
facts. Other kinds reject that payload. Attempts store no mission ID. Repeated
attempts for one person and attempts with an empty current queue are valid.
Date/sequence ordering, strict due boundaries and the fast-clock head shift apply
unchanged. Bodies 1..27 reject the new domain and tags.

Selected [NPC preparation](#npc-mission-dispatch-candidates) now initializes a
missing domain during opening when population is known. The default supplies
zero player/person status and empty grants/queues. This is an explicit standalone
legacy policy, not proof of an older person's native status. Known NPC facts skip
the provider and remain unchanged; unknown population stays unknown. Agent
creation, mission transfer/payment/grants and live event execution remain separate.
Opening does not seed NPC events. A due NPC event currently fails the complete
world preparation atomically; it cannot fall through to offer expiry. The
[private selected dispatch candidates](#npc-mission-dispatch-candidates) do not
publish these facts. [Native persistence and adaptations](evidence/access-log-tracing.md#npc-persistence)
define the recovered source mapping. Body 28 is unchanged by selected preparation;
the initialization export and scoped hosts are part of the script runtime contract.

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
provider-state schema. Current provider/runtime versions are listed in the
[runtime inventory](runtime-inventory.md). See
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
challenges or an authentication grant. [Saved challenge facts](#high-security-challenge-and-score-storage)
have a separate owner; [live authority](#criminal-and-cypher-child-authority)
and [entry presentation](#criminal-entry-presentation) do not follow from storage.

Bodies 1..20 decode both additions as unknown. They never infer the role from
Global Criminal Database, a retail address, Convictions fields or password
difficulty. New keys under older versions, missing keys in body 21, wrong types,
negative/overflow difficulties and dangling/aliased roles reject. Pure decoding
runs no Lua, consumes no RNG and writes nothing. Normal explicit saves write
body 22 with the unchanged envelope/checksum, preserving banks, stable IDs,
raw fields and other world values. Older engines reject this version. Read-only
probes expose only the role reference; private record and credential payloads
remain excluded.

Role/cypher storage adds no rule or authentication grant. The legacy
player_convictions carrier still round-trips independently; a present role's
[canonical bank owns live history](#canonical-player-criminal-history).
[Selected world preparation](#selected-criminal-world-preparation) supplies
missing candidates. Normal opening activation, purchased cypher work,
editing and criminal offers remain separate gates.
[Native mapping and checks](evidence/criminal-records.md#ms8e3a-role-and-cypher-storage).

### High-security challenge and score storage

HESESS01 bodies 22/23 require `state.high_security_hacks` and `high_security` on
all canonical computers. Each is independently nullable for uncaptured facts.
A known score is a signed-32 integer, including negative values produced by
native wrapping. Historical totals in older saves remain unknown. Pure decoding
never initializes or increments it; new-player creation starts at zero and
checked final publication counts successful grants.

A known high_security value is an ordered array of objects with exactly `kind`
and `security`. Supported kinds are `password` and `cypher`, each appearing at
most once. Security is a nonnegative signed-32 integer; zero is known and values
at or above 10 remain representable. A cypher requirement needs known
cypher_difficulty on that same computer. An empty array is a known empty
requirement set; null is unknown. C++ imposes these mechanism/reference limits
without inserting native requirements or choosing success thresholds.

The computer owns both requirements and completed levels independently of any
criminal role, connection or transient grant. Semantic kind identities replace
native child-page indices; UI navigation remains C++. Digits, locks, task work,
remote pages and live authority are not serialized here. The high-security score
belongs to SessionState independently of any one computer or requirement list.

Bodies 1..21 decode both additions as unknown without inference, Lua, RNG or
writes. Bodies 22 and later require both keys, even when null; older bodies reject them.
Unknown kinds, duplicate requirements, missing/extra fields, invalid types/ranges
and cypher requirements without metadata reject during encoding and decoding.
Normal saves write body 28 with the existing envelope/checksum and slot-generation
contract. Known fields retain their order and values under provider changes.
Selected requirement preparation and partial identities are implemented in the
[child authority contract](#criminal-and-cypher-child-authority), and final grants
use [checked publication](#checked-high-security-publication). The
[entry controller](#criminal-entry-presentation) retains the body-22 schema.
[Native persistence and deliberate adaptations](evidence/criminal-authentication.md#saved-facts-and-transient-state).

### Computer access-log storage

HESESS01 body 25 requires logs on every canonical company-world computer. Null
means uncaptured evidence; an empty array is a prepared empty bank. Bodies 1..24
leave this field unknown and reject the added key. Current decoding rejects a
missing key. Pure conversion never creates evidence, calls Lua, draws RNG or
writes a file. Computer log banks are independent of account-owned financial
logs and the current player's catalog-backed purchase logs.

[AccessLogBank](../src/game/access_log.h) is the shared C++ owner for computer and
financial-account raw logs. Its array has at most 4096 slots. Every slot has exactly
visible and original, each null or a raw log. A visible log requires an original;
holes and original-only slots retain their indices. A raw log has exactly date,
source, owner, type, suspicious and data. Date is nonzero unsigned-32;
type/suspicious are signed-32. Source is at most 23 bytes and owner at most 127.
data is exactly three nullable UTF-8 strings of at most 32768 bytes each. Null and
allocated empty strings differ. Text rejects embedded NUL. Append uses the array
extent and owns an independent original copy; it never fills a hole implicitly.

Computer banks participate in complete-world equality and validation. The codec
preserves every visible/original value, including raw historical sources and
owners that no longer resolve to live hosts or accounts. These strings are
stored evidence, not live access grants or developer-log payloads. Financial
account serialization keeps its existing fields and uses the same bank codec.

The [selected log-writing rule](#selected-access-log-writes) prepares missing banks
during live opening and records accepted connection/login/disconnect actions.
Pure decoding still preserves unknown banks. Logs pages, deletion and
investigations remain in [the tracing plan](TRACING_PLAN.md).
[Native ownership/persistence and adaptations](evidence/access-log-tracing.md#computer-storage)
record the recovered computer/account owner and standalone bounds.

### Selected access-log writes

Runtime org.hackerelite.lua-5.5.1.v171 and base 0.177.0 add access-logs-v1 and the
stateless target org.hackerelite.base:world.access-logs. Its four exports are
prepare() -> nil, connect() -> boolean, login(name: string, security: integer) ->
boolean and disconnect(tracing: boolean, traced: boolean) -> boolean. Every call
activates the selected provider through ContentSet. An error or cancellation
discards all candidate edits and makes the live writer inactive; there is no
default fallback. The rule cannot change the clock, RNG, credentials or route.
Body 25 and all provider-state schemas remain unchanged.
The base budgets are 8 MiB heap, one million instructions and 32768 host calls,
covering all 256 computers and a complete 4096-slot bank traversal.

prepare runs after canonical domain/high-security preparation and before live
owners are created, including on restore without a dataset. It must capture every
unknown canonical bank as empty and preserve all known banks. It cannot append
past activity. The default creates empty banks without RNG; native generated
background logs and other access-log producers remain unsupported.

The per-invocation host API uses zero-based computer, route, slot and data indices:

| Host operation | Result and scope |
| --- | --- |
| computer_count(); computer_address(computer); known(computer) | Canonical computer count/address and bank preparation flag. |
| capture_empty(computer) | nil; preparation only, rejects a known bank. |
| route_count(); route_address(hop); route_computer(hop) | Captured route; computer index is -1 when the host has no canonical computer. |
| now() | Current nonzero unsigned-32 game date. |
| count(computer); present(computer, slot) | Sparse bank extent and visible-slot presence. Missing banks or out-of-range slots reject. |
| date(computer, slot); type(computer, slot); source(computer, slot); owner(computer, slot) | Visible raw fields; holes reject. |
| append(computer, date, source, owner, type, suspicious) | Appends independent copies with three null data fields and returns the new slot. Existing raw value bounds apply. |
| set_data(computer, slot, field, value) | nil; fills a string in both copies of a slot appended during this invocation. Existing evidence cannot be rewritten through this operation. |
| mark_suspicious(computer, slot, value) | nil; disconnect only, sets both copies' signed-32 flag on a visible slot. |
| login_text(name, security) | Login only; formats org.hackerelite.base:access-log.login through the selected target's catalog authority. Level uses ungrouped signed decimal text. |

Mutation is limited to route computers for connect and the target for login or
disconnect. Preparation cannot use append/set_data/mark_suspicious. Boolean
results report the selected writer's handled/unavailable outcome, independently
of how many records it chooses to append. The default skips noncanonical route
hosts and returns false for incomplete connection scope or an unavailable target;
it does not fabricate a second log owner for legacy adapters. A canonical unknown
bank rejects live writes instead of silently dropping them.

Default connect writes type 4/source LOCAL at the gateway, type 5/previous source
at relays and type 2/previous source at the destination, in route order. Routing
entries store the next host in data[0]. A successful UserID login writes type 1
with the preceding source and catalog-formatted raw login metadata before the
admin trace evaluation. Invalid credentials write nothing. Disconnect always
appends type 3. An unfinished trace scans visible entries backwards until a
populated entry is more than 300 seconds old. The latest matching PLAYER type-2
entry/source gets paired suspicion 1; otherwise the new disconnect entry gets 1.
The equal five-minute boundary matches. Quiet and fully traced disconnects use 0.

GameSession includes all bank edits in the connection/authentication/security
candidate and complete-world guard. Refused destinations get no connect records;
replacing an existing connection keeps its disconnect effects in the same
transaction. Caught teardown captures the terminal trace before selecting its
disconnect evidence. Publication swaps only banks, preserving canonical computer
and record-bank addresses. Stale commands and failed presentation publish no logs,
grant, trace, RNG or route. Accepted writes emit counts/changed slots and selected
provider at tracing v2, without raw source/owner/data or entered login text.
[Native contract and adaptations](evidence/access-log-tracing.md#connection-login-and-disconnect-writes).

### Remote computer Logs

GameSession::remoteComputerLogs returns an owned address/title/AccessLogBank
snapshot only for the connected canonical computer under selected logs.read
permission. A missing bank remains unavailable, independently of an empty known
bank. The copy grants no subsequent read/edit authority and preserves the current
account, financial banks, RNG and evidence. No new Lua host, feature, provider,
runtime identity or saved field is added by this C++ read boundary.

Desktop's existing test/academic/social/criminal Logs entries open LogScreenPage
after permission and presentation preflight. Close/Escape returns to the same
authenticated menu. The view captures session revision, registration, route,
access epoch and principal; retired connections/grants cannot act through its
controls. Failed entry preserves the previous page and world. Native company
administration reaches the same controller and returns to its submenu.
Other administration routes remain separate. [Customer statements](#customer-bank-pages)
reuse this controller with their own account binding and selected permission.

The page owns fifteen stable rows in reverse physical order. Visible first/last
slots bound the scrollbar span; interior holes remain blank, while original-only
leading/trailing slots do not extend it. Native geometry, parity gradients and
short-date/action formats are retained. Appends preserve the old base and scroll
index until interaction; shrinking may clamp the index and counts below fifteen
reset to newest. Existing scrollbar controls retain an active thumb grab.
Row refresh and compound world publication preflight text before changing the
view; actual bank values remain in SessionState.

remote.logs.* owns headings, tooltips, title/subtitle and action templates;
calendar.short owns dates. Type -1 renders a deleted marker. Types 2..5 describe
connections; type 6/7 retain raw amounts and two bounded data1 tokens. Malformed
transfer metadata gets native invalid-transfer wording. Other missing required
data1 gets an explicit Invalid log label. Actor, suspicious flags, data3 and
original copies never become row text. Catalog edits affect presentation, not
stored evidence. Row clicks capture the physical slot and pass through the
selected Proxy permission before dispatch, including blank rows and clicks with
no selected tool. Denied access preserves selection and publishes the catalog
error. TaskManager consumes an allowed selected tool even when that tool ignores
the log target. The live deletion contract follows below.
[Native evidence and presentation adaptations](evidence/access-log-tracing.md#computer-logs-presentation).

Uplink's Admin row opens a standalone cypher page under selected host.admin
permission. C++ owns page 13, its 420-cell grid, Proceed and menu 2. The same
world.authentication cypher export supplies the principal from the unlocked count;
base grants Admin/1 only at zero. Unlike a configured high-security child, this
proof prepares full access. C++ binds it to the live grid, unchanged count,
canonical role/metadata, connection and access epoch. Proceed preflights the
administration menu before committing once. It adds no Login log/trace request,
parent review or high-security score. The native rows lead to files 14, security
9, Logs 10 and Main Menu 1 in that order. Default files.list/logs.read thresholds
are 1. Files/security destinations remain explicitly unavailable. Logs Close and
Escape return to menu 2; Main Menu returns to 1 and a later Admin visit creates a
fresh grid. Disconnect/restore retire grid and access. All new captions live under
remote.internal.admin, remote.internal.cypher and remote.internal.proceed.
[Native mapping](evidence/access-log-tracing.md#uplink-administration) and
[Desktop checks](../tests/uplink_administration.py).

### Log Deleter rule

Runtime org.hackerelite.lua-5.5.1.v174 and base 0.180.0 provide log-deleter-v1 and
org.hackerelite.base:tasks.log-deleter, implemented in log_deleter.lua. Its
state_schema is null. C++ creates a fresh VM per call and retains no hidden
provider state. The exports
are target(number version, integer slot) -> nil and advance(number version,
integer units, boolean connected) -> nil. LogDeleterRule activates the selected
provider through ContentSet::activate and rejects missing features, extra or
changed exports and non-null schemas. Failure/cancellation retires that rule;
there is no default fallback.

Targeting returns LogDeletionAdmission with work and semantic outcome only.
Advance returns a private bank, work, session RNG state, outcome, ordered edit
descriptors and semantic work samples. Input banks and RNG remain unchanged.
Preparing a result grants no live read/edit authority and is not committed deletion.

The host surface is confined to one copied AccessLogBank:

| Host operation | Contract |
| --- | --- |
| work(string field) -> integer | Captured phase, slot, cursor, required, completed or shift_work. Phase 0/1/2/3 means target/removing/shifting/finished. Slot is -1 or 0..4095, cursor 0..4096 and counters nonnegative signed 32-bit values. |
| count() -> integer; present(integer slot) -> boolean | Physical extent and visible occupancy. present returns false outside the extent; other slot operations require an existing physical slot. |
| date(integer slot) -> integer; source(integer slot) -> string | Require a visible entry. Original evidence is not readable by this tool provider. |
| replace(integer slot, integer date, string source, string owner, integer type, integer suspicious) -> nil | Replace visible properties, with null data fields, retaining the existing original. Require an original and valid raw fields. |
| copy(integer slot, integer source_slot, integer date, integer suspicious) -> nil | Copy a visible entry and its three owned optional data values into another slot, replacing date/suspicion while retaining the destination original. |
| set_data(integer slot, integer field, string value) -> nil | Set field 0..2 on a visible replacement made by this invocation only. Preserve its original. |
| clear(integer slot) -> nil | Clear visible evidence only. Preserve an original-only slot. |
| shift(integer slot) -> nil | Move the next visible/original pair into this visible hole, overwrite its previous original and clear the next pair. Both slots must exist and the next must be visible. |
| resize(integer extent) -> nil | Truncate both arrays together, never grow them. |
| location_count() -> integer; location(integer index) -> string | Retained host insertion order supplied by the caller, at most 256 unique bounded addresses. This is not sorted order. |
| random(integer minimum, integer maximum) -> integer | Existing inclusive session RNG, private until accepted publication. |
| file_access_text() -> string | Producer-authorized English access-log.file-access text for generated replacement evidence. |
| sample(integer phase, integer slot, integer cursor, integer required, integer completed, integer shift_work, string outcome) -> nil | Advance only, before publish; append validated semantic work observations, at most 8200 per call. No mutation. C++ can present intermediate work even if this invocation resets to idle. A provider may omit samples; the final work then supplies presentation. |
| publish(integer phase, integer slot, integer cursor, integer required, integer completed, integer shift_work, string outcome) -> nil | Exactly one validated result, after all reads/edits. No host bank operation may follow publication. |

Mutation and RNG hosts are unavailable during target, module initialization and
after publish. advance may edit only its candidate bank; no host can read or edit
another computer/account, credentials or financial values. Outcome values are
unchanged, admitted, busy, empty, unsupported, removing, shifting, modified,
compacted, finished, disconnected and lost-slot. Ordered edit descriptors contain
kind and physical indices only. Diagnostics observe accepted edits;
a provider's outcome alone does not establish that evidence changed.

The default admits versions 1..4 and sets 60 removal units. It preserves the
separate initial unit, 21-unit shift steps, physical holes, intermediate retained
originals, disconnection and finished reset. Versions 1/2 make native markers;
version 3 copies the first qualifying visible record or draws one location from
native tree preorder and makes Accessed File evidence. Version 4 clears and shifts
both arrays in separate steps. Unsupported versions explicitly reject admission.
The existing session RNG replaces native libc rand, and the two unused initial
shift counters start at zero instead of uninitialized native memory. Large CPU
allocations batch repeated increments without changing the unit boundaries.
Default limits are 8 MiB heap, 10,000,000 instructions and 32768 host calls, covering
4096-slot replacement scans, complete compaction and 256 maximum-length locations. Custom providers can change
admission, work and edits within these bounds; C++ does not infer default outcomes
from counters. Body 25 and existing persistent-state schemas are unchanged.
The runtime/provider change affects live gameplay identity; saved fingerprints
remain diagnostic under the save contract.
[Native contract and deliberate adaptations](evidence/access-log-tracing.md#log-deleter-work).

### Live Log Deleter

GameSession creates LogDeleterTask through the installed Log_Deleter program and
selected tasks.log-deleter provider. SessionLogTarget accepts a typed computer or
financial-account reference only under the current Logs/statement read authority.
It captures the physical slot, task selection, world, principal and session/access/
security epochs. Selected log_target_allowed runs before task dispatch; admitted
tool targeting alone prepares the log-target security event. C++ preflights the
window and any security presentation before publication. Stale, dropped or failed
commands publish no target, trace, bank or RNG change. Failed tool preparation
retires that task; private provider/presentation payloads do not escape errors.

The task retains its accepted source bank, not the subsequently displayed route.
Visible work uses the live connected flag and the original captured source;
hiding the view pauses work. The rule's private world candidate preflights both
the tool caption and affected Logs view, then rechecks task/view/world authority.
Commit swaps only the bank and RNG. A provider or presentation failure publishes
no candidate edit and retires the task. Close cancels remaining work without
rolling back earlier accepted compaction steps. A finished reset requests pickup
only if this task is still the last target tool; later selection is preserved.
Transient task state drops on restore; accepted bank edits persist in body 25.

FileToolWindow owns four controls, movement, pointer pickup/drop, close and
caption reveal. The native Log Deleter profile starts at y=450; targeting moves
to the clicked row over 1000 ms without delaying work. Ordered samples preserve
removing/shifting/finished presentation across a large allocation; they do not
instruct UI navigation or duplicate the Lua work loop. log-deleter.ui.* owns
versioned title, tooltips and status captions. remote.logs.denied.* owns Proxy
errors; remote.logs.unsupported.body explains immutable current-account recipes.
Raw NPC-account logs use the same typed task. Current-account catalog recipes
remain readable but cannot be edited as fabricated paired evidence.

Tracing diagnostics identify selected providers and physical indices. Rejected
Proxy/current-account/stale commands, interruption, failure and completion use
v1; accepted edits and phase transitions use v2. Only checked publication emits
edit success. Completion states whether this candidate changed its bank and
counts retained originals; it never claims that an investigation chain broke.

### Passive log lookup

The current runtime uses log-trace-v2, introduced under runtime v179/base 0.185.0, and
org.hackerelite.base:world.log-trace, implemented in log_trace.lua, with null
state_schema. It exports step(string destination, integer incident_date,
integer skill, integer computer_type, integer company_type) -> nil;
attempt(string hacker, integer skill, integer suspect_index) -> nil; and
attribute(string endpoint, integer suspect_index) -> integer. Replacements
provide all three exports; the prior log-trace-v1 surface is retired.
LogTraceRule uses ContentSet::activate for default and replacement providers,
creating a fresh VM for each bank and attribution query. No fallback runs after
a provider error.

Each step owns a copy of one computer AccessLogBank and observes a supplied set
of canonical source-computer addresses. These are computer-owned logs, including
on TYPE 8 computers, rather than a financial account's separate bank. Addresses
are unique, nonempty bounded raw strings; at most 256 source computers are
captured. Incident dates are nonzero uint32 game seconds, skill is signed int32,
and computer/company types are nonnegative int32. The rule has no RNG, clock,
credential, UI, financial-value or live-world host.

| Host | Contract |
| --- | --- |
| next_visible(integer after) -> integer | Next increasing visible physical slot, or -1. after is -1..extent. Original-only holes stay holes. |
| integer(integer slot, string field) -> integer | Visible type, date or suspicious value. |
| equal_original(integer slot, string field) -> boolean | Compare visible/original type, date, suspicious, source, owner or data1/data2/data3. Null and allocated empty data differ. Lua chooses which fields matter. |
| matches(integer slot, string field, string value) -> boolean | Visible source/owner/data1/data2/data3 byte equality. Null data never matches. |
| has_source(integer slot) -> boolean | Whether the visible source address names a captured canonical computer. It grants no read authority or bank access. |
| restore(integer slot, string kind) -> nil | Copy the original over the visible entry, retaining the original and physical extent. kind is marker or modified. Once per slot; record the index, selected kind and actual value change without raw contents. |
| reject(integer slot, string reason) -> nil | Record one rejected routing candidate per slot. Reasons are source-unavailable, computer-skill or company-skill. It does not stop scanning or mutate evidence. |
| publish(string outcome, integer slot) -> nil | Exactly once. origin/follow require a visible slot; follow additionally requires a captured source and returns that exact address. gateway/missing require slot -1. No lookup host may follow publication. |

All lookup hosts require the active step; module-load calls reject. Failure/cancellation
retires this owner and returns no candidate. Caller input validation does not
retire a valid rule. Default limits are 8 MiB heap, 1,000,000 instructions and
65536 host calls per invocation. Nested bank steps and person-attribution
queries use separate fresh VMs, keeping dense target scans and worst-case
person-tree construction within the existing bounds. Output is a private bank plus
semantic continuation,
matched slot, recoveries and rejected-match descriptors. Preparation changes no
input and emits no committed tracing diagnostic.

The default scans physical order and restores markers at skill >6, modified
non-markers at skill >8. Its modification predicate compares type, suspicion,
source, owner and date, excluding data fields. Recovery happens before the date
test. Candidates must be strictly within incident date minus/plus ten seconds.
Matching type 4 returns the current bank. Matching type 5 follows a valid source
only if current computer TYPE 8 has skill >5 and current company TYPE 6 has
skill >7. A blocked candidate permits scanning later entries. Exhaustion returns
the current bank only for computer TYPE 16; otherwise it is missing.

LogTraceRule::trace captures canonical computer/company metadata and collects
the selected steps without re-evaluating lookup for diagnostics. Continuation
passes the current bank as the next known destination, preserving incident date
and skill. It does not backtrack to later parent records after following a child.
The candidate retains earlier recovery even when the final lookup is missing.
Unknown initial computers, companies and banks have separate unavailable stops;
known empty banks still run the selected policy. Replacements may choose other
valid matches, recovery thresholds or outcomes through the same scoped API.

Native recursion has no proven cycle/depth limit. Standalone traversal stops on
a repeated (bank, destination) pair, then enforces at most 256 admitted steps.
Cycle and depth-limit are explicit unsupported-continuation outcomes, never an
invented origin or missing-match claim. A bank may be revisited with a different
destination. Changed banks are returned in captured world order, observations in
visit order. No candidate is a live edit or a saved investigation. Scheduling,
breach admission and consequences remain separate.
[Native findings and adaptations](evidence/access-log-tracing.md#route-lookup).

#### Target-bank attempts

LogTraceRule::attempt accepts a stable copied company world, one target computer,
a captured person list in native creation order, an index naming the resolved
suspect and signed investigator skill. Each person supplies name and localHost;
remoteHost is not an attribution key. At most 257 unique, nonempty names are
captured (256 population facts plus the independently owned player). Raw name/host
bounds and UTF-8 validation match stored log owners/sources. The suspect name
and any attributed name must fit the native 63-byte mission field. These are
borrowed synchronous facts, not another player/person owner or persisted schema.
A later live caller must capture the player in its native insertion position and
retain the complete facts for checked publication.

A missing target computer or unknown target bank returns a distinct unavailable
candidate without running a VM. A known bank activates the selected attempt
export in a fresh VM. It shares next_visible, integer, equal_original, matches
and restore with step; has_source and reject are step-only. Attempt registers:

| Host | Contract |
| --- | --- |
| clear_suspicion(integer slot) -> nil | Set visible and present original suspicion to zero, once per visible slot. Record actual changes to each copy. Lua chooses which slots qualify. |
| lookup(integer slot) -> string | Once per visible slot. Use its current source/date, the captured target as destination and the unchanged skill to run selected chain steps on the cumulative private world. Return an endpoint or empty string; retain the exact chain stop, visited steps and recoveries. A source absent from the captured computers records computer-unavailable without fabricating a bank. |
| unattributed(integer slot) -> nil | Once after a lookup returned a nonempty endpoint at this slot. Record the selected decision that no person was attributed; no evidence changes. |
| attribute(integer slot) -> integer | After lookup returned a nonempty endpoint, run selected attribute in a fresh VM with that endpoint and the captured suspect. Return a valid captured index or -1. No bank host is available in that query. |
| publish(string outcome, integer slot, integer person) -> nil | Exactly once. attributed requires a visible slot and valid person index/name capacity; exhausted requires slot/person -1. No attempt host may follow publication. |

The attribute export observes only person_count() -> integer,
person_host(integer index) -> string and person_name_compare(integer a,
integer b) -> integer. The comparison uses raw name bytes, normalized to -1/0/1,
with no locale/display sorting. Domain calls during module loading reject. A query
returns a captured person index or -1; other values reject the whole attempt.
It has no bank mutations, publish host, RNG, clock or persistent VM state.

The default restores target evidence before suspicion/owner filtering, with the
same predicate/skill thresholds as step. Matching nonzero suspicion clears both
copies. Only type 2 initiates lookup. It first compares a returned endpoint to
the expected person's local host; otherwise it selects the first matching person
in tree preorder reconstructed from captured creation order. The attempt caches
attribution results by endpoint for that invocation, without repeating lookup or
changing selection.
A nonempty unattributable endpoint emits its semantic observation and scanning
continues; missing/unavailable/bounded chain results remain explicit in the
lookup observations. An attributed result ends the scan immediately. Exhaustion
means the selected target scan ended, not proof that a log was deleted or that
all intervening metadata was available.

Target recovery, paired clearing, nested lookup and unattributed observations
retain invocation order. Nested lookup can revisit the target and change later
physical slots; the outer scan continues over those candidate edits. Earlier
changes survive a valid exhausted result. The final changed banks retain captured
world order. A provider failure, including one after earlier nested recovery,
cancels the entire attempt candidate and retires the shared owner without a
fallback. Invalid caller facts leave a valid owner active. All phases reject
module-load/domain calls, duplicate publication and operations from the other
phase. Logging off/on yields identical candidates and no committed-success record.

Custom providers may choose other valid suspicion/recovery, matching and
attribution outcomes through this same API. C++ validates identities, bounds and
publication shape; it does not enforce the default gameplay predicate. There is
no admission, NPC queue, attempt event, legal effect, save mutation or live
publication here. The future checked publisher must retain these candidates and
handle unsupported lookup metadata/continuations explicitly, rather than treating
an exhausted scan as proof of a complete investigation. See
[native attempt and attribution](evidence/access-log-tracing.md#investigation-attempts-and-attribution).

### NPC mission dispatch candidates

`org.hackerelite.base:missions.npc-dispatch` requires npc-mission-dispatch-v2 and
behaviors-v1, API 1/Lua 5.5 and null state_schema. It exports exactly:

```text
initialize(person_count: integer) -> nil
choose_agent() -> integer
choose_mission(now, notification_date: integer, investigator: string, rating: integer) -> nil
next_deadline(date: integer, initial: boolean) -> integer
```

[NpcMissionDispatchRule](../src/game/npc_mission_dispatch.h) prepares private
investigator and assignment choices. The caller first chooses an investigator,
then passes that choice or a separately generated agent and the resulting RNG to
mission selection. This preserves native agent-before-board ordering and permits
the native factory to return a new agent without rerunning eligibility selection.
The rule does not create people, grant payment/links/codes, move board entries,
modify saved queues, publish attempt events or emit committed tracing diagnostics.
Those effects require the later checked session publisher.

`prepareNpcWorld` fills only a missing NPC domain with a known population. It runs
initialize in a fresh selected VM and validates the complete world before returning
an owned candidate. The export receives the captured person count, including zero,
and observes only:

```text
person_id(index: integer) -> integer
person_name(index: integer) -> string
person_targetable(index: integer) -> boolean
set_player_status(status: integer) -> nil
set_person_status(index, status: integer) -> nil
```

Indices follow captured population order, are zero-based and bounded to 256.
The input is the canonical population, not a name sorted copy or an Agent-only
filter. IDs/names/targetability are immutable observations. Status writes require
signed int32, exactly once for the player and every person. Empty cohorts still
require a player status. Missing/duplicate/out-of-range writes, forbidden phases,
module-load calls, late errors, invalid returns, budgets and cancellation discard
the candidate and retire the owner. No RNG, deadline, assignment, grant or queue
host is available during initialize. Separate exports cannot use its write hosts.

The default uses the recovered Person constructor's zero for every status. C++
constructs empty grant/code/mission containers. For older standalone worlds this
is a declared selected migration policy; the constructor does not prove a past
status. A custom provider can supply other raw int32 statuses. Known domains skip
the export, preserving player/person status, grants, queue order, named events and
RNG even if the newly selected initializer fails. Unknown population remains
unknown without activating the provider. The normal C++ opening invokes this
phase after optional world preparation, including financial records. Publication
uses the existing checked opening/save path; restore preparation writes no files.
No NPC dispatch/attempt event is seeded here.

choose_agent receives a captured creation-order cohort through these hosts:

```text
person_count() -> integer
person_compare(a, b: integer) -> integer
person_targetable(index: integer) -> boolean
person_rating(index: integer) -> integer
person_status_known(index: integer) -> boolean
person_status(index: integer) -> integer
random(minimum, maximum: integer) -> integer
```

Indices are zero-based and bounded to the captured cohort, at most 256 people.
Names are unique, nonempty UTF-8 without NUL and at most 127 bytes. Comparison
uses their raw bytes and returns -1/0/1. Rating is nonnegative int32. Status is
optional signed int32; reading an unknown status fails rather than inventing zero.
The default reconstructs native tree preorder, retains targetable people with
rating greater than zero and status zero, and draws one uniform index, including
a singleton draw. It does not require an Agent subclass or handle. Unknown status
on an otherwise eligible person fails explicitly. No eligible person returns -1,
which requests agent generation; it is not successful dispatch. An empty native
cohort is unsupported. Custom providers may select another captured index or -1.

choose_mission has a separate host context with at most 256 immutable offers:

```text
offer_count() -> integer
offer_type(index), offer_minimum(index), offer_difficulty(index), offer_date(index) -> integer
offer_hacker(index: integer) -> string
offer_priority(index: integer) -> boolean
random(minimum, maximum: integer) -> integer
random31() -> integer
assign(index, attempt_date: integer) -> nil
```

This context also supplies the existing extended numeric bindings and binary32
store. Offers have distinct nonzero uint32 IDs, nonzero uint32 dates, type and
difficulty 0..65535, minimum rating 0..65535 and, for type 6, a nonempty captured
hacker of at most 63 UTF-8 bytes. Other types have no hacker. The investigator
name is bounded to 127 bytes and rating to nonnegative int32. assign may be called
once and records one captured mission ID plus a nonzero uint32 attempt date.
Returning explicit nil without assign is a valid no-assignment result. C++ checks
identity and bounds; eligibility, age, priority and delay are selected Lua policy.

The default scans board order, excluding type 0, excessive minimum rating and
self-target type-6 missions. The first eligible priority job wins without an age
check; its attempt date is notification_date plus a one-to-two-hour draw. Otherwise
jobs whose date plus seven days is strictly before now are sorted by increasing
difficulty, retaining ties. Selection truncates native normal(N>>2,N>>1) toward
zero and clamps negative indices to zero. It then draws a one-to-four-hour delay
from notification_date. Even N=1 consumes the twelve normal draws. Overdue attempt
dates are retained rather than changed to frame time. The native cadence returns
the initial date or prior notification date plus 480 minutes.

Each export uses a fresh ContentSet activation; no Lua locals survive between
calls. Module-load, wrong-context, duplicate assignment, invalid result/date,
provider, budget and cancellation failures discard the candidate and retire its
owner without fallback. Caller fact errors reject before activation and leave a
healthy owner active. Error messages retain safe VM categories and selected
provider identity without raw names or private payloads. Logging configuration
cannot change the candidate or RNG. The provider budget is 4 MiB, four million
instructions and 65536 host calls; maximum-cohort/offer checks cover tree and
stable insertion bounds. Body 27, saved statuses/queues and live dispatch remain
unchanged. [Native scheduling](evidence/access-log-tracing.md#investigator-selection-and-scheduling)
and [the tracing plan](TRACING_PLAN.md) retain the integration requirements.

### Financial world storage

HESESS01 body 23 requires `state.financial`. Null means financial preparation is
unknown; an object with empty banks/people is prepared empty. This domain is
independent of company, person, initialized-computer and criminal preparation.
Bodies 1..22 decode it as unknown without deriving accounts, choosing counters,
running Lua, drawing RNG or writing files. Body 23 rejects a missing key; older
bodies reject the added key. The [selected initializer](#selected-financial-world-preparation)
prepares missing facts during normal opening with an explicit new/legacy policy.

The object has exactly banks and people arrays, each bounded to 256. Each bank
has exactly host, previous_number and accounts. Host references one distinct
canonical TYPE-8 computer. previous_number is a nullable signed-32 allocation
cursor; unknown stays unknown, independently of existing accounts. accounts
retains native decimal-key tree preorder, not numeric order or the RecordBank's
sorted credential order. Duplicate numbers and invalid preorder reject.

Each account has a signed-32 number and a semantic kind:

| Kind | Other fields | Authority |
| --- | --- | --- |
| current | None. Money, person, credential or log fields are forbidden. | Must match the existing player account's bank/number and canonical player-bank initialized role. Reads use SessionAccount and the registered profile name. |
| owned | person, balance, loan, logs | person is a canonical nonzero generated-person ID. Balance/loan are signed-32 raw values, including negative values. logs owns paired raw slots. |

Every bank entry needs exactly one Password-bearing canonical record whose Name
and Account Number equal its decimal number. Every such bank credential needs a
financial entry. Password/Security remain in RecordBank; no second credential copy
is serialized. A bank at the current player's bank must include its current tag,
and an owned entry cannot duplicate that endpoint/number. Distinct canonical banks
can have equal account numbers. Financial banks cannot double as other initialized
services or academic/social/criminal roles. A company's public_host may reference
TYPE 8 only when that computer is a canonical financial bank; TYPE alone does not
grant that capability. Customer/admin UI and permissions remain separate mechanisms.

Each people entry has exactly person, credit_rating, current_account and accounts.
person must exist once in the population and occur once in this array.
credit_rating is signed-32 raw data, separate from the player's existing rating.
accounts is an ordered array of exactly bank/number objects, bounded to 256.
Every reference resolves to an owned account belonging to that same person;
duplicates, foreign ownership and orphan owned accounts reject. A nonempty list
requires an in-range unsigned-32 current_account index. An empty list requires
null. List order is retained separately from bank preorder. Omitted people in a
prepared financial domain have no declared financial facts; decoding does not
create them. Other player-owned accounts and native NPC remembered-code behavior
are not implemented by this representation.

An owned account's logs use the [shared access-log value and bank](#computer-access-log-storage).
Its account-specific JSON fields and authority are unchanged. Historical source/data
strings do not grant access or require a still-existing counterpart account. The
current player's existing catalog-backed purchase logs remain in SessionAccount
and are not guessed into raw logs. No log editing, transfer or investigation rule
is introduced by this representation.

SessionState owns this domain and includes all fields in sameWorld comparisons,
ignoring only storage generation. C++ validates it before encoding and after
decoding. Normal saves use the unchanged HESESS01 envelope/checksum, 4 MiB record
limit and two-slot publication. This representation adds no provider-state schema
or serialized locals. Known financial values survive selection changes without
initialization. Type-3 objectives remain unsupported.
See [native findings and checks](evidence/financial-missions.md#financial-world-and-records).

### Selected financial world preparation

`org.hackerelite.base:world.financial` requires financial-world-v1 and behaviors-v1,
API 1/Lua 5.5, null state_schema and exactly
`initialize(registered_name: string, initial: boolean) -> nil`.
[prepareFinancialWorld](../src/game/company_world.cpp) returns a checked session
candidate. It activates the selected provider only for unknown financial facts;
known empty or populated facts skip providers, resources and RNG. Missing
preparation requires known company, population and initialized-role domains.
The caller supplies initial explicitly. Normal session opening invokes it after
criminal preparation and before challenge facts, mail and initial offers. It
grants no connection, UI or account authority.

Call world once before declarations, then return explicit nil. Common company-world
resource, numeric, RNG, placement and new-object hosts retain their bounds. The
computer display recipes take the named string argument value, as in population
preparation. Existing companies, computers, people, credentials, files and player
money/logs are read-only. Company/person queries observe the captured input;
financial queries observe this invocation's declarations. Indices are zero-based
and person IDs are stable canonical references.

```text
company_count() -> integer
company_name(index: integer) -> string
person_count() -> integer
person_id(index: integer) -> integer
person_name(id: integer) -> string
current_bank() -> string
reference_current() -> nil
financial_bank(address: string, previous_number: integer) -> nil
financial_count() -> integer
financial_host(index: integer) -> string
financial_text(bank, key: string) -> string
financial_flag(bank, key: string) -> boolean
financial_previous(bank: string) -> integer
financial_has(bank: string, number: integer) -> boolean
financial_accounts(bank: string) -> integer
financial_number(bank: string, index: integer) -> integer
financial_owner(bank: string, number: integer) -> string
financial_value(bank: string, number: integer, key: string) -> integer
financial_account(bank: string, person, number: integer, password: string,
                  security, balance, loan: integer) -> nil
financial_person(person, credit, current_index: integer) -> nil
financial_log(bank: string, number, date: integer, source, actor: string,
              type, suspicious: integer, data1, data2, data3: string) -> nil
world_date() -> integer
date(year, month, day, hour, minute, second: integer) -> integer
advance_date(serial, days, hours, minutes: integer) -> integer
```

current_bank returns the captured PlayerBank role or empty string. reference_current
declares that bank once with a value-free current-account tag and unknown allocation
cursor. It copies no money, credentials or logs. financial_bank declares a unique
new TYPE-8 computer with a signed-32 known allocation cursor. Other initialized or
database roles cannot become banks. Bank vector order follows declarations;
financial_number visits native decimal-key account preorder, independently of
sorted login records. financial_previous rejects an unknown cursor. text keys
are company/name, flag keys are running/targetable and value keys are balance/loan.
These expose facts; Lua chooses eligible banks and draws.

financial_account creates a unique signed-32 account on a new declared bank,
with owned balance/loan, canonical person reference and sorted decimal Name/
Account Number/Password/Security credentials. It appends the person's reference
and advances the bank cursor only on success. Security is nonnegative signed-32;
credit, money and loan retain signed-32 values. Each declared person requires
exactly one financial_person call. current_index is -1 for an empty list or an
in-range list index. Terms may be declared before or after account creation;
complete validation rejects absent terms, orphan accounts and foreign references.

financial_log appends an independent visible/original pair to an owned account
on a new bank. The current player's account is read-only. All three data strings
are required by this initializer API, though storage separately preserves nullable
raw log fields. Existing raw-log bounds apply. Calendar/date helpers use the
30-day calendar, signed-32 components and nonzero unsigned-32 serial dates;
advance_date validates the signed offset result rather than saturating it.

The default Lua provider selects the company/password resource paths and parses
the token pools. Names can instead come from custom Lua tables. It declares the
current account, seven bank companies with public/internal/bank computers, one
account per captured person, credit/current selection and paired seeded history.
All population, naming, placement, security, credentials, terms, collision retries
and history choices live in Lua. Missing PlayerBank yields prepared empty without
resources or RNG. If no eligible bank or unused name is available, initialization fails.

For initial=true the default seeds history from 24 February 2010 to strictly before
24 March. Otherwise it starts at the saved world date, so legacy preparation does
not backdate history. History writes logs without transferring money. This separate
phase uses fresh naming pools with exact existing-company exclusion, omits native
mainframes/LANs and uses declared bank order. It does not claim full native startup
RNG parity. [Native evidence and deliberate adaptations](evidence/financial-missions.md#selected-financial-preparation)
define the supported subset. Provider errors, invalid output, limits and cancellation
discard the whole candidate, including RNG, without fallback or caller mutation.

### NPC bank transfer candidates

`org.hackerelite.base:bank.transfer` requires bank-transfer-v1, behaviors-v1,
API 1/Lua 5.5 and null state_schema. It exports exactly:

```text
evaluate(amount: integer, financial_known: boolean,
         source_known: boolean, destination_known: boolean,
         source_balance: integer, destination_balance: integer,
         source_writable: boolean, destination_writable: boolean) -> string
```

Each request activates a fresh selected VM with no domain hosts. C++ captures
the facts; the selected rule returns transferred, refused or unsupported.
Missing account balances are transported as zero;
the known flags distinguish them from real zero balances. Writable means an
owned raw account; a valid current-account tag is known but not writable.
Default Lua returns unsupported for an unknown financial domain. In a known
domain, missing accounts, amount <=0 or
source_balance <amount return refused. Otherwise immutable current-account logs
return unsupported; owned raw account endpoints permit a transfer. Destination balance
is available to replacement policies and does not affect the native default.

[prepareNpcBankTransfer](../src/game/bank_transfer.h) accepts complete bank/account
references, a signed-32 amount and a canonical nonzero population PersonId as the
actor. The registered Player has no identity in this NPC request. A matching human
caption does not turn a population person into the Player. Invalid actors or worlds
fail integrity validation.

preparePlayerBankTransfer accepts BankTransferRequest with the same references
and signed amount, without a caller-supplied actor name or population ID. C++
captures the registered Player identity from the validated input state and uses
the same selected rule and paired-log mechanism. It rejects either registered
current-account endpoint as unsupported before activating the rule, even for a
nonpositive amount or missing counterparty. Native theft attempts may schedule
an event before settlement refusal, so this boundary cannot classify such an
attempt as an ordinary refused transfer. Replacements cannot bypass that gate.
NPC-owned endpoints whose owner caption equals the Player remain NPC accounts.
The candidate supplies no connected-bank, login or Proxy permission; those
authorities and transfer controls remain separate integration work.

C++ returns a BankTransferResult with an owned SessionState candidate only for
transferred. Refused/unsupported outcomes have no candidate. The caller owns
publication and its enclosing world/authority guards. A returned state supplies
no access grant. This boundary changes no live session, profile or saved file.

The mechanism debits then credits with deliberate signed-32 wrapping. Aliased
source/destination references keep the balance and still append both logs. Type 6
and 7 use the captured date, source bank IP and canonical actor name on both sides.
Data1 is the counterpart bank/account, data2 is the signed decimal amount and
data3 is the counterpart owner. Each append retains independent visible/original
copies at the array extent. Loans, order, allocation cursors, credit, other accounts,
queued events, date and RNG remain unchanged. Current SessionAccount logs keep
their existing owner and cannot receive these raw writes.

All bank copies remain private until the complete candidate validates. A second
append/capacity failure, cancellation, bad provider/signature/schema/outcome or
script limit publishes nothing and has no default fallback. Script failures retain
their safe category without private payloads. Replacements may allow zero/negative
amounts or an overdraft; C++ does not repeat the default amount/funds policy.
Canonical writable targets and value bounds remain mandatory.

The operation uses existing account/log values and adds no persistent field
or VM state. Saved fingerprints remain diagnostic; current selection owns later
transfers. TraceTransfer generation composes the NPC operation; the player transfer UI
remains unavailable.
[Native arithmetic and paired evidence](evidence/financial-missions.md#settlement-arithmetic-and-original-evidence)
and the [focused check](../tests/bank_transfer.py) cover this boundary.

### Financial session opening

With an explicit world source, prepareSession runs financial preparation after
company/population/social/initialized/criminal facts and before high-security
facts, mail, initial offers and schedules. SessionOrigin::Created supplies initial=true;
restored unknown facts use false. Missing-state preparation therefore starts history
at the saved date. Known financial domains, including prepared empty, skip the
selected initializer and all its source/RNG access. A source-free structural
opening retains unknown facts; decode never creates a world phase.

The default supported full world now has 120 companies, 252 canonical computers,
eight declared banks including the existing player bank, and financial facts for
all 80 generated people. New bank-company internal servers participate in existing
supported target selection. The extra phase changes subsequent initial offers and
RNG; earlier saved offers remain authoritative rather than being regenerated.
Customer account views use the authenticated read contract above. Initial/live
Balance/Loan offers use the selected generator. Admin identity and transfers remain unavailable.

Preparation and restored publication perform no implicit storage write. First
new-world publication saves the complete candidate once. A first-save failure
retains the prepared financial world for retry without another Lua run. A later
provider/source failure discards the whole opening. Explicit saves persist the new
phase using the existing body-23 contract. Restore starts disconnected with no
transient tasks or account grant. Active provider selection owns later rules, while
known saved banks, money, credentials, history and RNG retain their canonical values.
The [opening check](../tests/financial_opening.py) covers default/custom/empty worlds,
new/legacy origin, failed first-save retry and changed-provider fresh-process records.
The VM, provider signature and record schema are unchanged by this integration.

### Criminal session opening

Frontend creates a starter candidate with SessionCreationFacts::PendingWorld.
This C++ factory mode defers Contact terms and compatibility history; it runs no
second history initializer before the selected registered criminal rule. The
standalone starter/probe mode retains its existing complete-starter behavior.
A caller supplying already known compatibility history keeps that known fact.

With a world source, prepareSession prepares companies, population, social,
initialized computers and criminal facts in that order. Financial preparation
follows before missing high-security requirements, initial offer admission and Contact facts.
The default criminal provider supplies its registered Name/Convictions record;
a custom provider can change those fields through the same selected API.
A present canonical role suppresses the legacy Contact convictions export.
Known absence retains compatibility history preparation. Missing criminal facts
on an older world preserve known legacy history through the migration check.
This supported phase sequence does not reproduce the native full startup RNG
interleaving.

Known criminal roles, banks, challenge levels and scores skip initialization,
including under changed world/record providers. Restored opening remains
structural until selected missing-fact preparation; it publishes disconnected
without tasks, grants or implicit storage writes. New publication saves the
complete candidate once. Provider/source errors discard preparation without
fallback or partial publication. Live authentication consumes the canonical role;
password success alone remains a partial identity until both challenges finish.
Criminal search/edit uses the controller below. Typed criminal offers use the
existing selected generator and deferred mail path. Arrest remains unsupported.
No script host, provider state, record schema or runtime identity is added by
this opening integration.

### Canonical player criminal history

A present criminal role makes its canonical RecordBank the history authority.
SessionState::playerCriminalHistory resolves the first Name equal to the registered
handle and returns its raw Convictions field. A missing computer, record or field
is unknown; a present empty string stays known. Typed lookup preserves exact
saved Name bytes; native text-query sanitization is outside this API. It does not
inspect a fixed IP, raw database caption, account grant or cypher setup.
C++ copies the observation;
selected missions.contact owns eligibility and newline counting through its
existing known/value inputs. Default unknown-history handling is unsupported,
without a clean-history fallback.

Unknown or deliberately absent criminal roles retain the legacy player_convictions
observation. Supporting an absent database with independent legacy character
history is a standalone compatibility choice, not a native missing-database
success path. The carrier remains saved, but a present role ignores it and
Contact preparation never synchronizes it from the bank or initializes a missing
bank field. Missing mission terms can still be prepared independently.
Pure codec inspection and restored opening do not rewrite either owner.

[Native mapping and checks](evidence/criminal-records.md#ms8e3c1-canonical-registered-history)
cover conflicting values, unknown versus empty data, live Contact, custom migration
and fresh-process no-write restoration. Automatic criminal-world activation and
the two-part login remain subsequent work. No Lua API, provider, catalog, runtime
contract or save-body version changes in this authority correction.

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
reject. Normal saves emit body 28 with the existing envelope/checksum; older
engines reject this version. Read-only probes expose only the preparation/role
references, without record/password payloads. No provider, VM host, catalog entry
or gameplay fingerprint changes in this storage-only checkpoint.

Selected initialization prepares these candidates through the API below.
Opening activation and authority/reset/UI-role publication are subsequent work.
Persistence alone does not enable initialized Proxy targets. [Native mapping and checks](evidence/initialized-computers.md#ms8d3b2b1-role-storage).

### Password-only challenge storage

SessionComputer.passwordChallenge optionally owns a SessionPasswordChallenge,
independent of RecordBank account passwords, loginDifficulty, cypherDifficulty
and high-security completion levels. Body 30 accepts an optional computer field
`password_challenge`, either null or an object with exactly `password` and
`difficulty`. The password is UTF-8 without NUL, at most 63 bytes; empty is a
known empty secret. Difficulty preserves the full signed-32 value copied by the
native setter, including -1. This storage range does not admit a live tool action.
Omission/null is unknown; normal encoding omits unknown challenges. Bodies 1..29
reject this new field and decode without inventing challenge facts. Encoding,
decoding and storage inspection execute no Lua, consume no RNG and grant no access.

The field participates in complete-world comparison and checked slot publication.
Probes expose no raw password/challenge payload. Missing-secret preparation,
password-only authentication/log publication, scoped Password Breaker targeting and
InterNIC administration navigation remain unimplemented. Bank administration also
requires native voice/cypher child review. The value is independent of provider
state and the VM surface; the save version owns its wire schema.
[Native evidence and ownership](evidence/password-administration.md).

### Selected initialized-computer candidates

`org.hackerelite.base:world.initialized-computers` uses initialized-computers-v2,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its exports are
`initialize(new_world: boolean) -> nil` and `administration_cypher() -> integer`.
The latter runs in a fresh VM without domain hosts and returns the nonnegative
signed-32 difficulty for a missing canonical Uplink Internal cypher. Default Lua
returns native 300. Opening prepares this metadata independently of initialized
world preparation, including when that phase is already known. Unknown/absent
roles and known difficulty skip activation. This preserves saved/custom values
without regenerating accounts, reading resources or consuming RNG. Cancellation,
invalid signatures/results and provider failures reject the candidate without
fallback or publication. No saved schema changes.

The [runtime inventory](runtime-inventory.md) owns current selection counts and
identity. Runtime v184 binds standalone cypher proofs to current full access and
extends the initialized-computer contract; numeric/RNG semantics are unchanged.

[prepareInitializedComputers](../src/game/initialized_computers.cpp) validates and
copies captured session state, activates the selected provider through ContentSet,
and returns a complete checked candidate plus staged RNG. It never publishes,
saves or falls back after a provider failure. Known preparation, including an
empty role map, skips activation and source access even under a changed provider.
An observed cancellation rejects, including before a known-fact return. Module-time
host calls reject; all domain hosts are scoped to the one initialize invocation.
Private script errors are suppressed at this owner. Limits are the selected
manifest's existing bounded VM/instruction/host-call budgets.

The base initializer allows 2,000,000 instructions, a 1 MiB heap and 1,024 host
calls. Its byte-wise password-pool parser must admit resources up to the host's
65,536-byte bound; the former 200,000-instruction limit rejected the valid retail
24,919-byte pool. The larger bounded budget changes no rule, numeric/RNG order,
host API or saved schema. Budget failure categories survive the sanitized C++
boundary for startup feedback; arbitrary script error text remains private.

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

InterNIC and bank admin PasswordScreen secrets are not generated during opening;
they remain separate from these record-backed accounts. InterNIC has no customer
UserID and retains login_difficulty zero. The bank customer UserID uses native difficulty 100; it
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

### Criminal edit rules and publication

org.hackerelite.base:records.criminal-edit requires criminal-edit-v1,
behaviors-v1 and null state_schema. Its exports are:

```text
can_edit(security: integer) -> boolean
change(action: string, security: integer, proxy_running: boolean,
       history_known: boolean, history: string, conviction: string) -> nil
```

CriminalEditRule activates a fresh selected VM for every call. can_edit is a pure
permission query without domain hosts. change accepts add or clear and exposes
only publish(outcome: string, write_history: boolean, history: string) -> nil.
Exactly one candidate is required. Outcomes are allowed, access-denied or
proxy-denied. A false write flag requires empty output bytes and preserves an
absent or existing field. Denied outcomes cannot carry writes. Module-time
publication, wrong signatures/results, malformed candidates, errors, budgets and
observed cancellation reject without fallback. Failure retires the rule object;
VM locals are never retained between queries. No bank, credentials, UI, RNG or
clock is exposed. The default limits are 256 KiB heap, 1,000,000 instructions
and 32 host calls. Input/output text retains raw external bytes, excluding NUL,
within RecordBank's 32 KiB value bound.

Default Lua permits editing below security 3 and denies changes while a Proxy
is running. Proxy observation comes from the current selected security description:
an enabled, non-bypassed type-1 system. Add replaces history containing exact,
case-sensitive None anywhere; otherwise it appends LF and the input. Empty input
is accepted. Add leaves a missing history field absent. Clear writes exact None,
including when the field was missing. A byte comparison preserves this literal
substring rule in the restricted VM. Custom providers may change permission,
Proxy, replacement, append and missing-field outcomes through the same API.

GameSession binds a command to its canonical criminal role/current route, a full
principal and the existing selected records.read permission. Data records must
have Name and no Password, an explicit integrity boundary protecting credential
records. prepareCriminalEdit captures owned before/after worlds and applies only
the selected optional Convictions write in the copied bank. It preserves IDs,
order/counter, other fields, compatibility history, credentials, date/RNG and
score. The canonical registered-history projection observes accepted edits.

commitCriminalEdit rechecks owner/registry/session/access/security identity,
cancellation, active full principal and the complete captured world by value.
Only storage generation is ignored. It swaps the validated bank without Lua,
allocation, extra RNG or storage writes, retaining live generation. Denied,
foreign, moved, consumed, reset, disconnected or stale commands cannot publish.
Known edits reopen under a changed provider without invoking this rule or
restoring grants. Record/body and provider-state schemas are unchanged.

C++ owns search navigation/timing, selection, input clearing, refresh and dialogs.
An accepted Add clears input even when no field was written; Clear does not clear
input. Native success has no extra modal. These are controller responsibilities,
not rule hosts. The controller below presents these operations; ordinary offers
use missions.generate. Arrest remains unavailable.
[Native contract](evidence/criminal-records.md#search-and-mutations).

### Criminal record presentation

[CriminalRecordPage](../src/app/criminal_record_page.h) owns the query dialog,
record scan, photos, history and Add/Clear controls. Desktop replaces it with
the criminal menu on Cancel, Done or an unconsumed Escape. C++ owns navigation,
input and drawing; Lua supplies can_edit and checked change outcomes through
the existing rule above. There is no UI provider, new host or saved cursor.
Catalog IDs remote.criminal.search.*, record.*, proxy.* and value supply text.
The value message takes a named string argument. Catalog-only changes retain
the gameplay selection and VM contract.

Each controller starts its scan timestamp at zero. An admitted presentation
update requires an interval strictly greater than 100 ms and shows one record,
including during game pause. ASCII case comparison follows display. A nonmatch
advances the mutation cursor while retaining the shown record; Add/Clear use
that cursor. No catch-up loop exists. The integer frame-clock bridge rejects
negative signed-wrap intervals; it is not an equivalence claim for every native
fractional-clock value. Query capture is bounded to 127 bytes at a grapheme
boundary. Missing Convictions retains its prior caption; an unknown person
still shows Name and photo0. Name stays on one clipped line; history wraps and
clips vertically within its permanent border. Authored Unicode uses the measured
fallback renderer inside these bounds.

An edit first prepares the selected bank candidate, formatted name/history,
photo, glyphs and optional cleared input. Original control registrations,
connection/principal, captured bank, cursor, frame and input proofs must remain
current before checked publication. Accepted Add clears input, including a
missing-field no-op; Clear retains input. Success adds no modal. Proxy/permission
denial retains the bank and draft. Preparation failure or stale/retired controls
cannot publish either. Page navigation reveals hidden task windows before later
task work. Restore rebuilds disconnected without grants, tasks, search or draft;
saved history appears after a new connection/search. Arrest, Logs and Security
have explicit unavailable feedback without invented effects.

[The controller check](../tests/criminal_record_page.py) covers default/custom
policy and captions, actual Proxy work, preflight rollback, hidden/retired views,
clipping pixels and separate-process saved captions without storage writes.
Its entry fixture locks cypher cells through the existing C++ mechanism; the
separate purchased-Decypher check owns that tool's full entry workflow.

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
View Logs uses the [shared computer view](#remote-computer-logs). The separate
generic Records screen remains unavailable.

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

### Financial mission objectives and claims

Record body 28 retains the type-3 objective key `financial_query`. It contains
signed-32 `account`, raw `mode` and
`receiver`. Mode is exactly `Balance`, `Loan` or `TraceTransfer`. Balance/Loan require
null receiver and observe the current numeric value at delivery. TraceTransfer
requires a captured receiver name, nonempty UTF-8 without NUL and at most 63 bytes.
The captured name is independent of later person/account names; it is not a person
reference or a transfer-log query. C++ SessionFinancialQuery owns these values.
The existing target is the bank address, bounded to 23 bytes and referencing a
saved host. Type-3 data/display_file are empty and record_change is forbidden.
Details retain contact without requiring target_file. Other families reject
financial_query. Missing/extra/wrongly typed fields, out-of-range accounts, unknown
modes, a name on a numeric objective or an invalid trace name reject atomically.
No numeric answer is cached; names are never truncated to fit.

Bodies 24/25 retain their exact two-key account/mode shape and admit only
Balance/Loan. Pure decoding adds null receiver without Lua, lookup, RNG or writes.
Bodies 1..23 retain supported mission families without synthesizing a financial
objective. Inspection and explicit saves preserve objectives, claims, payment
terms and canonical financial facts. The envelope, four-MiB bound and two-slot
publication are unchanged. Probes report the same structured financial_query,
including nullable receiver. The source account need not currently exist;
evaluation handles missing facts explicitly.

During selected missions.board initialization, offer accepts type 3. Declare its
objective exactly once before returning nil:

```text
offer_financial(offer_id: integer, account: integer, mode: string) -> nil
offer_financial_trace(offer_id: integer, account: integer, receiver: string) -> nil
```

The first host accepts Balance/Loan; the second constructs TraceTransfer. The
offer supplies the bank through target. Both validate signed-32 account,
ownership/type, duplicate calls and objective integrity. Module-load calls and
missing objectives reject the entire candidate. mission-board-v6 has no additional
export or provider state. Default admission uses existing rank/Contact/payment
rules for all three modes. Default generation emits all three through the
[financial generation contract](#financial-generation-policy), including checked
money/log effects for TraceTransfer.

`org.hackerelite.base:missions.financial-query` requires financial-mission-v2,
behaviors-v1 and null state_schema. It exports exactly:

```text
evaluate(recipient, body, contact, captured_description, bank: string,
         account: integer, mode, receiver: string) -> string
```

C++ activates a fresh selected provider for every query. receiver is the captured
name for TraceTransfer and the empty string for numeric modes. Hosts available
only during evaluate are account_known() -> boolean, balance()/loan() -> integer,
contains(value, needle: string) -> boolean and ascii_contains(value, needle: string)
-> boolean. Values are signed-32 observations of the source account captured by
SessionMail at delivery. Unknown/empty financial worlds and absent bank/account
references supply account_known=false; balance/loan reject without known values.
contains uses literal byte substrings. ascii_contains first folds only ASCII A..Z
in both strings; non-ASCII bytes are unchanged. Both validate UTF-8, exclude NUL
and limit each input to 32768 bytes. The provider has no other accounts, mutable
world, grant, UI, RNG, clock, payment or storage hosts.

Default Lua first requires exact recipient/contact and a body substring matching
the captured claim description. Missing source facts return unsupported for every
mode, including TraceTransfer. Balance/Loan search for the current signed decimal
value. TraceTransfer uses ascii_contains(body, receiver). There is no numeric
parsing, token boundary, attachment answer or proof of account access. For example
100 matches 1000 and zero matches 2010. Numeric answers can become inaccurate
after sending; the trace name stays captured.

Results are unmatched, inaccurate, completed, rejected, unsupported or
not-responsible. A custom provider may replace this predicate and its missing-fact
policy through the same observations. Invalid results, errors, forbidden hosts,
limits and cancellation reject without fallback. The query preserves safe
ScriptError categories when wrapping provider failures. world-mail-v8 exposes the result through process-only
financial_result(index), requiring a captured claim. Default mail turns inaccurate
into `org.hackerelite.base:mail.incomplete.inaccurate` and not-responsible into
`org.hackerelite.base:mail.incomplete.not-responsible`. Both consume the queued
reply and retain the assignment for retry. Unsupported facts reject dispatch
without an incomplete response or partial reward. Earlier feature versions do
not satisfy these contracts; replacements must declare the current features and
query signature explicitly.

Completion uses the existing common full/half/already-paid path, Uplink difficulty
score, responses, link hiding and assignment removal. Default type-3 Neuromancer
delta is zero. Abandonment uses -2*difficulty Uplink with no refund or moral-score
change. C++ publishes account/log/rating/message/queue effects only after complete
candidate validation. Late failure or a stale world retains accepted state. The
query never modifies a financial account. Current providers own queued claims
after restore; saved gameplay identity remains diagnostic.
[Native evidence and checks](evidence/financial-missions.md#deferred-completion-and-consequences)
define the default comparison and deliberate integrity limits.

The [paid journeys](evidence/financial-missions.md#custom-rules-and-saved-recurrence)
earn access through actual paid work and read generated objectives through the
customer UI. Default/custom claims and rewards, retained typed assignments,
complete fresh-process records and three controlled world/RNG projections pass.
Reselected Lua predicates/rewards own saved work and further recurring generation;
catalog changes reach the existing C++ views. Local retail-asset inspection fixes
the gameplay resource inputs while changing presentation assets. Both restored
continuations preserve profile bytes and modification times.

### Account-change mission completion candidates

`org.hackerelite.base:missions.account-change` requires
account-change-mission-v1, behaviors-v1 and null state_schema. It exports exactly:

```text
evaluate(source_bank: string, source_account: integer,
         destination_bank: string, destination_account: integer,
         amount: integer, source_balance: integer, destination_balance: integer) -> string
```

The two balances are captured objective values, not current observations.
[evaluateAccountChangeMission](../src/game/account_change_mission.h) accepts an
AccountChangeObjective with both FinancialAccountReference values, signed-32
amount/balances and optional current AccountChangeMissionValues snapshots. A
snapshot contains its signed balance and raw AccessLogBank. The caller owns
canonical lookup and the snapshots for the synchronous call. Equal references
require equal known/unknown facts, balances and complete banks. Bank identities
are nonempty UTF-8 without NUL, at most 23 bytes. Raw banks retain their existing
integrity limits. Invalid caller facts reject before provider activation.

Every query activates a fresh selected VM. Only during evaluate it exposes:

| Host | Result and scope |
| --- | --- |
| known(side: string) | Boolean snapshot availability. Side is exactly source or destination. |
| balance(side) | Signed current balance; unknown facts reject. |
| log_count(side) | Original-array slot extent, including holes. |
| log_exists(side, index: integer) | Whether that physical slot has an original; visible-only reads are never substituted. |
| log_type(side, index) | Signed original type; a hole rejects. |
| log_data_mask(side, index) | Integer bits 0..2 report non-null data1..3. An allocated empty string has its bit set; a hole rejects. |
| log_data(side, index, field: integer) | Original data string. Field is 0..2, and a null value rejects. |
| contains(value, needle: string) | Literal UTF-8 byte substring. Both inputs exclude NUL and are bounded to 32768 bytes. |

Indices must be in range; hosts do not retain mutable banks or grant later
account access. There is no mail body, attachment, clock, RNG, settlement,
payment, credential, UI or storage host. The provider budget is 8 MiB heap,
1,000,000 instructions and 65,536 host calls. The original-data mask keeps
worst-case reads of two full 4096-slot banks within the existing host-call cap.

Default Lua requires both accounts, reads source type-6 originals followed by
destination type-7 originals and preserves physical order. A matching counterpart
bank/account substring with exact signed decimal amount returns completed on
either side. Missing required transfer data returns unsupported when visited;
earlier matching evidence stops the search. With no matching log it applies
the captured-balance inequalities with signed-32 wrapping. A failed condition
returns not-transferred when either balance is unchanged, otherwise
incorrect-amount. The [native evidence](evidence/account-change-missions.md)
defines these rules and their required completion consequence.

Results are exactly completed, not-transferred, incorrect-amount or unsupported.
Custom rules may replace the evidence/balance and missing-fact policy. Unknown
results, forbidden/load-phase hosts, invalid indices, exceptions, budgets and
cancellation reject without fallback, preserving safe ScriptError categories.
No query changes its input snapshots or publishes an effect.

This candidate remains independent of the typed persistence contract below.
Board authoring, admission, deferred mail and generation do not enable type 7.
No catalog text is added before a controller consumes the result. Scoped
settlement, the -10 moral delta and required money-transfer investigation must
publish together before live completion. This query is not paid gameplay acceptance.

### Account-change objective storage

Record body 29 adds optional SessionMission.accountChange, using the same
AccountChangeObjective as the selected query. It is required exactly for type 7
on assignments, board offers and NPC queues. A mission retains empty data and
display_file; target must equal its source bank. Both bank identities must be
nonempty, NUL-free UTF-8, at most 23 bytes, and resolve known canonical hosts.
No caption, credential or second money/log owner binds the objective.

The required account_change object has exactly these fields:

```text
source: { bank: string, number: signed int32 }
destination: { bank: string, number: signed int32 }
amount: signed int32
source_balance: signed int32
destination_balance: signed int32
```

Nested references reuse the financial world's bank/number encoding. Booleans,
floating-point numbers, out-of-range integers, missing/extra fields and foreign
objective variants reject. Same-bank/same-account references, zero and negative
values are preserved. Captured balances are not compared with today's balances
or rewritten on decode. A missing financial domain/account remains unavailable
to the query; persistence never fabricates one to satisfy a historical reference.

Normal encoding adds account_change only for type 7. Bodies 1..28 preserve their
existing families without Lua, RNG, initialization or writes, and reject the
new tag/type. Explicit later saves emit the current body through normal generation-checked
two-slot publication. All captured fields participate in complete-world guards;
player/NPC/offer IDs retain their existing shared counter and uniqueness rules.

This changes no Lua feature, export, host, provider state or runtime contract.
No Lua authoring host is added here. C++ rejects automatic/Contact admission of
stored type-7 offers as an unsupported operation, including upfront payments
and grants; generic Contact negotiation cannot bypass the missing mechanisms.
Deferred completion, settlement and investigations remain separate work.
The record/storage checks cover signed objectives, aliasing, three owners,
old-body preservation, malformed fields, failed/stale saves and fresh-process
inspection under a replacement query that errors if activated. Inspection keeps
profile bytes and modification times unchanged; later saves retain exact facts.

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
invoking Lua or writing files. Subsequent explicit saves use body 28. Malformed,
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

Typed record authoring uses session-initialize-v6, current mission-board-v6 and
world-mail-v8. Existing record exports and host signatures retain their contracts;
the financial additions do not change record predicates. State schemas remain null
and current saves retain the body-17 objective fields in body 28. These hosts declare
or evaluate typed world facts; none controls navigation, focus, presentation timing
or UI audio.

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
Search admission still uses selected world.authentication. View Logs uses the
[shared computer view](#remote-computer-logs) under its independent permission.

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
world.population exports. Numeric/RNG semantics are unchanged.

[prepareCriminalWorld](../src/game/company_world.cpp) validates/copies a session
and activates the selected provider only when criminal preparation is unknown.
Missing preparation requires known company and population facts. Known absence
or a known role skips activation and source access. The candidate appends new
companies/hosts/computers; existing people, banks, IDs, roles, files, missions and
fields remain read-only. RNG publishes only with a valid complete candidate.
Provider errors, malformed output, budgets and cancellation fail without fallback
or caller mutation. Full-world opening calls this API after initialized computers
and before challenge authority, initial offers and Contact facts.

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
unchanged. C++ rejects a missing-phase candidate with a present role if its
registered history would differ from the known legacy carrier. This migration
integrity check applies to default and custom providers. Known phases skip it,
so later canonical edits remain authoritative while the compatibility carrier
can retain older bytes. Normal opening preserves this authority boundary.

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
native wording. T12a2c retires the earlier unsupported-receipt feedback. The English catalog contains 174 Help entries. Native text hashes and attribution are in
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
