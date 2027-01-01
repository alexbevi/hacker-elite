# Fines and investigations

Fines and investigation offers are issued through captured game events. See
[legal consequences](security.md#caught-legal-request-candidates) for execution,
[mail](mail.md#fine-confirmation-mail) for confirming payment and
[NPCs](npc.md#saved-trace-attempt-execution) for investigation attempts.

## Fines

### Selected fine generation

hacker-elite:missions.fine requires fine-mission-v2 and behaviors-v1,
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
| fine_due_recipe(key, named_month) | Select one authorized date message before emitting the fine. True supplies string `month_name` and integer `second`. False supplies integer `month`. Both supply integer `year`, `day`, `hour` and `minute`. |
| fine(bank, account, amount, due, payer, contact, payment, payment_status, difficulty, employer_key, description_key, details_key) | Emit exactly one typed result. |

fine validates captured bank/account indices, signed amount/payment, nonzero uint32
due date, payer UTF-8 up to 63 bytes, contact UTF-8 up to 127 bytes, status -1..2,
difficulty 0..65535 and catalog authority. Strings reject NUL. It supplies employer
argument company, description argument amount, and full-detail arguments offence,
bank, address, account, amount, due and contact. Offence renders the captured recipe
for the full instructions; the independent objective retains that original recipe.
The factory formats the emitted deadline using the chosen recipe and stores the
result as the English `due` argument. Providers that omit the selection use the
long calendar date. The saved objective retains the numerical deadline.
Missing, duplicate or invalid results fail.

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

English keys are hacker-elite:missions.fine.description and
hacker-elite:missions.fine.details. Existing
hacker-elite:world.company.name owns employer display. No successful tracing record is emitted
for this private work. [Native mapping](../evidence/fines.md#selected-fine-generation),
[default/custom and saved-value checks](../../tests/fine_generation.py).

### Selected Player fine assignment

hacker-elite:missions.fine-assignment requires fine-assignment-v1 and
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

`hacker-elite:missions.fine-payment` requires `fine-payment-v1` and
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
deferred canonical observations. [Daily phase dispatch](#known-daily-phase-dispatch)
processes due checks. The payment query does not admit an assignment.
[Native mapping](../evidence/fines.md#selected-payment-predicate),
[default oracle and replacement checks](../../tests/fine_payment.py).

### Unpaid-fine legal requests

`hacker-elite:missions.fine-failure` requires `fine-failure-v1` and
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
`hacker-elite:`. The fine's old deadline does not supply these request dates.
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

`hacker-elite:missions.fine-expiry` requires `fine-expiry-v2` and
`behaviors-v1`, API 1/Lua 5.5 and null `state_schema`. It exports
`check(now: integer) -> nil`,
`next_deadline(previous: integer, initial: boolean) -> integer` and
`initialize(now: integer, new_world: boolean) -> integer`. Version 1 providers
are rejected because they lack explicit missing-phase policy.
The selected expiry rule receives the processing date and these invocation-only hosts:

| Host | Result and scope |
| --- | --- |
| mission_count() | Player assignment count in the invocation's index view. |
| mission_type(index) | Signed mission type at the zero-based index. |
| due(index) | Captured nonzero uint32 due date of a typed fine. Other families reject. |
| fail(index) | Select the typed fine at this index for follow-up. Other families reject. |

Providers declaring `fine-expiry-indices-v1` see the captured assignment list.
Selecting a fine leaves all indices and the count unchanged for that check.
Each index can be selected once, and selections apply in the order Lua calls
`fail`. Older providers see the private list shrink and its indices shift after
each selection. The effect plan verifies the selected mission ID, amount and
due date before scheduling and removal. The bundled rule scans the captured
list in order and fails only type 20 with `now > due`. Equality stays assigned.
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

The [stateless pack event](sessions.md#stateless-pack-events) `mission-due-check`
uses its [Lua handler](../../packs/hacker-elite/src/game/missions/fine_expiry_event.lua)
after recipient and mail preparation. Its declaration registers
`"event_effect": "fine-expiry"`, which replacement handlers inherit. Packs
can register the effect on their own stateless events.

The bundled handler calls `host.apply_fine_expiry(rule)` with
[`missions.fine-expiry-flow`](../../packs/hacker-elite/src/game/missions/fine_expiry_flow.lua).
This operation requires `pack-fine-expiry-flow-v1` and a registered fine-expiry
effect. The selected stateless flow requires `fine-expiry-flow-v1` and exports
`run() -> nil`. It uses the named expiry, follow-up and removal operations
below and must complete the plan before returning. Rule IDs resolve within the
owning pack and the selected provider's pack. The handler can apply only one
expiry plan and chooses its successor separately.

Handlers using `pack-fine-expiry-effects-v2` can select an expiry rule by
name only on events registered for this effect. The v2 feature builds on `pack-fine-expiry-effects-v1`, `fine-expiry-v2` and
`pack-event-cadence-v1`. Handlers using v1 alone retain their original
feature-based access. Call `host.select_fine_expiry(rule)` once with a
stateless fine expiry provider under the
[event cadence namespace rules](sessions.md#recurring-cadence). The bundled handler chooses `missions.fine-expiry`
for both expiry and cadence. The host operation returns the count of selected
fines. The check observes a compacting assignment list while the private world
retains the selected fines for the next step.
With `pack-fine-followup-rule-v1` (runtime v1092), the handler calls
`host.select_fine_followup(rule)` before `host.remove_expired_fine()` for
each selected fine in check order. The first call resolves the named
stateless [unpaid-fine rule](#unpaid-fine-legal-requests) using the same
namespace rules as the expiry selection. Queued reasons retain that rule's
qualified ID and catalog key. The second call verifies the same
assignment and removes it. The handler must finish every selected fine
before returning. The bundled handler names `missions.fine-failure`.
Handlers without the feature call `host.schedule_fine_followup()`. Starting
in runtime v1256, this callback and the immediate legacy expiry effect select
the unpaid-fine rule once per dispatch, when first needed, through the
stateless [follow-up selector](../../packs/hacker-elite/src/game/missions/fine_followup_compatibility.lua).
It requires `fine-followup-rule-selector-v1`, exports `select() -> nil`,
and binds a rule with the same namespace rules as the legacy expiry
selector below. The bundled selector binds `missions.fine-failure`.

Legacy handlers can call `host.expire_due_fines()` or declare
`fine-expiry-effects-v1` and call `host.prepare_fine_expiry()` followed by the
split operations. They can use `host.fine_expiry_deadline(date)`, or call
`host.apply()` followed by `host.next_deadline()` on the original event.
Starting in runtime v1271, both immediate operations invoke the
[legacy expiry flow](../../packs/hacker-elite/src/game/missions/fine_expiry_legacy_flow.lua).
It requires `legacy-fine-expiry-flow-v1` and exports stateless `run() -> nil`.
The flow completes selection before requesting and removing each fine in check
order. It uses the same staged operations as the split interface and must
complete the plan before returning.
 Starting in runtime v1254,
these callbacks share one lazy selection per dispatch from the stateless
[compatibility policy](../../packs/hacker-elite/src/game/missions/fine_expiry_compatibility.lua).
It requires `fine-expiry-rule-selector-v1` and exports `select() -> nil`.
Call `host.bind(rule)` once with a bare name in Hacker Elite or a qualified
name in Hacker Elite or the selector provider's pack. The bundled selector
binds `missions.fine-expiry`. A handler must pick one effect path. The
live scheduler identifies the original daily phase by pack and event name.
A completed queue requires that check for a known enabled phase. An additional
registered event retains its own owner and name when it recurs.

Dispatch preserves strict event-date comparison, the detached due-prefix order
and at most two scheduler passes. The default callback composes fine removals and
legal requests, then asks for the next deadline from the prior event date.
The dispatcher requires a strictly later successor and inserts it after any
legal requests, preserving equal-date sequence
allocation. When several checks are due together, each uses the assignments
left by the preceding callbacks and schedules its own successor. Default
recurrence remains 1440 minutes, even when processing is late.
[Native paired dispatch](../evidence/fines.md#tied-daily-checks).

The dispatcher owns the private world and its detached queue while callbacks run.
Fine expiry stages removals in that world, and its unpaid-fine child supplies
captured requests to the same queue. Complete SessionState validation runs after
all due callbacks and successors have been composed and the queue is reattached.
A child, later callback, deadline, capacity or sequence failure discards the
private world and queue. Stale publication rejects the whole prepared result.

Desktop uses its existing mission-count notification preflight before publication.
Due removal adds no completed-mission count, so it does not stage the completion
success cue. Rendered and audible acceptance remains separate from these checks.

Opening retains known phase dates and enabled/disabled history without running
expiry. The initialization policy below prepares only unknown history. Assigned
Player fines may reopen. Fine offers and NPC queues retain their opening gates.
Legacy typed checks convert in place to stateless pack events, retaining every
deadline and sequence. A known disabled phase has no pending check.
[Checks](../../tests/lua/scenarios/fine_due_dispatch.lua) cover default/custom due policy and
cadence, processing-time legal dates, adjacent removals, confirmation before due
checks, strict equality, two-pass catch-up, equal-date insertion, late child and
deadline failures, queue bounds, stale publication and matching uninterrupted
and restored continuation. These checks use authored runtime facts. The
[earned fine journey](../../tests/fine_failure_journey.py) covers the desktop
presentation and retained consequences.

### Daily phase initialization and diagnostics

`initialize(now, new_world)` is a host-free query. The
[Lua opening schedule](mission-scheduling.md#opening-registration)
interprets zero as a disabled phase and a positive uint32 result as an enabled
phase with an initial `mission-due-check` deadline. The default starts at now
in new worlds, following native type 4 after security reset and before offer
expiry. Restored unknown history starts at now +1,440 minutes. This is standalone migration policy because native warm-up is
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

Committed tracing v1 reports expiry removal and request counts and both selected
providers. Tracing v2 reports removed IDs. If several expiry providers remove
fines in one update, tracing reports the expiry provider as `multiple`. Empty scans,
preparation, dropped or stale candidates and failures emit no successful expiry record. Records omit
offence, payer, destination, receipt and message text. They do not claim a legal
outcome or log-led hop. Provider identifiers are captured during preparation so
publication performs no content lookup. [Checks](../../tests/fine_schedule.py)
cover native new-world order, explicit restored policy, disabled/preserved phases,
minimum/maximum initial dates, restored-date overflow, instruction/heap/cancellation
failures and malformed providers, plus late rollback, logging equality, bounded
catch-up and fresh-process captured legal continuation under erroring
initializer/request replacements.

## Investigations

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

On a caught LAN pursuit, the selected
[`world.lan-catch`](../../packs/hacker-elite/src/game/lan/catch.lua)
behavior runs `run() -> nil`. It calls `host.select_investigator(rule)`,
`host.assign_investigation()`, `host.queue_npc_attempt(event)`, and
`host.disconnect()` once each, in order. The host rejects an incomplete or
out-of-order flow before publishing the candidate. A bare investigator rule
or event name resolves in the base pack. A qualified name can identify the
base pack or the selected flow provider's pack. The event must register the
`npc-attempt` effect and accept the captured investigator's name. Older catch
flows can call `host.schedule_attempt()` to queue `hacker-elite:npc-attempt`.

The bundled flow selects the shared
[NPC selection rule](npc.md#checked-npc-uptake). It can create an agent when
the eligible cohort is empty. The selected
`hacker-elite:missions.lan-investigation` behavior requires
`lan-pursuit-v1` and exports
`lan_caught(date: integer, target: integer, hacker: string) -> string`.
The target is the one-based canonical computer index and the hacker is PLAYER.
The default calls the same type-6 factory as other computer investigations,
with no ordinary breach gate, duplicate check or news event. The provider must
publish a matching mission and return `created`.

The catch removes the generated offer from the board and prepends its mission
to the chosen agent's queue. This direct transfer skips ordinary NPC uptake,
advance payment and link/code grants. After the factory draws,
`world.lan-pursuit.investigation_date` supplies the game date for the selected
event. The bundled flow chooses `npc-attempt`. The queue, named event, RNG,
connection and presentation publish together. Save records use the existing
NPC queue and event fields.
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
