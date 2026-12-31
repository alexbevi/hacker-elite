# Mail routing and results

[Content pack contracts](../CONTENT_PACKS.md)

Jump to [recipient routing](#named-recipient-routing), [Send admission](#send-admission),
[campaign replies](#campaign-replies) or [Composer Send](#composer-send).

## Mail routing and result candidates

The bundled `hacker-elite:world.mail` provider uses
`world-mail-v21`, `behaviors-v1` and a null state schema. The [MailRule](../../src/game/mail_rule.h) owner activates this provider and the
independently selected missions.file-copy, missions.file-delete, missions.record-change,
missions.financial-query, missions.fine-payment, missions.all-file-theft,
missions.account-change, missions.trace-user, missions.remove-computer,
missions.remove-user and missions.frame-user queries
through ContentSet::activate.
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
PLAYER and the exact player handle first, then internal@Uplink.net, the saved
Person and Agent names, and company mailboxes. Matching uses the entire raw
recipient. Removing a job does not remove its employer mailbox. Replacements
can define additional known IDs. The campaign reply provider evaluates ARC
and Arunmor mail after routing. [Campaign replies](#campaign-replies)

### Named recipient routing

world-mail-v18 adds the route-only host person_recipient_known(). It reports
whether the current To resolves to a Person or Agent in the saved actor
cohort. The company mailbox hosts retain their existing scope. Older providers
receive the earlier host set. The selected provider may decline a known person.
There is no fallback after a decline.

A routed person uses the existing pending submission queue, including the
attachment, captured claims and saved inbox predecessor. The commit checks the
addressed actor, selected recipient actor and predecessor again. The later world update processes the
reply through the selected mission evaluator in the saved actor order. Older
unattributed submissions keep their raw-key traversal.

### Campaign assignments in recipient order

`world-mail-v19` inherits version 18 and adds `campaign_assignment(index)`
for a saved special assignment at the current zero-based index. When the
selected plot reply supports v22, the recipient first runs its contact hook.
If that hook falls through, the mail rule calls `campaign_assignment` at the
matching employer and description in its ordinary scan. Earlier ordinary
effects and replies are applied to the private candidate before the call.
The plot reply may remove the current assignment. The host then updates the
live index view and the balance and rating values seen by later checks. The
default scan advances by one even after removal, skipping the assignment
that shifted into the vacated index. A retry leaves the assignment in place.
The inbox head and all effects publish together. Older provider pairs use the
combined plot reply before ordinary mail processing.

### Frame-user completion mail

world-mail-v17 adds recipient-only `frame_user_result(index: integer) -> string`.
It runs the selected `missions.frame-user` query for a captured type-5 objective
against ordered delivery-time news and caches the outcome for that assignment.
Unknown news returns `unsupported`. The stateless `frame-user-mission-v1`
export is `evaluate(person, crime, address: string) -> string`. It receives the
raw [saved objective](sessions.md#saved-frame-user-objectives). An empty address
denotes `HACKING`. The existing zero-based news hosts expose count, type and
`data1` as `news_target`. The query additionally reads `data2` with
`news_related(index)`. It has no RNG or writes.

The default query uses the first type-2 story with the exact person. An absent
arrest or a required address mismatch returns `awaiting-news`. `HACKING`
completes from the matching arrest alone. `FINANCIAL` or `DESTROYALL` also looks
for type 1 or 3 respectively with the computer in `data1`, anywhere in the
news list. A missing corroborating story returns `wrong-crime`. On a match the
query returns `completed` for `FINANCIAL` or `completed-destruction` for
`DESTROYALL`. A provider can return `unsupported`. C++ scopes the destruction
outcome to `DESTROYALL`.

The default mail checks the claim description and exact employer. A retry
retains the assignment. Wrong-crime mail reduces Uplink score by twice the
difficulty and retains the assignment and any advance. Successful claims record
one life ruined and also record systems destroyed for `completed-destruction`.
Those counters precede common payment, the -20 moral change, link hiding and
assignment removal. The existing counter hosts require matching results and
prevent duplicate effects. Failed child rules and stale publication discard
the candidate. The
[native record](../evidence/ordinary-missions.md#frame-user-claims) describes
which evidence the mission checks.

### Remove-user completion mail

world-mail-v16 retains v15 exports and adds two recipient-only operations for a
captured type-10 assignment.

| Host | Contract |
| --- | --- |
| `remove_user_result(index: integer) -> string` | Query selected `missions.remove-user` using the captured raw person name and known delivery-time news. Cache the result for the assignment. Unknown news returns `unsupported`. |
| `record_life_ruined(index: integer) -> nil` | Require a completed query, sender `PLAYER`, and a bound counter mechanism. Record the life at most once before common rewards through the [mission statistics rule](#mission-statistics). |

The selected query exports `evaluate(person: string) -> string` and requires
`remove-user-mission-v1` and a null state schema. It borrows the same zero-based
`news_count`, `news_type` and `news_target` observations as the remove-computer
query. `news_target` returns raw `data1`. It has no RNG or writes. The default
returns `completed` for any type-2 entry with the exact name, or `awaiting-news`
otherwise. Replacements may change the predicate or return `unsupported`.

Default mail matches the captured claim and exact employer mailbox, then checks
the description substring. The native insufficient-damage reply retains the
assignment. A completed query records the counter before rewards, applies the
common payment status, Uplink difficulty and -60 moral delta, and consumes the
claim and assignment. Child failures, invalid or duplicate counter use, and
stale candidates fail through the existing checked publication. The catalog
uses authored insufficient-evidence wording under `mail.incomplete.remove-user`.
Runtime v278 and body 61
introduce the host surface and storage. [Native evidence](../evidence/ordinary-missions.md#remove-user-generation-and-completion).

### Remove-computer completion mail

world-mail-v15 retains the four exports and all v14 hosts. It adds two
recipient-process operations for captured type-8 assignments:

| Host | Contract |
| --- | --- |
| `remove_computer_result(index: integer) -> string` | Resolve the assignment's raw data location to its owning computer and require known news. Run the selected missions.remove-computer query over delivery-time ordered metadata. Return completed, partial, awaiting-news or unsupported. Missing observations return unsupported. Cache the first result for this assignment in the invocation. |
| `record_destruction(index: integer) -> nil` | Require sender PLAYER, a completed query, a bound counter mechanism and one call per assignment. Apply preceding private effects, then update the [systems-destroyed statistic](#mission-statistics). |

The default requires exact mailbox/contact equality, a captured claim and its
case-sensitive description substring. It queries the raw data address rather
than generic target, first link or rendered text. The [selected predicate](record-missions.md#remove-computer-completion-query)
owns first-match full/partial/no-news decisions. For a dial-up objective, the
bulletin must name the exact modem number in its first data field. The decision
is independent of the subject, attachment, other body text and current running
or file state.

Awaiting-news sends mail.incomplete.destruction with the native automated suffix,
consumes the queued submission and retains the unchanged assignment without
payment, counters, ratings or RNG. Unknown news rejects the whole dispatch.
Full success records destruction before common rewards. Partial success sends
mail.destruction.partial.subject/body first, divides the original signed payment
by two toward zero, then supplies that amount to common settlement. Payment
status 1 halves it again; status 2 sends the already-paid result without a debit
or credit. Partial success does not record a destroyed system. Both successes
apply difficulty to Uplink score and native +30 to Neuromancer score, hide
eligible links and remove the assignment. Type 8 has no native caught or
investigation consequence in the shared consequence dispatcher.

A v15 result cannot complete type 8 without a successful full/partial query;
full completion also requires recording the counter. A recorded destruction
must be consumed by completion. Repeated, wrong-kind and partial-only counter
requests reject. Child failure rejects the parent even through Lua pcall.
SessionMail publishes replies, paired payment logs, money, ratings, progress,
link visibility, queue consumption and removal through the existing checked
world transaction. Failed, stale, cancelled or dropped candidates publish none
of these effects. Abandonment uses ordinary selected failure without success
effects. Legacy v8..v14 host sets retain their contracts and current default
source reports type-8 claims/abandonment unsupported without v15 hosts.

Claims add no saved field or task. Body 60 retains the kind-8 assignment,
ordered news, Player progress and queued claim. The query and v15 host surface
are included in runtime v273; base remains 0.1.0. Saved opening/inspection does not
run the query, including under a failing replacement. Player admission and
[generation](mission-generation.md#remove-computer-generation) use the selected v19 path.
The [Console](security.md#selected-console-operations) supplies deletion and
shutdown through selected game rules and C++ command/navigation mechanisms. The
selected [offline reset](security.md#selected-offline-recovery) produces
full or partial destruction news for a clean target. Recovering an infected
target clears its infection and deletion flag without adding destruction
news. The recipient reads its queued claim before the scheduled security
sweep, so a report generated that tick can satisfy a later submission.
[Queued claim across recovery](../evidence/ordinary-missions.md#destruction-claims-after-infected-recovery)
[Native recovery](../evidence/ordinary-missions.md#remove-computer-generation-and-completion)
and [default/custom checks](../../tests/remove_computer_mail.py).

### Trace-user completion mail

world-mail-v14 retains the four exports and all v13 hosts. It adds three
recipient-process operations for captured type-6 assignments:

| Host | Contract |
| --- | --- |
| `trace_user_result(index: integer) -> string` | Run the selected missions.trace-user query over captured culprit/receiver names and the submitted body. Return completed, receiver-only, not-responsible or unsupported. An absent culprit returns unsupported. Remember completed results for this invocation. |
| `identify_hacker(index: integer) -> nil` | Require sender PLAYER, a completed query for this assignment and a bound identification mechanism. Update the [lives-ruined statistic](#mission-statistics) at most once per assignment before rewards. |
| `trace_consequence(index: integer) -> nil` | Require prior identification and a bound caught mechanism. At most once per assignment. Apply the parent's current private effects before running the selected claim consequence flow against the captured culprit and first link. A child failure rejects the parent. |

The default requires exact contact/mailbox equality, a captured claim and its
description substring before querying. A culprit match completes even when the
receiver is absent. The selected predicate owns matching and retry decisions;
known empty receivers retain their native substring behavior. Unsupported facts
reject dispatch without consuming the queued submission.

Receiver-only and not-responsible send mail.incomplete.trace-user.receiver-only
and mail.incomplete.trace-user.not-responsible, including the native automated
suffix. They consume the queue head and retain the assignment without rewards,
identification, caught effects or RNG draws. The wrong-person text is distinct
from the type-3 financial reply.

Success identifies the culprit before common full/half/already-paid settlement,
adds difficulty to Uplink score and -30 to Neuromancer score, then requests the
caught consequence before hiding links and removing the assignment. The live
owner resolves the captured non-Player culprit and first-link computer. For a
dial-up link, the caught stages use the owning LAN and link hiding uses the
original modem location.
[Native modem resolution](../evidence/npc-trace-publication.md#investigations-linked-to-a-dial-up-modem).
The selected
[`missions.player-trace-consequences`](../../packs/hacker-elite/src/game/security/caught_consequences.lua)
flow exports `run() -> nil` with a null state schema and uses the
[checked caught operations](npc.md#saved-trace-attempt-execution). Its admission
query invokes `world.caught-immediate` with the culprit's status. The bundled
admission accepts status zero. The bundled flow runs the immediate, connection,
response and legal stages when admitted. A replacement may keep the completed
claim and omit the caught effects. Once it starts the caught prefix it must
finish all phases in order. C++ publishes replies, money/logs, ratings, the existing
SessionProgress counter, caught world/queue changes, hidden links and removal in
one checked world transaction. Failed, cancelled or stale candidates publish
none of these effects. Publication adopts Player progress and the culprit
ratings/connection fields and disconnect logs even when the batch contains no
NPC mission attempt. No second counter or save field is introduced.

A processed v14 result cannot identify an assignment without completing it or
complete type 6 without identifying it. Custom parents may change rewards or omit
the caught request; query and caught rules remain independently selectable.
Legacy v8..v13 host sets retain their contracts. Copies of the current default
source report type-6 completion/abandonment unsupported without v14 hosts.
Abandonment uses ordinary selected failure with no identification or caught
request. Player self-culprit consequences are explicitly unsupported; their
teardown is not composed by this callback. Non-self jobs now use ordinary
automatic/Contact admission, advances and grants.
[Generated UI continuation](../evidence/account-change-missions.md#generated-trace-user-ui-continuation)
covers a bounded NPC incident, log inspection, retry and paid reply across three
saved boundaries under default/custom rules. Larger-network recovery remains open.

[Native mapping](../evidence/account-change-missions.md#deferred-trace-user-claims),
[publication and restart checks](../../tests/trace_user_mail.py).

### Mission statistics

For known Player progress, the checked mail operation activates
[`world.mission-progress`](../../packs/hacker-elite/src/game/missions/progress.lua)
with `mission-progress-v1` and a null state schema. Its sole export is
`advance(counter, current) -> integer`, with `lives-ruined` or
`systems-destroyed` as the counter name. The bundled rule adds one with
signed 32-bit wrapping. The host rejects a result outside that range.
Unknown progress stays unknown and skips the callback.

The result writes the existing saved counter before common rewards.
Each invocation receives the current value from the private candidate,
including earlier completed claims in the same dispatch. A failed rule
discards the counter and the rest of the dispatch. Reopening a pending
claim uses the active selection.

### Account-change completion mail

world-mail-v13 retains the four exports and all v12 hosts. It adds two
recipient-process operations for captured type-7 assignments:

| Host | Contract |
| --- | --- |
| `account_change_result(index: integer) -> string` | Run the selected missions.account-change query against the typed objective and lazy current source/destination balance and original-log projections. Return completed, not-transferred, incorrect-amount or unsupported. An unknown objective returns unsupported without looking up accounts. |
| `transfer_consequence(index: integer) -> nil` | At most once per assignment in an invocation. Compose the selected Player money-transfer investigation with the parent's current private effects. It requires a typed objective and a bound completion mechanism. Return after child effects; a child error rejects the parent even if Lua catches it. |

The default requires sender PLAYER, exact contact/mailbox equality, a captured
claim and its description substring. Reply subject, remaining body and attachments
do not affect the query. Current originals on either account or the native
captured-balance fallback can complete the job. Visible deletion alone does not
erase original evidence. Retry results send mail.incomplete.not-transferred or
mail.incomplete.incorrect-amount with the native automated-response suffix,
retaining the assignment without rewards, RNG draws or investigation.

Success uses common full/half/already-paid settlement, difficulty as the Uplink
delta and -10 as the Neuromancer delta. The default invokes transfer_consequence
after payment and ratings, before hiding links and removing the assignment.
SessionMail applies those accumulated private effects before invoking the
existing selected money-transfer factory. SessionSecurity supplies the actual
Player actor and captured source/destination/amount. Rewards, replies, logs,
removal, offers, grants, receiver, priority and RNG publish atomically at the
existing world boundary. This query performs no transfer. Abandonment uses the
ordinary selected failure path and creates no transfer investigation.

Legacy v8..v12 host sets remain unchanged; copies of the current default source
report matched type-7 claims and abandonment as unsupported without v13 hosts.
Custom v13 parents can change rewards and whether to request a consequence;
the predicate and factory remain independently replaceable, with no fallback.
The runtime contract identifies these bindings; base remains 0.1.0. The
[save contract](sessions.md#saves-and-compatibility) owns the current body version.
[Native mapping](../evidence/account-change-missions.md#deferred-player-claims),
[publication and restart checks](../../tests/account_change_mail.py).
Typed offers now use [automatic/Contact admission](missions.md#automatic-admission).
[Default generation](mission-generation.md#account-change-generation) now publishes these
typed offers. [Generated paid UI continuation](../evidence/account-change-missions.md#generated-paid-ui-continuation)
now covers both retry bodies, actual transfers, replies/rewards and investigations
across three saved boundaries under default/custom recurring rules.

### ALL theft completion mail

world-mail-v12 retains the four exports and adds three recipient-process hosts:

| Host | Contract |
| --- | --- |
| `all_theft(index: integer) -> boolean` | Whether the captured assignment is type 1 with the exact ALL marker. |
| `theft_result(index: integer) -> string` | Evaluate the independently selected delivery query over a known typed objective and a lazy delivery-time source. Unknown objectives return unsupported. Cache the result once per mission identity during this process invocation. |
| `theft_payment(index: integer) -> integer` | Read the selected signed adjusted payment only after that mission returned partial. |

The default requires sender PLAYER, the exact receiving contact, a captured claim
and its description substring before querying delivery. It ignores attachments
for ALL. SessionMail supplies the captured count, total, category and payment,
plus the source computer's company and the delivery computer's current FileBank.
Each saved location can be a LAN modem. The claim reads the delivery bank when
the recipient processes the submission. An unavailable source or delivery bank,
or an unsupported or indeterminate query result, leaves the claim queued.

Missing, encrypted, insufficient and insufficient/encrypted data produce the
four mail.theft.* retry bodies, with no reward, removal, news or investigation.
A partial result emits mail.theft.partial.subject/body before common completion,
using the query's adjusted payment as raw numeric text. Common completion then
uses that payment under the existing unpaid/half-paid/already-paid policy. The
captured objective and generic assignment remain unchanged until removal; C++
does not install a second payment formula. Full results use the captured payment.
Both paths retain the existing score, credit, link and scan/removal order.

`world-mail-v20` inherits v19 and adds two recipient-only operations:

| Host | Contract |
| --- | --- |
| `all_file_claim(index: integer) -> boolean` | Read whether the captured assignment is a native ALL theft or deletion claim. |
| `file_consequence(index: integer) -> nil` | Request the selected news or investigation child once for a successful matched Player ALL claim. Complete the same assignment in this invocation. |

The bundled Lua rule requests this child after rewards. At `complete`,
SessionMail applies the accumulated effects and runs the requested child against
the captured mission before later mission payments. A replacement can omit this
request and still settle the assignment. Providers through v19 retain their
implicit ALL-file completion callback.
The queued submission is consumed only after the parent rule succeeds. SessionSecurity
rechecks the complete captured world and publishes replies, rewards, logs,
removal, hidden links, news, temporary accounts, pending offers and RNG together.
No intermediate result saves or grants authority. Failure, cancellation or stale
facts publish none of them. A caught child-query error still rejects the parent;
custom pcall cannot consume the queued request after provider failure.

world-mail-v8 through v11 retain their host sets. The base source checks for the
new marker host before taking this branch; legacy replacement copies retain the
existing unsupported ALL file-copy result. Replacements declaring v12 can choose
mail policy, while the delivery and consequence rules remain independently
selected. No provider error invokes the default. Body 49 already stores all
required facts. No record-format change is needed.

Committed tracing diagnostics report actual news and investigation publication,
including selected provider attribution. Preparation and rejected candidates emit
no committed success. [Native mapping](../evidence/all-file-theft.md#deferred-mail-publication)
and [default/custom, retry, stale and fresh-process checks](../../tests/all_theft_completion.py)
cover this boundary. Known typed ALL theft offers now use automatic/Contact
admission and the same checked assignment helper. The journey includes an odd
half advance, partial remaining payment, captured-objective stale rejection and
fresh-process continuation. A separate
[Desktop journey](../evidence/all-file-theft.md#paid-desktop-continuation) covers
default/custom generated ordinary ALL jobs, actual delivery, payment and saved
recurrence through the existing UI. Protected-source/mainframe/LAN journeys and
NPC completion remain separate work.

### Fine confirmation mail

world-mail-v10 retains the four exports and null schema. It adds four process
hosts: claim_description(index: integer) -> string reads the saved claim snapshot;
contains(text, fragment: string) -> boolean performs exact substring search;
fine_result(index: integer) -> string invokes the independently selected
[receipt query](fines-and-investigations.md#selected-fine-payment-query); and
fine_offence(index: integer) -> string formats the captured offence recipe.
The fine hosts require a type-20 objective during recipient processing. Claim
lookup requires a captured claim; no account lookup occurs while capturing mail
inputs. Borrowed sources last only through synchronous evaluation.

The default requires sender PLAYER, exact contact/mailbox equality, a captured
claim and its description substring in the body before querying payment. Paid
and unpaid send mail.fine.paid.* or mail.fine.unpaid.* from the receiving contact,
with the captured offence. Paid removes the assignment. Neither branch uses
ordinary rewards, balance logs, ratings or link hiding. The scan advances its
index after removal, preserving the native skip of the newly shifted assignment.
Receipts are not consumed. Unknown or malformed evidence returns unsupported;
provider errors retain typed script failures while redacting private payloads.

SessionMail supplies the captured world's original bank logs and lazy Player/
linked-owner observations. Missing linked accounts differ from unavailable banks.
The [current-account bank](financial-world.md#current-account-log-storage) now
exposes raw originals, preserving holes and independent visible edits. Its
catalog-backed type-1 entries expose metadata without formatting descriptions
into transfer receipts.
[Current-account transfers](financial-world.md#player-bank-transfer-attempts) and
[log editing](financial-world.md#current-account-log-storage) are implemented.
Failed evaluation discards replies, removals and earlier effects from the complete mail candidate. Saved queued mail resumes
through the same owner without a new record body. Selected private assignment,
daily due dispatch and [explicit abandonment](mission-contact.md#explicit-fine-abandonment)
are implemented. Assigned Player fines reopen; board/Contact and NPC fine
admission retain their gates.

On an eligible tick with a confirmation and an overdue fine, the recipient
sweep runs before daily expiry. A paid confirmation settles the assignment
before the check. An unpaid confirmation replies and leaves the assignment
for the check to expire. [Reopened tick evidence](../evidence/fines.md#confirmation-and-expiry-on-the-same-reopened-tick)

[Earned primary-account payment](../evidence/fines.md#earned-primary-account-payment)
checks actual bank transfers and default/custom confirmation through saved UI
continuation without ordinary rewards. Additional-account and failure UI
acceptance remain separate.

Legacy world-mail-v8/v9 replacements retain their existing host sets and policy;
v10 provides the new hosts without imposing the default fine predicate on custom
mail rules. Replacing missions.fine-payment changes the result seen by the default
mail provider, with no default fallback.

### Gateway escape consequences

world-mail-v9 adds the gateway-escape process event and
`host.rating_delta(field: string) -> integer`. The host exists for v9/v10/v11
providers and is available only during this event. Fields uplink and neuromancer
read the signed-int32 deltas captured from the selected world.gateway-seizure
outcome. Module loading, initialize, route and other process events cannot read
them. The four exports and null schema are unchanged. A world-mail-v8 provider
continues to handle existing events; escape returns explicitly unsupported
without invoking it. There is no default fallback.

The snapshot contains known current mail scores/ranks/credit, registered handle,
date, balance, inbox/log counts and connection-analyser ownership. It contains
no submission, missions, claims, attachment or record banks. C++ permits only
ratings and response messages. pay is forbidden even for zero; completion,
failure and link effects have no valid mission indices. Final validation also
rejects money, logs, hidden links or removed missions. Responses retain selected
provider text authority and normal inbox/identity limits.

The default sends mail.gateway_seizure.subject/body from raw Uplink Corporation,
then changes Neuromancer score, then Uplink score. It shares rating thresholds,
notices and credit high-water behavior with mission rewards. Both raw additions
wrap at signed 32 bits. A negative Uplink delta is ignored below rank 3;
otherwise the wrapped negative result is clamped to at least 2. Rank changes
emit their native notices, including the skilled-agent notice before an upward
rank notice when eligible. Credit rises only with an upward Uplink rank.

SessionMail::prepareGatewayEscape returns a private complete candidate to the
existing due-event executor. It does not initialize missing scores or save.
The surrounding world command publishes event removal, ratings and ordered
inbox entries together after view preparation. Errors, limit exhaustion,
cancellation or stale world authority publish nothing. ScriptError reasons
survive redaction. A later escape in an already fatal detached pass changes
current mail/ratings without reevaluating the frozen obituary; a further explicit
fatal call captures the updated values. [Native evidence](../evidence/gateway-seizure.md#escape-rating-and-mail-order).
Current execution/save identities are in the [runtime inventory](../runtime-inventory.md).
MailRule and selected rating changes share the C++ reply/text/integer/reference
recipe bindings. Their producer authority remains the activating behavior;
shared bindings add no gameplay policy or mail export. Canonical NPC ratings
change no Player rating owner.

### Canonical employer routing

world-mail-v3 adds `host.mailbox_count() -> integer` and
`host.mailbox_name(index: integer) -> string` only during route. C++ captures a
copy of the ordered raw company mailbox IDs for each Send, queued dispatch and
document-mail query. Repeated banks keep their own saved company records and
contribute their shared mailbox at its first occurrence. The routing list
accepts up to 256 distinct UTF-8 IDs. Each must contain 1 to 127 bytes
with no NUL bytes. PLAYER and the player handle are reserved. Unknown or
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

The selected
[`world.mail-recipient-order`](../../packs/hacker-elite/src/game/world/mail_recipient_order.lua)
exports `order(actor_count, recipient_count, player_index: integer) -> nil`
with a null state schema. The captured list starts with actors in saved insertion
order, including the Player. It ends with distinct queued mailbox keys without
a matching non-Player actor, in first queued occurrence order. Indices
are one-based and `player_index` is zero when the cohort has no Player.
`host.recipient_name(index)` reads the raw key and `host.compare_names(a, b)`
returns its bytewise ordering as -1, 0 or 1. The flow must call
`host.append_recipient(index)` once for every index. C++ validates the full
order before dispatch. The bundled flow visits the saved actor tree in preorder
and appends legacy keys in byte order. Saved mailboxes and queue IDs retain
their existing format.

On an admitted connected tick with world-security-v11, the Player node
separates recipient work before and after the Player's monitor, pursuit and
physical trace. Both batches use the same captured actor order and private
world. The [connected sweep selector](../../packs/hacker-elite/src/game/world/connected_sweep_selector.lua)
requires `connected-sweep-selection-v1` and exports stateless `select() -> nil`.
Call `host.bind(rule)` once. A bare ID refers to a Hacker Elite behavior.
A qualified ID may refer to Hacker Elite or the selector provider's pack.
The selected stateless behavior exports `before_player() -> nil` and
`sweep() -> nil`. The bundled selector chooses
[`hacker-elite:world.connected-sweep`](../../packs/hacker-elite/src/game/world/sweep.lua).

The first sweep phase that runs resolves the rule once for the tick.
`before_player()` can query and deliver the first batch. The later `sweep()`
uses the [world sweep phase API](sessions.md#session-starting-date-and-world-warm-up)
and may run on a due tick without a pre-Player batch. A failed selection or
sweep rejects the private tick candidate.
Runtime v1086 exposes the same [recipient facts](mission-scheduling.md#dispatch)
as the disconnected sweep. They describe the candidate after pre-Player mail,
Player processing and any activity requested by the later sweep. The order can
remain captured even when the queue is empty. Existing providers can still
read the combined `host.has_recipient_mail()` query.
When `host.recipient_order_captured()` is true, the Lua sweep can call
`host.deliver_remaining_recipient_mail()` for the captured suffix. When false,
it can call `host.deliver_fresh_recipient_mail()` to capture an order from the
current candidate. The host validates the choice
and permits one delivery across both operations and the legacy
`host.deliver_recipient_mail()`, which selects the appropriate batch.

A replacement can hold a batch for a later tick. The default delivers each
available batch once and runs due events after the second batch. A provider
failure discards both batches and the Player update and reports a generic
sweep error with the original failure kind.
The sweep uses the Player position as a boundary and skips its inbox.
[Delivery evidence](../evidence/ordinary-missions.md#employer-mail-delivery)
· [Connected recipient sweep](../evidence/session-start-date.md#recipient-inboxes-around-a-live-trace-hop)

When both the actor inbox and legacy submission queue have a head for a
recipient, the selected
[`world.mail-head-choice`](../../packs/hacker-elite/src/game/world/mail_head_choice.lua)
exports `prefer_inbox(mailbox: string, predecessor_pending: boolean) -> boolean`
with a null state schema. The mailbox is a raw identity. The boolean reports
whether the submission's recorded predecessor still exists in the inbox.
The default chooses the inbox while its predecessor is pending, then chooses
the submission. A replacement can choose either available head. A single
available head needs no policy call. A failure discards the entire private
update. Each recipient still attempts at most one delivery per admitted sweep.

Process receives recipient, bounce, abandon or gateway-escape and a copied/bounded C++ snapshot:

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
This is the captured assignment set for this invocation. Fines born during a
payment become canonical assignments but do not acquire claims or enter this
same submission's remaining-index snapshot.

SessionMail supplies synchronous mechanisms over its private candidate.
pay requires a balance-change mechanism; missing one rejects without a numeric
fallback. The live mechanism composes selected
[player.balance-change](financial-world.md#selected-player-balance-changes),
including wrapped current money, paired logs, any fine/advance, mission ID and
RNG. Its returned balance becomes the value read by subsequent balance calls.
complete applies accumulated ratings, hidden locations and newly completed IDs,
then composes any [ALL-file consequence request](#all-theft-completion-mail). Later payments therefore see
earlier child effects and use their resulting RNG. Child failures retain their
typed limit/cancellation reason and reject the whole parent preparation.
Isolated MailRule tests supply an explicit arithmetic mechanism; they do not
stand in for the live SessionMail/fine composition.

Reply recipes remain deferred until process returns so arguments can still be
added after complete. They receive inbox IDs once, followed by consumption of
the captured queue ID. The dispatcher reacquires that ID after child operations;
it retains no queue iterator across a private-world replacement. None of these
steps publishes or saves. The binding semantics belong to the
[execution contract](../../src/scripts/contract.h); no saved field is added.

| Host | Contract |
| --- | --- |
| agent(), sender(), mailbox(), body() -> string | Raw copied identity/body fields, with no translation. |
| analysis() -> boolean | Actual connection-analyser ownership fact. |
| balance(), mission_count() -> integer | Current balance after payment/child effects, and the remaining captured assignment count. |
| mission(index: integer, field: string) -> integer | Zero-based remaining index; field type, difficulty, payment or payment_status. |
| contact(index: integer) -> string | Current mission's protocol contact. |
| has_claim(index: integer) -> boolean | Whether the submission carries that stable mission ID. |
| file_result(index: integer) -> string | Requires a captured claim. Invoke the selected evaluator with the attachment and body for named theft, the owning bank's file observation for named deletion, or ordered news and the saved address for ALL deletion. |
| financial_result(index: integer) -> string | Requires a captured type-3 claim; query selected missions.financial-query with delivery-time account values. |
| encryption() -> integer | Requires an attachment; return its actual level for failure narrative. |
| rating(field: string) -> integer | Current candidate uplink_score, neuromancer_score, uplink, neuromancer or credit. |
| ratings(uplink_score, neuromancer_score, uplink, neuromancer, credit: integer) -> nil | Set checked candidate values. Exactly once during initialize; available during process for ordered awards. |
| pay(delta: integer, description_key: string) -> nil | Request a signed-int32 current-account change through the scoped mechanism, including zero. The producer-authorized description resolves through this provider. Live composition returns after selected balance/fine children; overflow wraps and zero still logs. Forbidden during gateway escape. |
| reply(sender, from_key, subject_key, body_key: string) -> nil | Append a player-directed response recipe with a raw sender and three text references. No live message ID, date stamp or delivery occurs. |
| text(slot, name, value: string) -> nil | Add a literal string argument to the last reply. Slots are from, subject or body. |
| integer(slot, name: string, value: integer) -> nil | Add an integer argument to the last reply. |
| reference(slot, name, key: string) -> nil | Add a plain catalog reference under this selected provider's authority. |
| employer(index: integer, slot, name: string) -> nil | Copy the mission's existing producer-authorized employer reference. Do not resolve English into an argument. |
| hide_links(index: integer) -> nil | Recipient only. Request hiding only that mission's supplied targetable links, deduplicated. |
| complete(index: integer) -> nil | Recipient only. Record the completed ID, compose its scoped completion mechanism when supplied, then remove its remaining-index entry. Live dispatch applies removal and any requested ALL-file consequences before returning. |
| failure(index: integer) -> nil | Abandon only. Record that failed ID and remove its remaining-index entry. |
| employer_name(index: integer) -> string | Captured canonical company name when supplied; an empty string means unknown. It is independent of employer captions. |
| mission_description(index: integer, slot, name: string) -> nil | Copy the captured producer-authorized description reference into the last reply. Like employer, this requires a plain reference without nested references. |

Raw fields reject NUL/invalid UTF-8 and preserve the draft/file bounds. Message
and mission collections are bounded to 256. Current history plus new payment logs
must fit the shared 4,096-slot [Player history bound](financial-world.md#player-account-storage).
Responses must fit
the remaining inbox capacity; there is no eviction. A reply field has at most 32
unique arguments and references combined. Field/name/namespace/signature errors reject the candidate.
Formatted reply keys are resolved after all typed arguments/references are staged.
`formatMailText` resolves the one-level references at the requested display locale,
then formats the parent under its producer authority. Raw sender remains separate
so a translated From caption cannot become a routing address.

The default single-file result keeps full/half/already-paid payment semantics,
signed half-payment truncation, the zero-credit bank log, Uplink score/rank/credit
updates and type-1 zero Neuromancer change/recomputation. Completion mail precedes
rank mail. Entering exactly Skilled can add analyser information before the
promotion mail. Employer/rank values remain catalog references. The native
targetable flag controls requested link hiding. The ordinary single-file rule
uses no direct RNG host; selected balance/fine consequences may consume RNG.
Negative rewards use the same selected balance operation as other changes.
Family eligibility and ALL queries retain their separate contracts above.

Processed returns an owned MailEvaluation, including balance/ratings, completed
IDs, hidden links, recorded payment descriptions and ordered responses. Money
and canonical paired logs are already staged by the supplied mechanism; the
dispatcher does not add them again or overwrite a fine-assignment advance.
Unsupported returns
no candidate and discards even earlier staged effects; the instance stays usable.
Wrong results, invalid host operations, bounds, provider errors, limits or
cancellation discard everything and retire the owner. Bad caller inputs reject
before invocation and preserve a healthy instance. Repeated preparation against
the same unchanged input is possible; it is not a publication or reward.

The base owns the mail.* catalog text. The custom-rejected response and raw-sender
formatter are authored additions; other text is mapped in
[provenance](../evidence/mission-mail.md).
[The training test fixture](../../tests/fixtures/rule-packs/org.example.mail/manifest.json) changes
mailboxes, payments, scores and narrative through the same API. These changes
are deliberately different from native defaults and require no C++ UI changes.
T13b's [installed submission/restore check](../evidence/tutorial-custom-gameplay.md)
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

SessionDraft owns claim snapshots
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
targetable. Unknown targetability is not false. Dispatch resolves missing facts through the selected owner before evaluating mail.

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
cursor. The same cursor gates computer-before-person dispatch. Unlike
native serialization, standalone stores both queued Data and this cursor so a
reload does not lose the attachment or repeat a sweep at the strict boundary.
Transient trace/connection state continues to reset on open.

Records before body 7 have no saved claims, raw sender, mail scores or
recipient queues. The world cursor and unpaid mission payment status default
to zero. Decoding does not run Lua or write files. Live preparation fills missing
facts without regenerating inboxes, missions or files. See
[save compatibility](sessions.md#saves-and-compatibility).

### Prepared world mail

The selected targetability query is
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
recipient consumes at most its first queued message. Dispatch visits the saved
actor cohort in the order described under [canonical employer routing](#canonical-employer-routing).

The prepared result includes queue consumption, mission removal, account/logs,
scores/ratings, response IDs/raw sender/deferred text, host display and the shared
cursor. Link hiding tests the owning computer's targetable flag and sets the
literal location's display state to hidden. Runtime v482 applies this rule to
dial-up links during preparation and publication. The saved link, codes and route
remain available. Each response gets a monotonic inbox ID and the current world
date. The completed-mission count is available to C++ for success cues.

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
must pass [notification preflight](runtime.md#hud-notifications), prospective text
checks for open Finance/Status views, cue capacity and any caught-disconnect
destination before world publication. Dropped preparation leaves the complete
world, queue, RNG and cursor intact. See [world-update audio](runtime.md#world-update-audio)
for cue selection and publication order.

These checks preserve native view timing: Finance changes on its existing poll,
and an open Status pane retains its entry ratings until reopened. Notifications
retain their existing arrival/reflow and selection semantics. Custom rewards,
ratings and mail use the same C++ consumers as defaults. This changes no Lua
signature, provider/schema identity, save body or content version.

The authored-queue checks cover delivery. See [Send admission](#send-admission)
for checked submission and [raw sender facts](#raw-sender-facts) for reply routing.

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
lookup. Manually composed submissions use [automatic claim capture](#automatic-claim-capture).

### Automatic claim capture

The stateless [world.mail-claim-capture](../../packs/hacker-elite/src/game/world/mail_claim_capture.lua)
behavior exports `select(source: string, candidate_count: integer) -> nil`
from runtime v1097. The source is `queue` at Send admission or `inbox`
when an actor's saved Player message reaches ordinary settlement. The runtime
offers native assignments without an existing snapshot in current mission
order. Authored assignments use explicit claim metadata.

A provider can inspect `host.mission_id(index) -> integer` and call
`host.capture(index)` with any distinct subset of the one-based candidate
indices. The bundled provider captures each index in order. C++ validates the
indices and formats the selected descriptions after the rule returns. Queued
mail uses the composing locale, and saved Player inbox mail uses English.
Existing claims retain their text and order. Invalid indices, duplicate
selections and script failures discard the pending transaction. The save
format and later mission predicates use the same claim snapshots.

### Raw sender facts

The selected initializer resolves a missing raw sender with:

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
[Help document receipts](services.md#help-document-receipts).

Preparation returns a checked copy and publishes no files, RNG/date, new messages
or regenerated world/file banks. Query errors, invalid output and cancellation
discard the complete candidate, including earlier assigned sender fields. No
default provider is invoked after custom failure. A normal explicit save persists
accepted facts through the existing body-7 sender field.
Structural record inspection does not run the query. Live GameSession preparation
runs it before publication; restore's stale-record check retains the original
decoded record rather than comparing storage to upgraded fields.

The [reader](runtime.md#mail-reader) chooses the displayed From and reply
framing in Lua. Only the captured raw sender can populate Reply's To field.
If it remains unknown, dismissing the notice leaves the reader and retained
draft intact. Close and Delete remain available.

The [base manifest](../../packs/hacker-elite/manifest.json) declares all
required initializer exports. Supported older worlds reopen under the active selection. See
[Send admission](#send-admission) for how composed mail enters the queue.

### Canonical computer names

The selected initializer resolves a canonical computer name with:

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
The query does not mutate state or write files. See the [base manifest](../../packs/hacker-elite/manifest.json)
for the complete initializer declaration.

The existing message_sender boundary stays limited to initializer-owned messages.
It is not used with a fabricated message to look up a bank name. Interest uses
the canonical saved bank computer name as raw sender; a legacy account without
a captured computer uses computer_name. The accepted sender stays in the saved
message field, independent of later initializer selection. See
[live publication](banking.md#l3b3b-live-loan-interest).
[Native evidence](../evidence/loan-interest.md#l3b3a-canonical-computer-data)
records the generator, name capacity and notice use sites.

### Send admission

To prepare Send, the caller supplies an owned copy of the accepted text,
attachment and claims. Preparation publishes nothing. The result exposes a
read-only proposed world and Queued/Delivered/Bounced outcome for C++ preflight.
The [composer](#composer-send) publishes only after preflight.

The selected world.mail route supplies the canonical destination independently
of active missions and translations.
[`world.mail-admission`](../../packs/hacker-elite/src/game/world/mail_admission.lua)
exports stateless `select(recipient: string) -> string` since runtime v1096.
It receives `PLAYER` for a player alias, the routed mailbox key, or the
empty string for an unknown recipient. Its choices are:

| Result | Checked operation |
| --- | --- |
| `deliver` | Append directly to the Player inbox. Requires the `PLAYER` destination. |
| `queue` | Capture and queue the submission for its routed mailbox. Requires a nonempty destination other than `PLAYER`. |
| `bounce` | Evaluate the selected bounce event and publish its response. |
| `reject` | Reject the attempt before preparing mail or draft changes. |

The bundled rule delivers to Player, queues other routed keys and bounces
unknown recipients. The default bounce creates MAIL SERVER mail with the
original body and recovered unknown-recipient subject. Bounce input has
no mission/link facts. Recipient submissions append an owned body-7 queue
entry stamped with the current date and raw sender PLAYER. Rejection,
invalid output or provider failure leaves the draft and world intact.
[Lua admission and rollback checks](../../tests/lua/scenarios/mail_admission.lua).

Recipient admission snapshots assignment descriptions through
[automatic claim capture](#automatic-claim-capture). The selected file rule
searches the actual body and evaluates actual Data at the later world gate.

Direct player mail keeps raw To/sender and stores From, Subject and Body through
the mail.authored ICU template. Its sole argument holds literal user text,
including braces and apostrophes. Direct delivery with an attachment rejects
without clearing the draft. Recipient queue attachments remain owned and persist
independently of gateway files.

Admission does not change RNG, date, world cursor, security connection or task
state. It does not process a recipient mission inline. IDs are monotonic, queues
and inboxes retain the 256-entry bound, and no existing message is evicted. Full
collections/exhausted IDs reject; freeing capacity allows a new preparation.
Immediate player delivery and bounce both require a free inbox slot and ID before
invoking an outcome provider. This is the standalone capacity contract, not a
native eviction policy. Custom bounce output must also fit the remaining space.
Before applying a mail change, commit encodes one candidate to enforce the record
capacity contract. For ordinary admission, it checks capacity against the current
world plus the prepared mail changes, including any unrelated growth since preparation.

Commit checks the publication scope, selected rule owner, and captured values.
Direct and queued mail compare the draft, mail state, inbox, missions, routing
facts and, for queued mail, the recipient's incoming-notice cursor. Document
delivery also checks current connection authority and the captured source name.

Bounce and abandonment may affect money, ratings and legal work through selected
rules, so they compare a complete typed snapshot. Save generation alone does not
invalidate a candidate. Stale, moved, consumed, reset or cancelled candidates reject.
Successful commit retains the SessionState allocation and publishes mail, draft
clearing when applicable, and any selected effects together. Commit never reruns
the selected rule. Explicit saves retain their existing separate ownership.

The existing world dispatcher consumes queued recipient heads under its strict
computer-before-person gate; no timer is added. Default/custom admitted Data and
manual claims reach that same path after save/reload. See
[Composer Send](#composer-send) for the UI handoff.

### Recipient head dispatch

[`world.mail-recipient-route`](../../packs/hacker-elite/src/game/world/mail_recipient_route.lua)
exports stateless `route(mailbox: string, from_inbox: boolean, from_player: boolean) -> string`
since runtime v1095. It receives the raw mailbox key and source facts for
the already selected head. It cannot change mailbox order or pick another
head. Return one of the following operations.

| Result | Checked operation |
| --- | --- |
| `retain` | Leave the selected head for a later update. |
| `consume` | Remove the selected head without evaluation. |
| `notice` | Ask the incoming-mail rule to consume or retain a non-Player inbox head. |
| `ordinary` | Evaluate a queued submission or saved Player inbox head through ordinary mail settlement. |
| `report` | Pass a Player head through the campaign routing policy. |

The bundled rule sends Player mail through report routing, NPC inbox heads
through the incoming-mail rule, and other queued submissions to ordinary
settlement. C++ checks the operation against the captured sender and source.
A failure discards the complete sweep, including effects staged for earlier
recipients. The queue and save format stay the same.
[Lua dispatch and rollback check](../../tests/lua/scenarios/recipient_mail_route.lua).

### Saved Player replies

A canonical NPC inbox may contain a saved message from raw sender PLAYER. For
ordinary recipients, the next eligible head uses the selected world.mail
recipient evaluator. C++ reads the literal Body from the saved mail.authored
argument. Ordinary settlement ignores the Subject. The saved inbox contains no attached Data or claim
snapshot, so the evaluator receives no attachment and reads the current
assignments' English descriptions once for that delivery. The selected rule
decides which literal body claims match and applies the ordinary family outcome.

Delivery uses the existing combined inbox and pending-submission order. A
successful private candidate includes the reply, any settlement effects and
removal of the captured head by its local ID. A failed dispatch leaves the head
pending and publishes none of its effects. Links and codes on a saved inbox head
are delivery metadata. Settlement uses the separately saved grant owners.
Player messages without a literal Body remain unsupported.

### Campaign replies

The selected
[`world.plot-mail-routing`](../../packs/hacker-elite/src/game/campaign/plot_mail_routing.lua)
exports `route(recipient: string, contact_available: boolean) -> string` with
a null state schema. For a Player report, the recipient is its raw mailbox key.
Availability means a supported plot reply provider and a saved world schedule.
Return `campaign` to invoke the available contact provider, `ordinary` to run
ordinary settlement, or `retain` to leave the selected head queued. An invalid
route or provider failure discards the private sweep. The default invokes the
available provider. When contact is unavailable it retains the ARC and Arunmor
addresses and sends other addresses to ordinary settlement.

A campaign route runs the selected
[`world.campaign-report-flow`](../../packs/hacker-elite/src/game/campaign/report_flow.lua),
which exports `run() -> boolean` with a null state schema. Its
`host.campaign_contact() -> string` evaluates the captured report once.
It returns `handled`, `retain`, or `ordinary`. An ordinary outcome requires
one call to `host.settle_ordinary()` before the flow returns. The flow returns
true after contact handling or ordinary settlement to consume the head, and
false to retain it before contact or after a retain outcome. C++ checks that
disposition against the completed operations and discards the private sweep on
invalid sequencing or a child failure. An ordinary route goes directly to
settlement.

When a selected `hacker-elite:world.plot-reply` provider declares
`plot-reply-v1` through `plot-reply-v22`, recipient evaluation can call its
stateless `handle(date, recipient, body) -> boolean` before ordinary settlement.
Both queued submissions and saved Player inbox heads pass their raw recipient
and literal body when selected for campaign routing. `true` handles the head.
`false` falls through to ordinary settlement, except when the campaign
defers the head. The [scene hosts](sessions.md#opening-campaign-state)
let the callback publish notices, grants, news, Agent computer changes
and a successor. Version 2 can also read and
assign the same saved Agent roles as `plot-scene-v4`. Version 3 also has
`tracer_address() -> string`, which returns the last recorded computer address
or an empty string for an absent observation. Version 4 adds the
[special-assignment hosts](sessions.md#special-assignments). The selected rule
checks the claim and chooses the objective and Neuromancer direction.
When the shipped campaign reply uses `complete_special` or
`complete_repeatable_special`, it subtracts the difficulty from Neuromancer
for the exact saved contact `internal@ARC.net` and adds it for other contacts.
Removal of the processed head publishes with those effects. A callback failure
retains the captured head and rolls back the private world. The ordinary
default mail rule leaves type-0 objective settlement to the campaign reply.

The bundled [Act 4 replies](../evidence/ordinary-missions.md#compound-act-4-replies-through-the-retail-inbox)
search Tracer, Leader and Infiltration for Arunmor, or Darwin, Jury and
ShinyHammer for aligned ARC, in that order. A resolved first match
consumes the head before any later match or ordinary settlement.
A successful reply pays the first active assignment even if the objective's
completion bit is [already set](../evidence/ordinary-missions.md#act-4-settlement-with-completion-already-recorded).
A reply that schedules a bulletin draws its offset from
the scaled range. Five replies use two hours plus R(6). ShinyHammer uses
two hours plus R(3).

#### Lua-owned campaign mail routing

With `plot-reply-v14`, the selected rule sees Player mail in sessions with a
world schedule before any check for an active campaign assignment. The rule
can query `special_assigned(number)`, issue its first assignment with
`assign_special`, and schedule its successor in the same update.

Return `true` to commit the campaign effects and consume the head. Return
`false` to discard the campaign effects and continue ordinary mail handling.
To discard the effects and leave the head queued, call `defer_reply()` and
return `false`. A deferral still lets other recipients proceed on the same
tick. Explicitly deferring and returning `true` rejects the update. All three
outcomes use the existing mail and scheduler save records.

The shipped rule handles ARC contact and settlement during Act 2, Arunmor's
Act 2 counteroffer and Act 3 submissions, and both contacts' Act 4 replies.
Campaign replies read the phase current at their recipient's visit. During
Act 2 scene 3, the first eligible ARC claim or Arunmor submission in actor
tree order settles before the other mailbox runs. The new phase makes the
other campaign handler decline.
[Native order and saved check](../evidence/ordinary-missions.md#competing-act-2-replies-in-one-sweep).
If the contact handler declines at a known phase, the ordinary scan checks
the same head, including any matching Directory assignment. A campaign
address with an unknown phase keeps its pending head. Selected replacement
rules can defer explicitly. For `plot-reply-v13`, the stateless
[`hacker-elite:world.plot-reply-scope`](../../packs/hacker-elite/src/game/campaign/plot_mail_routing.lua)
policy requires `plot-reply-scope-v1` and exports
`legacy_claim(has_assignment, retain_recipient) -> string`. It receives whether
a pending special assignment matches the recipient and whether unavailable
campaign routing would retain the head. Return `pass` for ordinary settlement,
`retain` to keep the head, `reply` to invoke the reply, or `reply-retain` to
invoke it and keep the head if it declines. The bundled rule requires a matching
assignment to invoke the reply and follows the unavailable route on a decline
or missing assignment.

In Act 4, Arunmor checks Tracer, the controlled test and Infiltration in
that order. For ARC allies, ARC checks Darwin, Jury and ShinyHammer in
that order. Each handler consumes the message at the first matching
description, even when the objective is already resolved or its evidence
is insufficient. Other messages to either campaign contact are consumed
in Act 4. [Native claim routing](../evidence/ordinary-missions.md#act-4-claim-order)

The base scenes and replies use `Problems@UplinkCorporation.net` as the
raw sender of campaign compatibility notices. Reply takes its recipient
from the saved sender. In the default world this address has no receiver,
so the normal unknown-recipient bounce handles a reply.
[Native compatibility mail](../evidence/ordinary-missions.md#campaign-compatibility-notices)

#### Maiden Flight contact and counteroffer

`plot-reply-v15` inherits version 14 and enables the existing
`campaign_player_notice` and `notice_attach_program` hosts on replies. It
adds `credit_player(amount, receipt_key) -> nil`. The amount must be a positive
signed 32-bit integer. The selected Player balance-change rule owns the credit
and account history.

A Player message to `internal@ARC.net` in Act 2 scene 1 triggers the welcome,
a 3 Gq Revelation 1.0 program attachment and a 10,000 credit deposit. The
mail keeps its attachment if gateway storage has no room for the program
copy. The scene needs the named Arunmor Internal Services computer to issue
objective 5. The direct assignment has difficulty 6 and pays 10,000 credits on
completion. It grants no links or codes. On success the reply advances the
phase to Act 2 scene 2 and queues scene 3 for two minutes later. The reply
leaves the current faction and the existing scene 2 deadline intact.
A repeated home closure can restore scene 1 while the first assignment is
active. The next ARC reply issues another welcome, deposit, assignment
and counteroffer deadline.

`repeatable-special-v1` extends `plot-reply-v22` in runtime v452.
Runtime v455 also allows the feature with
[`plot-scene-v41`](sessions.md#revelation-launch).

| Host | Result |
| --- | --- |
| `assign_repeatable_special(number, difficulty, payment, contact, employer_key, description_key, details_key) -> nil` | Append a Player assignment with its own ID and the given terms. An earlier assignment or recorded completion for the number still permits issue. A board offer for the same objective conflicts with the new assignment. |
| `complete_repeatable_special(number, arc, receipt_key) -> boolean` | Pay and remove the first active assignment in list order, even when completion is already recorded. Use its saved terms, the selected balance and rating rules and the same score direction as `complete_special`. Return false if none is assigned. |

The earlier hosts keep their one-assignment and completion gates. The default
reply uses the repeatable hosts for Maiden Flight. The [save format](sessions.md#special-assignments)
keeps the ordered assignments and shared completion history.

A missing Arunmor computer triggers the welcome, credit and both compatibility
notices before passing the same message to ordinary mission evaluation through
`continue_reply()`.

Scene 3 sends the Player Arunmor's 15,000 credit offer. In the saved replay
from an earned Maiden Flight assignment, the counteroffer and membership
notices arrive in callback order. The assignment and existing scene 2 deadline
keep their original IDs, and the counteroffer queues no successor.

A reply during scene 3 qualifies when it carries a type-2 executable named
exactly `Revelation`.
Encryption and compression do not affect this check. Arunmor adopts its
version for Faith even when it is lower than the saved version. Arunmor
deposits the payment, adds 10 to each of the Player's Uplink and Neuromancer
scores, and sends an acknowledgement.
The reply records objective 0, selects Arunmor, advances the phase to `(2, 4)`
and schedules `(3, 1)` after one scaled draw of 0 to 11 hours. Each dispatch
of that scene can expire one pending objective 5 assignment. A missing or
mismatched attachment falls through to ordinary delivery.
After a successful purchase, the same message can also settle a matching
ordinary claim. The acknowledgement precedes that claim's reply.

In scenes 2 and 3, any Player reply to ARC checks the named Arunmor computer.
A clean target leaves the assignment active. A missing target produces a
compatibility notice. A positive infection settles the first active objective
5 assignment at its saved payment and difficulty. A later claim in an eligible
phase can settle the next assignment. Difficulty raises the Uplink score and
lowers the Neuromancer score for the standard ARC contact. The payment, scores
and objective bit require an assignment. The reply acknowledges a positive
infection, selects ARC, advances to `(2, 4)`, sets Revelation 1.0 and Faith 0.1,
and schedules `(3, 1)` after two hours plus one scaled draw of 0 to 5 hours.
It preserves the existing Act 2 deadlines.
[Native handoff draws](../evidence/ordinary-missions.md#scaled-act-2-and-3-handoffs)
[Unassigned reply comparison](../evidence/ordinary-missions.md#maiden-flight-reply-without-an-assignment)

If ARC settles the objective before the pending counteroffer, scene 3 still
sends Arunmor's offer and sets the active phase to `(2, 3)`. Accepting it
awards the second payment, selects Arunmor and keeps both completed objectives.
The scheduler retains both `(3, 1)` events and each queues its own `(3, 2)`
successor. [Retail sequence](../evidence/ordinary-missions.md#arunmor-counteroffer-after-arc-payment)

`plot-reply-v16` inherits version 15. It adds
`change_player_score(score, delta) -> nil` for `uplink` and `neuromancer`
through the selected rating rule, and `record_special_completed(id) -> nil`
to record an objective without an active assignment. Calling
`continue_reply() -> nil` and returning `false` keeps the campaign effects in
the candidate for ordinary mail evaluation. This outcome cannot defer or
claim the head. Any failure in either evaluation discards the whole update.

[Native contact and settlement](../evidence/ordinary-missions.md#maiden-flight-contact)

#### Act 3 Revelation submissions

During Act 3, a Player message to `internal@Arunmor.net` is consumed by
the bundled campaign reply. A type-2 attachment named exactly `Revelation`
qualifies for purchase if its binary32 version exceeds saved Faith and a
faction other than 1 (Arunmor) is stored. Encryption and compression do not
affect this check. The reply saves the new Faith version,
credits 25,000 through the selected balance rule, adds 10 to both Uplink and
Neuromancer scores, and publishes an acknowledgement from `Arunmor`.
An equal or older version, or faction 1, receives a refusal.
Missing or mismatched attachments are consumed silently. If the saved
Faith version or faction is missing, only the refusal conditions that
can be decided from known facts apply.
The ordinary mission scan skips the consumed message even when its body
would settle an ordinary assignment. Recipient updates run before scheduled
scenes. When the Tracer offer advances the campaign to Act 4 in the same
sweep, only the inbox head can still qualify for the purchase. The next
submission is evaluated in Act 4. An attachment without a matching
mission claim is consumed silently.
[Last purchase before Act 4](../evidence/ordinary-missions.md#last-purchase-before-act-4)

The reply leaves the faction, phase, objective history and scene queue
intact. It uses the existing attachment, balance, rating and notice hosts.
Both outcomes use the English catalog under `plot.revelation-submission.*`.
A queued submission retains its attachment across standalone reloads.
Retail keeps the queued message and drops its attachment, so the later
recipient update consumes it silently.
[Queued attachment comparison](../evidence/ordinary-missions.md#queued-revelation-attachments-on-reload)
[Native recipient branch](../evidence/ordinary-missions.md#act-3-revelation-submissions)

#### Tracer confirmation

During Act 4, a Player reply to `internal@Arunmor.net` claims Tracer when its
body contains the full mission description. The base rule accepts the
description captured when the message was composed or its current English
catalog description. A mention of the executable alone does not claim it.

A missing ARC computer produces the compatibility notice. An absent or
different saved run address produces Arunmor's retry. Both leave the mission
open. On a matching run address Arunmor sends the confirmation, sets the
saved `tracer-resolved` flag and raises Faith by 1.0. The reply settles an
active objective 1 from its saved payment and difficulty, then queues Act 4
scene 4 after a draw of 2 to 7 hours. Confirmation advances the campaign
when there is no assignment to pay. A resolved claim is consumed without
another reward, notice or deadline. The separate
[board expiry](sessions.md#tracer-assignment) can resolve the offer without
Player credit. An unknown historical Faith version remains unknown.

`plot-reply-v17` inherits version 16. `reply_text(key) -> string` renders
owner-qualified English catalog text without arguments, bounded to 127 bytes.
`publish_notice(index) -> nil` appends staged notices through the given ID
in order on the private candidate. Published IDs no longer accept grants or
attachments. The confirmation uses this host so it appears before any
promotion notices. Unpublished notices still append after the callback.

[Native Tracer reply](../evidence/ordinary-missions.md#tracer-outcomes)

#### Darwin delivery reply

During Act 4, an ARC-aligned Player claims Darwin by including the full
mission description in a reply to `internal@ARC.net`. The rule accepts the
description captured at composition or the current English catalog text.
It resolves the first exact match for the ARC File Server name and scans
its saved file records in slot order, independently of their memory
positions or whether the computer is running. The first unencrypted file
with the `DARWIN` marker for each parsed index from 0 through 9 contributes
its size. A zero-size record still takes that index. A missing bank produces
the compatibility notice. Zero total sends a retry and leaves the assignment
open.

A positive total sends a personalized confirmation with the counted Gq
before settlement. The rule records `darwin-resolved`, adds one level to known
Revelation per full 45 Gq, settles the first active objective 6 at its saved
payment and difficulty, and queues Act 4 scene 10 after one draw of 2 to 7
hours. The assignment pays in full even below 45 Gq. The bank and other
deadlines are preserved. After resolution a repeated claim leaves any
remaining Darwin assignment and the first award intact.

`plot-reply-v18` inherits version 17 and adds
`campaign_data_notice(sender, sender_key, subject_key, body_key, units)`.
It stages a Player notice with `player` and positive unsigned 32-bit `units`
arguments in the body. It returns an ordinary notice ID, including for use
with `publish_notice`.
[Native Darwin reply](../evidence/ordinary-missions.md#darwin-delivery-reply)
[Paired Linux delivery boundary](../evidence/ordinary-missions.md#linux-darwin-replies-at-the-45-gq-boundary)

#### ARC's jury reply

During Act 4, an ARC ally claims objective 7 by including its captured
description or current English catalog description in a reply to
`internal@ARC.net`. Darwin has priority if both descriptions appear. The
handler consumes a resolved claim without checking the evidence again.

The base rule finds the latest selected person by the captured real name,
then resolves their personal computer and the saved bank. An older save with
only the target ID uses that ID. Missing facts produce the compatibility
notice. The rule reads visible physical slots in the
bank computer's log, in order. For each type-2 connection with nonzero
suspicion it traces the source at skill 10 using the entry's date. A dial-up
source starts the trace in the modem's owning computer and keeps the source
string in the bank log. The first trace that reaches the person's home clears
suspicion in that bank slot and its original. The other slots retain their
suspicion. Relay recoveries from the selected trace rule persist even if
the claim is unsuccessful.

Without a matching trace, a type-2 arrest story with both the raw person name
and bank address also qualifies and leaves the bank flags alone. The rule
checks the saved archive without a date cutoff. With neither form of evidence
it sends one of two retries. A trace reaching a different address receives
the wrong-person reply. An unresolved trace or absent incident receives the
insufficient-evidence reply.

The success notice precedes settlement of the first active assignment at its
saved payment and difficulty. Any later Jury assignment stays in the list.
Uplink score rises and Neuromancer score falls. The rule sets
`jury-resolved`, lowers known Faith by 1.0 with a 0.2 minimum, and
queues scene 11 after 2 to 7 drawn hours. The confirmation and progression
also run when there is no assignment to pay.

`plot-reply-v19` inherits version 18 in runtime v429 and adds these hosts.

| Host | Result |
| --- | --- |
| `campaign_person_text(person, field)` | Read the raw `name` or matching personal computer's `home` address by person ID. Return empty text when the fact is missing. |
| `campaign_log_count(address)` | Return the computer log's physical slot count or -1 if unavailable. |
| `campaign_log_integer(address, slot, field)` | Read visible `type` or `suspicious` at a zero-based slot. A hole has neither fact and returns zero. |
| `campaign_trace_log(address, slot, skill)` | Trace the visible entry using the selected [log-trace rule](logs.md#passive-log-lookup) and stage recovered banks. Return the endpoint or empty text. |
| `campaign_clear_suspicion(address, slot)` | Set visible and original suspicion to zero at the specified visible slot. |
| `campaign_has_news(type, data1, data2)` | Test exact raw fields of a saved news item. |

Runtime v469 adds `campaign_saved_person(role, fallback_id) -> integer`
for `plot-reply-v22` providers with `plot-person-name-v1`. It resolves the
captured name to a current Person ID or returns zero if the name has no
match. A role with no captured name returns the supplied in-range fallback ID.

[Native evidence and bulletin](../evidence/ordinary-missions.md#arc-jury-reply)
[Linux arrest-story fallback](../evidence/ordinary-missions.md#linux-jury-arrest-story-fallback)

#### Arunmor's controlled test reply

During Act 4, a reply to `internal@Arunmor.net` claims objective 2 when its
body contains the captured mission description or the current English
catalog description. The handler checks Tracer first. Any faction can make
the claim. The target is Arunmor Internal Services. An absent target produces
the compatibility notice. An unknown infection value consumes the claim
without settlement. A known value of zero or greater qualifies.

The rule settles an active assignment at its saved payment and difficulty,
with increases to both ratings. Arunmor's confirmation is appended after
any rating notices. The confirmation still goes out when there is no active
assignment. The rule records `leader-resolved`, raises known Faith by 1.0 and
queues Act 4 scene 5 after one draw of 2 to 7 hours. A repeated claim after
resolution has no further effect. The existing `plot-reply-v18` hosts cover
the reply.

[Native reply and expiry](../evidence/ordinary-missions.md#arunmor-controlled-test-reply)
[Linux offline-target replay](../evidence/ordinary-missions.md#linux-leader-replies-for-an-offline-target)

#### Revelation research delivery reply

During Act 4, a reply to `internal@Arunmor.net` can claim objective 3
regardless of faction. The body must contain the captured mission description
or its current English catalog description. Tracer and the controlled test
have priority when more than one description appears.

The rule resolves the first exact match for the Arunmor File Server name
and checks that computer's saved bank, including when offline. It
counts the first unencrypted file with the `REVELATION` marker for each
parsed index from 0 through 9, in physical slot order. A missing bank
produces the compatibility notice. Zero useful Gq produces a retry and
leaves the assignment active. The bank is preserved.

A positive count publishes a confirmation with the player's name and
the counted Gq before any rating notices. The rule marks
`infiltration-resolved` and adds `truncate((Gq / 90) × 3)` to known Faith,
using the extended arithmetic hosts for the division and multiplication.
It settles an active assignment at the saved payment and difficulty, with
both ratings increasing. The full payment applies even when the version
gain is zero. The rule queues scene 6 after a draw of 2 to 7 hours, including
when there is no assignment to pay. A claim before acceptance leaves the
offer on the board and preserves its expiry deadline. The later expiry can
raise Faith by another 2.0 and queue a second bulletin when it removes the
offer. If both are due in the same world sweep, the recipient processes the
report before expiry. With an accepted assignment the reply pays, and board
expiry has no offer to remove. A resolved claim has no further effects.

[Native reply, expiry and bulletin](../evidence/ordinary-missions.md#arc-infiltration-reply)
[Claim before board acceptance](../evidence/ordinary-missions.md#infiltration-claim-before-board-acceptance)
[Report and expiry in one sweep](../evidence/ordinary-missions.md#research-report-and-board-expiry-in-one-sweep)

#### ShinyHammer reply

During Act 4, an ARC ally can claim objective 8 in a reply to
`internal@ARC.net`. The body must contain the captured mission
description or its current English catalog form. Darwin and the jury
assignment have priority if their descriptions also appear. A resolved
claim is consumed without further effects.

A missing Arunmor LAN produces a compatibility notice. Otherwise the
reply reads the running flag and the pending file deletion flag.

| Running | Deletion pending | Outcome |
| --- | --- | --- |
| Yes | No | Send a retry and retain the assignment. |
| Yes | Yes | Confirm deletion and reduce Faith by 1.0. |
| No | No | Confirm the shutdown and reduce Faith by 0.5. |
| No | Yes | Confirm both effects and reduce Faith by 2.0. |

All reports use the same subject. A successful reply keeps known Faith
at or above 0.2, records `shiny-hammer-resolved` and pays and removes the
first active assignment. Later assignments stay in the list. The report
precedes the rating notices. Settlement increases Uplink score and
decreases Neuromancer score. It queues Act 4 scene 12 after 2 to 4 drawn
hours independently of Act 5.

Recipient mail runs before scheduled security sweeps on the same world
update. A claim already pending can use the deletion flag on the tick
that publishes its news report and clears it. A claim first handled
after that sweep retries while the LAN is running.

[Security deadline comparison](../evidence/ordinary-missions.md#shinyhammer-at-the-security-sweep)
[Native outcome matrix and bulletin](../evidence/ordinary-missions.md#campaign-disruption-objective)
[Paired Linux claim and bulletin replay](../evidence/ordinary-missions.md#paired-linux-shinyhammer-claims)
[Paired ShinyHammer assignments](../evidence/ordinary-missions.md#paired-shinyhammer-assignments)

#### Delivery-bank evidence

`plot-reply-v5` inherits version 4 and adds read-only queries for captured
File Server banks. The selected reply defines which delivered files count
and whether to settle the assignment or send a retry notice.

| Host | Result |
| --- | --- |
| `delivery_bank_address(name) -> string` | Resolve an exact raw computer name of 1 to 63 bytes. Return the address of the unique captured File Server with a known bank, or an empty string if it is absent or ambiguous. |
| `delivery_slot_count(address) -> integer` | Return the stored file-entry extent including holes, or -1 for an unknown delivery bank. |
| `delivery_slot_title(address, slot) -> string` | Return the raw file title or an empty string for an in-range hole. |
| `delivery_slot_size(address, slot) -> integer` | Return the occupied memory units of a file. |
| `delivery_slot_encryption(address, slot) -> integer` | Return the file's saved encryption value. |

Slots are zero-based file-entry indices. Metadata queries reject a hole.
All slot queries reject an out-of-range index or unavailable bank. An offline
server can still have a captured bank. These queries use the world at receipt
time and leave the bank intact. They consume no RNG and add no save fields.
Select a host-call budget that covers the intended scan. A complete scan of
256 files using all three slot queries and both bank queries needs 770 calls,
before any other reply work.
[Native delivery checks](../evidence/ordinary-missions.md#campaign-delivery-objectives)

With `campaign-delivery-bank-v1` and `plot-reply-v5` or later, the name
query uses the first exact match in saved computer order. It returns an
empty string if that computer has no captured bank. The slot queries
accept any captured computer bank. The base pack uses this capability
for Darwin and Infiltration. Directory deliveries still start with the
assignment's saved address.
[Native first-match selection](../evidence/ordinary-missions.md#campaign-delivery-bank-name-order)

#### Attached programs

`plot-reply-v6` inherits version 5 and adds four queries on the submitted
file. The `handle` export keeps its three arguments.

| Host | Result |
| --- | --- |
| `attachment_present() -> boolean` | Whether the queued submission contains captured Data. |
| `attachment_title() -> string` | The file's exact raw title. |
| `attachment_type() -> integer` | The saved file type. |
| `attachment_version() -> number` | The saved binary32 version widened to a Lua number. |

The last three queries require a present attachment. The reply reads the
owned file snapshot admitted at Send, including after save and reopen.
The inbox-head path supplies an empty attachment to the selected reply. The
rule chooses its acceptance and retries. A failed callback retains the queued
attachment and discards the other prepared effects.
[Native attachment checks](../evidence/ordinary-missions.md#campaign-program-submissions)

Version 7 can compare a submitted version with the
[saved campaign program version](sessions.md#campaign-program-versions)
and record an accepted upgrade on the same candidate. Version 8 can read
and set the [campaign faction](sessions.md#campaign-faction) during delivery.
Version 9 can read and advance the [current act and scene](sessions.md#current-campaign-phase)
with the reply's other effects.

#### Computer infection evidence

`plot-reply-v10` inherits version 9 and gives a reply the target computer's
captured infection version at receipt time.

| Host | Result |
| --- | --- |
| `campaign_computer_address(name) -> string` | Resolve an exact raw computer name of 1 to 63 bytes. Use the first matching computer in saved creation order. Return an empty string if the name is absent. |
| `campaign_infection_version(address) -> number` | Read the captured computer at the supplied address. Return -1 for unknown history, 0 for known clean state, or the saved binary32 infection version widened to a Lua number. An unavailable address rejects the callback. |

The version remains readable when the computer is offline. Both queries leave
the world and RNG unchanged. The reply owns name selection, the completion
predicate, and any settlement or retry effects. Standalone reads the existing
[per-computer infection observation](sessions.md#saved-revelation-observations)
after reopening. The built-in [Maiden Flight reply](#maiden-flight-contact-and-counteroffer)
uses that observation to check the named Arunmor computer. The
[retail comparison](../evidence/ordinary-missions.md#maiden-flight-contact)
covers clean and infected targets, including an offline target.
[Native infection objective](../evidence/ordinary-missions.md#campaign-infection-objective)

#### Computer disruption evidence

`plot-reply-v11` inherits version 10 and adds two queries on a captured
computer address.

| Host | Result |
| --- | --- |
| `campaign_computer_running(address) -> boolean` | Read the computer's saved running flag. |
| `campaign_deletion_pending(address) -> boolean` | Read the captured file bank's pending-deletion flag. |

The deletion query reads the flag consumed by the
[security sweep](security.md#selected-offline-recovery). A bank can be empty
after the sweep has cleared its flag. An unknown computer or a missing bank
for the deletion query rejects the callback. The reply chooses the outcome
for each combination and can publish the assignment result, version change,
phase and notice together. The base [ShinyHammer reply](#shinyhammer-reply)
uses both flags.
[Native disruption objective](../evidence/ordinary-missions.md#campaign-disruption-objective)

#### Variable awards for delivery replies

`plot-reply-v12` inherits version 11 and adds
`complete_special_award(number, payment, uplink_delta, neuromancer_delta, receipt_key) -> boolean`.
The rule supplies a nonnegative signed 32-bit payment and two independent
signed 32-bit rating deltas. A zero delta skips that rating rule. The receipt
key formats the balance entry through the existing settlement path.

The host returns false for an absent or completed objective. Otherwise it
applies the chosen award, removes the pending assignment and sets the saved
completion bit. The reply can use a true result to schedule a follow-up once.
The award, bank history, completion bit and queued follow-up publish
with the consumed mail head. A callback error retains all of them as they were
before the attempt. The older `complete_special` operation uses the saved
assignment terms. Runtime v397 adds the new host without save fields.
[Native variable award](../evidence/ordinary-missions.md#campaign-variable-delivery-awards)

#### Directory delivery claims

`plot-reply-v14` gives Lua the active assignment facts it needs to decide
whether a message is a claim.

| Host | Result |
| --- | --- |
| `special_assignment_contact(number) -> string` | Saved contact. Returns empty text if the assignment is absent. Versions 14–20 also return empty text for a completed objective. |
| `special_assignment_description(number) -> string` | The wording captured with the submitted message, or the saved assignment's English description if no wording was captured. Uses the same availability as the contact query. |
| `special_assignment_link_count(number) -> integer` | Number of granted addresses, or zero for an absent or completed assignment. |
| `special_assignment_link(number, index) -> string` | Granted address at the zero-based index. An absent assignment or invalid index rejects the operation. |
| `contains_literal(text, literal) -> boolean` | Test for an exact byte substring. An empty literal matches any text. |

The shipped Lua rule claims a report when its contact and literal assignment
wording match. Runtime v462 adds `special_assignment_target(number) -> string`
for `plot-reply-v22`. It returns the pending assignment's captured completion
address, or an empty string if the address or assignment is absent. The
Directory rule uses that address when present. It uses the first saved link
for an older assignment whose completion address is empty.
Older `plot-reply-v13` providers keep `special_delivery_claim(number) -> string`.
The host checks that the pending assignment belongs to the recipient and has
exactly one saved link. Then the stateless
[`hacker-elite:world.legacy-delivery-claim`](../../packs/hacker-elite/src/game/campaign/legacy_delivery_claim.lua)
rule requires `legacy-delivery-claim-v1` and exports
`matches(body, wording) -> boolean`. It receives the captured wording or the
saved English description when no wording was captured. The bundled rule
requires nonempty wording and uses the `contains_literal` host. A match returns the saved link to the
reply, and a mismatch returns an empty string.

The default rule checks objective 10 at the bank captured on the assignment.
It reads the first unencrypted file for each numbered fragment and recognizes
the unencrypted reader separately. A bank with no readable fragment gets a
retry. The reader alone gets its own retry. The rule uses the runtime's
extended arithmetic for the two Linux x86 truncations. The
[macOS and Linux x86-64 awards](../evidence/ordinary-missions.md#directory-payout-rounding-across-builds)
use a binary32 quotient and pay 100 credits less at some totals. The same
evidence records the Windows 53-bit x87 rounding differences.
The `plot.directory.delivery-summary` receipt reports coverage rounded down to tens,
reader inclusion and the credited amount. An unrounded 100 percent and a
50,000-credit payment each have their own wording. Coverage and payment can
exceed those figures when the delivered fragments total more than 50 Gq.
The rule publishes the receipt before crediting the account and applying a
−200 Neuromancer delta.
Settlement keeps the files, removes the assignment, records completion and
schedules [scene (13, 1)](sessions.md#campaign-agent-status) seven days later.

`plot-reply-v13` supports the claim query and extended arithmetic.
`plot-reply-v20` inherits v19 and provides
`campaign_delivery_receipt(sender, sender_key, subject_key, body_key, coverage_kind, coverage, reader, payment)`.
It stages a Player notice with strings `coverage_kind` and `reader` and
integers `coverage` and `payment` as named body arguments. The caller selects
the values and can pass the returned notice ID to `publish_notice`. Older
directory receipt keys remain renderable for saved mail.

`plot-reply-v21` inherits v20 and exposes the contact and
description of an assignment that is still saved after objective completion.
`withdraw_completed_special(number) -> boolean` removes that assignment and
returns true when completion is recorded and the assignment is present. The
base rule uses it after publishing `plot.directory.withdrawn-details` for a
matching objective 10 claim. The withdrawal needs no delivery bank and has
no payout, rating change or new deadline.

`plot-reply-v22` inherits v21. The reply scope policy's
`ordered(mail_supports_assignments, replies_support_assignments) -> boolean`
selects separate contact and assignment calls. The host checks that both
providers support ordered handling before enabling it. The bundled policy
uses combined handling whenever either provider lacks support.

`reply_scope(objective)` asks the stateless
[`hacker-elite:world.plot-reply-objective-scope`](../../packs/hacker-elite/src/game/campaign/plot_mail_routing.lua)
policy, which requires `plot-reply-objective-scope-v1` and exports
`scope(ordered, assignment, captured_objective, requested_objective) -> string`.
The host passes zero for the captured objective outside an assignment call.
The bundled rule returns `contact` before the assignment scan, `assignment`
at a matching special objective, `skip` at another objective, or `combined`
during combined handling. A replacement may return `skip` for any query.
The host rejects a result that reports a different scope or objective. During an
assignment call the rule can handle a retry or remove that assignment.
The recipient rejects deferral and changes to the identity or order of the
other active assignments.
[Native mailbox and award](../evidence/ordinary-missions.md#campaign-variable-delivery-awards)

### Incoming campaign programs

`plot-scene-v16` inherits version 15 and adds
`notice_attach_program(handle, title, size, version, software_type) -> nil`.
It replaces any previous attachment on the staged Player notice with a type-2
executable. Size must be positive and fit the file-bank limit. Version uses
the binary32 file representation. The title and software type follow the
gateway file contract. Unknown handles, other recipients and invalid data
reject the scene.

After the scene returns, each Player notice retains its attachment and
attempts one copy into the first contiguous run large enough in gateway
memory. If no run fits or no file IDs remain, the mail stays in the inbox
and the copy is skipped. The inbox row, any file copy and the scheduler
update publish together. If Memory is open, Desktop prepares the changed
inventory before publication, including when the same update forces a
disconnect. A presentation failure leaves the notice and disconnect pending
for retry. The reader lists the attachment title under
`desktop.mail.attachment`.

Body 109 adds the optional `attachment` field to Player inbox rows, using
the same file value as a draft attachment. Reopening restores the inbox and
gateway bank as saved. The selected scene chooses the program and delivery
date. The base GrandTour scene sends both equipment notices each time it runs.
[Native delivery evidence](../evidence/ordinary-missions.md#campaign-notice-attachments).

### Authored file claims

The claim evaluator identifies the accepted assignment through its saved
instance ID and checks the Player sender and destination mailbox before
dispatch. A [mission contribution](missions.md#mission-contribution-offer-preparation)
exports `evaluate(requested_file, submitted_file, encrypted) -> boolean`.
The file arguments are strings. A missing attachment supplies an empty name.
For a job with persistent progress, export
`evaluate_progress(requested_file, submitted_file, encrypted, progress) -> boolean`.
The callback receives the saved integer or zero for unknown progress.
`host.set_progress(value)` stages one replacement integer. An incomplete
evaluation that updates progress leaves the assignment active without a
missing-file reply. Evaluation runs once per claimed instance in a submission.
A failed callback discards its writes with the rest of the mail candidate.

A successful evaluation uses
the existing file-job award and confirmation path. A refusal leaves the
assignment active. The queue, rewards, notices and mission removal publish
together. An ordinary message without an explicit claim cannot infer an
authored claim from its text or attachment.

### Composer Send

The [composer view](runtime.md#mail-composer) requests Send. Its adapter
captures one owned SessionDraft with the visible committed text, claims
and copied Data. Pending reveal targets and IME preedit stay out of the
snapshot. Duplicate callbacks coalesce until the request is taken.
Cancellation, ownership loss and teardown discard the request.

Desktop passes the snapshot to checked admission. The
[Composer Send view](../../packs/hacker-elite/src/app/desktop/composer_send_handoff.lua)
then chooses a [pane handoff](#mail-pane-handoff) from the proposed session.
The bundled view closes the editor. Desktop preflights the chosen reader
and any changed notification rows before committing admission. It retires
the editor without storing its visible fields over the cleared draft.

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

Incoming player attachments,
plot recipients and other mission families remain explicitly unsupported.

#### Mail pane handoff

`hacker-elite:composer-send-handoff`, `hacker-elite:mission-abandonment-handoff`,
and `hacker-elite:mail-deletion-handoff` receive `handle(messages, missions)`
with notification counts from the proposed session. Return `close` to
retire the current pane. To open a notification, call
`host.open_notification(kind, index)` once and return `notification`.
Kind is `message` or `mission`, and the index is one-based in the proposed
list. Desktop checks the entry ID and prepares the reader, notification
selection, and any changed HUD rows as part of the same publication.
Queued Send can select an existing notification. Immediate delivery can
select its new inbox entry. Deletion uses the slots after removing the
captured message.
