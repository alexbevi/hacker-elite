# Financial and record mission objectives

[Content pack contracts](../CONTENT_PACKS.md)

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
[financial generation contract](missions.md#financial-generation-policy), including checked
money/log effects for TraceTransfer.

`hacker-elite:missions.financial-query` requires financial-mission-v2,
behaviors-v1 and null state_schema. It exports exactly:

```text
evaluate(recipient, body, contact, captured_description, bank: string,
         account: integer, mode, receiver: string) -> string
```

C++ activates a fresh selected provider for every query. receiver is the captured
name for TraceTransfer and the empty string for numeric modes. Hosts available
only during evaluate are account_known() -> boolean, balance()/loan() -> integer,
contains(value, needle: string) -> boolean and ascii_contains(value, needle: string)
-> boolean. The first account host called during evaluation resolves the assigned
bank and account in the private delivery candidate. All account hosts share that
invocation's signed-32 balance and loan values. Unknown financial worlds and
absent accounts supply account_known=false. Balance and loan reads require a
known account. A known zero balance or loan is a valid value.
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
into `hacker-elite:mail.incomplete.inaccurate` and not-responsible into
`hacker-elite:mail.incomplete.not-responsible`. Both consume the queued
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
[Native evidence and checks](../evidence/financial-missions.md#deferred-completion-and-consequences)
define the default comparison and deliberate integrity limits.

The [paid journeys](../evidence/financial-missions.md#custom-rules-and-saved-recurrence)
earn access through actual paid work and read generated objectives through the
customer UI. Default/custom claims and rewards, retained typed assignments,
complete fresh-process records and three controlled world/RNG projections pass.
Reselected Lua predicates/rewards own saved work and further recurring generation;
catalog changes reach the existing C++ views. Local retail-asset inspection fixes
the gameplay resource inputs while changing presentation assets. Both restored
continuations preserve profile bytes and modification times.

### Account-change mission completion candidates

`hacker-elite:missions.account-change` requires
account-change-mission-v1, behaviors-v1 and null state_schema. It exports exactly:

```text
evaluate(source_bank: string, source_account: integer,
         destination_bank: string, destination_account: integer,
         amount: integer, source_balance: integer, destination_balance: integer) -> string
```

The two balances are captured objective values, not current observations.
[evaluateAccountChangeMission](../../src/game/account_change_mission.h) accepts an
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
incorrect-amount. The [native evidence](../evidence/account-change-missions.md)
defines these rules and their required completion consequence.

Results are exactly completed, not-transferred, incorrect-amount or unsupported.
Custom rules may replace the evidence/balance and missing-fact policy. Unknown
results, forbidden/load-phase hosts, invalid indices, exceptions, budgets and
cancellation reject without fallback, preserving safe ScriptError categories.
No query changes its input snapshots or publishes an effect.

This candidate remains independent of the typed persistence contract below.
[Deferred mail](mail.md#account-change-completion-mail) now composes typed claims,
retry text, rewards, the -10 moral delta and the selected money-transfer
investigation through one checked world transaction. Typed offers now use the
ordinary automatic/Contact admission mechanism. Board authoring and default
generation retain their gates. This query is not earned paid UI acceptance.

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
No Lua authoring host is added by this storage representation. Stored typed
type-7 offers now use automatic/Contact admission, including selected upfront
payments and grants, while retaining their exact captured objective.
Deferred completion and investigations now use the linked mail transaction;
scoped customer settlement remains a separate operation.
The record/storage checks cover signed objectives, aliasing, three owners,
old-body preservation, malformed fields, failed/stale saves and fresh-process
inspection under a replacement query that errors if activated. Inspection keeps
profile bytes and modification times unchanged; later saves retain exact facts.

### Investigation receiver storage

Record body 31 adds optional `SessionMission.traceReceiver`, encoded as
`trace_receiver` only when present. It is a captured name for type 6, independent
of `trace_hacker`, current population names and financial-account ownership.
Body 59 permits a known empty value as well as a nonempty captured name. Both
must be UTF-8 without NUL, at most 63 bytes. Bodies 31..58 retain their nonempty-only
wire contract. Other mission types reject this field. Null, overlong and wrongly
typed values reject; encoding never truncates a name. Omission remains unknown
in every supported body and is never converted to a known empty value.

Player assignments, board offers and ordered NPC queues use the same value and
codec. A type-6 mission keeps the address of its first link as its target. That
address can identify a primary location or a saved LAN modem. The saved target
and link keep that literal address for navigation. Complete-world comparison
includes the receiver. Bodies 27..30 retain
their existing type-6 shape and reject this new key. Decoding them does not infer
a receiver from a current account, invoke Lua, draw RNG or write a save. Normal
explicit saves retain this field. The envelope, four-MiB bound, two-slot publication
and gameplay fingerprint contract are unchanged.

The [native money-transfer factory](../evidence/account-change-missions.md#captured-investigation-receiver)
captures the destination owner for a distinct receiver-only retry answer.
The [selected money-transfer factory](missions.md#money-transfer-investigation-candidates)
supplies this fact when preparing an investigation. Computer and file-completion
investigations capture the native known empty value through the same scoped host.
There is no new mission subtype or provider. The selected query below handles
captured names. Publishing
claim consequences and the receiver-specific reply remains unfinished. NPC
tracing retains the shared source-bank Computer-log path.

### Trace-user completion query

`hacker-elite:missions.trace-user` requires `trace-user-mission-v1` and
`behaviors-v1`. The [runtime contract](../../src/scripts/contract.h) identifies the
selected execution and host semantics; the base pack remains 0.1.0. This query
has no state schema and exactly one export:

```text
evaluate(hacker: string, receiver_known: boolean, receiver: string,
         body: string) -> string
```

[evaluateTraceUserMission](../../src/game/trace_user_mission.cpp) supplies the
captured culprit and optional receiver to a fresh selected instance per query.
The culprit must be nonempty; both names are at most 63 bytes. The body is at
most 32,768 bytes. All strings must be valid UTF-8 without NUL. An absent receiver
passes false and an empty placeholder. A known empty receiver passes true and
an empty string. The storage contract above preserves both known empty and
unknown receivers; the query does not initialize either fact.

The invocation-only host is `ascii_contains(value: string, needle: string) ->
boolean`. It validates a value of at most 32,768 bytes and a needle of at most
63 bytes, folds only ASCII A..Z and performs a literal substring match. It leaves
non-ASCII bytes unchanged. Empty needles match every value. Module-load calls,
invalid text and overlong arguments reject.

The default provider checks the culprit first and returns `completed` when its
name matches. Otherwise a known matching receiver returns `receiver-only`;
a known nonmatching receiver returns `not-responsible`. If the culprit does not
match and the receiver is absent, it returns `unsupported`. This last rule is
a standalone policy for incomplete historical facts, not a recovered native
empty-string branch. A custom provider may replace these decisions through
the same public selection API.

Only those four result strings are accepted. Invalid declarations, return values,
host calls, VM failures or cancellation reject without falling back to the
default. Provider failures retain script categories and identify the provider
without exposing the names or message body. The query performs no actor/account
lookup, world mutation, RNG draw, counter change, payment or save.
[Deferred type-6 mail](mail.md#trace-user-completion-mail) composes this query with
the native counter, caught consequences and common rewards in one checked world
candidate. Non-self offers now use ordinary automatic/Contact admission.
[Generated UI continuation](../evidence/account-change-missions.md#generated-trace-user-ui-continuation)
covers a bounded incident through saved default/custom claims and recurring resets;
larger-network recovery remains open.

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
state publication. These mission providers remain stateless.

The evaluator uses existing saved objective fields. See
[native and storage evidence](../evidence/academic-records.md#ms8c4a-record-objective-storage).

### Selected record-change predicate

`hacker-elite:missions.record-change` uses record-change-mission-v1,
`behaviors-v1` and a null state schema. It exports:

```text
evaluate(recipient, body, contact, description, record, field, first, second: string) -> string
```

The C++ [evaluateRecordChange](../../src/game/record_change_mission.h) function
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
rewards and checked removal. Generation follows in MS8c5. See [the evidence](../evidence/academic-records.md#ms8c4b1-selected-record-predicate).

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
The [authored record mission check](../../tests/record_mission.cpp) reopens
assignments admitted through both paths. The offer ID, objective and authored
terms survive, including any accepted change to payment and payment status.
It also follows an authored record offer through the scheduled 30-day cutoff
and the next weekly expiry sweep. After reopening, the expired ID is unavailable
to Accept and the surviving offer remains admissible.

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
UI/recurring journey is checked in MS8c5c. See [native and local evidence](../evidence/academic-records.md#ms8c4b2-authored-and-delivered-claims)
and [paid acceptance](../evidence/academic-records.md#ms8c5c-paid-academic-journey).

### Remove-computer completion query

[evaluateRemoveComputerMission](../../src/game/remove_computer_mission.h)
activates `hacker-elite:missions.remove-computer` through the public
ContentSet API for each synchronous query. The provider requires
remove-computer-mission-v1 and behaviors-v1, a null state_schema and exactly
`evaluate(address: string) -> string`. The default is
[remove_computer_mission.lua](../../packs/hacker-elite/src/remove_computer_mission.lua).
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
