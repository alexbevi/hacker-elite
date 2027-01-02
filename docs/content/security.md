# Security rules

[Content pack contracts](../CONTENT_PACKS.md)

Jump to the [security rule](#security-rule), [legal requests](#caught-legal-request-candidates),
[seizure and endings](#pending-seizure-execution-and-ordinary-endings) or [Console](#selected-console-operations).

## Immediate caught-effect candidates

`hacker-elite:world.caught-immediate` requires caught-immediate-v2 and
behaviors-v1, with null state_schema and exactly these exports:

```text
prepare(action, company_size, recent, current_period, previous_period: integer) -> nil
admit(status: integer) -> boolean
```

[prepareCaughtImmediate](../../src/game/caught_immediate.h) resolves a captured
Player, population or mailbox actor, the actual computer, its host counters and
owning company. Inputs come from validated canonical facts. Existing storage
admits nonnegative company sizes and action masks 0..31; this API does not widen
those domains. Every query activates the selected provider through ContentSet.
Its invocation-only hosts are:

```text
counters(recent, current_period, previous_period: integer) -> nil
has_criminal_record() -> boolean
convictions_known() -> boolean
convictions() -> string
set_convictions(value: string) -> nil
change_rating(field: string, delta: integer) -> nil
```

Counters must be emitted exactly once as signed int32 values. Criminal hosts
resolve the captured actor's raw criminal name in the canonical criminal bank;
Player uses the registered handle. Missing database authority rejects a record
query. A missing record returns false; a missing Convictions field differs from
known empty. Reading unknown text fails. set_convictions writes only that
existing record's field, at most once, under the record bank's UTF-8/size bounds.
change_rating accepts uplink or neuromancer and signed-int32 deltas. It composes
the [selected rating-change candidate](npc.md#selected-rating-changes) over the
current private result, including canonical notices, without default fallback.

The default first increments recent/current counters with signed-int32 wrapping,
leaving previous unchanged. For signed action >=4 it edits an existing criminal
record, then changes Uplink score and Neuromancer score in that order. It preserves
old Convictions plus one newline only when the field exists and contains no
case-sensitive None substring, then appends `Unauthorised systems access` plus a
newline. These bytes are canonical record data. A missing record skips only that
edit. Each score delta is the negative of company_size/10+1, with integer division
toward zero. Active tracing and saved type-6 attempts use this same selected
prefix; world.security no longer owns a second caught-counter operation.

C++ returns one validated private world copy. It offers no money, access, code,
status, event, clock, RNG or UI hosts. A later record/rating/notice failure,
invalid declaration/output, budget or cancellation discards all earlier effects;
nested ScriptFailure categories survive redaction. Base limits are 1 MiB,
one million instructions and 64 host calls, including bounded old-text scanning.
No provider state or new save field is added.

prepare owns the prefix before caught action bits. Active tracing and saved
type-6 attempts compose it with connection, warning/code, fine and legal phases.
Type-7 publication remains unfinished.
[Native evidence](../evidence/npc-trace-publication.md#immediate-caught-candidates),
[focused check](../../tests/caught_immediate.py).

The same selected world.caught-immediate provider also exports
`admit(status: integer) -> boolean` under caught-immediate-v2. Its fresh query has
no domain hosts. The default accepts exactly status zero, matching trace-user
completion's caller gate. Unknown status rejects before admission; a custom
provider may suppress or admit another known status. This does not change the
unconditional prefix's prepare entry. Active tracing calls prepare without
admit, preserving its native status-independent trigger. Both exports are
required; retired v1 requirements reject. [Live type-6 attempt ownership](npc.md#saved-trace-attempt-execution)
composes admission with the prefix, connection, response and legal stages.

## Caught warning and code-change candidates

[prepareCaughtResponse](../../src/game/caught_response.h) composes warnings, fine
assignments and credential changes after disconnect and before legal requests. Selected
hacker-elite:world.caught-response requires caught-response-v3,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its exports are:

```text
disconnect(action: integer) -> nil
respond(action: integer, player: boolean, now: integer, company_size: integer) -> string
```

The respond invocation-only hosts are:

```text
warning(subject_key, body_key: string) -> nil
fine(amount: integer, due: integer, offence_key: string) -> nil
change_codes() -> nil
```

[prepareCaughtConnection](../../src/game/caught_response.h) invokes disconnect in
its own fresh VM for a canonical actor. Its only hosts are
`target_matches() -> boolean` and `disconnect() -> nil`. For non-Player actors,
target_matches requires known saved Connection history and compares its last hop with the captured caught
computer, independently of trace state; an empty route returns false. The default
calls disconnect only for bit 1 and a match. An action without bit 1 leaves unknown
history untouched. A custom provider may request disconnect for another mask.

The non-Player disconnect operation requires a matching target, known local host, at least
two captured hops and an available selected [log writer](logs.md#selected-access-log-writes).
It prepares disconnect evidence before setting remote host to local host and
replacing the Connection with trace 0, cursor 0 and one local-host hop. It accepts
one disconnect per invocation. Other actor, Player, grant, rating, warning, code,
RNG, clock and queue facts remain unchanged. Missing facts, unavailable writes,
late errors, cancellation and limits discard the whole candidate. Nested log
failures retain their typed category without exposing provider payloads.
Mailbox remote-host results use [body-54 storage](npc.md#canonical-actor-cohort-storage).
For Player, target_matches reads the captured Player route independently of its
connected or tracing flags. A requested teardown requires the synchronous
CaughtPlayerDisconnect operation from the live GameSession owner; private callers
without it reject. The operation prepares disconnect evidence, selected monitor
retirement, exposed-route code changes and local route reset before respond runs.
It uses the progress already prepared by this world update, including a hop
advanced before the passive attempt. Exposed-route selection retains that cursor
across monitor retirement. The owner preserves selected bypass flags while
projecting earlier private system changes. v3 requires both exports; retired v2
requirements reject at load.

C++ captures the canonical actor and computer; scripts cannot substitute another
recipient or target. warning validates catalog recipes and stages canonical notice
delivery with the computer's raw company as sender. The from recipe is
hacker-elite:caught.warning.from with captured company. Subject/body keys
can be qualified replacement catalogs. Player receives the notice in messages;
Person, Agent and mailbox owners receive it in their known incoming queue.
Delivery stamps the game date and next local ID, preserves older notices and
combined order with queued Player submissions, and grants no attachments/codes.
Unknown/full/exhausted inboxes reject when delivery is requested.

change_codes captures only that computer's Password-bearing record identities,
systems, native type/address and existing canonical role mapping. It invokes the
selected security-reset change_codes command and applies its validated record,
enabled-system and RNG candidate to the same private world. Every invocation is
fresh; successive calls observe the previous staged systems and RNG. There are no
log, route, score, counter, legal, UI or raw-password observation hosts in respond.
Resource ownership and bounds follow the reset contract below. Borrowed sources
last only through the synchronous query.

fine is scoped to Player. It accepts signed-int32 amount, nonzero uint32 due and
an authorized catalog recipe with captured argument computer equal to the caught
computer's raw name. The rendered offence is bounded to 191 UTF-8 bytes. C++ invokes
the [selected fine factory](fines-and-investigations.md#selected-fine-generation) against the staged
world through the independently selected
[assignment operation](fines-and-investigations.md#selected-player-fine-assignment). It appends the
typed mission, advances nextMissionId and retains RNG plus any selected upfront
payment together. Earlier assignments/offers and account history are preserved.
Full lists/logs, exhausted IDs, payment bounds and provider failures reject the
whole candidate. Factory payment status 1/2 now uses the selected advance policy
rather than rejecting or silently ignoring it. Other factory terms are retained.

The default sends caught.warning.subject/body then changes codes for bit 2. Bit 4
creates a Player fine and then changes codes for every actor. Combined bits retain
both rotations with fine-generation draws between them. Lua computes the amount
as signed-32 wrapping (company_size / 10 + 1) * 1000 and the due date as now plus
10,080 minutes rounded down to the resulting day's midnight. Dates outside the
standalone uint32 range reject at the host boundary. The offence key is
hacker-elite:caught.fine.offence. NPC bit 4 creates no fine. Other action
bits belong to surrounding caught phases. Fine storage remains
[body 47](sessions.md#saved-fine-objectives); no recurring phase is created here.

Only prepared returns a candidate; unsupported, other results, provider/resource
errors, host/budget failures and cancellation discard it without fallback. Nested
ScriptFailure categories survive the host bridge. Replacements may omit, repeat
or reorder these operations, choose other fine terms and catalog text, or omit
fines. C++ does not reapply native action-bit decisions. The retired v1 feature
rejects at pack load. This phase emits no successful tracing record for private
work; the saved-attempt parent reports committed consequences.
The phase adds no saved fields; mail, records, fine assignments and RNG use their
existing storage. [Queued confirmation](mail.md#fine-confirmation-mail) is implemented
separately. Active tracing and saved trace attempts now publish Player fine
assignments and legal requests, including matching Player teardown. Complete
fine payment/failure UI acceptance remains unfinished.
Replacing the fine factory does not replace the response pack that owns a saved
custom offence recipe; inspection still needs that pack's catalog.
[Native mapping](../evidence/npc-trace-publication.md#caught-warning-and-code-composition),
[independent/default/custom/saved checks](../../tests/caught_response.py).

The live owner publishes route/security retirement, codes, access revocation,
notices, fines, legal requests and queue removal in one checked world command.
Desktop preflights the disconnected view even for a matching draft route before
publication. A failed view or later rule retains the complete world and live
security. Default bank-style action 9 resets the route before capturing its
independent delayed gateway consequence. This adds no Lua host, feature, catalog
entry or saved field. Runtime v248 records live Player disconnect scope and the
shared EndAttack-before-code-reset execution order. Standalone direct connection
queries still require an explicit live operation.

## Person legal candidates

`hacker-elite:world.person-legal` requires person-legal-v1 and behaviors-v1,
with null state_schema and exactly three exports:

```text
prepare(new_world: boolean) -> nil
resolve(kind: string) -> nil
arrest() -> nil
```

[prepareLegalNews](../../src/game/person_legal.h) activates prepare only for
unknown news. Its sole domain host, `capture_news() -> nil`, captures a known-empty
container at most once. The default calls it for a new world and leaves old
unknown history unchanged. Normal opening runs this after administrator
preparation/repair and before mission Contact preparation. Known empty or nonempty
news skips the provider, including metadata validation and module loading.
No RNG, source resources or status operations are exposed during prepare.
This captures the new world's empty constructor state before the opening
warm-up. Native initial dynamic and plot news remain open. A custom old-history
capture is explicit policy, not evidence that an old native list was empty.

The scheduler selects arrest and shooting handlers by pack and event name.
The four event declarations register `"event_effect": "person-legal"`.
Replacement handlers inherit this effect. The host requires a typed capture
from the canonical legal event before it exposes the effect.
[preparePersonLegal](../../src/game/person_legal.h) receives that name and the
[captured payload](sessions.md#saved-person-legal-events-and-news). It validates
the payload and returns a private SessionState candidate.
For non-warning events, the stateless `hacker-elite:world.person-legal-subject`
rule receives `is_player(saved_name, registered_name) -> boolean` without
host operations. The default recognizes raw `PLAYER` and the registered name.
A false result requires an exact lookup in the canonical actor roster. Status
and arrest news use the same resolved actor. Warnings skip subject selection.
`resolve` receives arrest, shot-by-feds, arrest-warning or shot-by-feds-warning.
Its hosts are:

```text
status(value: integer) -> nil       # Non-warning events only, at most once.
arrest_news() -> nil                # Arrest only, at most once.
```

status accepts signed int32 and composes the existing selected
[status/administrator candidate](records.md#selected-status-and-administrator-replacement)
over the current result. Its canonical world and captured-administrator
prerequisites apply; newly created replacements and their records/RNG remain
part of that same candidate. The default arrest writes status 1 before
arrest_news; shooting writes status 2. Previous status never suppresses a default
assignment. Default NPC warnings return nil without effects. A custom provider
can omit supported effects, choose another raw status or change their order.
Warning hosts do not authorize status/news changes.

arrest_news first resolves the captured nonnull address to both host and computer,
then activates the selected arrest export in a fresh VM against the current
candidate. Null is distinct from an allocated empty address; an unresolved known
address fails. Its invocation-only hosts are:

```text
actor_name() -> string
uplink_known() -> boolean
uplink() -> integer
alias_known() -> boolean
alias() -> string
address_known() -> boolean
address() -> string
reason() -> string
random(minimum, maximum: integer) -> integer
news(type: integer, data1, data2, headline_key, details_key: string) -> nil
text(slot, name, value: string) -> nil
integer(slot, name: string, value: integer) -> nil
```

Unknown rank, alias or address reads fail. Alias is the actual Agent handle or
registered Player handle; ordinary people/mailboxes do not get fabricated aliases.
reason formats the captured recipe in English at execution. Its resulting bytes
become a captured news argument, matching the native reason string's lifetime.
random uses a private copy of the current session RNG with the existing inclusive
signed-int32 bounds, including a draw for a singleton interval. No clock mutation,
money, rating, grants, scheduler, storage or UI operations are available.

news emits at most one catalog-backed item. C++ stamps this producer target and
current processing date, validates signed-int32 type/raw metadata, then prepends
the item while retaining existing news order. Publishing requires a known news
container with fewer than 4096 items; there is no implicit old-history capture.
No publication is also valid custom policy. Slots are headline/details; names
are ASCII identifiers up to 64 bytes, unique within at most 32 typed arguments.
String arguments are NUL-free UTF-8 up to 32768 bytes; integers are signed int64.
The existing catalog authority and saved headline/details byte bounds apply.

The default uses exactly-zero rank for innocence, other signed ranks below 3 for
amateur, 3..10 for experienced and above 10 for leader. Every branch uses scaled
R(3) for the headline. Only innocence then uses scaled R(2) for the court paragraph. It
captures type 2, raw person name and the address or one ASCII space. English
news.arrest.headline.* / details.* entries retain the recovered wording,
paragraph order and spacing. Administrator replacement consumes RNG before news.

Each activation has 1 MiB heap, 20000 instructions and 128 host calls. Error,
limit or cancellation discards every earlier status, administrator, birth, news
and RNG effect; nested ScriptFailure categories survive redaction. There is no
default fallback. Body 46 is unchanged; runtime v212 records the new VM surface.
This candidate API removes no event and performs no live publication. The shared
scheduler publishes its complete result through the checked boundary below.
Selected ordinary/fast request candidates are implemented below; full caught
admission remains unfinished.
[Native evidence](../evidence/caught-legal-events.md),
[default/custom check](../../tests/person_legal.py).

### Pending person legal publication

The [stateless Lua handlers](sessions.md#stateless-pack-events) for arrests,
shootings and their independent warnings select a rule once with
`host.select_person_legal(rule)` under `pack-person-legal-rule-v1`. A bare
name resolves in the event owner's pack. A qualified name can also select a
rule in the handler provider's pack. The rule must implement `person-legal-v1`.
The bundled handlers select `world.person-legal`. The native binding supplies
the saved kind and subject and requires one application before the entry can be
consumed. Arrest news uses the selected rule's catalog authority.

Handlers can inspect `host.legal_event_kind()` and `host.legal_subject()`.
Earlier handlers use `host.warn_person_legal(subject)` or
`host.resolve_person_legal(subject)` for the queued phase, or `host.apply()`.
The named operations require the saved subject. Starting in runtime v1262,
these operations choose their rule through the stateless
[legacy legal selector](../../packs/hacker-elite/src/game/security/person_legal_compatibility.lua).
It requires `person-legal-rule-selector-v1` and exports
`select(kind: string) -> nil` with the saved event kind. Call `host.bind(rule)`
once with a bare name in Hacker Elite or a qualified name in Hacker Elite or
the selector provider's pack. The bundled selector binds `world.person-legal`.

[Saved legal events](sessions.md#saved-person-legal-events-and-news) retain
their captured subject and payload. The saved deadline controls dispatch, and
news uses the processing date. A later arrest still assigns status after a
shooting. Default warnings leave person/address resolution, proximity and RNG
untouched.

GameSession retains the complete before/after worlds for presentation preflight.
Queue removal, canonical Player/person/mailbox status, administrator replacement,
new people and their companies/devices/records/financial facts, name pools, news
and RNG publish together. Existing host, computer, company and actor elements stay
at their original addresses. Opening and boot-completion candidates reserve their
saved integrity bounds before views borrow them; preparation and commit both
check append capacity. Commit appends owned suffixes with nonthrowing moves.
RecordBank and FileBank publication preserves the bank objects used by current
pages and tasks. Authentication receives the complete candidate company authority;
new hosts receive selected security descriptions prepared before commit.

The retained runtime Resources::Reader supplies fallback creation bytes and the
same variant-specific map loader used at opening. It outlives the opening source
callbacks. Resources are read only when selected replacement needs a birth;
missing bytes fail the complete candidate.

Stale world/access/security authority, cancellation, failed description/record
preparation, a later due-event failure or failed presentation discards the whole
candidate. Ordinary legal execution adds no implicit save. When the same update
also creates a fatal Player result, checked saving precedes publication and
Desktop retirement, retaining prior legal effects in that saved candidate.
[The scheduled check](../../tests/scheduled_legal.py) covers complete default/custom
births, strict deadlines, independent warnings, ordered repeated status, owner
addresses, stale/cancel/failure rollback and fresh-process selection of an
alternate rule for a saved pending arrest. [The ending check](../../tests/seizure_ending.py)
covers legal status rollback with failed terminal presentation/storage and
accepted terminal saving.
This enables existing pending legal events. Saved type-6 NPC attempts compose
new requests through the selected scheduling candidate below. Active tracing
uses the same scheduling candidate after its response phase. Other caught callers
remain unfinished.

## Caught legal request candidates

[prepareCaughtLegal](../../src/game/caught_legal.h) prepares requests through
the rule selected by the caught-consequence policy. With
`pack-caught-legal-rule-v1`, the policy calls `host.select_caught_legal(rule)`
after the response phase. Bare IDs resolve in the policy target's pack.
Qualified IDs may also name a rule in the selected provider's pack. Bundled
policies select `world.caught-legal`. Earlier policies use `host.apply_legal()`
to invoke `hacker-elite:world.caught-legal` at the same phase.

The event-dispatch overload takes a
validated world without an attached schedule and returns the separately owned
WorldSchedule. The dispatcher keeps detached due events outside that schedule
and recombines the complete world after the batch. The standalone overload
returns a complete private SessionState. The stateless
caught-legal-v1 provider exports schedule(action: integer, now: integer,
player: boolean) -> nil. C++ resolves the supplied actor and computer/host before
activation and requires a prepared WorldSchedule. Action is the canonical 0..31
mask; now is the nonzero uint32 session date. Player means the canonical raw
PLAYER actor, independently of its registered handle. No status eligibility gate
suppresses a request.

Invocation-only hosts are:

```text
event(kind: string, date: integer, reason_key: string) -> integer
warning(event: integer, date: integer) -> nil
schedule(event: integer) -> nil
```

Event kinds are gateway-seizure, arrest and shot-by-feds. event creates an owned
private capture and returns a zero-based handle valid only in this invocation,
without inserting it. At most 256 captures are allowed. C++ stamps the public
producer, raw actor name, raw computer-name argument named computer and the
provider-authorized reason key. Gateway seizure additionally requires and captures
the current signed gateway instance ID. Arrest captures the computer address;
shooting has no address. Only the chosen kind requires its corresponding facts.
A custom provider may select any supported kind for the resolved actor.

warning inserts one independent full copy with its own date and the capture's
terminal date in wrappedDate. schedule inserts the terminal capture. Each may
run at most once per handle, in either order. Creating an unused capture, queuing
only a warning or terminal, and returning no requests are valid custom policies.
Every date must be nonzero uint32. Past dates remain past. C++ neither inserts
missing requests nor changes their dates or call order. WorldSchedule sorts by
date and preserves insertion order for equal dates. Capacity/sequence exhaustion
rejects the complete candidate, including any earlier insertions.

The default tests bit 8 and then bit 16 independently. Bit 8 requests arrest for
NPCs or gateway seizure for Player at +180 minutes, with its warning at +178.
Bit 16 requests shooting or Player seizure at +5 minutes, warning at +4. Each
warning is inserted before its terminal event. Both Player captures retain the
same current ID. Two English catalog recipes retain uppercase Hacking for Player
and lowercase hacking for NPCs, the raw computer name, period and trailing LF.
The catalog recipe and captured argument persist; native saves store rendered
reason bytes. The default adds no request for masks without either bit.

Each query uses a fresh selected VM with 1 MiB heap, 20000 instructions and 1024
host calls. There are no RNG, resource, status, money, mail or UI hosts. Module
host calls, invalid handles/kinds/text/dates, duplicate insertions, limits, late
errors and cancellation discard the entire candidate without fallback. Typed
ScriptFailure survives diagnostic redaction. Counter/rating/criminal edits,
disconnect/reset, warnings and fines compose before this phase in the
[saved type-6 caller](npc.md#saved-trace-attempt-execution) and
[active caller](#active-caught-publication). Other caught callers remain unfinished.

To change scheduling, replace `world.caught-legal` or select an alternate
rule in the consequence policy. The captured reason retains the selected
rule's catalog authority. The gateway-seizure provider handles warnings and
resolution. Opening or executing a saved event does not rerun scheduling.
[Native mapping](../evidence/caught-legal-events.md),
[independent vectors and saved execution](../../tests/caught_legal.py).

## Gateway seizure candidates

`hacker-elite:world.gateway-seizure` requires gateway-seizure-v2 and
behaviors-v1, API 1/Lua 5.5 and null state_schema. It exports exactly:

```text
warning(proximity: integer) -> integer
resolve() -> nil
```

[GatewaySeizureRule](../../src/game/gateway_seizure.h) prepares private warning increments and
semantic terminal outcomes. The caller supplies stable
captured facts: whether the event names the Player, its signed-int32 captured
gateway ID and the optional current gateway ID. The stateless
[subject rule](../../packs/hacker-elite/src/game/security/gateway_seizure_subject.lua)
`world.gateway-seizure-subject` exports `classify(name: string) -> boolean`.
Both stages pass the raw saved name. The bundled rule matches the exact
protocol name `PLAYER`. For a false result, resolution requires a match in
the canonical actor index. Warning accepts the classification without an
actor lookup, matching its unconditional native increment.
The API grants no live event, score, mail, profile or UI authority. The live C++
executor and presentation contract are described below. Identity advance and
admission of new caught events remain separate.
[Native contract](../evidence/gateway-seizure.md).

Scheduling is owned by [caught legal requests](#caught-legal-request-candidates).
This behavior has no scheduling export or host.

warning and resolve expose invocation-only immutable observations:

```text
is_player() -> boolean
captured_id() -> integer
current_id_known() -> boolean
current_id() -> integer
```

Reading an unknown current ID fails rather than supplying zero. warning receives
raw signed-int32 proximity and returns a signed-int32 increment. It cannot schedule
or resolve an outcome. The default returns two without checking current/captured
IDs or target identity, matching the native warning method. The pack applies
the increment through the [warning proximity rule](../../packs/hacker-elite/src/game/security/gateway_warning_proximity.lua).
The stateless `world.gateway-warning-proximity` behavior requires
`gateway-warning-proximity-v1` and exports
`apply(proximity: integer, increment: integer) -> integer`. The bundled
rule adds the increment with signed-int32 wrapping. The host checks the
returned range before assigning it to the pending world state. Current and
legacy warning handlers share this operation.

resolve exposes `outcome(kind: string, uplink_delta, neuromancer_delta: integer) -> nil`
and must emit exactly once before returning nil. Kinds are none/escape/disavow;
score deltas must fit signed int32. None requires zero deltas. Only none is
supported for a non-Player target; NPC terminal effects are not provided by this
API. The default returns none for non-Player names without reading the current ID.
For PLAYER, equal IDs return disavow with zero score changes. Different IDs return
escape with Uplink -30 and Neuromancer +150. Unknown current identity fails for
the default Player branch. A custom rule may choose another supported outcome,
including handling unknown identity explicitly, without C++ rechecking equality.

Every query creates a fresh ContentSet activation. No RNG, clock mutation, resource,
world write or UI host is present. Module-load hosts, wrong phases, duplicate or
invalid requests, missing/invalid results, late errors, budgets and cancellation
discard candidates and retire the owner without fallback. A zero caller date
rejects before activation and leaves a healthy owner active. The base budget is
1 MiB, 10000 instructions and 64 host calls. No provider state is saved.

The [focused check](../../tests/gateway_seizure.py) compares independent default
and custom vectors across signed-ID/proximity extremes, unknown IDs, date bounds,
request order and fresh queries. It also covers selected-provider
errors and incompatible declarations. These are candidate checks; no recurring
save/reload/UI acceptance or live seizure execution is established here.

## Pending seizure execution and ordinary endings

The [Lua handler](../../packs/hacker-elite/src/game/security/gateway_seizure_event.lua)
is selected by the queued pack and event name for
`hacker-elite:events.gateway-seizure-warning` and `hacker-elite:events.gateway-seizure`.
Both declarations register `"event_effect": "gateway-seizure"`, which
replacement handlers inherit. The native binding owns the prepared outcome
and its completion checks. It requires a typed capture from the canonical
seizure event before exposing the effect.

Restoring an older typed row preserves the payload and promotes it to the
same named event before dispatch. The handler can read the captured stage,
subject and gateway with `host.seizure_warning()`, `host.seizure_subject()`
and `host.seizure_gateway_id()`.

Handlers declaring `pack-gateway-warning-effects-v1` can stage a warning
increment with `host.prepare_gateway_warning(selector)`, then apply it with
`host.apply_gateway_warning(proximity_rule)`. The host checks that the captured
proximity is still current and rejects missing or repeated application. The
bundled handler uses `world.gateway-warning-proximity` for the projection.
Handlers declaring `pack-gateway-seizure-selector-v1` can still use
`host.select_gateway_warning(selector)` to do both steps. Resolution starts
with `host.select_gateway_seizure(selector)`.

Before either stage prepares, a handler declaring
`pack-gateway-seizure-selector-v1` may call
`host.select_gateway_seizure_subject(rule)` once. The host calls the stateless
classifier with the saved subject name. The bundled handler selects
`world.gateway-seizure-subject`, which is also the default for older handlers.

These calls apply to the saved capture. Bare rule IDs resolve in the event's
owning pack. Qualified IDs can also name a rule in the handler provider's pack.
The bundled handler chooses
[`world.gateway-seizure-selector`](../../packs/hacker-elite/src/game/security/gateway_seizure_selector.lua).
The selector requires `gateway-seizure-selector-v1` and exports
`select(warning: boolean) -> nil`. Call `host.bind(rule)` once with a bare
name in the selector's owning pack or a qualified name in that pack or the
selector provider's pack. The bundled selector binds `world.gateway-seizure`
for both stages.

Resolution returns `none`, `escape` or `disavow`. The handler calls
`host.finish_gateway_seizure()`, `host.apply_gateway_escape()` or
`host.capture_gateway_disavowal(reason_key)` once, respectively. The reason
key comes from a catalog the selected event handler can read. An absent or
mismatched effect rejects the update.

Older handlers can call `host.warn_gateway_seizure(subject, gateway_id)`
for warnings. With `gateway-seizure-effects-v1`, they call
`host.prepare_gateway_seizure(subject, gateway_id)` and the matching effect
for resolution. Earlier interfaces use
`host.resolve_gateway_seizure(subject, gateway_id)` or `host.apply()`.
These calls select the default selector through the compatibility path.
The `world.gateway-warning-legacy-effects` behavior stages and applies warnings
using the shared Lua projection choice. It requires
`pack-gateway-warning-effects-v1` and exports `run() -> nil`.

Starting in runtime v1265, legacy resolution runs the stateless
[compatibility flow](../../packs/hacker-elite/src/game/security/gateway_seizure_legacy_effects.lua)
under `legacy-seizure-effects-v1`. Its `run() -> nil` uses
`host.prepare_gateway_seizure()` for the saved identity and the same three
checked effect operations as the event handler. The bundled flow and
handler share the [Lua effect sequence](../../packs/hacker-elite/src/game/security/gateway_seizure_effects.lua).
The compatibility flow records disavowal reasons under
`hacker-elite:world.gateway-seizure`. Omitting the effect, applying an effect
that disagrees with the outcome, or failing after staging it rejects the
pending update.

[Saved seizure events](sessions.md#stateless-pack-events) retain their captured
payload and queue position. Warning requires known current proximity and
evaluates its update using the preceding candidate value. It does
not resolve the captured name or compare IDs. Seizure resolves canonical PLAYER
or a member of the saved actor cohort before invoking selected resolve. Unknown
names reject; a non-Player none outcome consumes the event without changing status.

A disavow outcome with zero score deltas captures canonical obituary facts at that
explicit call. C++ supplies the current world date and captured cause as the
`date` and `reason` arguments, then calls captureObituary through selected balance/calculation
rules. Later due work in the detached pass continues. A further explicit fatal
call replaces reason/statistics; ordinary queue continuation does not reevaluate
that result. The final candidate has speed zero. Any later failure discards the
whole private update, including earlier warnings and terminal capture.

Escape outcomes call the selected world.mail gateway-escape event with both
captured score deltas. Mail, ratings and event removal remain in the complete
private update and publish together through the existing Desktop preflight.
[The mail contract](mail.md#gateway-escape-consequences) owns response and rating
semantics. Non-escape score deltas remain unavailable. Missing ID/proximity/mail,
financial or progress history is never inferred. The selected seizure rule owns
ID policy; custom providers can decline, escape or disavow under different
conditions. C++ does not recheck default equality after a valid selected outcome.

Ordinary commitSecurity rejects terminal candidates. Desktop delegates them to
Frontend, which prepares the [Lua ending form](runtime.md#timed-endings)
and first frame before calling GameSession::completeTerminal. The method rechecks full-world, session, connection,
access, cancellation/rule-lifetime and gameplay-selection guards, then saves the
complete candidate through checked two-slot storage. After successful publication,
only nonthrowing state publication remains; a later cancellation cannot undo a
published file. Generation and revision advance with that accepted result.
[Selected campaign endings](sessions.md#selected-campaign-endings) use the same
publication path with a catalog-backed campaign narrative.

Views continue borrowing the stable old storage until Desktop returns; Frontend
then retires Desktop and resets the session before installing the prepared screen.
No clocks, tasks or autosaves survive that transition. Save/preflight failure
retains Desktop, the live world and the due events. Demo and warez
interstitials remain open. [Gateway loss](services.md#gateway-device-drivers)
saves a playable replacement through the same checked publication mechanism.

Disavowed starts blank. Native whole-second timing requires strictly more than
four seconds before starting the caption and another four before registering
Return, even while the caption is still typing. Lua selects a duration of
50 ms per byte. CaptionReveal advances complete graphemes.
Return opens Login. A later load opens the frozen obituary through its existing
read-only route. [Presentation and native mapping](../evidence/obituary-ui.md),
[focused publication/UI check](../../tests/seizure_ending.py).

## Obituary calculation candidates

The stateless hacker-elite:world.obituary behavior requires obituary-v1
and exports evaluate() -> nil. [prepareObituary](../../src/game/obituary.h)
activates the selected provider through ContentSet::activate for each query.
It accepts captured handle/date/reason, normal/demo/warez flags and nine explicit
signed-int32 observations. It does not resolve a current session or fill missing
historical facts. Balance must already represent the resolved person's complete
linked-account total. Gateway value is the current definition's value.

Invocation-only hosts are:

```text
fact(name: string) -> integer
warez() -> boolean
capture(money, uplink, neuromancer, special_missions, lives_ruined,
        systems_destroyed, high_security_hacks, score: integer) -> nil
```

Fact names are balance, uplink, neuromancer, special_missions, lives_ruined,
systems_destroyed, high_security_hacks, uplink_score and gateway_value. The raw
Uplink score is distinct from the displayed rating. Special missions is a raw
bit mask, not a completed-job count. Unknown names fail. Capture must run exactly
once, with all eight results fitting signed int32, followed by a nil return.
C++ retains the input handle, processing date, typed catalog reason and flags.
Handle/date/text authority use the same bounds as the stored terminal result.

The default caps captured money above 10000000, preserves the other six observed
statistics and counts only the mask's lowest 16 bits for scoring. It uses signed
division toward zero and signed-int32 wrapping for the native score:

```text
(uplink_score + lives_ruined + systems_destroyed + high_security_hacks
 + money / 100 + gateway_value / 1000 + completed_low_16_bits * 200) * 100
```

Warez forces the score to zero. Demo does not alter this calculation. A custom
provider may choose different captured statistics or score; C++ does not reapply
the default cap, mask interpretation or formula. Identity/reason/flags remain
capture facts rather than provider-selected display flow.

Module-load host calls, missing/duplicate/invalid captures, wrong returns, late
errors, budgets and cancellation discard the private result without fallback.
Script failure categories survive diagnostic redaction. There is no RNG,
resource, world-write or UI host. The base budget is 1 MiB, 10000 instructions
and 64 host calls. The behavior has no persistent state schema; the current
execution contract is recorded in the [runtime inventory](../runtime-inventory.md).

[Native evidence](../evidence/gateway-seizure.md#terminal-calculation) and the
[independent check](../../tests/obituary.py) cover cap/division/overflow boundaries,
raw masks, flags, custom replacement, fresh queries and failed publication.
These are private calculations. Canonical capture below assembles known current
facts. Supported pending-event execution and the ordinary live terminal route
use the checked boundary above.

## Canonical obituary capture

[captureObituary](../../src/game/obituary.h) accepts a const SessionState and typed
reason for an explicit ordinary game-over request. It returns a private
SessionObituary through the selected Player balance and obituary calculation
rules. It does not activate preparation rules or publish terminal state.

C++ captures the registered handle, current processing date, displayed Uplink and
Neuromancer ratings, raw mail Uplink score, current progress counters/mask,
high-security count and gateway-definition value. Money comes from selected
playerBalance over every saved Player link. The host reapplies no default cap or
score formula after a custom calculation. Account values, loans, logs, RNG,
queues, Person status and all other session facts remain unchanged.

Unknown financial/link history, progress, high-security count, raw score or
gateway value rejects. No fact is inferred from an old obituary or replaced by a
new-player default. Inputs must satisfy SessionState integrity; reason, result
and cancellation retain the calculation/query checks. There is no resource,
storage or UI operation. Provider failures discard the private result without
falling back to another rule.

For a first ordinary request, demo/warez flags are false, matching the native
constructor. Further ordinary requests preserve existing flags, recalculate
statistics from the current world and replace the reason with the supplied value.
The processing date records that explicit request in the standalone representation. Native seizure instead embeds
a date in its reason string; GameObituary has no date field. Demo/warez entry
points remain separate work.

Explicit capture is distinct from reading a saved report. Codec, slot inspection
and obituary UI keep the frozen result without calling either rule. This adds no
Lua host, provider or persistent field. Current save and execution identities are
recorded in the [runtime inventory](../runtime-inventory.md). The pending-event
executor above publishes supported ordinary terminal requests.
[Native mapping](../evidence/gateway-seizure.md#terminal-calculation),
[focused check](../../tests/obituary_capture.py).

## Security rule

The selected `hacker-elite:world.security` rule requires
`behaviors-v1`, `world-security-v11` and a null state schema. It evaluates
traces and monitors, describes systems and checks target permissions.
The independently selected rules above handle caught consequences.
[Connection-tracing evidence](../evidence/connection-tracing.md) covers the
native timing, arithmetic and Tracker presentation.

```text
describe(address, bank: string) -> nil
evaluate(event: string, now: integer, login_name: string, tracing: boolean,
         cursor, deadline, monitor, index, monitor_deadline, flagged,
         next_update: integer) -> nil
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
system publication below. Replacements declare world-security-v10 or
world-security-v11, provide all five exports and handle remote and singleton
local contexts.

For connected world updates, v11 uses `idle(now, next_update)` to check the
selected world-update gate before computer activity, mail that precedes the
Player, or timed LAN pursuit. Earlier mail can change the account or system
facts for the trace. The subsequent connected update must advance the gate
when earlier mail was staged. The selected
[`world.connected-pursuit`](../../packs/hacker-elite/src/game/world/connected_pursuit.lua)
behavior sequences eligible LAN ticks using `run(monitor_due) -> nil`.
Call `host.update_monitor()` first when offered, then
`host.advance_pursuit()` once. The result is `caught`, `begin-trace`, or
`continue`. A catch ends the sequence. A trace request takes
`host.begin_trace()` before `host.update_player()`. Otherwise call
`host.update_player()` directly. The host rejects missing, duplicate,
or out-of-order phases before publishing.

The monitor runs `monitor-update`. It can start tracing at cursor zero and
update monitor state while preserving the physical trace deadline and
world-update gate. It cannot report a catch. The Player phase then uses
`trace-update` to preserve the resulting monitor state and advance the
physical trace and world-update gate. The phases share one candidate and
RNG stream. Legacy v10 replacements receive no monitor phase and keep
the combined `update` event. Other updates also use `update`.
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
The LAN administrator requests this trace when it enters the staged path.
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

Monitor status is 0, 1 or 2. Index is valid for the captured system list, or zero
for an empty list. Status 2 requires one valid flagged index; other statuses
require flagged=-1. This compacts the native array whose scan flags one system
at a time. Existing extended-math hosts and ext_store_float are available only
during evaluate; handles expire when it returns. Descriptions cannot draw RNG,
read route/account/evaluation state or publish state. They can read only their
copied canonical computer facts. Module load cannot call hosts.

describe and evaluate return explicit nil within their declared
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
of copying native overflow. The [practice test fixture](../../tests/fixtures/rule-packs/org.example.security/manifest.json)
changes first-hop timing and uses no trace RNG. Its separate world.caught-immediate
replacement increments counters by two through the same selected phase as the
default. The retired world.security caught export and host are unavailable.
Retired feature declarations, including v9, reject at pack load.

### Active caught publication

On an accepted Update result with caught=true, GameSession invokes the selected
[`world.active-trace-consequences`](../../packs/hacker-elite/src/game/security/caught_consequences.lua)
flow. It exports `run() -> nil` with a null state schema and shares the
[checked caught operations](npc.md#saved-trace-attempt-execution) with NPC
tracing. Here `host.caught_allowed()` reports the active catch as admitted.
The flow must call the prefix, connection, response and legal operations in
order and complete all four before publication. Each phase reads the current
private world. The canonical computer action supplies consequence policy.
The selected `world.security` description supplies trace timing, eligibility
and progress. Required computer, company, rating, account and schedule history
must be known when a selected operation needs it.

A fully traced Player who remains connected can be caught again on a later
eligible update, even if no hop advances. The selected response controls whether
the live operation disconnects. That operation uses the already prepared terminal
cursor and RNG for disconnect evidence, monitor retirement, exposed-route reset
and the local route. Subsequent warning/code, fine and independent legal effects
observe that result, including the current gateway identity.

A caught result promotes even a SecurityOnly Update to complete-world publication.
It preserves the prepared hop/deadline, RNG, counters, ratings, records, notices,
fines, codes, legal requests and route/security effects under one stale/cancel
check. Changed computer authority is prepared before commit even when the selected
response leaves the route connected. Later mail/events consume the same private
world in their existing order. Failure of a later phase or Desktop presentation
publishes none of these effects. Save/open preserves accepted consequences without
replaying them; opening still disconnects and retires transient tracing.

[Native trigger and mapping](../evidence/connection-tracing.md#shared-active-caught-composition),
[default/custom and saved checks](../../tests/active_caught.py),
[Desktop publication and rollback](../../tests/desktop_world.cpp).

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
playable Proxy task remain later work. [Native mapping and checks](../evidence/proxy-disable.md#ms8d3a2b-consistent-system-publication)
record the supported scope.

### Remote Security view

The [Security view](../../packs/hacker-elite/src/ui/screens/remote_security.lua)
targets `hacker-elite:remote-security`. The [game entry](runtime.md#game-entry)
selects the view, keys and return menu for each site. The base pack returns
to the administrator submenu for Internal Services and company computers
and the main menu for the Criminal Database. Close and Escape both request
`host.command("close", "")` without changing the grant.

`compose(state, address, initial, count, selected, changed, site, name, editable, outcome)`
returns `"form"`. The [form](runtime.md#sheets-and-forms) uses
[menu title data](authentication.md#remote-computer-menus). Each device
has one-based `host.number` fields `type`, `level`, `enabled` and `bypassed`.
The flags are 0 or 1. Bypassed takes display priority. The view lays out
up to 64 devices in columns of 22, with a separate empty state.

With the [toggle rule](#administrator-device-toggles) available, `editable`
is true. The base view binds the status button to the device index.
`handle(state, action, running)` requests `host.command("toggle", index)`
using the decimal index string. A paused game ignores toggle requests.

- Initial composition receives an empty outcome.
- On `"denied"`, Lua may request one `host.alert(title, body)` using catalog
  keys. The session stays unchanged.
- On `"changed"`, the view receives the candidate device state. A failed
  composition or stale grant discards the change, including trace effects.
  Successful publication updates the existing status controls in place.

[Development reload](runtime.md#development-reload) reopens the view under
the same grant. Each site retains its last accepted route. A replacement
cannot select a menu service or override a device decision. A new login
retires the previous controls, including Close.

### Administrator device toggles

The Security page can request a change to an existing device through the
current `host.admin` grant. The session resolves the captured device slot
against the connected computer and rechecks world, grant and security scope
on publication. It persists the enabled flag in the existing record and
preserves the live bypass flag. A stale or denied request changes neither
device nor trace state.

The selected [observation rule](../../packs/hacker-elite/src/game/security/device_toggle_observations.lua)
`hacker-elite:security.device-toggle-observations` receives `observe(slot) -> nil`.
It reads the checked system list through `system_count()`, `system_type(index)`,
`system_enabled(index)` and `system_bypassed(index)`. The slot and all
indices are zero-based. It supplies `observed(proxy_running, other_monitor_running)`
once. The bundled rule checks every slot for a running Proxy and excludes the
toggled slot from the Monitor check. Each check requires an enabled device
with its bypass flag clear.

The host-free `hacker-elite:security.device-toggle` behavior requires
`security-device-toggle-v1` and a null state schema. Its `decide(type: integer,
enabled: boolean, bypassed: boolean, proxy_running: boolean,
other_monitor_running: boolean) -> string` export returns `denied`, `toggle`
or `trace`. The default rejects a running Proxy. Otherwise it evaluates
Monitor coverage after the change. A trace result uses the selected existing
trace-request rule with the updated device description. Invalid results and
provider failures in either rule reject the whole change. The enabled flag and trace
candidate publish together through the checked system publication above.

[Native evidence](../evidence/criminal-authentication.md#remote-security-settings)
records the original callback and save fields.

### Selected security reset candidates

`hacker-elite:world.security-reset` requires security-reset-v3 and
behaviors-v1, with API 1/Lua 5.5 and null state_schema. Its five exports are:

```text
sweep() -> nil
check(computer: integer) -> nil
change_codes(computer: integer) -> nil
disconnect(cursor: integer) -> nil
next_deadline(date: integer, initial: boolean) -> integer
```

[SecurityResetRule](../../src/game/security_reset.h) prepares owned password,
system-enable, lost-login, log-bank, news/admission-observation and final-RNG candidates
from captured facts. Every query uses a fresh ContentSet::activate VM. No live bank, session, grant, connection
or saved queue changes in this rule owner. The checked C++ publisher below binds
runtime resources and applies these candidates. During sweep, check_computer(i)
activates a fresh selected check VM restricted to computer i. Each computer can be
checked once; the child has no check_computer host. Module-load calls fail, and
nested failure/cancellation categories survive the host bridge. The parent owns
traversal; shared copied facts, resources, descriptors and RNG preserve order.
Captured account IDs remain unique. TYPE-8 banks and stock market computers may
retain duplicate Names. Stock market accounts may also carry an empty Name.
Bank reset enables disabled systems without
rotating passwords or consuming password RNG. [Native mapping](../evidence/bank-records.md#name-rewrite-and-standalone-prerequisites).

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
only breach clock. [Known-clean offline recovery](#selected-offline-recovery)
has its own branch. Hacked-computer news
belongs to selected investigation admission and its checked publisher below.

Sweep, disconnect and change_codes use these zero-based captured indices:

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
lost_login rejects outside disconnect. No domain host is available to next_deadline,
and module initialization cannot use these hosts. Shared host.debug retains its
existing contract; there is no UI, bank, filesystem or live-mutation host.

Captured computers are in creation order, at most 512, with unique nonempty
addresses of at most 23 UTF-8 bytes. Known raw names are nonempty and at most
63 bytes; equal names are allowed. Read-only adapters outside sweep may have an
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

change_codes prepares one explicit writable computer, independently of disabled
systems, running state and suspicious logs. Every indexed read/write is restricted
to that captured index; other computers cannot be inspected or changed. It exposes
no route, log or investigation hosts and produces no lost-login outcome. The
default calls the same account-selection/password/system helper used by check and
disconnect. Each complex password draws both words from the 100-slot wordlist
blocks and retries vacant slots before choosing mutations. All-enabled systems
still permit password rotation. Non-password
computer kinds enable disabled systems without reading resources or drawing RNG.
Role-based database mapping remains the existing standalone extension.

This operation supplies the ChangeSecurityCodes mechanism needed by caught warning
and fine branches. A caller must compose it after disconnect and before legal
requests, preserving separate calls when both native bits require rotation.
It remains a private candidate and emits no successful tracing record. The
[saved type-6 parent](npc.md#saved-trace-attempt-execution) publishes supported
warning/fine/code effects and their tracing record together.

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
[retained-reader checks](../evidence/resource-mounts.md#retained-dataset-readers).

next_deadline accepts a nonzero uint32 date and requires a nonzero uint32 result,
at least the date for initial scheduling and strictly later otherwise. Invalid
caller facts reject before activation without retiring a healthy rule. Provider
errors, malformed outcomes, resource failures, budgets and observed cancellation
retire the owner without exposing script/resource error text or falling back.
The default limits are 4 MiB heap, 4,000,000 instructions and 65,536 host calls.

The bundled sweep can skip a child VM for a running computer with known logs,
no visible suspicion, no pending deletion and all systems enabled. It bounds
that scan to keep even a linear name tree within the parent host-call budget.
Larger scans and uncertain cases use the full isolated check.

The default reconstructs native name-tree insertion and preorder traversal,
resets running computers with any disabled system, and uses the recovered
disconnect cursor/half-route order without an active-trace gate. It enables all
systems on each reset. Types 2/4 rotate admin; type 0 at the three native database
addresses rotates admin, readwrite, readonly in that order. The academic and
social-security roles also select those accounts at custom addresses, an explicit
standalone extension. LAN resets preserve the admin and main-server passwords.
Missing required accounts reject. The offline branch below
skips this credential/system-reset path. Unknown or positive Revelation history
still rejects instead of inventing recovery or omitting plot effects.

Default complex passwords use data/wordlist.txt with ASCII whitespace parsing
and retain its final token. They draw the checked discarded word, copied word,
0..4 mutation count, then index and letter pairs over an eight-byte buffer.
Each uses the [Linux bounded conversion](../evidence/password-administration.md#scaled-credential-draws).
An overlong discarded word or NUL-containing pool rejects; the copied word can
truncate to eight bytes. Final values still require valid UTF-8. The first
deadline is the supplied date; later deadlines add 480 minutes from that date.
[Evidence and checks](../evidence/proxy-disable.md#ms8d3a3a-selected-reset-candidates)
separate this policy from live publication and recurring-save acceptance.

### ALL deletion news candidates

`hacker-elite:world.all-deletion-news` requires all-deletion-news-v1,
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its sole export is
`create(recent: integer, category: string, company: string) -> nil`. Its limits
are 1 MiB heap, 100000 instructions and 1024 host calls. The synchronous C++
[prepareAllDeletionNews](../../src/game/all_deletion_news.h) captures a nonzero
date, exact source address, raw company/category and signed recent-hack count.
It returns one owned SessionNews without publishing or drawing RNG.

The invocation supplies only `news(type: integer, headline_key, details_key:
string) -> nil` and `argument(field, key, value: string) -> nil`. Fields are
headline/details, arguments must be unique, and all catalog recipes use the
selected producer's authority. The captured operation fixes date and source.
Runtime v471 uses the native single-space second data field for new entries.
Restored entries retain their saved field. Lua selects type, recipes and
arguments. Missing/duplicate news, bad arguments/catalog authority, overlong
formatted text, module-load host calls, provider errors, budgets and cancellation
reject without fallback. There are no RNG, resource, UI or world-write hosts.

The default chooses first for recent counts 0..1, second for exactly two and
again for all other signed values. It supplies type 3 and news.all-deletion.*
recipes. The English catalog preserves native spelling and joins introduction,
category paragraph and concluding paragraph with two newlines each. Unknown
categories preserve the native empty headline and empty category paragraphs.
The category is independent of any assigned mission's saved category.

Sweep/check now exposes `files_deleted(i: integer) -> boolean` and
`deleted(i: integer, category: string) -> nil`. The query observes the captured
file bank's pending flag; an unmodeled bank supplies no pending deletion.
The command requires a writable captured pending bank and can run once per
computer. It activates the selected news child and appends a typed observation.
It is unavailable to disconnect/change_codes contexts. Default check runs all
ordered logs first, draws one category with scaled R(4) for a pending flag, prepares
news and requires credential reset after that draw. It does not infer deletion
from an empty bank. Inserted Data does not consume the pending flag.

SessionSecurity stages these observations with logs, password/system changes,
news and shared RNG in the same world candidate. Prefix application makes earlier
news visible to later log admissions. Publication preserves the borrowed host and
FileBank owners, then consumes exactly the prepared flag. Unknown/full news
history, stale/cancelled publication and preparation failure preserve the complete
accepted world. Committed v2 tracing records target/date/provider, never news text.
Live deletion preparation reads the current recent-hack count after earlier log
admissions. The parent applies prior observation prefixes before invoking the
selected news child; it does not infer an increment from the admission result.
Standalone sweep callers without that parent callback use their explicitly
captured deletion facts. Runtime v256 records the corrected live input semantics.
News failures preserve engine-owned phase/provider context through the reset and
scheduled-event boundaries; tracing v1 reports the safe failure category without
Lua payloads. Failed candidates retain counters, news, logs, flags and credentials.
Runtime v255 introduced these additive reset hosts and the selected child; existing
custom reset policies may deliberately omit deletion processing. Body 55 and base
version 0.1.0 remain unchanged. Offline destruction news uses the separate
[recovery contract](#selected-offline-recovery).

[Native evidence](../evidence/file-deleter.md#all-generation-and-destruction-news),
[news/live/saved checks](../../tests/all_deletion_news.py) and
[ordered reset checks](../../tests/security_reset.cpp) cover this path. Default
mission-parent admission and a paid ALL-deletion UI journey remain separate work.

### Selected offline recovery

`security-offline-recovery-v1` adds these hosts to the existing security-reset-v3
sweep/check adapters. Disconnect, change_codes and next_deadline do not expose them.

```text
revelation_known(computer: integer) -> boolean
revelation_version(computer: integer) -> number
files_known(computer: integer) -> boolean
recover_clean(computer: integer, report: boolean) -> nil
```

Queries read the captured computer. Reading an unknown version rejects.
Recovery requires the current per-computer check, a writable offline computer,
a known version and a known file bank. The v1 write host accepts version zero.
Each check can request recovery once. Recovery and `deleted` are mutually
exclusive for the same computer. C++ stages the recovery in a candidate.

`security-offline-recovery-v3` exposes `recover_with_effects(computer: integer,
effects: integer) -> nil` in place of the recovery write hosts from v1 and v2.
The selected rule uses the same captured facts and per-computer scope. Every
accepted operation restores running state. The rule can combine these bits.

| Bit | Effect |
| --- | --- |
| 1 | Prepare the selected destruction report |
| 2 | Acknowledge the file bank's deletion flag |
| 4 | Remove the address from the saved infection list |
| 8 | Notify the selected campaign recovery provider |
| 16 | Store positive binary32 zero and retain the saved infection date |

Mask zero just restarts the computer. Removing an address or notifying the
campaign requires a positive version and a saved
[plot infection list](sessions.md#opening-campaign-state). Clearing a positive
version requires a known list with the address absent after any selected
removal. For a closed campaign notice, the removal scan can leave an adjacent
duplicate and still clear the version. The publisher prepends any report,
restarts the computer, scans for the address to remove, invokes the callback,
clears the infection and acknowledges deletion in that order, applying the
effects requested by the rule. Runtime v449 retains the infection date when
this host or the Faith host clears the version.

`security-offline-recovery-v4` replaces the effects mask with
`recover_in_order(computer, sequence)`. The sequence is space-separated. It
includes `restart` once and can include `report`, `acknowledge-deletion`,
`untrack`, `notify` and `clear-infection` once each. The checks above apply to
each effect against the candidate at its step. The report uses captured
deletion facts, and the callback receives the original infection version
and the count at the `notify` step. Reports and callbacks consume the same
candidate RNG in the order requested. Invalid or failed steps discard the
whole sweep. Runtime v1074 adds the ordered operation.

The bundled Lua check requires captured Revelation and deletion history.
For a clean computer it selects report, restart, clearance and acknowledgement.
For a positive version it selects restart, removal, campaign notification,
clearance and acknowledgement. It returns after either recovery, leaving
file rows, deleted originals, logs, passwords and disabled systems for later
running checks. The current Player connection is preserved. New connections
use the updated running state.

The v1 `recover_clean(computer, report)` adapter restores running state, writes
positive binary32 zero and acknowledges deletion, with a report if requested.
The v2 `recover_infected(computer)` adapter stages the default infected effects.
The campaign notification invokes the selected
`hacker-elite:world.plot-recovery` provider with
`plot-recovery-v1` through `plot-recovery-v6` and the stateless export
`recover(date, address, version, remaining) -> nil`. The callback receives
the prior infection version and the remaining list count. It can use
`random`, `news` and `schedule_scene` from the scene contract. The sweep
publishes callback effects, RNG, schedule and computer changes together.
An admitted callback requires a saved infection list and schedule. Offline
notifications require a compatible provider.

The stateless
[`hacker-elite:world.plot-recovery-phase-policy`](../../packs/hacker-elite/src/game/campaign/plot_recovery.lua)
requires `plot-recovery-phase-policy-v1` and exports
`admits(phase: string, supported: boolean) -> boolean`. The host supplies
`offline`, `shutdown` or `program` and reports compatibility with the
selected provider's contract. The bundled policy admits every supported
phase. A policy can skip the callback while cleanup continues. Allowing an
unsupported phase rejects the candidate.

`plot-recovery-v2` also runs after a timed [running shutdown](world.md#computer-activity).
The export signature stays the same. The host `running_shutdown()` returns
true at that point and false on the offline sweep. Both calls see the
updated list count. The running callback precedes connection retirement
and the rest of that computer's activity. A version 1 provider participates
in the offline sweep.

Version 3 keeps both earlier phases and also receives successful program
disinfection. `recovery_phase()` returns `offline`, `shutdown` or `program`.
`running_shutdown()` is true only for `shutdown`. Each callback receives the
version from before cleanup and the list count after removal.
Version 4 also supports [recording a victory](sessions.md#campaign-victory)
and `notice(0, sender, from_key, subject_key, body_key) -> integer`.
The notice is delivered to the Player after a successful callback and uses
the same catalog and inbox limits as scene mail. The returned value is its
one-based handle for the invocation. A failure rolls back the notice,
victory and cleanup together. Version 5 can also read the saved
[campaign recovery gate and settle an assignment](sessions.md#campaign-recovery-rewards).
Version 6 can make a notice visible on the private candidate before an award
adds rating mail. The base CounterAttack rule uses this ordering.
[Console programs](#selected-console-programs)

For a report, the host invokes `hacker-elite:world.computer-destruction-news`
in a fresh VM. It requires computer-destruction-news-v1, a null state_schema and:

```text
create(files_deleted: boolean, company: string, computer: string) -> nil
random(minimum, maximum: integer) -> integer
news(type: integer, headline_id, details_id: string) -> nil
argument(field, name, value: string) -> nil
```

Only create is an export; the other entries are phase-scoped hosts. The child
uses a private session RNG and declares exactly one owned news item.
C++ supplies the current world date and the target address as `data1`.
Runtime v476 writes one space to `data2` on new reports. Saved reports retain
their field values. The selected target owns recipe authority. Arguments can
target the headline or details and cannot repeat. Formatted UTF-8 bounds are
127 bytes for the headline and 16,383 for details.
Input names use the existing 63-byte computer/company bounds. Inclusive signed-32
random bounds and the returned RNG state follow the session mechanism.

Default Lua consumes five scaled draws over 0..2 in headline, introduction, method,
impact, response order. It selects type 6 for the captured all-files-deleted flag,
type 5 otherwise, independently of current file count. Catalogs own all wording,
including native spelling and paragraph separators. A replacement can change the
news kind, text and draw count. A selected reset can request report=false, which
restores the clean computer and consumes the flag without activating the news
provider or drawing news RNG. It cannot clear positive or unknown Revelation
history through this operation.

News construction, later callbacks, capacity/authority validation, cancellation
or stale publication failures retain the entire prior world. Typed child errors
preserve safe phase/provider context through scheduled events; tracing records
committed recovery at v2 and child rejection at v1 without logging news bodies.
The existing saved reset event owns recurrence. Body 60 stores the per-computer
version and Body 100 stores plot membership.

[Native evidence](../evidence/ordinary-missions.md#remove-computer-generation-and-completion),
[independent native text fixture](../../tests/fixtures/computer-destruction-news.json),
[query/live/saved checks](../../tests/offline_recovery.py) and
[NPC shutdown/recovery UI checks](../../tests/npc_shutdown_attempt.py).
The built-in plot consequences remain open.

### Checked reset publication

GameSession::prepareSecurityReset(cancellation) prepares a sweep through the
selected reset rule and returns SessionSecurityChange. It can run while connected
or at the gateway. The publisher requires booted, current authentication/security
authority and a live reset rule. It captures the complete world and stages
password RecordBank changes, canonical enabled/running flags, clean Revelation
observations, news, deletion flags, derived descriptions, copied authentication
authority, RNG and current trace binding together. Preparation
changes no live record or connection and adds no implicit save.

Canonical computers retain their saved creation order. Facts project only
Password-bearing record IDs/names, canonical type/running/systems, optional
Revelation observations, known file-bank deletion history and the selected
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
lostLogins exposes owned raw addresses for C++ presentation preflight.

Caught-hack Disconnect records evidence and retires monitors before exposed-route
code resets. Selection uses the pre-retirement cursor and cumulative RNG. The
active caller then dispatches recipients/events; a passive caller continues its
caught phases in the current event batch. Logoff prepares its disconnect and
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
are described below. Known-clean offline repair/news now use the selected
recovery contract above; positive Revelation and general legal/log effects remain
unsupported.
[Native mapping and checks](../evidence/proxy-disable.md#ms8d3a3b2-checked-reset-integration)
record the supported transaction separately from recurrence. The
[disconnected list](../evidence/connection-tracing.md#disconnected-lost-login-list)
now presents captured lost-login outcomes through the same checked transaction.

### Scheduled security resets

The live scheduler identifies each pending reset by pack and event name.
The save reader converts [earlier typed reset entries](sessions.md#saves-and-compatibility)
with their saved dates and insertion sequences.
Bodies 1..18 decode structurally without rules or writes, leaving a missing
reset phase unprepared.

[Opening registration](mission-scheduling.md#opening-registration) queries the
selected `next_deadline` when no reset is queued. New worlds pass `initial=true`
and the default uses the current date. Missing restored phases pass
`initial=false` and the default adds 480 minutes. Known dates, including overdue
ones, survive provider changes. Opening preserves existing sequences, banks and
RNG. A missing phase is eligible for preparation on restore.

The [Lua event handler](../../packs/hacker-elite/src/game/world/security_reset_event.lua)
runs as `hacker-elite:events.security-reset`. Its declaration registers
`"event_effect": "security-reset"`, which replacement handlers inherit. Packs
can register the effect on their own stateless events. Recurrence retains the
queued event owner and name.

The bundled handler uses `pack-security-reset-effects-v2`. This feature
requires registration to call `host.select_security_reset(rule)` once with a
stateless reset provider. Handlers using `pack-security-reset-effects-v1`
alone retain feature-based access. Both versions use `security-reset-v3`
and `pack-event-cadence-v1`. The rule name follows the
[event cadence namespace rules](sessions.md#recurring-cadence). Intermediate
changes stay in the private candidate so later checks in the sweep can see
them. The native reset binding owns the prepared sweep for one event.
The handler calls `host.complete_security_reset()` to stage the final
log banks, observations and RNG. The bundled [reset policy](../../packs/hacker-elite/src/game/world/security_reset_policy.lua)
supplies the same rule to opening registration and dispatch. By default
`world.security-reset` owns the sweep and deadline, and packs can replace that
behavior through the usual selection rules.

Legacy handlers with `security-reset-effects-v1` can prepare with
`host.prepare_security_reset()` and then complete. Earlier handlers use
`host.sweep_security()` and `host.security_reset_deadline(date)`, or the
original event's `host.apply()` and `host.next_deadline()`. Starting in
runtime v1252, those sweep and cadence callbacks share one lazy selection
per dispatch from the stateless
[compatibility policy](../../packs/hacker-elite/src/game/world/security_reset_compatibility.lua).
It requires `security-reset-rule-selector-v1` and exports `select() -> nil`.
Call `host.bind(rule)` once with a bare name in Hacker Elite or a qualified
name in Hacker Elite or the selector provider's pack. The bundled policy
binds `world.security-reset`. An invalid selection, sweep or successor
rejects the world update.

Starting in runtime v1272, the immediate sweep operations run the
[legacy Lua flow](../../packs/hacker-elite/src/game/world/security_reset_legacy_flow.lua).
It requires `legacy-security-reset-flow-v1` and exports stateless `run() -> nil`.
It uses the same preparation and completion sequence as the bundled event
handler. The host rejects an incomplete sweep before the event can reschedule.

World admission processes mail before the strictly due event prefix in saved
order. Each reset sees current candidate facts and RNG, including changes from
earlier sweeps in the same batch. The default handler requests its successor
using the selected `next_deadline(event.date, false)`. Cadence uses the event's saved date, including
a fast-clock shift at the head. Equal deadlines follow insertion order. The
two-pass bound leaves overdue successors queued for later admission.

Bank/flag/description/authentication, trace/RNG, recipient results and the complete
queue publish together for connected and disconnected updates. Trace processing
precedes events, so a reset cannot retroactively prevent a caught hack. Current
trace/monitor progress remains for later observation. Target credential changes
retire old access and password scopes. Unrelated grants survive. When a reset
revokes a full grant at company Internal Services or a dedicated File Server,
Desktop prepares UserID before accepting the sweep. On a protected mainframe,
Desktop prepares the challenge screen whenever the reset retires the current
access. The old controls retire with the access and the route stays connected.
Running, enabled computers without breach or deletion evidence consume no
reset RNG under the default rule. Replacements can choose other valid effects.
The [windowed opening replay](../evidence/session-start-date.md#security-checks-around-registration)
checks nine sweeps on the captured device states and paired log flags.

Sweep, cadence or later callback failures publish none of the staged effects.
The failing domain retains its retirement semantics. The scheduler sanitizes
script error bodies without default fallback. Reset publication reuses an existing
complete-world value guard without encoding a save record.

Explicit saves retain the pending deadlines and committed effects. Restore
prepares missing phases and preserves known dates without writing storage.
The active rule owns later outcomes after the preserved pending date.
[Lua tests](../../tests/lua/game/world/security_reset_test.lua) cover the
preorder scan, clean-computer fast path and cadence. The
[Lua replay scenario](../../tests/lua/scenarios/security_reset_dispatch.lua)
checks tied and staggered dates, replacement handlers, and rollback using
world snapshots from the [scheduled replay](../../tests/session_security_reset.cpp).
The replay also checks fresh-process continuation.
The [offline branch](#selected-offline-recovery) shares this recurrence and
publication. Positive Revelation and general legal/log effects remain outside
the implemented contract. Lost-login presentation uses the shared disconnected view.
[Evidence and checks](../evidence/proxy-disable.md#ms8d3a3c-saved-breach-recurrence)
separate kernel/codec behavior from the live UI acceptance.

### Playable security-disabling tools on canonical targets

The selected tasks.proxy-disable and tasks.firewall-disable exports connect to
[SecurityDisableTask](../../src/game/security_disable_task.cpp) and
[the shared task panel](../../src/app/task_panel.cpp). The bundled
[launch selector](software.md#installed-software-launch-rule) maps
`Proxy_Disable` and `Firewall_Disable` to their respective task kinds after
installed-file and version validation. Both appear in Security, matching the
retail catalogue's category 3.

Lua still owns work budgets, advancement, trace requests, version/eligibility
checks and partial outcomes. Each admitted visible task tick calls advance once
with the CPU owner's units; the default advances one work unit regardless of
that input. C++ owns Idle/Analyze/Disable/Failed/Success task phases, current
endpoint, cancellation and progress conversion.
The tool can start on a supported connected computer before login.

Go captures the current canonical endpoint, clears work and requests the selected
analysis budget. It leaves the visible bar and caption intact. Ready requests
the selected disable budget from the current systems, clears work and publishes
any selected trace/system candidate before entering that phase. Terminal outcomes
publish successful partial disables even when the overall result is Failed.
Close requests retirement through the [desktop task router](runtime.md#desktop-task-window-routing).
An accepted close removes the task and controls without re-enabling systems or rotating codes.
DataBank clicks while either disabler is selected consume the target selection
without changing its work or the file bank. Remote Firewall denial still runs
before task dispatch.

Hidden/detached views return before endpoint or deadline checks. A visible
positive-phase tick removes the task when its endpoint differs. A same-endpoint
credential/reset publication does not invalidate the task; later work observes
the current systems. On completion the selected
[retirement rule](../../packs/hacker-elite/src/game/security/disabler_retirement.lua)
`hacker-elite:tasks.security-disable-retirement` requires
`security-disable-retirement-v1` and exports
`retire_at(kind: string, outcome: string, completed_second: integer) -> integer`.
It runs once in a fresh VM without domain hosts. The kind is `proxy` or
`firewall`, and the outcome is `succeeded` or `failed`. The returned first
eligible second must be between the completion second and the clock's
representable limit. The bundled rule returns completion plus three, which
preserves the native strict comparison to completion plus two.
An invalid rule result rejects the entire completion.

C++ extends the scoped monotonic uint32 presentation clock across wrap, using
the existing less-than-half-cycle observation bound. A later visible admitted
tick retires the task when that clock reaches the selected eligibility second.

Work/flags/trace and prepared UI publish once after task/view/endpoint, session,
access and security-epoch checks. Flag commits use SessionSecurityChange, keeping
canonical facts, selected descriptions and authentication consistent. A failed,
stale, cancelled or unrenderable preparation publishes no candidate effects and
retires the failed task. Successful existing disables survive failure of later
work. Tool/view/clock state is transient; explicit saves retain only the accepted
canonical world effects under the current save body. Reopen does not recreate a task.

Known initialized roles now supply canonical local and built-in remote targets.
Local Go observes the saved gateway computer, including its native zero systems,
and uses the same selected two-stage work. Local flag publication does not create
a remote connection, grant or trace. Unknown-phase read-only adapters still reject
mutation. Default/custom local/public/test/Internal/bank/InterNIC saved Desktop
continuation now passes the [supported UI acceptance](authentication.md#initialized-service-ui-acceptance),
including unknown/empty role restoration and changed live reset rules. This closes
the initialized-target check. See [Social Security screens](services.md#social-security-screens)
and [paid Social Security missions](../evidence/social-security.md#ms8d5b1-paid-social-journey)
for coverage beyond initialization. See the [initial task mapping](../evidence/proxy-disable.md#ms8d3b1-canonical-task-and-window)
and [initialized routing integration](authentication.md#initialized-opening-and-local-tool-routing).
[Firewall recovery](../evidence/firewall-disable.md) records its native lifecycle,
40/80 costs and extra disable-phase trace requests. The shared task check runs
separately for each selected rule, including custom providers and fresh-process
flag restoration. The [paid ALL theft journey](../evidence/all-file-theft.md#paid-desktop-continuation)
checks refused file targeting, live Firewall work, retained Proxy protection,
transfers, completion and saved recurring continuation on generated protected
Internal Services sources.

#### Progress tool view

One [native progress panel](../../src/ui/task_progress_view.cpp) serves
the selected [progress-tool view](../../packs/hacker-elite/src/ui/tasks/progress_tool.lua)
for disablers and LAN Scan, Probe, Spoof and Force, and the [Decypher view](software.md#decypher-task-and-current-page-publication).
Disablers, LAN tools and Decypher use the
[shared task-panel host](../../src/app/task_panel.cpp) for live task checks,
control ownership, stacking and checked reload.
The [progress adapter](../../src/app/progress_tool_panel.cpp) stages progress
width, captions, movement and cues for publication with the task update.
The selected [program selector](../../packs/hacker-elite/src/ui/tasks/progress_panel_program.lua)
receives `select(kind)` at attachment and on F5. The host supplies the checked
task kind, one of `lan-scan`, `lan-probe`, `lan-spoof`, `lan-force`,
`proxy-disable`, `firewall-disable` or `decypher`. Return a key of up to 64
ASCII letters, digits or underscores starting with a letter or underscore.
The bundled selector preserves the familiar program names such as `LAN_Scan`
and `Decypher`. The key selects presentation only. It carries no task
or command authority.

The bundled views share [pack-local program definitions](../../packs/hacker-elite/src/ui/tasks/progress_panel_definitions.lua)
for catalog and control IDs, layout variants, primary input, captions and
update routes. A pack can still replace the layout or update view on its own.
The shared [progress widget](../../packs/hacker-elite/src/ui/widgets/progress_panel.lua)
builds control IDs for both layouts and accepts their qualified tooltip keys.
These controls use the same checked registration and pointer binding as canvas views.
Private imports resolve inside the pack that provides the view.

`open()` returns view state. `compose(state, instance, program)` receives
the task instance as a string and the selected program key. It returns
`"window"` after declaring the following.

| Host operation | Required declarations |
| --- | --- |
| `control(role, id, x, y, w, h, action, tooltip)` | One control each for `title`, `border`, `progress` and `close`. The input policy binds the `primary` and `close` release inputs. `hover` responds to hover and press without a release action. An empty action is passive. The tooltip may be empty or use a qualified catalog key. |
| `icon(asset)`, `close_images(normal, hover, pressed)` | TIFF paths relative to the graphics resource root. |
| `border(appearance, r1, g1, b1, r2, g2, b2)` | One two-color gradient per `normal`, `hover` and `pressed` appearance. Use channel values in [0, 1] after declaring the border control. |
| `caption(phase, key, millisPerGrapheme)` | The immediate `title` plus the phases required by the selected caption policy. Captions use qualified catalog keys. Zero delay shows the full caption immediately. |
| `motion_adjustment(role, dx, dy)` | Optional Decypher adjustment to a control's offset relative to the title when following or landing. The initial layout stays as declared. |

The selected [input policy](../../packs/hacker-elite/src/ui/tasks/progress_panel_input.lua)
receives `compose(program)` at attachment and reload.
`host.supports_command(command)` reports whether the task registers that
command. Use `host.on_release(input, command)` at most once per input and
return `"input"`.
An unbound input still supports hover and press. The bundled policy binds
`primary` to `start` for disablers and Scan, and to `select` for Decypher
and LAN-node tools. It binds `close` to `close` for every panel.
A replacement can select or close any live panel and can start work on
disablers and Scan. The host validates each binding against the task's
registered commands before publishing the view. Both inputs can share one work command. The candidate is rejected
if they request different work commands, because dispatch receives a single
pending work command.

The [dispatch view](../../packs/hacker-elite/src/ui/tasks/progress_panel_dispatch.lua)
receives `handle(program, blocked, close, work)`. The close and blocked flags
are boolean. The work argument is `start`, `select` or empty. The view calls
`host.enqueue(command)` for each command to deliver, in order, and returns
`"dispatch"`. The host validates and caches every combination at attachment
and reload. A command must be pending, may appear at most once and is
unavailable while blocked.

The bundled view queues Close before work. The shared panel delivers the
accepted commands. The [desktop task router](runtime.md#desktop-task-window-routing)
handles selection and dismissal. An accepted close ends delivery for the retired task. If the
router rejects close, delivery continues with any remaining work.
Each composed panel owns its queued releases. Reload requires an empty queue.
A removed control cannot add a release to its replacement.

The selected [caption policy](../../packs/hacker-elite/src/ui/tasks/progress_panel_caption_requirements.lua)
receives `compose(program)` after layout. It calls `host.require_caption(phase)`
for each required phase and returns `"caption-requirements"`. The bundled policy
requires `success` and `failed` for disablers, `scanning`, `links`, `finished`,
`failed` and `unavailable` for LAN tools, and `working` for Decypher. A
replacement can pair its own phase IDs with a matching layout and progress
policy. Reload also requires the candidate layout to declare the currently
displayed phase. A missing phase rejects the candidate.

The [placement view](../../packs/hacker-elite/src/ui/tasks/progress_panel_caption_placement.lua)
receives `compose(program, borderWidth, progressHeight)` after layout. It calls
`place_caption(inset, baseline, clipX, clipY, clipWidth, clipHeight, clipReference)`
once and returns `"caption-placement"`. Coordinates are relative to the
progress control. Keep the inset and nonempty clip inside the supplied panel
width, the clip inside the progress height, and the baseline in 0…767.
The [shared text painter](../../src/ui/remote_text.cpp) clips shaped text and
clips reference glyphs when `clipReference` is true. The bundled placement
leaves reference glyphs unclipped and draws captions five pixels in and nine
pixels down.

At attachment and on F5, the selected
[update router](../../packs/hacker-elite/src/ui/tasks/progress_panel_policy_route.lua)
receives `handle(program)` and returns the qualified target of an update
view. The same program key goes to the layout, input, caption, palette and
LAN progress policies. The target must belong to the router provider or one of its direct
dependencies. The host checks that the selected updater exports `handle`.
The task's work contract determines which host operations that updater
receives. An invalid key, missing target or missing export rejects the
candidate before publication. Reload publishes the accepted key together
with the replacement controls and update policy.

The selected [palette](../../packs/hacker-elite/src/ui/tasks/progress_panel_palette.lua)
receives `compose(program)`. It declares a border outline with
`border_outline(r, g, b, a)`, border texture opacity with `border_opacity(alpha)`,
and at least one `progress_fill(width, r, g, b, a, hoverR, hoverG, hoverB, hoverA)`.
Use floating-point color channels in [0, 1], byte opacity for the texture,
and consecutive signed widths in ascending order. Return `"palette"` after
the declarations.
The renderer uses the nearest endpoint color outside the declared range and
clips the rectangle using the actual signed width. Reload validates the
palette before publishing the candidate.

The [layer view](../../packs/hacker-elite/src/ui/tasks/progress_panel_layers.lua)
receives `order(program)` at attachment and on F5. Return a space-separated
sequence containing `icon`, `border`, `progress`, `caption` and `close` once each.
The bundled view draws them in that order. Layer ordering controls painting.
Control declaration order still determines pointer priority. An invalid order
rejects the candidate and leaves the current panel available.

The bundled view keeps the existing control identities and passive disabler bar.
Its terminal captions advance by complete graphemes at 50 milliseconds each.
The [progress effects policy](../../packs/hacker-elite/src/ui/tasks/progress_panel_effects.lua)
receives `handle(kind, program)` at attachment and on F5. Its space-separated
result selects `extended` arithmetic, `motion`, `sound` and `require-width`.
An empty result keeps optional width and caption updates. The host rejects
repeated effects and requests for motion or sound that the presenter cannot
publish. Disablers default to extended arithmetic and a required width. LAN
tools default to motion and sound. Decypher defaults to extended arithmetic and
motion. A panel without `require-width` retains its last width when an update
omits `host.set_width(width)`.

For a disabler, the registered
[progress policy](../../packs/hacker-elite/src/ui/tasks/security_disable_progress.lua)
receives `handle(before, after, stage, required, completed)` for each checked
work result. The first two arguments are task phase IDs. `stage` identifies the
work that ran, even when that work advances the task to a different phase.
Call `host.set_width(width)` at most once with a signed 32-bit integer. The
bundled policy supplies a width and returns a declared caption phase or an
empty string to retain the caption.
The default uses extended division and truncation. Zero required work and
conversion overflow use the native integer-indefinite width. The renderer
clips the fill to the viewport.

For a LAN tool, [the progress policy](../../packs/hacker-elite/src/ui/tasks/lan_tool_progress.lua)
receives `handle(program, before, after, displayed, required, completed, placing, discovered)`.
`displayed` and its counters describe the work to paint. On the tick that
starts Probe's link stage, these still report the preceding system work. The
policy can omit `host.set_width(width)` to retain the current width and return
an empty string to retain the caption. The bundled policy uses both when a
finished node tool accepts another placement. `host.play(sample, volume)`
stages one WAV cue with volume from 0 to 100. The bundled policy plays it
when `discovered` is true. On placement it stages 300 ms of `absolute` motion.

For LAN tools and Decypher, `host.move_with(profile, ms)` stages one motion to
the checked destination. Duration ranges from 0 to 10000 ms. The available
profiles truncate the interpolated absolute position (`absolute`), sample a
binary32 rate (`float-rate`), or truncate a rational displacement
(`integer-offset`). Older policies can call `host.move_in(ms)` with the profile
selected by [`progress-panel-sampling`](../../packs/hacker-elite/src/ui/tasks/progress_panel_sampling.lua).
Its `select(kind)` export returns one of those profiles. The bundled selector
uses `absolute` for LAN tools and `float-rate` for Decypher. The host validates
the selection at attachment and reload. A motion already in progress retains
its profile and deadline. The shared sampler snaps to the destination at
the deadline.

The adapter preflights the policy result and any new caption before publishing
work. Reload validates the replacement policy's entry point and retains the
current width and reveal. The next work result uses the accepted policy.

### Initialized-computer recovery boundary

MS8d3b2a [records the native initialized subset](../evidence/initialized-computers.md).
Local Gateway has zero systems. Fixed Uplink public/Internal/test computers use
TYPE 0; their purpose does not make them ordinary TYPE-1/2 machines. Internal
Services has a generated admin and a distinct registered security-5 member.
The bank uses TYPE 8 and a decimal account-number login with Security 3. Its
customer credentials and financial account have separate native owners. The
fixed services' reset paths re-enable without rotating these passwords, and
PasswordScreen secrets are not RecordBank admin records.

The [initialized_world storage contract](records.md#initialized-computer-role-storage) is
implemented separately from selected world.initialized-computers preparation.
Selected candidate preparation and opening activation are implemented below,
with authentication/reset/UI-role owners consuming the same facts. Raw names,
initial accounts, resources/password draws and role decisions belong in
Lua; controller dispatch, local observation and atomic publication belong in
C++. No new UX Lua behavior or hardcoded fallback is authorized by this recovery.

### File-target permission

Before calling `file_target_allowed() -> boolean`, C++ validates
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
The [File Server view](#authorized-remote-file-server) selects the denial text.
The session validates authority, bank identity and task lifetime before dispatch.

Standalone saves reopen under the active rules. Read-only inspection does not
invoke the file-target policy.
[The evidence](../evidence/file-server.md#t9a2a-selected-file-target-permission)
records the native predicate and its limits. This stateless query does not close
L3 recurring gameplay or the full tutorial.

### Authorized remote file server

The [game entry](runtime.md#game-entry) maps `files.list` to
[`hacker-elite:remote-files`](../../packs/hacker-elite/src/ui/screens/remote_files.lua)
with the `files` collection and reports `file-server` for the `list` role.
It forwards row, scroll and Close actions and maps Escape to `escape`. The
screen chooses the layout, filename aliases, tooltips, refusal text and commands.
The [shared remote view](../../src/app/remote_view.cpp) checks the grant or
retained LAN access. Its [file adapter](../../src/app/remote_file_rows.cpp)
supplies the captured host bank in memory order, including free intervals.
An absent bank fails entry. Opening or browsing the page leaves tracing active.

The [sparse list](runtime.md#sparse-lists) receives the site, company or owner
name and requested offset. For each visible one-based index, `selected` means
occupied, `cell` supplies the stored name and `number` supplies size or the
occupied file's encrypted and compressed levels. Lua shows fifteen slots
and the scrollbar from fifteen intervals onward. It sends `target` for a
clicked slot, including a blank one. The adapter resolves the absolute index
and uses the displayed bounds for the tool. Direct file servers have no menu
return. A retained LAN page still accepts a click on Close or a row.
The default screen requires a current grant for Escape and scrolling.

F5 rebuilds the visible window against the same bank without replaying entry
or sending a target. A changed bank, offset or slot count rejects the reload.
A failed composition keeps the prior controls and task selection.

The prepared [session target](../../src/game/session_file_target.h) captures the
session, grant epoch/principal/registration, route, security owner/epoch, bank
contents and selected task handle. C++ validates FileId plus interval start;
free space has a null FileId. Commit rechecks those inputs after presentation
preflight. Moves consume the old command; successful/failed commits cannot be
replayed. Bank and offset changes replace the rows and retire their callbacks.
A failed row composition keeps the previous bank and controls together. A stale
display refreshes without consuming a selection. File identity comes from the
stored ID and interval. Reconnect with matching account values still invalidates
the old page.

The selected world.security permission runs before row/task targeting, including
invalid rows. Firewall refusal preserves task selection and uses the existing
modal. A valid click can log access even without a selected task. The selected
[file-click task response](file-tools.md#file-click-task-response) handles
validated clicks in both remote File Server and gateway Memory.
[Remote Logs](logs.md#remote-computer-logs) use their own access and edit rules.

The remote.files catalog family contains title/subtitle, header.filename/size/
encryption/compression, free-space, row.tooltip, close.tooltip, denied.title/body,
name.test-data/random-file/sample-program and size/level templates. size takes
integer size; level takes integer level, both without digit grouping. Zero levels
are omitted. Native filename aliases affect display only. Other canonical file
names display as stored; a general per-file catalog-reference schema remains
future work. English retains native unclipped row glyphs. Translated single
lines are shaped whole and clipped to their columns; long headings can clip,
without truncating UTF-8 or changing target identity.

[Caption provenance](../evidence/file-server.md)
and [native evidence](../evidence/file-server.md#t9a2b-authorized-page-and-targeting)
record the mapping. [Desktop scenarios](../../tests/lua/scenarios/file_server.lua) cover
default and custom permissions, bank changes, translated captions, reload
failures and target lifetimes.

### Session authority and publication

[SessionSecurity](../../src/game/session_security.h) belongs to GameSession. Session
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
gates. Empty live sweeps retain selected progress without a world snapshot or
replacement views when mail/schedule history is known, recipient queues are empty
and no event is strictly due. Required inactive rules, unknown history and caught
effects retain the checked candidate path. When a due event requires a candidate
and the recipient queues are known empty, C++ skips recipient preparation once it
has checked the relevant rule lifetimes. It still prepares due events in order and
validates the complete candidate. Computer publication reuses the input validation
already performed for that dispatch. The explicit prepared-world API still captures
a complete world. [Clock mapping](../evidence/session-clock.md#very-fast-dispatch).
Pause stops dispatch. A caught outcome is supported only from a world
update; other trigger callbacks must not request caught consequences. An
unavailable target description or unsupported consequence rejects explicitly.
Desktop prepares the [disconnection notice](#disconnection-notice), header
and map before committing route, RNG, counters and grant revocation. Failed
preparation keeps accepted state and controls intact. Repeated failures are
reported once until a successful update. Closing the tool or its CPU row
does not cancel the connection's trace.

### Disconnection notice

When the expanded map is open, the
[map handoff policy](../../packs/hacker-elite/src/app/desktop/disconnect_map_handoff.lua)
receives `handle(source)` before disconnect publication. Source is `manual`
or `remote`. Return `keep` to retain the expanded map and camera, or
`collapse` to transfer its route animation to the compact map. The default
keeps the expanded map for manual disconnection and collapses it for remote
termination. A rejected choice or map preparation preserves the live
connection, map and remote page.

The [disconnect policy](../../packs/hacker-elite/src/app/disconnect_notice.lua)
receives `handle(source, lost)`. The source is `manual` or `remote`, and
`lost` indicates captured login revocation. The policy selects a registered
form with no data source or parent. Desktop prepares the form before it
commits the disconnect. The default [form](../../packs/hacker-elite/src/ui/screens/disconnected.lua),
`gateway.disconnected`, receives
`compose(page, address, initial, count, selected, changed, remote, lost)`
and returns `"form"`. The address is the gateway and the selection flags are
false. The view chooses the gateway or remote-host message and starts its
2000 ms reveal.

An accepted desktop-layer reload (Shift+Alt+F5) supplies both disconnect
policies and the notice form. A prior targeted reload for the selected form
takes precedence. An open notice keeps its source until it closes or is
reloaded directly.

`lost` means the disconnect captured revoked logins. `count` counts the
resolved names in capture order. For a nonempty list, `host.item(index)`
returns one name using a one-based index. Lua formats each name through
`desktop.gateway.disconnected.lost-system`, combines the lines and starts
an independent reveal of `desktop.gateway.disconnected.lost-logins`.
See the [native mapping](../evidence/connection-tracing.md#disconnected-lost-login-list)
for missing hosts and legacy names.

The [notice widget](../../packs/hacker-elite/src/ui/widgets/gateway_notice.lua)
also handles [rejected dials](authentication.md#connection-admission) and
[gateway upgrades](services.md#gateway-upgrade-notice). Its
`handle(page, action, running, connected)` accepts an OK click even while
paused, or Return or keypad Enter while running. Disconnected notices request
`host.command("open", "gateway.links")`. Only recovery can leave the public
server connected when the player dismisses a notice.

When that command opens Links with the expanded map active, the
[Gateway Links handoff policy](runtime.md#gateway-dialogs) receives
`gateway.disconnected` as the notice operation. A rejected decision or
Links preparation preserves the accepted notice and map.

F5 reuses the selected operation, captured names, termination source and original start time.
Rejection leaves the existing notice active. Neither reload nor dismissal
runs the disconnect again or writes a save.

### Saved counters and transient tracing

HESESS01 body 6 adds required recent_hacks to each host, with exact keys recent,
current_period and previous_period. All three are signed int32; native additions wrap. Versions
1..5 decode with zero counters without writes, RNG draws or rule activation.

Trace deadlines, monitor scan state and the shared next-update cursor are
transient. Saving keeps them live; restore deliberately disconnects and creates
a fresh owner with no trace. The caught counters survive restore.

Provider-state storage and L3 recurring-rule/restart acceptance remain open.
Transient traces plus saved counters do not satisfy that gate. This API retires
world-security-v1/v2, updates active fixture/example pins and adds the remote-
termination catalog entry without changing body-6 records. Rules replacing
security now declare all four exports, including idle. Other legal/account/log
effects remain unsupported; live tracing alone does not complete chapter 2.

### Scheduled recent-hack updates

The saved [stateless pack event](sessions.md#stateless-pack-events)
`recent-hack-check` uses its [Lua handler](../../packs/hacker-elite/src/game/world/recent_hack_event.lua).
With `recent-hack-event-counters-v1` and `recent-hacks-v1`, a stateless
handler can read the dispatch day and canonical computer count through
`host.recent_hack_day()` and `host.recent_hack_count()`. It can apply the
compatibility rule once using `host.apply_recent_hack_rule(day, count)`.
Both inputs must match the current world. It can also read and write the indexed counters described below.
Direct writes and an invocation of the selected rule are mutually exclusive
within an event.

The owning declaration registers `"event_effect": "recent-hack-update"` for
`recent-hack-check`. Replacement handlers inherit the registration. A pack can
register the effect on its own stateless event, whose successor retains its
owner and name.

A registered handler with `pack-recent-hack-effects-v2` can call
`host.update_recent_hack_counters(rule)` once. The selected rule writes its
counters directly to the private world candidate. The bundled handler selects
`world.recent-hacks` for both that call and `host.event_deadline(rule)`. Rule
names use the [shared cadence namespace](sessions.md#recurring-cadence).

The v1 `host.select_recent_hack_updates(rule)` returns the number of staged
writes. Its handler applies them in order with `host.apply_recent_hack_update()`.
An incomplete batch or a changed counter rejects the event.

Legacy handlers can stage writes with `host.prepare_recent_hack_updates()`
under `recent-hack-effects-v1`, or use `host.update_recent_hacks()` once per
event and query `host.recent_hack_deadline(date)` independently. Replacements
of the original event can also use `host.apply()` followed by
`host.next_deadline()`. Runtime v1251 uses the stateless
[compatibility selector](../../packs/hacker-elite/src/game/world/recent_hacks_compatibility.lua)
once per event for these callbacks and the indexed rule invocation above.
The selector requires `recent-hack-rule-selector-v1` and exports
`select() -> nil`. Call `host.bind(rule)` once with a bare name in Hacker Elite
or a qualified name in Hacker Elite or the selector's pack. The bundled
selector binds `world.recent-hacks`.

Starting in runtime v1276, the immediate and indexed compatibility operations
run the [legacy Lua flow](../../packs/hacker-elite/src/game/world/recent_hack_legacy_flow.lua).
It requires `legacy-recent-hack-flow-v1` and exports stateless `run() -> nil`.
The compatibility flow must finish applying its staged writes before the
event can reschedule.

The rule requires `recent-hacks-v1` and has no provider state.
`next_deadline(date, year, month, day, initial) -> integer` receives the current
game date when seeding a missing event and the event's scheduled date when
recurring. Only this invocation can call `host.date(year, month, day, hour,
minute, second)` to convert calendar fields to game seconds. The returned
deadline must advance within the uint32 calendar.

For a missing event, the [opening schedule](mission-scheduling.md#opening-registration)
selects a stateless `seed_allowed(company_world_known, computer_count) -> boolean`
rule. The count is the size of the validated canonical computer index, or zero
when it is unknown. The bundled rule admits a known index, including an empty
one. A replacement can decline seeding. Opening preserves existing events
without evaluating this rule.

The default seeds missing events on day 1 of the following month at 01:01:01.
It advances a saved deadline by seven days when its day is below 22 and
otherwise schedules day 1 of the following month at 01:01:01. In the current
date-only opening, initialization uses the post-warm-up date. Older saves
without the event seed from their saved date.

The rule's `update_hosts(day, count) -> nil` receives the dispatch day and
number of captured hosts. Host indices are one-based. With
`recent-hack-host-selection-v1`, the captured
list starts with canonical computers in saved computer order, including
offline computers, then includes the remaining hosts in saved host order.
`host.is_computer(index) -> boolean` identifies canonical computers and
`host.host_address(index) -> string` reads the saved address. The bundled Lua
rule selects the canonical computers. Earlier rules and indexed handlers
still receive the canonical computer list. A rule reads counters
with `host.recent(index)`, `host.current_period(index)` and
`host.previous_period(index)`. It can call
`host.set_counters(index, recent, current, previous)` once per index with
signed int32 counters. Providers with the legacy
`update(day, recent, current, previous) -> nil` still publish each
computer's counters using `host.counters`. The selected
[`hacker-elite:world.recent-hack-traversal`](../../packs/hacker-elite/src/game/world/recent_hack_traversal.lua)
requires `recent-hack-traversal-v1` and exports stateless `run(count) -> nil`.
It calls `host.update_counter(index)` once for every canonical computer.
The bundled traversal uses saved computer order. A duplicate or omitted
index rejects the entire event.
The default moves current into previous and clears current on day 1. On other days it subtracts previous
divided by four, rounded toward zero, from recent with 32-bit wrapping. It
then clamps recent and previous to zero if negative. The rule uses no RNG.

The checked world update publishes the counters and successor together.
The save reader converts historical body-81 rows, retaining each queued
deadline and sequence. When several checks
are due, each consumes the counters left by its predecessor and schedules its
own successor from its stored deadline. The first pending check uses the
recurring-event reservation. Additional checks use ordinary queue capacity.
The [Lua rule tests](../../tests/lua/game/world/recent_hacks_test.lua) cover
rollover, signed decay, overflow and weekly cadence.
[Native mapping](../evidence/session-start-date.md#recent-hack-notification).

### Trace Tracker presentation

The default [software launch rule](software.md#installed-software-launch-rule)
selects the Trace Tracker observer for installed versions 1–4. The Lua rule
uses the task's accepted shared trace snapshot to predict time remaining,
choose captions, and schedule beeps. Its native task owns the observation
lifetime, monotonic clock, staging, and mute. Tick observes only while its view
is present and the selected CPU policy supplies work. Pause and zero allocation
stop observation. Shared tracing continues when the observer is hidden or
closed. View recreation retains timers
and mute, starts with the native title and repeats the entrance movement.
Save retains live tasks; restore drops the tracker and transient trace, retaining
purchased software. The C++ presenter prepares glyphs and bitmaps, interpolates
positions, clips the display and stages cues. A failed preparation publishes
neither caption state nor a beep. Dispatch retires a failed task through the
existing registry contract.

The trace-tracker.ui catalog family contains title, task.title, close.tooltip,
audio.tooltip and status.traced/none/begun/progress/imminent/percentage/seconds/
estimate. Percentage takes integer percentage; seconds takes integer seconds;
estimate takes integer seconds and estimate. Templates suppress digit grouping.
English retains native wording; translated single lines are shaped whole and
clipped to the native 100x13 display, which can clip long translations. Canonical
file/task/control/resource identities remain independent of text.
[Evidence](../evidence/trace-tracker.md)
records the native observer mapping.

T8b4's installed checks exercise default and custom security through this same
observer with the native direct/prescribed three-relay routes. Caught counters
survive save/reload while transient tasks/tracing drop; actual target credentials
remain usable. [The acceptance record](../evidence/connection-tracing.md#t8b4-installed-trace-acceptance)
defines controlled clock/input scope and the remaining mutable-account/log,
physical/listening and full-chapter limits. It adds no API or persistence change.

#### Trace Tracker observation rule

The selected `hacker-elite:software.trace-tracker` behavior requires
`trace-tracker-v1` and has no save schema. Its
`observe(version, active, cursor, size, remaining, audio, previous, prediction, next_beep, last_caption)`
export returns whether to request a beep. The positions and nominal seconds
come from one snapshot. The remaining arguments carry the current mute setting
and the accepted transient observation history. Previous cursor, prediction,
and beep deadline begin at –1, and the caption timestamp begins at zero.

- `host.clock()` reads the task clock in monotonic milliseconds.
- `host.prediction(cursor, deadline)` stages a cursor and its prediction.
  `host.schedule(deadline, interval)` stages a beep deadline and the signed
  interval used by the display highlight.
- `host.caption(phase, value, estimate, refreshed_at)` stages a known caption
  phase with nonnegative integer arguments. Pass –1 to retain the caption
  timestamp, or a sampled time to record a refresh.

Effects become visible together after the current task and view pass
publication checks. A live view reload keeps its task's selected rule and
observation history. Select a new gameplay provider in a fresh session.

#### Trace Tracker view

The `hacker-elite:trace-tracker-window` view chooses the control layout, caption
keys, tooltip keys, images, and cue. The task-window router selects it on launch
or when reopening a hidden tracker. The default view moves over 500 ms and
requests `sounds/tracebleep.wav` at 25% gain.

The view uses the [task panel](runtime.md#task-panels) bindings. The
[shared canvas task host](../../src/app/canvas_task_window.cpp) subscribes to
the task's caption updates and draws its current signal. The view draws a
passive caption over a two-color gradient, with separate Close and Audio
controls. The observation
supplies the gradient's dynamic channels and the mute state selects the
artwork. The bundled layout uses a steady level of 0.8 below a 100 ms beep
interval and scales the pulse by 0.7 at longer intervals. Older layouts
without a signal style use those same settings. The view can send `close` through the
[desktop task router](runtime.md#desktop-task-window-routing). The Audio
control reads the current state and issues `host.command("set-audio", state)`
with `on` or `off`. The host also accepts the older `toggle-audio` command
with an empty argument. The view maps `title` and the eight status phases
above to catalog keys.

With the pointer over the Tracker, [development reload](runtime.md#development-reload)
applies the new layout, signal style, captions, and actions to the live
task. The current caption phase and values, mute, and beep deadline carry
over. An entrance in
progress uses the time already elapsed. A settled window moves to the new
destination immediately. A changed cue is queued for caching only when the
replacement is accepted.

## Selected console operations

The stateless target `hacker-elite:world.console` requires
`console-operations-v1`. Its exports are `delete(directory: string) -> string`,
`erase(directory: string) -> boolean` and
`shutdown(system_files_deleted: boolean) -> string`. Each invocation activates
the selected provider through ContentSet. The default uses no clock increments
or RNG. Base budgets are 1 MiB heap, one million instructions and 32768 host calls,
including a complete 4096-slot bank traversal. The `stoppable` host is available from runtime execution contract v286.

Directories are protocol values `/`, `pub`, `usr`, `log`, `rec` and `sys`.
`delete` returns `ready`, `ready-format`, `proxy`, `firewall` or `inaccessible`.
`ready-format` is valid only for SYS with a captured file bank. It requests the
extra USR finalizer after SYS messages. `erase` reports applied or declined and
cannot decline after staging a write. `shutdown` returns `proxy`, `reboot` or
`kernel-missing`. The last requires one `stop` for a stoppable computer and
zero for a protected LAN computer. The other outcomes forbid a `stop`. SYS
deletion is interface-local, resets on a new console and has no
save field. The embedded [ConsolePage](../../src/app/console_page.cpp)
opens from ordinary company Administration, Uplink Test, captured mainframe
and active LAN main-server menus. It uses the
shared field input owner and the remote OpenConsole permission.

| Invocation host | Scope |
| --- | --- |
| `system_running(type)` | Any captured selected system of that signed-32 type which is enabled and not bypassed. |
| `file_count()` | Populated entries in the known target bank. |
| `format_files()` | USR erase only, once; stage FileBank::format without changing the borrowed bank. |
| `log_count(); log_present(slot)` | Known sparse visible-bank extent and presence at a valid zero-based index. |
| `replace_log(slot, source, owner, type, suspicious)` | LOG erase only, once per populated slot; stage a visible replacement at the current game date with null data fields, retaining the original copy. Raw log bounds apply. |
| `stoppable()` | Shutdown only. Reports whether the target supports a permanent running-state change. |
| `stop()` | Shutdown only, once on a stoppable target; stage running=false. |

The default checks Proxy before every deletion request, Firewall for USR only,
and neither gate again in the erase callback. SYS queues its extra format only
when no populated files exist at request time. LOG replaces each populated
visible slot with source `Unknown`, owner one space, type -1 and suspicion 0.
An intact SYS reboot leaves running unchanged. Missing-kernel shutdown stops
ordinary computers. The [native LAN class exception](../evidence/ordinary-missions.md#shutdown-from-a-retained-lan-console)
still queues the missing-kernel output and delayed disconnect while leaving the
physical computer running. The live main-server node and captured layout select
this behavior.

GameSession requires a captured file/log bank and an ordinary type-2,
captured type-4 mainframe, initialized TestMachine or captured LAN main-server
target. Opening Console requires current OpenConsole permission or an enabled
callback from a main-server menu retained at Guest security. Commands from a
retained Console use their owning main-server page while the physical LAN
connection stays at Guest on a node without an entry page. Entry uses
the selected access-log writer's console event. Effects stage a complete private
candidate and retain connection/security/access scope. Commit checks the world,
authority and cancellation again, preserves live FileBank addresses, and publishes
logs, file contents, running state and authentication authority together.
Consumed, moved-from, stale and cancelled commands cannot publish. Errors in
`world.console` retire that rule and expose only a host diagnostic. Pending UI callbacks
prepare against the then-current world instead of retaining a candidate
across presentation delays. No new save fields or provider-state schema are added.

Native control flow and remaining scope are recorded in
[remove-computer evidence](../evidence/ordinary-missions.md#remove-computer-generation-and-completion).

### Console view

The [game entry](runtime.md#game-entry) selects the
[remote-console view](../../packs/hacker-elite/src/ui/screens/remote_console.lua)
for `console.open` and maps the `edit` and `submit` controls. An empty action
does nothing. The default maps each control to its own action and reports
`none` for the tutorial. The shared [remote view owner](../../src/app/remote_view.cpp)
opens Console from the selected route and commits its entry log with page
publication. It forwards F5 to the live Console so the queue and reveal
clock survive. Console exits through the shared remote menu return policy.
An unavailable route or one declaring a collection, snapshot or parent
leaves the current menu and session intact. The view owns layout.
Its [command module](../../packs/hacker-elite/src/ui/console_commands.lua)
parses input and selects directory transitions, captions, delays and follow-up actions.
The adapter owns input, authority checks and cancellation.

- `open()` returns the initial directory. `compose(directory, state)` returns
  its prompt. Runtime v1078 passes the same accepted state flag to both
  composition and command handling. Declare a stationary region with an
  empty action and bind it with `host.editor("edit", id, style)`. Use `text`
  or `boxed` and call `host.inputs("", submitId)` with a separate control
  whose action is also empty. The returned prompt supplies the field's
  initial text. The [shared input bindings](runtime.md#editable-forms)
  validate the controls and restore focus by role. Older views may use
  `edit` and `submit` control actions alone to select the plain text editor.
  Declare the history regions in display order with action `output` and bind each with
  [`host.region_caption(key, style)`](runtime.md#view-execution).
  The bundled view selects `inset-wrapped`. Older views can still use
  `host.output_style(key)` to bind that style to every output region.
- `handle(directory, action, value, state)` returns the directory.
  Only `cd` may change it. Entry passes the user name or an empty guest name.
  By default, Post and Return pass the entire field as `submit`. Only the
  selected screen receives the command text. `host.find(text, literal)`
  searches bytes and returns a one-based position or zero.
  `host.prompt(text)` stages a field replacement on submission or CD.
- `host.enqueue(action, value, delayMs)` stages a batch in emission order.
  The selected `hacker-elite:console-queue-placement` view receives the
  producing action in `handle(action)` and returns `front` or `back` before
  the batch can publish. The bundled policy sends submissions to the back
  and puts other batches first. A head command whose delay started keeps
  its place. Opening and F5 probe placement for entry and submission.
  `host.append(text)` explicitly adds a line at the back for a failed CD.
  The queue holds up to 8,448 commands. For `text` and `echo`, use
  `host.reveal(text, ms)`. `host.navigate(action)` accepts `exit` or
  `disconnect`.
- `host.string_arg` and `host.integer_arg` supply named arguments.
  `host.format(key)` consumes them and returns text. `host.dialog(titleKey, bodyKey)`
  requests an error dialog. Catalog access stays within the provider and its
  declared dependencies.
- Use `host.extent(bank)` and `host.present(bank, slot)` for `files` or `logs`
  with one-based physical slots. `host.extent("populated")` counts occupied
  files. Read occupied files with `host.file_name(slot)` and
  `host.file_number(slot, field)`. The shared numeric fields are `size`,
  `type`, `encrypted` and `compressed`. Older views can use
  `file_size` and `file_type`. Console uses physical file slots and File
  Server displays files and free runs in memory order. Both read metadata
  from the same bank. Log reads use the [shared visible fields](logs.md#remote-computer-logs)
  and reject holes. DIR and DELETE allow 65,536 calls and one million
  instructions per batch. RUN and its delayed callback allow 1,024 calls
  to search up to 256 slots.
- `host.command(name, argument)` stages one checked Console action and
  returns its outcome. Use `console.delete` and `console.shutdown` with an
  empty argument, `console.erase` with the approved callback directory, and
  `console.run-file` with the one-based physical slot as a decimal string.
  Each command must match the current callback. The host binds a program
  request to the current file ID and checks the authorized USR directory,
  executable type and queued name. A successful program that stays connected
  returns the selected [feedback token](#selected-console-programs).
  The view maps the result to captions and timing. The host checks queued
  output before committing the candidate and discards pending work if the
  handler fails. Older views can use `host.apply()` for the current action
  and `host.run_file(slot)` for execution by slot.
- `host.stage_state(flag)` sets the next Console state once during an approved
  SYS erase callback. The bundled view stages true when that callback runs and
  reads the stored flag to select its SYS listing. Shutdown receives the same
  flag. New pages start false. Older views can still call `host.apply()` during
  the SYS erase callback to stage true.
- F5 prepares new controls from the live directory. It preserves field text,
  focus, history, SYS state, the reveal clock, deadlines and queued arguments.
  Already formatted lines retain their text. Future actions use the new provider.
  A changed row count, active IME composition or invalid layout rejects reload.
  Entry and its access log run only when opening the page.

The selected `hacker-elite:console-state` view owns the accepted directory
and SYS listing flag. `open(directory, sysDeleted)` restores both fields
and returns nil. The read-only exports `compose()` and `handle()` return
the directory and flag respectively. On a state change or F5, the host
seeds a fresh instance and checks that both fields round-trip before
publishing it. Checked game commands use the current accepted snapshot.
A rejected snapshot leaves the previous instance and controls active
during reload.

The selected `hacker-elite:console-update` view's `handle` receives the
32-bit UI millisecond clock, a reveal-active flag, the pending deadline and
the delay on the head command. The deadline and head delay are `-1` when
absent. The view picks one operation per update with work pending.
`reveal` advances an active caption and `dispatch` executes a head command
whose delay has been consumed. `schedule` consumes the head command's
positive delay and asks the host to wake the pane strictly after the
resulting deadline. `wait-until-deadline` keeps that wake for a pending delay
at or before its deadline. The legacy `delay` and `wait` results keep polling
on frames. C++ checks the operation, supplies the clock and publishes checked
effects. Input and animations can still wake the pane during a delay. Dispatch
requests a repaint even if it retires the Console. F5 validates timing in a
separate VM and preserves the queue and absolute deadline. Retirement cancels
the pending wake with the pane.

The selected `hacker-elite:console-queue` view stores pending command IDs in
execution order. `open()` initializes an empty queue and returns nil.
`compose()` returns the current head ID or zero. The adapter offers
contiguous batches with `handle(placement, firstID, count, keepHead)`.
Placement is `front` or `back` and the result is the pending count.
`handle("take")` removes and returns the head ID. C++ owns the validated
payload attached to each issued ID and consumes it at dispatch. It rejects
an unissued or consumed ID and keeps an active delay attached to its
original command. F5 retains the queue instance and its order. Changes to
the queue provider apply on the next Console opening, while placement and
timing providers can change on F5.

The selected `hacker-elite:console-history` view owns visible history in a
private instance. It initializes with `open(rowCount)` and supplies row
text with `compose(row)`. Rows are one-based in display order.
`handle("roll", row, caption)` makes room for the next line at the final row
and keeps that row's visible text until the native reveal advances it.
`handle("set", row, caption)` records a visible fragment or restores a row
during F5. The bundled policy rolls 21 rows. F5 initializes a new instance
and verifies that it preserves every visible caption before replacing
controls. The reveal clock and pending target stay with the live session.

The bundled timing policy gives the 200 ms UTF-8-safe reveal priority and
resumes queued work strictly after its UI deadline, including across clock
wrap. These waits continue independently of game speed. Leaving the page,
changing the captured route or registration, or retiring the session cancels
the queue. Ordinary pages also retire their queue when the captured grant ends.
Entering a saved [LAN node without an entry page](authentication.md#saved-lan-file-server-without-an-entry-page)
on the same physical connection keeps the registered main-server Console,
its input, current directory, caption reveal and queued commands. The
physical LAN still owns the Files and Logs banks. Exit opens a fresh Guest
menu with its service rows disabled.
USR/LOG finalizers and shutdown invoke the selected game rule.
A custom declined erase prints an authored decline line.

The parser preserves native ASCII lowercase and substring precedence, CD/RUN
argument offsets, first-greater-than splitting and execution-time echo prompts.
Directories remain protocol values. Root, SYS, sparse USR and visible LOG listing
order and inaccessible PUB/REC text follow the recovered controller. Enter and
Post share submission. EXIT returns to the captured host's menu. DISCONNECT uses
the normal checked Player disconnect and lost-login presentation.

Console captions use `hacker-elite:remote.console.*`; output uses native text wrapping inside
one clipped row, the ten-pixel inset and the theme DefaultText color. Native
ASCII console rows retain byte-glyph rendering, including HELP tabs, even when
shaped presentation is otherwise requested. UTF-8 rows use the fallback pipeline.
Lua requests a modal Proxy refusal for shutdown and queued lines for deletion
refusals. C++ prepares glyphs and advances the reveal. Tests use synthetic SDL input and
software-rendered pixels.

## Selected console programs

`RUN` looks up the first matching filename in the sparse `usr` bank using
ASCII case folding. A type-2 file queues the launch captions and a callback
with a 1,000 ms UI delay. The bundled Lua view uses the same lookup at dispatch
against the current authorized computer. It silently skips a missing file or a
non-executable first match. A same-name executable replacement can run using
its own current version. The queue owns the callback until it fires or the
console closes. Runtime v486
permits program effects on a stopped computer while that Console authority
is still current. The connection rules still govern a new dial.
[Native NPC shutdown and Console dispatch](../evidence/ordinary-missions.md#console-programs-after-an-npc-shutdown)

Runtime v1077 selects the stateless `hacker-elite:world.console-program-feedback`
rule after a program runs and the Console remains connected. With
`console-program-feedback-v1`, it exports
`describe(program: string, tracer_installed: boolean, infection_version: number) -> string`.
The program is the case-folded launch argument. The version describes the
candidate after the rule's effects and is -1 when unknown. The callback has no
host operations. Return a token of 1 to 64 lowercase ASCII letters, digits or
hyphens. The default returns `tracer-installed` for a tracer installation,
`faith-succeeded` or `faith-failed` for Faith with a known result, and
`applied` otherwise. A selection without the rule returns `applied`. A failed
feedback callback discards the program's candidate. The token cannot authorize
a disconnect or publish a candidate.

A pack can replace `hacker-elite:world.plot-program` with a stateless rule.
`plot-program-v1` through `plot-program-v4` export
`execute(date: integer, address: string, title: string, version: number, trace: integer) -> nil`.
Trace values are 0 for idle, 1 for active and 2 for reached.
Runtime v1076 adds `plot-program-v5` with
`execute_facts(date: integer, address: string, title: string, version: number, tracing: boolean, cursor: integer, last_hop: integer) -> nil`.
Version 5 providers may also declare the legacy export. The cursor and final
hop are zero-based positions in the captured route. Scene-driven Faith receives
false, zero and zero.

The rule receives the stored title and version of the current file. It can use
`random`, `news` and `schedule_scene` under the shared campaign contract. News,
the world RNG and queued scenes publish through the checked console transaction.
Script errors discard those effects. Versions 2 through 5 dispatch when the
saved schedule is known and have these hosts scoped to the executing computer.

- `infection_version() -> number` returns the captured version or `-1` if unknown.
- `disinfect() -> nil` requires a captured positive infection version. It
  scans the known infection list for the address and calls a selected version
  3 recovery rule when available. The scan can leave an adjacent duplicate
  for a closed campaign notice. The host then clears the version and retains the
  saved infection date. A missing list stays unknown. The attempt total, banks
  and connection are preserved.

The default handles `faith` using the stored executable version. A captured
positive infection at or below that version clears without a draw. Otherwise
the rule scales one 31-bit session draw into 0 through 99 and accepts
values at or below `max(33, trunc((1 - (infection - executable) * 0.5) * 100))`.
It multiplies the raw value by 100 and takes the integer part after division
by 2³¹. A known clean computer consumes that draw. Unknown version history
skips the operation.

After a remote `faith` command finishes, Console reads the resulting
computer version. A known clean computer gets the two success lines.
A positive version gets the two failure lines. The result follows the
normal launch captions with no added pause. For an unknown version,
Console shows the launch captions alone. The program effects and the
result captions publish together after the console validates the text.
[Native Faith results](../evidence/ordinary-missions.md#remote-faith-results)

The issued Faith 0.0 from CounterAttack also runs from the remote user
directory. On Revelation 3.0 the inclusive cutoff is 33, and each attempt
advances the RNG once. [Issued-file check](../evidence/ordinary-missions.md#counterattack-with-faith-00).

Version 3 adds `record_tracer() -> nil`. It replaces the saved address with
the executing computer's address in the console transaction. A selected
version 3 campaign reply can use that address after save and reopen.

Version 4 adds the following launch hosts when the global campaign version
is known.

- `infection_systems()` and `infection_running_systems()` return the target's
  total system count and the count of enabled systems with no active bypass.
  Runtime v444 reads the live security description at Console dispatch.
- `infection_attempts()` returns the known attempt total or `-1` for an
  absent observation.
- `launch_infection(succeeded, immediate)` accepts one attempt on a
  known-clean computer. It increments a known count even when the launch is
  resisted. Success captures the executable version and the current date.
  Immediate success stops the computer and clears both banks before the
  optional outbreak callback.
- With `campaign-infection-effects-v1`, `launch_infection_effects(succeeded,
  effects)` replaces `launch_infection`. Lua combines `1` to stop the computer,
  `2` to format its files, and `4` to clear its logs. A resisted attempt still
  counts and applies none of the requested effects.
- `infection_news(headline, details)` adds one type-6 report for the attempted
  launch, with the target address as `data1`. Details use named `computer`
  and `company` arguments.

The default uses those hosts for `revelation`. An active trace reaches the
Player when the cursor equals the final hop. Full trace and active trace
with every system running resist it. A version at or below 1.0 takes a
successfully infected computer offline immediately and reports the attempt
even when resisted. Its English details report containment, local file
and log loss, damage to nearby systems, or damage across the company network
for exposures 0 through 3. Higher versions preserve the running flag.
Either attempted outcome disconnects a route dialed to the computer's primary
address after applying the program effects. Through a modem
route, the effects apply to the physical computer and the connection stays open.
When a disconnect is due, Desktop preflights the destination screen before
publishing the world change, disconnect logs and any lost logins. The
[campaign scenes](sessions.md#revelation-launch) can stage executable files on
File Servers. The [CounterAttack recovery](sessions.md#revelation-deadline-and-counterattack-recovery)
settles eligible cleanup and queues the later report.
[Native console evidence](../evidence/ordinary-missions.md#console-program-entry)

### Revelation report headlines

`campaign-infection-headlines-v1` requires `plot-program-v4` or later, or
`plot-scene-v41`. It adds `include_company: boolean` as the last argument to
`infection_news` and to the scene's infection-with-news host. When true,
the headline key must accept the target's `company` as a named string.
When false, the headline takes no arguments. Providers without the feature use the two-argument Console host
and the five-argument scene host.

The base rules name the company at attempt totals zero, one and two.
Totals zero and one use the first-report title. Later reports and reports
from saves with unknown totals use the general title. The first and second
company titles have distinct catalog keys. The earlier plain keys still
render saved reports and support providers with the earlier bindings.

### Tracer installation

`plot-tracer-install-v1` requires `plot-program-v4` or later and adds
`install_tracer() -> nil`. The bundled rule calls it for
`revelationtracer`. It records the address, then looks for the exact title
`RevelationTracer` in physical file slots below the current occupied-file
count. The first match is erased, freeing its memory slots. Removing the
final file sets the bank's saved pending-deletion flag. An earlier hole
can leave the executable outside the scan. Installation still records
the address and reports success in that case. The host accepts one
installation per execution. The console queues a one-second pause before
its concealment status, followed by the installation, visibility and
listener captions. The address and any removal publish together. Runtime
v443 adds this host and uses the existing saved file bank and tracer address.
[Native console dispatch](../evidence/ordinary-missions.md#console-program-entry)
