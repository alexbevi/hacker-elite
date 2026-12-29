# Mission failure and contacts

[Content pack contracts](../CONTENT_PACKS.md)

## Assigned-mission failure preparation

`GameSession::prepareMissionAbandonment(id)` captures one live assigned mission
and the complete world. It uses the session's retained SessionMail/MailRule
owner and selected `world.mail.process("abandon")` through ContentSet::activate.
The input has exactly one remaining mission, no attachment/claims, current
ratings/economy/message limits and canonical employer facts. This is a player
action, independent of the world-event gate; it does not run recipient queues.

The default supports campaign assignments, ordinary jobs and typed fines. It applies
ChangeUplinkScore(-2*difficulty): zero changes are ignored; negative changes are ignored below rank 3, otherwise the
score is floored at 2 and the rank is recomputed. The shared Lua rating helper
also retains promotion/Skilled-information branches for differing saved
score/rank facts. Rank notifications precede the employer's failure message.
Neuromancer and historical credit remain unchanged on ordinary demotion. Score changes wrap at signed 32 bits before the negative floor and rank query,
including an overflow that raises rank and credit. Ordinary failure has no default
payment/refund, bank log, link hiding, Data deletion, deadline or RNG draw. Completion retains its existing ordering
and uses the same rating helper.

Native failure's raw From is the employer name, distinct from the completion
contact mailbox. Current ordinary jobs use canonical company mailbox/name facts;
C++ supplies the matching name in the captured failure observation. The default
Lua initialized-world adapter maps internal@Uplink.net to Uplink. Ordinary
failure requires one of these mappings. Failure From/subject/body use qualified
mail.failed.from, mail.failed.subject and mail.failed.abandoned catalog IDs under
hacker-elite. Employer/description remain producer-authorized references.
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
and delivery-time bank snapshots. v7 added financial_result for delivery-time
Balance/Loan queries. Four exports and null state_schema remain. These mail operations use the current [record layout](sessions.md#saves-and-compatibility).
Current selected rules own failure effects after reload; saved gameplay identity
remains diagnostic. See [native mapping](../evidence/ordinary-missions.md#ms6a-assigned-mission-failure).

### Campaign assignment abandonment

The default treats an assigned type-0 objective as a mission failure on
confirmed Abandon. It applies the shared Uplink penalty, sends a failure notice
and removes the assignment. The completion bit, other progress, grants,
Neuromancer score and account stay as they were. The raw sender uses the
canonical employer if the contact maps to one. A custom objective with an
unmapped contact uses its captured contact as the sender. The visible employer
and description still use the mission's catalog recipes.
[Native failure path](../evidence/ordinary-missions.md#campaign-assignment-abandonment)

### Explicit fine abandonment

`world-mail-v21` (runtime v1093) retains the four exports and null schema
and exposes `select_fine_followup(index: integer, rule: string) -> nil`.
Unqualified names resolve in the game pack. Qualified names can address the
game pack or the selected mail provider's pack. The name must resolve to a stateless
[unpaid-fine rule](fines-and-investigations.md#unpaid-fine-legal-requests).
The bundled handler names `missions.fine-failure`. Queued reasons retain the
selected rule's qualified ID and catalog key.

The host is available during abandon for the captured typed fine, at most once.
It supplies Player and the captured signed amount. Current physical-index
checks apply. Calling after the assignment has been removed rejects. Module
initialization, recipient processing and ordinary missions cannot use it.
The callback borrows only the invocation's private candidate.

The default applies the shared Uplink score change and rank notices first, then
requests unpaid-fine legal events, emits the employer's raw-name message using
mail.fine.failed.subject/body, and marks the assignment failed. The fixed native
body does not include its description or generic abandonment reason. Default
fine difficulty zero still produces the legal requests and failure message.
There is no payment, refund, receipt consumption, link hiding or RNG draw.
Daily overdue removal remains a separate path without these rating/mail effects.

SessionMail composes legal requests, ratings, notices, failure mail and removal
privately. commitMailSend publishes the queue with the existing mail candidate
under its complete-world guard. Missing required gateway/queue history, capacity
or identity exhaustion, cancellation, stale authority and any later provider
failure discard the whole result. Saved consequences resume without repeating
abandonment; no save schema or persistent Lua VM is added.

Custom handlers may omit the follow-up operation or choose different failure
effects. Custom unpaid-fine rules may omit or change legal requests. Failure of
the selected rule rejects abandonment. Gateway capture is required only when
the child requests it. Mail handlers from v11 through v20 use
`refuse_fine(index)` with the `missions.fine-failure` target. Legacy v8
through v10 reject fine abandonment before invoking process.

Assigned Player fines may reopen. Earned primary-account payment, expiry and
[abandonment UI](../evidence/fines.md#earned-fine-abandonment) now have
default/custom saved checks. Additional-account opening and broader changed-provider
fine acceptance remain unfinished.
[Native mapping](../evidence/fines.md#explicit-fine-abandonment),
[default/custom publication checks](../../tests/fine_abandonment.py),
[named follow-up and rollback](../../tests/lua/scenarios/fine_abandonment.lua).

### Abandon confirmation and publication

The [Lua mission view](runtime.md#mission-details) changes the caption to
`desktop.mission.abandon.confirm` on the first release. Closing or replacing
the pane cancels confirmation. The second release requests abandonment.
Desktop checks the captured index and ID against its current pane and
notification before preparing the failure outcome. A shifted or removed
assignment closes the pane without failing its replacement. The HUD pause
dialog blocks both releases. Resuming retains the armed confirmation.

The [handoff view](../../packs/hacker-elite/src/app/desktop/mission_abandonment_handoff.lua)
`hacker-elite:mission-abandonment-handoff` receives `handle(messages, missions)`
with notification counts from the proposed session. Return `close` to
retire the pane. To open a notification, call
`host.open_notification(kind, index)` once and return `notification`.
Kind is `message` or `mission`, and the index is one-based in the proposed
list. Desktop checks the captured ID and composes the selected reader
before publication. The bundled view returns `close`.

Desktop stages the pane, notification rows and close cue before committing
the mail command. Failure preserves the world, current pane and confirmation
so a repaired presentation can retry. Acknowledging feedback does not
submit another abandonment request. Provider errors keep the backend's
permanent retirement and no-fallback contract.

The default close publishes sounds/close.wav at one-quarter gain, followed
by ordinary arrival cues for the new rating and failure messages. It never requests
the mission-completion success cue. Finance, Status and MailReader present the
selected consequences through their existing code. No save occurs until the
normal explicit save/autosave path runs. Confirmation itself is transient;
only its published world consequences persist.

See the [controller evidence](../evidence/ordinary-missions.md#ms6b-abandonment-controller).

## Contact eligibility and negotiation

Selected `hacker-elite:missions.contact` uses mission-contact-v2,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its stateless commands are:

```text
eligible(rank, minimum: integer, convictions_known: boolean, convictions: string,
         type: integer, captured_hacker: string) -> string
question(question: string) -> string
```

[MissionContactRule](../../src/game/mission_contact.cpp) creates a fresh VM per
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
unsupported/denied. Type-6 PLAYER targets return denied before rank; non-self
type-6 jobs use the ordinary rank, known-history and conviction checks.
For supported types, the default first applies the Contact minimum-rank check,
then rejects unknown criminal facts as unsupported. A newline byte in the raw
field restricts exactly-minimum-rank agents to refusal; other words or CR alone
do not count. Higher-rank agents pass that criminal-history branch. A replacement
can explicitly choose different eligibility using the same known/raw inputs.
Viewing and automatic-Accept policy remain separate.

Non-self trace-user offers retain captured culprit/receiver names through
negotiated terms, advances and grants. Contact does not identify or catch the
culprit; [deferred mail](mail.md#trace-user-completion-mail) owns that boundary.
Authored saved jobs cover ordinary/custom advances, stale captured receivers and
saved agreement followed by a paid claim.
[Generated trace UI](../evidence/account-change-missions.md#generated-trace-user-ui-continuation)
now uses the factory's own Contact answers and odd half advance through saved
claims. Larger-network recovery remains separate.

Known typed account-change offers use this same eligibility/negotiation path.
Agreement retains their endpoint references, amount and captured balances while
composing selected advances and grants through the shared assignment publisher.
The predicate and bank investigation run only at deferred claim processing;
opening Contact and agreeing do not perform the transfer. Default generation and
earned paid UI acceptance remain separate gates.
[Native mapping and saved checks](../evidence/account-change-missions.md#automatic-and-contact-admission).

Known typed ALL theft offers now use this same selected eligibility/negotiation
path. C++ preserves the complete delivery/count/total/category objective through
checked agreement, advances, link/code grants and assignment. Older ALL theft
offers with no captured objective remain unsupported. No Contact-specific theft
rule or new question protocol is added. The [admission mapping](../evidence/all-file-theft.md#automatic-and-contact-admission)
and [paid saved journey](../../tests/all_theft_completion.py) cover automatic
Accept and negotiated half-upfront completion. Default ALL generation remains
separate work.

Question protocol values are money-reason/target/security/more-money/half-upfront/
all-upfront/agree/refuse. Nonterminal questions return answered, denied or
unsupported; agree returns agreed, denied or unsupported; refuse returns refused.
C++ rejects mismatched outcomes. The [view](#contact-presentation) presents
the result. Domain hosts are active only during `question`.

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
zero remains a real request. C++ validates the owned description and composes
the shared [assignment advance](missions.md#automatic-admission), including
wrapped current-account money/logs and selected balance/fine consequences.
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
`(rank-7)*10+100` and all upfront uses `(rank-10)*10+100`. Thresholds at most
zero reject without a draw. Thresholds at least 100 succeed without a draw.
Other thresholds succeed when scaled R(100) is at most the threshold. The
more-money request draws before checking whether the maximum is nonzero and
different from current payment. Requests consume their attempt even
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
The balance child sees the assigned mission before its link/code grants; final
publication owns negotiated terms, advance, any fine, mission ID and RNG together.
Its cancellation token comes from this conversation's rule owner. Balance/fine
child failure leaves the accepted conversation and its offer unchanged, allowing
an explicit retry; it does not retire a healthy Contact rule.

SessionContactChange is move-only and owns the captured world and replies.
Answers that change terms, RNG or assignment also own a candidate world.
Dropping the change publishes nothing. commitMissionContact checks the session
revision, current Internal Services access, conversation epoch and provider
liveness, then compares the captured world directly. A save-generation advance
does not invalidate a prepared change. Agreement checks the candidate record
size before publication because assignment can add grants, payments and fines.
C++ prepares before UI preflight, then commits changed state with no-throw swaps
while preserving FileBank addresses. Every committed answer advances the
conversation epoch, including no-effect information replies. Parallel/stale preparations cannot
reuse an earlier flag snapshot. Account/assignment capacity errors remain
unpublished and can be explicitly retried after repair.

interruptMissionContact, authentication revocation, disconnect, reset and session
publication retire the context without restoring terms. Save/reload preserves
payment/status/RNG in body 13; it restores no active chat, original-term snapshot,
attempt flags or VM. Known partial terms remain authoritative under changed
providers. The [Contact view](#contact-presentation) presents this runtime. See
[native evidence and checks](../evidence/ordinary-missions.md#ms7a3-contact-eligibility-and-negotiation).

### Contact presentation

The Mission Board requests `missions.contact` from the [game entry](runtime.md#game-entry)
after eligibility succeeds. The [Contact screen](../../packs/hacker-elite/src/ui/screens/mission_contact.lua)
receives the selected offer's `replies` collection under the board's access grant.
Replace `hacker-elite:mission-contact` through the [view API](runtime.md#view-execution).
The [rule](../../packs/hacker-elite/src/game/missions/contact.lua) owns eligibility,
terms, attempts and agreement or refusal.

- `handle(state, action, running, outcome)` receives an empty outcome for a
  control action. Submit `host.command("ask", question)` with a question name
  from the negotiation contract. A terminal `agreed` or `refused` result arrives
  with an empty action and requires `host.command("board", "")` before publication.
- `compose(state, address, initial, count, selected, changed, eligibility, question, outcome)`
  returns `form`. The two selection flags are false. Eligibility is the original
  start result. Read the player with `host.cell(0, "player")`. A nonterminal
  answer provides a question, outcome and `count` replies available through
  `host.cell(index, "reply")` starting at one. An idle update with queued text
  has an empty question and `initial` false. Advance one line with the
  [form helpers](runtime.md#sheets-and-forms).
- [F5](runtime.md#development-reload) starts a new transcript for the same
  conversation. It preserves the offer ID, opening terms, attempts and RNG.
  A failed reload retains the previous transcript and controls.

The default view lays out the header, fourteen transcript rows and eight choices
in two columns. A criminal refusal offers only the exit choice. The view
drains one line at a time. The old bottom caption remains visible until the
next reveal begins. Each reveal takes five milliseconds per UTF-8 byte. CaptionReveal advances complete graphemes. Choice input remains
available during reveals. Return has no text-input target and Escape has no
navigation effect. Agreement and Refuse return to a fresh board through the
[game entry](runtime.md#game-entry), using the last accepted board provider.
Disconnect or page retirement interrupts without restoring terms.

Entry prepares all text, fonts, art and controls before committing the runtime
start. Each nonterminal answer prepares its complete queued text before game
publication. Agreement/refusal preflight the replacement board and affected HUD
notifications before commit. A rejected answer or board handoff keeps the
conversation open for another attempt. A failed gameplay provider retires to
the board without fallback. Session revision, access identity, owned controls
and conversation epoch reject stale callbacks, including a reopened conversation
for the same ID.

Insufficient-rating/denied starts reveal the native response in board details;
unsupported starts show the existing unavailable notice. No rejected start
publishes a conversation or game changes. A removed offer produces the native
unavailable reply; refusal can safely close that conversation. Nonterminal
unsupported/denied outcomes without authored replies use explicit standalone
feedback. No UI action implicitly saves. Negotiated state survives normal
save/reload, while transcript, queue and conversation remain transient.

UI catalogs under hacker-elite are remote.contact.* and
mission.board.ui.contact.*. They own introductions, choices, speaker/entry
formatting and rejected-start feedback. Game replies retain the selected rule's
SessionText authority and existing missions.contact.* references. Catalog-only
overrides do not change gameplay identity. Fixed native row bounds clip longer
text in the remote text painter. [Native mapping and checks](../evidence/ordinary-missions.md#ms7b-contact-controller)
separate default behavior, custom outcomes and rendering limits.

## Contact fact preparation

Contact rules use `behaviors-v1` and a null state schema. The bundled
`hacker-elite:missions.contact-facts` provider declares
`mission-contact-facts-v2` and exports:

```text
prepare(count: integer, history_available: boolean) -> nil
convictions() -> string
mission() -> boolean
```

[prepareMissionContactFacts](../../src/game/mission_contact_facts.cpp) validates
a private candidate. It exposes missions and board offers with unknown
Contact terms in stored order, assigned missions first. Indices are 1-based.
The legacy conviction summary is writable only when it is unknown and the
world has no canonical criminal role. If there is nothing writable, the host
skips provider activation. [Scheduled offer handlers](sessions.md#event-mission-offer-generation)
can name a different rule. The saved text recipes retain the chosen behavior
target and can be formatted after reopening the offer.

During `prepare`, Lua can inspect candidates and request work:

```text
candidate_source(index: integer) -> string
candidate_integer(index: integer, field: string) -> integer
candidate_text(index: integer, field: string) -> string
prepare_mission(index: integer) -> nil
prepare_convictions() -> nil
```

The source is `assigned` or `offer`. The read fields match the corresponding
`mission_integer` and `mission_text` hosts below. A request must name an
available fact exactly once. The host invokes `convictions` if requested,
then `mission` in the selected order. The bundled selector requests the
legacy summary when available and chooses type-1 and type-2 candidates.
Providers declaring `mission-contact-facts-v1` may omit `prepare` and retain
the implicit selection of all unknown missions and offers and the writable
legacy summary.

The mission export returns true with exactly one terms declaration, or false
without one to leave explicitly unsupported facts unknown. Mismatched outcomes,
duplicate emission, invalid text/record data, cancellation, budget exhaustion,
script/host errors or unsupported declarations discard the whole candidate.
There is no default-provider retry. The preparation and mission hosts are
available only in their respective invocations. Convictions has no domain
hosts. The ten extended-math hosts are available during mission with fresh
invocation-local handles.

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
`hacker-elite:missions.theft.money_reason` above difficulty 3 and leaves
the other answers absent. Type 2 uses the same extended payment ceiling and
`hacker-elite:missions.deletion.money_reason` above difficulty 4. Other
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
[storage](npc.md#contact-and-criminal-record-storage) and
[native recovery/checks](../evidence/ordinary-missions.md#ms7a2-selected-contact-facts).
