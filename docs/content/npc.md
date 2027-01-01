# NPC storage and dispatch

[Content pack contracts](../CONTENT_PACKS.md)

### Canonical actor cohort storage

Body 32 optionally carries `actor_world`. Missing or null means unknown; normal
encoding omits unknown state. A known object contains exactly `order` and
`mailboxes`. It requires known company/population domains, including known-empty
ones. This is the complete canonical attribution cohort, not another identity
owner or a selected investigation outcome.

`order` interleaves references to the separately owned Player, population people
and company mailbox people. Each reference has one exact shape:

```json
[
  {"kind": "player"},
  {"kind": "person", "person": 7},
  {"kind": "mailbox", "company": "Fixture Company"}
]
```

There must be exactly one Player, every population PersonId exactly once, and
every company with a nonempty mailbox exactly once. Person references retain
the population vector's existing creation order; Player/mailbox positions are
explicit. IDs, owner references and all resolved raw names must be unique and
valid. Company identity is its canonical raw name, independent of catalog text.
A population/mailbox name collision rejects the known cohort. Unknown owners,
missing/duplicate references, invented tags or extra fields reject atomically.

`mailboxes` contains exactly one object per nonempty company mailbox, with
`company`, nullable `local_host`, nullable signed-int32 `status` and the body-41
`ratings` object and nullable body-42 `incoming_mail` queue described below.
Body 54 also permits optional `remote_host`, an existing host address or null for
unknown. Canonical encoding omits unknown remote hosts. Earlier bodies reject
this key and decode remote history as unknown, independently of local host and
Connection. The non-Player caught disconnect operation records its accepted
local-host result here; decoding, opening and mailbox creation do not infer an
older remote host.
Known hosts must resolve the saved host table. Null differs from an empty/invalid host and
from status zero. These facts are owned here; mailbox names/targetability still
come from the company. No public-server address or native constructor default is
used to fill an unknown value. Entry order is retained; `order` alone defines
the combined actor insertion order.

The bound is 513 actors: one Player, at most 256 population people and at most
256 mailbox people. Mailbox facts retain the existing 256-company bound. A
known-empty population/company world has a Player-only cohort, not an empty
order. This is a standalone storage bound. The selected log-attempt operation
and canonical capture accept the complete bound; no actor is silently discarded.

`SessionState::actorFacts` resolves borrowed name/local-host/status views through
the canonical owners. Player name is protocol token PLAYER and local host is
the existing canonical gateway. Player/population status comes from npc_world
and remains unknown when that domain is absent. Mailbox facts come from
actor_world. The registered handle is not another Person. Views expire when
their owning state/values change; a live caller must retain a stable snapshot.
Complete-world comparison includes the cohort and mailbox facts.

A saved type-6 captured hacker may name a mailbox only when the known cohort
resolves it. The existing 63-byte captured-name bound still applies. No authoring,
assignment, completion, warning or legal behavior is enabled by that validation.
Bodies 1..31 reject the new key. Decoding their existing families leaves the
cohort unknown without Lua, resource reads, RNG, current-owner guessing or writes.
Selected missing-state preparation is defined below. Canonical capture feeds
[log attempts](logs.md#target-bank-attempts) and
[saved trace-attempt execution](#saved-trace-attempt-execution). Pure storage
adds no Lua host/export/runtime contract.
Canonical rating storage is described below; pending gateway captures use the
[seizure contract](security.md#pending-seizure-execution-and-ordinary-endings).
Connection facts are described below; saved type-6 attempts compose selected
caught admission. [Native boundary](../evidence/npc-trace-publication.md).

### Canonical non-Player ratings

Body 41 gives each population person and company mailbox person one ratings
object with exactly these fields:

```text
uplink, neuromancer, credit, uplink_score, neuromancer_score: int32 | null
```

SessionPerson::ratings and SessionMailboxPerson::ratings own these facts.
Each null is independently unknown. Known zero, signed extremes and inconsistent
rank/score pairs are retained literally. A population agent still requires a
known nonnegative signed-int32 Uplink rank, preserving its existing supported
contract. Other raw fields are not clamped or derived from thresholds.

Agent facts now contain only the raw handle. Financial-person facts own account
references/current selection, with credit owned by the population person's
ratings. There is no second rank in agent facts or credit in financial facts.
The Player keeps its existing displayed ranks/credit and mail raw-score owners.
SessionState::actorFacts returns copied rating observations from the canonical
owner for Player, population and mailboxes. Missing Player mail leaves its raw
scores unknown. findPerson returns a borrowed canonical person until population
storage changes; it creates no person or defaults.

Decoding bodies 16..40 moves the saved agent Uplink rank to the person, and
bodies 23..40 move each saved financial-person credit to that same person.
These are structural moves of retained values. Other scores/ranks/credit remain
unknown; mailbox ratings in bodies 32..40 are wholly unknown. Body 41 requires
all five nullable fields and rejects the retired agent uplink_rating and
financial-person credit_rating keys. Older bodies reject ratings objects.
Pure decoding runs no provider, threshold query, initialization, RNG or write.
Normal encoding emits only the canonical owners under the current save body.

Existing agent/financial generation hosts retain their signatures. Agent
construction composes the selected rating rule below; financial_person stores
the selected credit on the scoped person. Criminal generation observes the
canonical Uplink rank for ordinary people as well as agents. An unknown legacy
rank still has the inherited zero observation described below.
Saved type-6 attempts now use these ratings in supported caught effects.
Active tracing uses the same caught phases. NPC ALL-file and bank-transfer
attempts now use selected consequences. NPC shutdown also executes through this
publisher. Player type-7 completion remains unfinished.

Full-world comparison includes every optional field. Codec, slot publication,
changed-provider inspection and fresh-process resaving preserve the distinction
between unknown and known without activating rules. [Native evidence](../evidence/npc-trace-publication.md#rating-facts-required-by-caught-admission),
[codec](../../tests/session_record.cpp), [storage](../../tests/session_storage.py).

### Selected rating changes

`hacker-elite:world.rating-change` requires rating-change-v1 and
behaviors-v1, null state_schema and exactly `change(field: string, delta: integer,
player: boolean) -> nil`. [prepareRatingChange](../../src/game/rating_change.h)
resolves a canonical actor and requires all five captured rating observations.
Each query creates a fresh selected ContentSet activation. No unknown raw score
is inferred from rank. field is uplink or neuromancer; delta fits signed int32.
player is a captured identity fact, not provider-controlled routing.

Invocation-only hosts are rating(field), agent(), analysis(), ratings(raw_u,
raw_n, rank_u, rank_n, credit), and the existing reply/text/integer/reference
[mail recipe hosts](mail.md#mail-routing-and-result-candidates). rating reads immutable input using the
five canonical field names. agent returns the Player handle or NPC raw name;
analysis is Player-only and observes HUD_ConnectionAnalysis. ratings must emit
exactly once, with five signed-int32 values. Player displayed ranks/credit retain
their existing 0..65535 bounds; NPC values retain canonical storage validation.
Reply recipes are authorized by this behavior's selected provider.

The default shares world_mail.lua's thresholds and transition helpers with mail
rewards and constructor setters. Uplink ignores zero deltas and negative deltas
when old rank <3. Otherwise addition wraps signed int32, negative changes floor
raw score at two, thresholds choose rank, and a post-addition score below two
becomes score/rank two. Credit rises only on promotion. Neuromancer wraps and
recomputes rank even for delta zero. Notices appear only for rank changes. Player
crossing to exactly Skilled without its analyser receives information before the
promotion notice. NPCs receive their raw-name notices without that Player-only
message. C++ appends notices to the canonical inbox in call order.

Missing required history, duplicate/missing/out-of-range output, invalid recipes,
full/exhausted/unknown inboxes when a notice is emitted, late errors, limits and
cancellation discard the whole candidate. No fallback, RNG, time, payment,
mission, grant or UI host is present. Base limits are 1 MiB, 10000 instructions
and 256 host calls. Existing save fields retain the accepted values/messages;
inspection and restoration never rerun transitions. The private
[caught prefix](security.md#immediate-caught-effect-candidates) composes this
operation; saved type-6 attempts compose it after selected status admission.
[Native mapping](../evidence/npc-trace-publication.md#immediate-caught-candidates),
[independent checks](../../tests/caught_immediate.py).

### Selected connection creation and missing history

Opening also supports [uniform history preservation](#opening-actor-history-ownership).

`hacker-elite:world.actor-connections` requires actor-connections-v1 and
behaviors-v1, API 1/Lua 5.5 and null state_schema. Its required exports are:

```text
create(kind: string) -> nil
prepare(kind: string) -> nil
```

Kinds are person, agent and mailbox. [createActorConnection](../../src/game/actor_connections.h)
opens a fresh ContentSet activation for a new canonical actor. C++ supplies the
final kind, an independently optional local host and the captured world-host
inventory. [prepareActorConnectionHistory](../../src/game/actor_connections.cpp)
visits unknown connections in canonical cohort order. Known empty or raw
connections skip activation, as does Player and an unknown cohort. Each query
gets its own VM; it cannot share locals with another actor or invocation.

Invocation-only hosts are:

```text
local_host_known() -> boolean
local_host() -> string
host_count() -> integer
host_address(index: integer) -> string
connection(trace, cursor: integer) -> nil
hop(address: string) -> nil
```

Host indices are zero-based and preserve captured world-host order. Reading an
unknown local host or invalid index fails. connection may run at most once,
with trace in 0..255 and cursor in signed-int32 range. hop requires that output
first, accepts only a known captured host and appends in call order, including
repeated hops, up to 256 entries. C++ does not insert a local hop, normalize raw
values or deduplicate the route. create must emit a complete Connection; prepare
may emit nothing to preserve unknown history. A known optional Connection is
never exposed as writable preparation input.

The default emits trace/cursor zero for every birth. Ordinary person creation
then appends its local host, matching GeneratePerson's explicit Reset. Agent
and mailbox creation retain empty routes, matching their distinct native paths.
The default prepare returns nil without filling old history. A custom provider
may choose other bounded birth observations or explicitly supply missing history;
C++ reapplies no default route or zero values after its result.

Population and person-factory parents finalize connection creation after their
Lua declarations establish the actor's final kind. Thus a newly declared Agent
receives one connection query, rather than an ordinary-person query followed by
an Agent query. New mailbox context likewise queries after selected cohort
preparation has captured its local host. Existing actors never take these birth
paths. No parent host observes an unfinished connection. This deferred private
composition is a standalone boundary; default record/RNG order remains unchanged
because the connection query has no RNG, clock or record host.

Normal opening prepares missing connections after canonical actor/rating facts
and before incoming mail. Later failure discards the whole candidate. A bad
module/declaration, missing creation output, duplicate/invalid output, unknown
hop, late error, budget or cancellation never falls back to a default provider.
ScriptFailure categories survive parent/query redaction. Base limits are 1 MiB,
10000 instructions and 1024 host calls. No resource, identity, rating, grant,
mission, Player connection, live disconnect, timer or UI host is available.

Known facts persist under the existing body 45 schema and pure inspection never
runs either export. The existing C++ opening preserves raw NPC observations;
this adds no automatic NPC trace update. [Native mapping](../evidence/npc-trace-publication.md#selected-connection-initialization),
[default/custom and opening checks](../../tests/actor_connections.py),
[population oracle](../../tests/world_population.cpp), [factory oracle](../../tests/person_factory.cpp).

### Non-Player connection storage

SessionPerson::connection and SessionMailboxPerson::connection each own one
optional SessionActorConnection. Player keeps its existing SessionState route
and WorldSecurity observations. Agent granted links, mission first links and
local/remote host strings are independent facts, not replacement route owners.

Body 45 requires connection on each saved population/mailbox person. Null means
unknown history. A known object contains exactly:

```text
trace: uint8
cursor: int32
route: ordered array of known host addresses, at most 256
```

A known empty route differs from unknown and from a one-host route. Storage
retains route order/repeated hops, trace bytes 0..255 and the complete signed
cursor, including inconsistent combinations. It does not reinterpret the trace
byte as a saved boolean, clamp a cursor or infer a route. These raw observations
match native Connection::Load's literal reads. Host-reference and size checks
are standalone integrity bounds; this does not claim native list limits.

Bodies 1..44 reject connection fields and retain unknown connection history.
Body 45 rejects missing fields, extra/copied owner identities, wrong types,
out-of-range numbers, unknown hops and overlong lists. The canonical containing
Person/mailbox identifies the owner, avoiding a duplicate native copied-name
buffer and imposing no new truncation on existing person names. Pure decoding,
inspection and resaving execute no Lua, RNG, trace update, reset, initialization
or grant import. Full-world comparison includes every optional/raw field.

Normal live opening also retains these observations literally, including raw
trace/cursor/route combinations outside birth defaults. Person::Update processes
mail and Agent::Update delegates to it; automatic trace advancement belongs to
Player::Update. No NPC trace timer or admission restriction is inferred from
these fields. Caught/disconnect consumers must validate the observations they
actually use when those operations are implemented. Selected creation/preparation
is defined above; its default never turns a loaded empty mailbox route into an
ordinary-person local-host route.

The storage representation adds no provider state. Selected initialization above
uses its own versioned rule API; current execution identities are in the
[runtime inventory](../runtime-inventory.md).
[Native mapping](../evidence/npc-trace-publication.md#caught-disconnect-connection-facts),
[codec checks](../../tests/session_record.cpp),
[opening preservation](../../tests/actor_ratings.cpp),
[slot and fresh-process checks](../../tests/session_storage.py).

### Non-Player incoming mail storage

SessionPerson::incomingMail and SessionMailboxPerson::incomingMail own each
non-Player's optional incoming queue. The Player keeps SessionState::messages and
SessionMailState::nextMessageId. SessionMailState::pending still owns submitted
Player mail awaiting recipient evaluation; it is not an NPC inbox.

Body 42 requires incoming_mail on every saved population/mailbox person. Null
means unknown history. A known object has exactly next_message_id and messages;
an empty messages array is known empty. Bodies 1..41 reject this field and decode
without an incoming queue. Pure decoding never supplies an empty queue, runs a
provider, imports links/codes, consumes a message or changes RNG/time. Encoding
preserves vector order, including order that differs from dates or numeric IDs.

Each message uses the existing SessionMessage wire shape: id, date, to, sender,
from, subject, body, links and codes. Raw sender must be nonempty; raw to must
match this canonical person's name or the company's mailbox identity. Sender
need not resolve a current actor. Display recipes retain producer catalog
authority and their existing bounded typed arguments/references. Saved links and
codes retain their existing host/reference validation. No attached Data field is
accepted, matching native Message::Save's omission of Data.

The C++ integrity bounds are 256 messages per known inbox, nonzero uint32 dates,
distinct nonzero inbox-local IDs, and a nonzero uint32 next_message_id greater
than every retained ID. IDs may overlap across inboxes or the Player inbox.
The counter survives an empty queue and UINT32_MAX is retained as exhaustion;
removing a message cannot authorize reusing its ID. These local identities and
bounds are standalone storage choices, not recovered native list limits.
The total record-size bound still applies.

Full-world guards include null/empty differences, message contents/order and the
counter through the canonical owner. Codec and slot/restart checks preserve them
under changed selected rules without running Lua. New Person/Agent and genuinely
new mailbox construction capture an empty list as a C++ container mechanism.
Older missing queues remain unknown until selected preparation described below.
[Native delivery/order](../evidence/npc-trace-publication.md#caught-rating-notices-and-recipient-queues),
[codec](../../tests/session_record.cpp), [slots and fresh-process checks](../../tests/session_storage.cpp).

### Selected incoming notices and update order

Opening also supports [uniform history preservation](#opening-actor-history-ownership).

`hacker-elite:world.incoming-mail` requires incoming-mail-v1 and behaviors-v1,
with null state_schema and these required exports:

```text
prepare(kind: string) -> boolean
consume(kind: string) -> boolean
```

Kinds are person, agent and mailbox. Per-actor queries use fresh selected VMs without
RNG, time, resources, UI or message-body hosts. prepare is called in canonical
actor order only for unknown incoming queues. True captures an empty queue;
false retains unknown history. Known empty/nonempty queues skip activation. The
default returns false for old history. A custom provider may explicitly choose
empty missing history. Normal opening runs this phase after actor/rating facts.
C++ stages the complete candidate; later failure discards earlier preparation.

consume decides whether the current non-Player notice head leaves its inbox on
this world update. The default returns true, matching native Person::Update for
a non-PLAYER sender. False retains the head and its position ahead of later
submissions. The query does not authorize payment, ratings, missions, grants or
mail creation. Its base budget is 1 MiB, 10000 instructions and 64 host calls.
Errors/cancellation/limits reject without fallback or partial publication.

prepareActorNotice accepts a resolved actor and a MailResponse containing raw
sender and catalog recipes for From/Subject/Body. SessionMail::prepareNotice
delegates after checking its parent lifetime. C++ requires a known inbox, stamps
its local ID, current date and canonical raw To, and appends in a private
world candidate. Player delivery uses its existing message vector and counter.

A producer can supply a MailGrants value with ordered links and codes. The
message retains both collections. Player and known Agents import them at
delivery into their own grant banks. Each new link is prepended in delivery
order. The corresponding location is revealed even when the recipient already
has the link. Codes use the existing owner's exact-duplicate and same-key
replacement rules. Ordinary people and company mailboxes retain the payload
in their inbox only. A save or a later head consumption leaves the grant banks
as captured. The C++ notice path carries links and codes. Player submissions
own attached Data and claims.

[Selected campaign scenes](sessions.md#opening-campaign-state) use this same
notice path for ordered Player and Agent grants in a scheduled world update.

Unknown recipients or Agent grant history, Player senders, invalid text and
grants, or exhausted capacities reject the private candidate. A notice without
grants can still reach a known inbox when Agent grant history is unknown.

Player submissions keep their owned Data and captured claims in
SessionMailState::pending. Body 43 adds required nullable after_incoming to each
pending entry. Null is unknown relative order. Zero records no preceding inbox
message. A positive ID records the last inbox message ahead of the submission.
A known value requires the recipient's canonical inbox and is below its next ID.
It may identify an already consumed message. Bodies 1..42 reject this key and
retain unknown order when decoded. This reference is a standalone adaptation
for preserving the existing owned-submission representation alongside notices.

Send captures the inbox's current tail, including zero for an empty known list.
Notice delivery can capture zero for older pending submissions only when the
inbox is known empty before appending: every existing submission then precedes
the new notice. It rejects unknown mixed order for a nonempty inbox. No timestamp
comparison or guessed sorting repairs old mixed history. Structural decoding
never supplies an ordering value.
The [legacy continuation check](../../tests/session_record.cpp) opens a
body-42 save with a pending submission and a known empty inbox. A new notice
at the same game date records the submission's zero predecessor. Reopening
preserves that proven order, and the two updates consume one head each.

The [recipient sweep](mail.md#canonical-employer-routing) supplies this saved
predecessor fact to the selected head rule when the two queues compete. New
notices require canonical actors. The whole mail/world candidate publishes
atomically.

Opening accepts supported inbox messages with known mixed order and leaves them
queued. A saved PLAYER head with a literal Body uses the
[recipient settlement rule](mail.md#saved-player-replies), including the
campaign contact hook when a schedule and selected rule are present. Player
heads without a literal Body and ambiguous mixed history reject live opening.
Inspection and resaving preserve those records. The body-42 writer at
`f8555005` stored the two queues independently. The
[record check](../../tests/session_record.cpp) projects opposite orders with
equal game timestamps into the same body-42 bytes. It checks that live opening
rejects the ambiguous record without changing the selected save, and that
resaving it preserves both queues and the unknown predecessor. When the newer
save retains that ambiguity, live opening leaves both slots intact even if the
older slot can be played.
[Incoming checks](../../tests/incoming_mail.py) cover default/custom retention,
interleaved order, delivery-time grants, rollback, saved Player settlement and
reopening. The known-order Act 4 cases save and reopen through alternating slots
after each recipient update on both faction paths. Private caught/rating
candidates compose this delivery. Saved type-6
callers publish supported caught effects and
queue removal. Checked uptake now publishes selected assignment, grants and
scheduling. ALL-file, bank-transfer and shutdown attempts also execute through
this owner.

### Opening actor-history ownership

A new session runs the stateless
`hacker-elite:session.opening-actors.prepare(needs_npc_facts: boolean) -> nil`
with `opening-actors-v1`. The bundled flow calls `prepare_npc_facts()` when
there is a population without NPC facts, then `index_actors()`. It requests
`prepare_ratings()`, `prepare_connections()` and `prepare_incoming_mail()`
in that order. History steps require the actor index and run once each. All
steps share the private world and its RNG. Failure discards the candidate.

The [restore flow](sessions.md#restored-world-preparation) uses the same
checked operations and fills missing facts as permitted by the selected
rules. Both flows validate their private history candidates before and
after the group. Standalone domain preparation copies its caller's world.

The three providers may declare the optional `preserve_history() -> boolean`
export under `actor-history-preservation-v1`. The base declarations mark it
`optional: true` under [optional-exports-v1](runtime.md#implemented-m5b2-selection-and-activation),
so older replacements may omit it. When a known cohort has missing
facts in that domain, C++ asks this selected provider once before per-actor work.
The query has no world, RNG, time, resource or UI hosts; the standard bounded debug
host remains available. True retains all missing history literally and skips the
per-actor prepare export for that pass. False or an omitted export runs the existing
per-actor preparation in canonical order. A separate fresh VM runs every per-actor
query, so policy-query globals never reach those calls.

The base providers return true, preserving the same unknown history as their
previous per-actor no-ops. Providers without the optional export keep their v1
contract. Known domains and unknown cohorts skip activation. Births still use the
selected create export. Invalid declarations/results, module errors, cancellation
or limits discard the complete history candidate without fallback. No save field,
VM host binding or numeric contract changes. [The focused check](../../tests/actor_history.py)
covers default preservation at 513 actors, custom preservation, legacy/false
per-actor isolation, known-history skips and failed-policy rollback.

### Selected construction and missing rating history

Opening also supports [uniform history preservation](#opening-actor-history-ownership).

`hacker-elite:world.actor-ratings` requires actor-ratings-v1 and
behaviors-v1, with null state_schema. Its required exports are:

```text
create(kind: string, requested_uplink: integer) -> nil
prepare(kind: string) -> nil
```

Kinds are person, agent and mailbox. create observes an unknown new Person or
mailbox, or the complete preceding Person constructor facts for an agent. The
requested rank is zero and unused for person/mailbox; for agent it is the rank
chosen by the selected population/factory rule. The selected rating rule owns
the resulting values. C++ requires a complete signed-int32 result and a
nonnegative agent Uplink rank; it does not enforce default thresholds or require
a custom agent result to equal the requested rank.

The invocation-only hosts are `known(field: string) -> boolean`,
`value(field: string) -> integer` and `set(field: string, value: integer) -> nil`.
Field names match the five saved rating keys. Observations are the immutable
captured input, not earlier staged writes. Reading an unknown field, an unknown
key, a duplicate write, a non-int32 value or a module-load call rejects. create
may replace its constructor input; prepare may write only originally unknown
fields, even when a proposed write equals a known value. No actor identity,
Player field, records, money, messages, RNG, clock, resources or UI host is exposed.

The default Person/mailbox constructor sets all five values independently to
zero. It does not derive Neuromancer score from rank zero. The agent step sets
the requested Uplink rank and its threshold raw score, raises credit to at least
that rank and preserves the constructor's Neuromancer fields. The default supports
ranks 0..16; custom ranks require an explicitly selected rating provider that
defines their raw facts. The default prepare operation leaves old missing history
unknown. A custom provider may supply explicit missing-history policy.
The default implementation shares world_mail.lua's threshold table through its
own declared functions. world.mail and world.actor-ratings remain independently
selected behaviors; replacing one does not implicitly replace the other.

Population/factory person and agent hosts compose these selected creation calls
before publishing the new actor. Financial generation still owns its later,
explicit credit assignment. Constructor failure rejects the parent's whole
private candidate, including names, IDs, records and RNG. New mailbox capture
uses an explicit C++ ActorWorldContext only when opening actually creates the
company domain. It requires an unknown cohort. Restored known companies do not
turn old mailbox ratings into constructor facts merely because actor metadata
was missing.

After the cohort is prepared, normal opening calls prepareActorRatingHistory.
It follows saved actor order, skips Player and activates the selected prepare
operation only for incomplete population/mailbox ratings. Fully captured zeroes
also skip activation, including under a changed/erroring provider. Unknown
cohorts remain unknown. Each per-actor query uses a fresh VM; provider globals are not
continuation state. The whole private update validates before return. Failure,
cancellation or limits discard earlier actor results without fallback.
The base budget is 1 MiB, 10000 instructions and 64 host calls per query.

Known canonical Uplink ranks now feed criminal-record generation regardless of
whether the person is an agent. The inherited record-initialization adapter
still observes zero for an unknown legacy rank without making that rating known.
Moving that missing-value choice into the record API remains separate work;
live rating history is never reconstructed by this adapter.

No save shape or catalog entry changes. Current execution and provider counts
are in the [runtime inventory](../runtime-inventory.md). Default native vectors,
custom values/ranks, missing-history preparation, known-zero preservation,
parent rollback, limits, cancellation, saved reselection and the complete
513-actor bound are covered by [actor-ratings-contract](../../tests/actor_ratings.py).
[Population](../../tests/world_population.py), [factory](../../tests/person_factory.py),
[criminal records](../../tests/criminal_world.py) and
[opening](../../tests/financial_opening.py) check the affected callers.
The adapter itself publishes no attempt. Saved type-6 execution is described
below. Checked uptake and ALL-file/bank-transfer connection setup use the same
canonical ratings. NPC shutdown also uses this owner. Player type-7 completion
remains unfinished.

### Selected actor preparation

`hacker-elite:world.actors` requires actor-world-v1 and behaviors-v1,
API 1/Lua 5.5 and null state_schema. It exports `prepare() -> nil`.
[prepareActorWorld](../../src/game/actor_world.cpp) captures a private candidate
only when company and population domains are known and actor order or mailbox
facts are missing. Known-empty owners still prepare the Player-only cohort.
Unknown owners remain unknown without activating a provider. Fully known order
and mailbox facts skip activation, including under a changed/erroring provider.

The immutable inventory uses zero-based indices: Player at zero, population people
in their saved vector order, then nonempty company mailboxes in company vector
order. It contains at most 513 entries. These indices identify references and do
not prescribe the resulting attribution order. The invocation-only hosts are:

```text
actor_count() -> integer
order_known() -> boolean
actor_kind(index: integer) -> string
actor_name(index: integer) -> string
company_name(index: integer) -> string
public_host(index: integer) -> string
host_known(index: integer) -> boolean
local_host(index: integer) -> string
status_known(index: integer) -> boolean
status(index: integer) -> integer
roles_known() -> boolean
role_address(role: string) -> string
computer_address(raw_name: string) -> string
append_actor(index: integer) -> nil
set_host(index: integer, address: string) -> nil
set_status(index, status: integer) -> nil
```

Kinds are protocol tokens player/person/mailbox. Name/host/status observations
resolve canonical owners. Reading an unknown host/status rejects; presence is
separate from its value. company_name/public_host and both setters accept mailbox
indices only. Computer lookup returns an empty string for an absent raw name.
role_address requires a known initialized domain and a valid semantic role;
an absent role returns an empty string. No lookup creates a host or owner.

append_actor is available only for an originally unknown order, accepts each
index once and must produce complete canonical coverage with population order
preserved. Known order cannot be edited. Setters fill only unknown mailbox facts;
hosts must exist and statuses must fit signed int32. Duplicate writes and writes
to Player/population facts reject. A provider may leave unavailable mailbox facts
unknown, so partial preparation can be retried on opening. Previously known
facts remain protected. There are no RNG, clock, resource, queue or event hosts.

The default Lua provider places available Government, Protovision, OCP, Steve
Jackson Games, Introversion Software and Uplink mailboxes in that order before Player. Remaining
mailboxes follow company order, then the saved population. Generic mailbox hosts
use each company's public_host. The three developer mailboxes resolve their native
raw computer names; Uplink uses the uplink-internal role. Missing fixed computers or
roles leave the host unknown instead of substituting the public server. Missing
mailbox status becomes zero. Applying these declarations to legacy worlds
uses the selected migration policy.

A fresh mailbox starts with its remote host equal to its selected local
host. This also applies to newly attached authored-LAN and plot-company
mailboxes. When the local host is unknown at creation, the remote host
also stays unknown. Restoring an existing mailbox preserves the saved
remote host or its absence. Body 54 already supports this field. Runtime
v472 applies the initial location to new mailboxes.
[Native mailbox and Agent comparison](../evidence/session-start-date.md#comparing-saved-npc-grants-and-mailbox-locations)

C++ opens a fresh ContentSet activation and validates the complete candidate.
Module-load hosts, wrong kinds/indices, missing or duplicate references, invalid
writes/returns, provider errors, budgets and cancellation discard it without
fallback or borrowed-input changes. The default budget is 8 MiB, one million
instructions and 65536 host calls. Normal opening runs this after NPC status
preparation and before mission admission. Preparing an opening writes no profile
files; the existing checked session publisher owns persistence. The rule adds no
saved provider state or schema change. Current versions are in the
[runtime inventory](../runtime-inventory.md).

[Actor-world checks](../../tests/actor_world.py) cover default/native host choices,
fixed ordering, known/partial/unknown/empty worlds, maximum cohorts, independent
custom policy, rollback, repeated preparation, save round trips and default/custom
normal opening. No live passive investigation or terminal consequence is enabled here.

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
Body 56 adds stored type-8 shutdown missions with a computer location
in raw data; [the storage contract](sessions.md#saved-shutdown-missions) defines
the version gate independently of live Player admission.

The canonical world queue stores `npc-dispatch` and `npc-attempt` as stateless
pack events. Each has its own date and insertion sequence and requires known
NPC facts. The save reader decodes either legacy event directly into the
pack queue with its saved date and sequence. For named attempts it reads the
legacy `agent` field as the payload, which carries the canonical population
name. The name is nonempty, valid UTF-8, NUL-free and at most 127 bytes.
Attempts store no mission ID.
Repeated attempts for one person and attempts with an empty current queue are valid.
Date/sequence ordering, strict due boundaries and the fast-clock head shift apply
unchanged. Bodies 1..27 reject the new domain and tags.

Selected [NPC preparation](#npc-mission-dispatch-candidates) now initializes a
missing domain during opening when population is known. The default supplies
zero player/person status and empty grants/queues. This is an explicit standalone
legacy policy, not proof of an older person's native status. Known NPC facts skip
the provider and remain unchanged; unknown population stays unknown. Agent
creation and mission transfer/payment/grants now compose in
[checked uptake](#checked-npc-uptake). Saved trace, ALL-file, bank-transfer and
shutdown execution are described below. Opening prepares a missing uptake
phase when NPC facts are known, through the selected deadline export. Known
phases remain unchanged. Due uptake resolves through the
[pack event handler](mission-scheduling.md#handler-registration). Uptake and
its named attempts publish through the checked world command. [Native persistence and adaptations](../evidence/access-log-tracing.md#npc-persistence)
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

MS7a1 adds storage/validation; [selected preparation](mission-contact.md#contact-fact-preparation)
now supplies new/missing Lua facts. [Selected negotiation](mission-contact.md#contact-eligibility-and-negotiation)
prepares game outcomes around checked C++ operations; the
[C++ controller](mission-contact.md#contact-presentation) presents them. Storage adds no competing rule or
provider-state schema. Current provider/runtime versions are listed in the
[runtime inventory](../runtime-inventory.md). See
[native facts and scope](../evidence/ordinary-missions.md#ms7a1-contact-fact-storage).

### Company and computer facts

Body 10 requires `company_world`, either null for unknown/not generated or an
object with ordered `companies` and `computers` arrays. A known-empty object is
distinct from null. Bodies 1..9 retain unknown state without generation, RNG
draws, Lua calls or writes. The selected generation API below prepares missing
facts separately from decoding. The same company fields remain in bodies 11..16.

Each company stores raw `name`, `mailbox`, `public_host`, signed 32-bit `type`,
`size`, `growth`, `alignment`, and boolean `mailbox_targetable`. Each computer
stores `address`, raw `name`, owner `company`, booleans `running` and
`externally_open`, nonnegative `login_difficulty`, a [record bank](records.md#computer-record-banks)
and `security`. Bodies 10..14 instead hold ordered typed `accounts` with raw
`name`, `password` and nonnegative integer `security`. Computer security holds
integer `type`, `speed`, `action` and ordered `systems` with `type`, `level`,
`enabled`. Temporary system bypass is excluded.
Computer targetability remains the existing `SessionHost.targetable` fact and
must be known for every computer. File banks remain owned by SessionHost.

C++ validates UTF-8/NUL exclusion, identities, references and bounds on both
encode and decode. Companies are limited to 256; body 53 permits up to 512
computers/physical hosts, while bodies 1..52 retain the older 256-entry arrays.
Computers must reference distinct existing hosts and have unique raw names/addresses.
Localhost requires the explicit initialized gateway role under body 20. Every owner must exist; a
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

### Saved trace-attempt execution

[prepareNpcMissionAttempt](../../src/game/npc_mission_attempt.h) resolves the
scheduled raw name to a canonical population person and its known NPC queue.
It captures the current head at execution, independently of the assignment that
created the event. An empty queue changes nothing and does not require rank or
activate a provider. A nonempty head now invokes the selected
[attempt command](#npc-file-attempts-and-bounce-evidence). Its default preserves
native no-op/removal cases and composes type-6, ALL-file and bank-transfer
mechanisms. Type-8 attempts use the shutdown mechanism below.

For type 6, C++ captures the first link, hacker and known signed Uplink rank.
If the link is a modem, the log lookup and caught stages use its physical LAN.
The culprit's route still has to end at that computer's primary address for
the default caught disconnect.
[Native modem resolution](../evidence/npc-trace-publication.md#investigations-linked-to-a-dial-up-modem).
The [selected log attempt](logs.md#target-bank-attempts) owns recovery, clearing,
lookup and attribution. All canonical actors participate; missing required
cohort/hosts or unavailable target evidence reject. Exhaustion retains accepted
bank recovery/clearing and removes the head. Attribution updates the private
head's hacker and invokes the selected
[consequence flow](../../packs/hacker-elite/src/game/security/caught_consequences.lua)
with that culprit and the first-link computer. Non-Player and Player caught
effects are supported. A matching Player teardown
uses the synchronous live-owner operation; a standalone caller without that
operation rejects the request. A rejected admission still finishes the attempt
and removes its head. Investigator status and Agent subclass are not eligibility gates here.

`hacker-elite:missions.npc-trace-consequences` has a null state schema and exports
`run() -> nil`. Its `host.caught_allowed() -> boolean` calls the selected caught
admission once with the attributed culprit's known status. The default calls
`apply_prefix()`, `apply_connection()`, `apply_response()` and `apply_legal()`
in order when admitted. These host operations each return nil. A replacement
can retain attribution and decline caught effects. Once it starts the prefix,
it must complete the remaining phases in order. An invalid call or an incomplete
sequence rejects the whole attempt, including any staged connection teardown.

The default removes the head only after the accepted terminal path. No Player claim
publisher, completion reward or investigator grant is invoked. Every stage sees
the cumulative private world and RNG. Errors, unknown facts, cancellation and
limits retain the source banks, queue and schedule. Custom admission and log
providers use the same scoped calls, without default fallback.

The input and result world have no attached schedule. The dispatcher passes its
remaining queue separately, allowing legal requests while other due events are
detached for the same batch. It recombines the schedule before full validation.
This preserves loan-interest and fine-check invariants without inventing events.

The [Lua event handler](../../packs/hacker-elite/src/game/missions/npc_attempt_event.lua)
runs as `hacker-elite:events.npc-attempt`. The queue dispatches by pack and
event name, with the investigator's saved name as the payload. The owning
declaration registers `"event_effect": "npc-attempt"`, which replacement
handlers inherit. Other packs can register the same effect on their own
stateless event. The host requires the investigator from the saved payload
before exposing this effect. Opening converts legacy typed
rows in place, preserving dates and insertion order.

A handler declaring `pack-npc-attempt-effects-v1` and `npc-mission-attempt-v1`
can call `host.select_npc_attempt_rules(attempt, queue)` once. Both behavior IDs
follow the [event cadence namespace rules](sessions.md#recurring-cadence).
The host runs the selected queue rule on the saved investigator's current
assignments. If it picks a mission, the host runs the selected attempt rule
and returns whether that mission should be consumed. Pass the result to
`host.complete_npc_attempt(consume)`. The bundled handler selects
`missions.npc-attempt` and `missions.npc-attempt-queue`. Older handlers calling
`host.select_npc_attempt(rule)` use the active provider of the bundled queue
rule.

The [queue rule](../../packs/hacker-elite/src/game/missions/npc_attempt_queue.lua)
exports stateless `select(count: integer) -> integer`. Slots are one-based
in saved queue order. The rule can read `host.mission_type(slot)`
during selection. With `npc-attempt-queue-selection-v2`, the selector receives
empty queues too and may return zero to consume the scheduled event without
attempting any assignment. The bundled rule returns zero for an empty queue
and chooses slot one otherwise. Selectors with only
`npc-attempt-queue-selection-v1` still run only for nonempty queues and must
return a valid slot. An invalid selection rejects the candidate. Publication
checks that a selected mission ID still belongs to the investigator before
removal.

Legacy handlers can use `host.prepare_npc_attempt(investigator)` with
`npc-attempt-effects-v1`, or call `host.attempt_npc_mission(investigator)`
or `host.apply()` to settle the attempt in one operation. Starting in runtime
v1258, these callbacks use the stateless
[legacy rule selector](../../packs/hacker-elite/src/game/missions/npc_attempt_compatibility.lua)
when preparing the attempt. It requires `npc-attempt-rule-selector-v1` and
exports `select() -> nil`. Call `host.bind(rule)` once with a bare name in
Hacker Elite or a qualified name in Hacker Elite or the selector provider's
pack. The bundled selector binds `missions.npc-attempt`.

The one-call operations run the stateless
[legacy attempt flow](../../packs/hacker-elite/src/game/missions/npc_attempt_legacy_flow.lua).
It requires `legacy-npc-attempt-flow-v1` and exports `run() -> nil`. The flow
calls `host.prepare_npc_attempt()` for the captured investigator and passes
its boolean result to `host.complete_npc_attempt(consume)`. The bundled
handler and the legacy flow share this Lua sequence. An omitted, repeated,
or mismatched completion rejects the candidate.

A replacement may defer the attempt with `host.reschedule(date)`, which
preserves the captured name. The shared dispatcher preserves
the strict due boundary and two-pass queue ordering. It publishes evidence, ratings,
canonical inboxes, remote/connection state, records, assignments, legal requests,
RNG and queue removal together after complete-world guards. Existing person,
mailbox, host and record owners keep their addresses. Stale, discarded and failed
commands produce no committed trace diagnostics. The live Player operation uses
prepared security progress and returns its pre-teardown trace snapshot for
committed hop/retirement diagnostics. New-session warm-up dispatches due
attempts. Reopening retains the saved queues and pending attempts for the
next eligible world update. The [staggered attempt check](../../tests/npc_mission_attempt.cpp)
reopens between two deadlines and checks that the later event still waits for
its own due tick. The [Lua replay](../../tests/lua/scenarios/npc_attempt_dispatch.lua)
checks that an event handler can choose its own selector, skip the attempt or
select the second mission. Invalid selection and failed attempt handlers
preserve the live world and checkpoint.
Checked uptake supplies new named attempts.
[Warm-up and first-save evidence](../evidence/session-start-date.md#comparing-npc-attempts-during-warm-up).
ALL-file, bank-transfer and shutdown execution are described below.
[Active tracing](security.md#active-caught-publication) uses the same checked
operations with its own flow selection and admission.
[Native order](../evidence/npc-trace-publication.md#native-call-order),
[checked default/custom coverage](../../tests/npc_mission_attempt.py).

<a id="npc-file-attempts-and-bounce-evidence"></a>

### NPC attempt commands and bounce evidence

hacker-elite:missions.npc-attempt requires npc-mission-attempt-v1 and
behaviors-v1, null state_schema and exactly
`attempt(kind: integer, data: string) -> boolean`. Inputs are the captured head's
raw kind/data, independent of display text. Invocation-only hosts are trace(),
establish(), format(), file_completed(), transfer(), money_completed() and shutdown(). All
return nil except transfer(), which returns a settlement boolean. Each can run once.
They operate only on the captured investigator, mission and target. trace requires
a type-6 objective; format requires a file mission and known target bank;
file_completed uses the existing typed ALL consequence contract. Calls do not
grant Player authority or use a claim/reward publisher. true consumes the current
head after the command succeeds; false retains it explicitly. Either outcome
consumes the scheduled one-shot event. A retained head can be attempted by a later
named event. Module calls, repeated operations and later failures reject the whole
candidate. The budget is 1 MiB, 20000 instructions and 1024 host calls.
Retaining a head does not undo caught, file or money consequences. Publication prepares
their record authority from the phases that ran, independently of consumption.

The default runs trace() for kind 6. For kinds 1/2 with raw data exactly ALL it
dials the source location as stored, formats the owning computer's file bank
for kind 2, then invokes the selected file-completion consequence. Theft leaves
the source files intact. Named-file jobs and unhandled native kinds are no-ops
followed by consumption. Kind 7 runs establish(),
transfer(), then money_completed(), ignoring the settlement boolean. Kind 8 runs
establish(), then shutdown(). Its native consequence dispatch has no type-8 branch.
The no-op cases need no rank, route,
target bank or file objective. Custom commands may omit operations or retain the
head; they do not silently call the default after failure.

For kind 7, transfer() requires the captured typed AccountChangeObjective and a
known source account, matching the native caller's source assertion. It invokes
selected bank.transfer on the current candidate with the requested endpoints,
amount and real NPC identity. It never credits the source first or compares the
objective's historical balances. Transferred stages the returned balances and
paired receipts; refused returns false without settlement edits; unsupported
rejects the complete attempt. Existing account representations support owned,
additional Player and current-account alias endpoints. The NPC caller does not
admit Player robbery or invoke claim rewards.

money_completed() is restricted to that typed kind-7 head and shares the one
consequence-call limit with file_completed(). It composes selected missions.generate
money_transferred on the cumulative world/RNG. The default NPC chance runs before
account resolution. Refused settlement still reaches this consequence under the
default attempt policy. A custom command can inspect the boolean, omit settlement
or consequence, or retain the head. C++ does not force omitted game decisions.
The v1 export/feature remains unchanged; runtime v259 records the current hosts.
No provider, export, state schema or saved field is added; body 55 retains the
existing typed objective in NPC queues.
[Native mapping](../evidence/npc-trace-publication.md#npc-bank-transfer-attempts),
[default/custom saved checks](../../tests/npc_transfer_attempt.py).

shutdown() requires kind 8 and captures that head's raw data address, independently
of its display text, generic target and first link. It changes only the canonical
computer's running flag to false. It can run once, including for an already offline
computer. For this kind, establish() dials the literal data address, including
a saved modem number. The destination security and log bank belong to the
computer at that location. Lua chooses when to call either operation and can
omit either call or retain the queue head.
No file deletion, account removal, reward, news or investigation is inferred from
shutdown. Native SetIsRunning changes only the flag, and the consequence dispatcher
has no type-8 action.

Checked publication retains the canonical computer address and updates authentication's
captured world even when only running changed. It leaves the Player's current
connection in place. Later connection decisions observe the new flag through
selected world.authentication; the default returns offline. The existing Desktop
offline page presents this result. No UI Lua, catalog entry or new provider is added.
Body 56 stores this mission kind across owners; older bodies still reject it.
[Storage](sessions.md#saved-shutdown-missions),
[native mapping](../evidence/npc-trace-publication.md#npc-shutdown-attempts),
[default/custom saved UI checks](../../tests/npc_shutdown_attempt.py).

`hacker-elite:world.npc-connection` accepts `npc-connection-v1` or
`npc-connection-v2`. Both require `behaviors-v1`, a null state schema and exactly
`establish(rank: integer, target: string) -> nil`. The caller captures a real
population person, its known rank and a target computer. NPC mission attempts
and [selected campaign scenes](sessions.md#campaign-agent-actions) use the same
rule. The synchronous source
callbacks are borrowed through nested Internal Services creation. No UI task,
authentication grant or wall-clock timer is created. The operation protocol is
reset, zero or more hop requests, connect, optional evidence editing, disconnect,
reset. C++ validates these phases. The first reset replaces even unknown/old
Connection history with a known local-host route. The final reset follows a
disconnect and retains only that local host, trace zero and cursor zero.

All indices below are zero-based. Raw strings remain private gameplay inputs.

| Hosts | Scope |
| --- | --- |
| reset(); hop(address: string) | Routing initialization/final reset and known-host append. Duplicate addresses are ignored; at most 256 distinct hops. |
| route_count(); route_address(hop) | Current NPC route and bounded reads of literal hop addresses. |
| trace_speed(); connect(tracing: boolean); disconnect() | trace_speed reads the computer at the current destination while routing. Connect/disconnect compose the selected shared access-log writer using this actor's saved route/trace, then retain native remote-host/reset effects. |
| computer_count(); computer_text(index, key); computer_type(index); computer_running(index); computer_targetable(index); computer_compare(left, right) | Captured canonical computers, raw address/name/company keys, flags and raw-name comparison. Requested unknown targetability rejects. |
| company_count(); company_name(index); company_type(index); company_compare(left, right) | Canonical companies in captured insertion order and raw-name comparisons. |
| internal_services(company_index) -> integer | Routing only. Compose the selected fresh Internal Services factory and shared RNG, returning its appended computer index. No alternate/default factory on error. |
| location_count(); location(index); location_compare(left, right) | Complete canonical host cohort and raw-address comparisons, including non-computer locations. |
| random(minimum, maximum) | Inclusive int32 portable session RNG. Singleton draws consume the stream. |
| bank(route_hop) | Connected phase only, once. Select the known log bank of the computer at that hop for private visible editing. |
| count(); present(slot); date(slot); source(slot); owner(slot) | Selected bank extent and visible metadata. Null slots remain distinct from entries. |
| investigator(); matches(slot, source); different_source(slot, source) | Raw captured owner, a present owner/source match, or a present different-source entry. These queries do not recover or mutate evidence. |
| replace(slot, date, source, owner, type, suspicious); copy(slot, from, date, suspicious); clear(slot); set_data(slot, field, value) | Edit visible records within the selected extent. Original copies remain unchanged; no insertion, resize or second bank is permitted. Metadata obeys the shared log bounds. |
| file_access_text() | Existing English hacker-elite:access-log.file-access recipe through selected catalog authority. |

The default reconstructs native name-tree preorder from captured computer order.
Equal names go to the left. Each occurrence resolves to the first computer
with that name before the type-mask, running, targetability and owner checks.
Repeated names can give one eligible address several slots. If the first
match is ineligible, none of its occurrences enter the pool. Relay draws use
type mask 14 and exclude Government. The route still consumes rejected draws
for addresses already on the route or equal to the target.
An empty pool selects a native eligible company in tree order and composes the
existing Internal Services factory. Added computers affect subsequent draws.
The route rule divides rank by three, truncates toward zero and uses the result
as the first draw's bound. The first draw plus two is the relay count. A second
draw with bound equal to the first result plus one selects the cleanup source
and bank. At ranks zero through two both draws have bound zero and return −1.
The route has one relay and both cleanup lookups resolve to the local host.
The [native list mapping](../evidence/npc-trace-publication.md#low-rank-route-selection)
also covers signed inputs. The default scales portable draws for the relay count,
relay sites, fallback owners, cleanup segment and fallback log sources. Missing
required banks and exhausted relay searches reject the complete candidate,
including its private births, logs and RNG.

Runtime v477 adds `trace_action() -> integer` for `npc-connection-v2`. It reads
the current destination's captured action while routing. The bundled rule
starts a trace when that value is positive. Trace speed does not enter this
decision. The speed query and explicit trace flag on `connect` remain available
to both versions. The [paired log comparison](../evidence/npc-trace-publication.md#trace-action-during-npc-connection)
checks both speed and action through reopen.

Connection evidence uses the shared writer, including type 4/5/2 connect entries
and paired suspicion marking on disconnect. No clock advance occurs between
them. Cleanup scans physical visible slots for the investigator/source pair.
Ranks 2/3 replace matches with Unknown/type -1 markers. Ranks at least 4 clear
each visible match and copy the first surviving different-source entry, retaining
the matched date and clearing suspicion. With no such entry they draw a location
in address-tree preorder and write the native single-space owner/type-1 file-access
record. Originals, holes, order and unrelated metadata survive. Rank below 2
does not edit matching logs. The budget is 4 MiB, eight million instructions and
65536 host calls; native nontermination/assertion paths remain explicit failures.

File completion uses MissionGeneration::fileCompleted with the NPC's canonical
identity. Theft news precedes the NPC chance draw; deletion uses its distinct
chance/admission path. An admitted investigation resolves the first attached
link independently of the source and retains the new offer, any temporary
credentials and RNG. Formatting uses FileBank::format, retaining capacity and
the monotonic FileId counter. Destruction reports follow through
[ordered breach checks](security.md#all-deletion-news-candidates), separately
from this attempt. Whole-world publication adopts files, evidence,
Connection state, any new relay authority, news/offers and queue consumption
together, preserving borrowed owners. Success diagnostics appear only after
that publication and omit raw owners, credentials and log payloads.

Runtime v254 records the new selected commands and non-Player connect binding.
Base remains 0.1.0. The connection command adds no stored fields; body 55
separately adds captured ALL-deletion categories.
[Native ordering](../evidence/npc-trace-publication.md#file-attempts-and-establishconnection),
[independent route/evidence and saved default/custom file-page checks](../../tests/npc_file_attempt.py).

### Opening dispatch eligibility

The [opening scheduler](mission-scheduling.md#opening-registration) asks
`missions.npc-dispatch-opening` for
`seed_allowed(npc_world_known, person_count) -> boolean` when the dispatch event
is missing. The bundled rule accepts a prepared NPC world, including an empty
cohort. A replacement can decline a missing event using those facts. The rule
has no RNG or dispatch operations. Saved dispatch entries keep their dates and
queue positions.

### NPC mission dispatch candidates

`hacker-elite:missions.npc-dispatch` requires npc-mission-dispatch-v3 and
behaviors-v1, API 1/Lua 5.5 and null state_schema. It exports exactly:

```text
initialize(person_count: integer) -> nil
choose_agent() -> integer
choose_mission(now, notification_date: integer, investigator: string, rating: integer) -> nil
next_deadline(date: integer, initial: boolean) -> integer
```

[NpcMissionDispatchRule](../../src/game/npc_mission_dispatch.h) prepares private
investigator and assignment choices. The caller first chooses an investigator,
then passes that choice or a separately generated agent and the resulting RNG to
mission selection. This preserves native agent-before-board ordering and permits
the native factory to return a new agent without rerunning eligibility selection.
The exports evaluate selection and timing. The checked publisher below supplies
a synchronous assignment operation at the selected boundary, before later delay
draws. Direct candidate calls without that operation only record the choice.
Neither mode emits a successful tracing diagnostic before world publication.
[Canonical status and administrator consequences](records.md#selected-status-and-administrator-replacement)
use a separate owned candidate. They do not publish an NPC assignment or attempt.

`prepareNpcWorld` fills only a missing NPC domain with a known population. It runs
initialize in a fresh selected VM and validates the complete world before returning
an owned candidate. Full new-game preparation records [each Agent's bank code](financial-world.md#selected-per-person-financial-records)
when the financial record provider selects that capability. The export receives
the captured person count, including zero, and observes only:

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
NPC-domain initialization itself seeds no event. The later shared schedule
preparation owns the uptake phase described below.

choose_agent receives the complete captured actor cohort in creation order
through these hosts:

```text
person_count() -> integer
person_compare(a, b: integer) -> integer
person_targetable(index: integer) -> boolean
person_rating(index: integer) -> integer
person_status_known(index: integer) -> boolean
person_status(index: integer) -> integer
random(minimum, maximum: integer) -> integer
```

Indices are zero-based and bounded to the captured cohort, at most 513 actors.
The live adapter uses actorWorld.order, including Player, population and mailbox
entries. Player is untargetable in the standalone model, matching GeneratePlayer;
population and mailbox targetability come from their saved canonical owners.
Names are unique, nonempty UTF-8 without NUL and at most 127 bytes. Comparison
uses their raw bytes and returns -1/0/1. Runtime v474 accepts a captured
signed int32 Uplink rating in the selection cohort. Reading an unknown
rating fails. Untargetable actors need no rating query. Status is
optional signed int32; reading an unknown status fails rather than inventing zero.
The default sorts immutable indices by raw-name comparison, then reconstructs
the native creation-order tree using those numeric ranks. This retains native
preorder without exhausting host-call limits at 513 actors. It retains targetable
people with rating greater than zero and status zero. It selects an index by
scaling one 31-bit sample to the eligible count, including a singleton draw.
An eligible person can have any subclass and the handle is optional. Unknown
status on an otherwise eligible person fails explicitly. No eligible person returns -1,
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
assign(index: integer) -> nil
attempt(attempt_date: integer) -> nil
```

This context also supplies the existing extended numeric bindings and binary32
store. Offers have distinct nonzero uint32 IDs, nonzero uint32 dates, type and
difficulty 0..65535, minimum rating 0..65535 and, for type 6, a nonempty captured
hacker of at most 63 UTF-8 bytes. Other types have no hacker. The investigator
name is bounded to 127 bytes and rating to nonnegative int32. assign may be called
once and records one captured mission ID. If supplied, the synchronous C++
assignment operation runs there against the private world and returns its resulting
RNG. Subsequent random calls observe that state. attempt must then be called
exactly once with a nonzero uint32 date. Calling it before assignment, duplicating
either operation or returning an incomplete pair rejects. Returning explicit nil
without either operation is a valid no-assignment result. C++ checks identity and
bounds; eligibility, age, priority, operation order and delay are selected Lua policy.

The default scans board order, excluding type 0, excessive minimum rating and
self-target type-6 missions. The first eligible priority job wins without an age
check. It assigns that job before drawing an attempt date at notification_date
plus one or two hours. Otherwise
jobs whose date plus seven days is strictly before now are sorted by increasing
difficulty, retaining ties. Selection truncates native normal(N>>2,N>>1) toward
zero and clamps negative indices to zero. It assigns the selected mission, then
draws a one-to-four-hour delay from notification_date. Both delay branches
scale one 31-bit sample to the hour count after assignment. The conversion
divides the product of sample and bound by 2³¹, truncating toward zero. Even N=1
consumes the twelve normal draws. Overdue attempts keep their generated dates.
The native cadence returns the initial date or prior notification date plus
480 minutes.

Each export uses a fresh ContentSet activation; no Lua locals survive between
calls. Module-load, wrong-context, duplicate assignment, invalid result/date,
provider, budget and cancellation failures discard the candidate and retire its
owner without fallback. Caller fact errors reject before activation and leave a
healthy owner active. Error messages retain safe VM categories and selected
provider identity without raw names or private payloads. Logging configuration
cannot change the candidate or RNG. The provider budget is 4 MiB, eight million
instructions and 65536 host calls; maximum-cohort/offer checks cover tree and
stable insertion bounds. Retired v2 requirements reject. These binding changes
and checked uptake are recorded by runtime v252; base remains 0.1.0. No saved
field or catalog entry is added.
[Native scheduling](../evidence/access-log-tracing.md#investigator-selection-and-scheduling),
[selection checks](../../tests/npc_mission_dispatch.py).


### Checked NPC uptake

[prepareNpcMissionDispatch](../../src/game/npc_mission_dispatch.h) takes a private
world without an attached schedule and the event owner's remaining queue. The
selected [uptake flow](../../packs/hacker-elite/src/game/missions/npc_dispatch_flow.lua)
runs as `hacker-elite:missions.npc-dispatch-flow` with a null state schema and
one export, `run() -> nil`. It uses three checked operations:

- `host.prepare_investigator() -> nil` invokes the existing investigator selection.
- `host.choose_mission() -> boolean` requires a prepared investigator and reports
  whether the selected rule assigned an offer.
- `host.queue_attempt() -> nil` requires an assignment and requests an attempt
  with its selected date and investigator identity. Each assignment must
  request exactly one attempt.

Each operation is available at most once per run. The default prepares an
investigator and chooses a mission, then queues the attempt if assigned.
A replacement can skip uptake while the event handler schedules the next
notification. Invalid sequencing discards the whole candidate. The investigator
rule sees the complete canonical cohort before the board is read.

The shared [investigator resolution](../../packs/hacker-elite/src/game/missions/investigator_resolution.lua)
rule, `hacker-elite:missions.investigator-resolution`, requires
`investigator-resolution-v1` and exports stateless `run(has_selection: boolean) -> nil`.
It runs once after selection for scheduled uptake, LAN catch and campaign
random-person status changes. It must call exactly one of these hosts during
`run`:

- `use_selected()` uses the chosen population person regardless of Agent subclass.
  An empty selection, Player or a mailbox rejects this operation.
- `create_agent()` invokes the selected `world.person-factory` and retains its
  person, computers, records, accounts and RNG result. Required unknown history
  or unavailable birth resources reject the candidate.

The default uses the selected person and creates an Agent when selection
returns -1. A replacement can request a birth even with an eligible selection.
Selection and its RNG draws run once. A failed or incomplete resolution
discards the candidate, including any staged birth.

The selected mission moves from the board to the investigator's queue tail under
its existing ID. It retains captured objective facts, including a known empty or
omitted unknown trace receiver, without consulting the current generation provider.
This occurs before the selected
hacker-elite:missions.npc-assignment operation. That stateless behavior
requires npc-mission-assignment-v1 and behaviors-v1, and exports exactly
`assign(payment, status: integer) -> nil`. Its invocation-only hosts are:

```text
account_count() -> integer
pay(amount: integer, description_key: string) -> nil
links() -> nil
codes() -> nil
random(minimum, maximum: integer) -> integer
```

account_count requires captured financial history for this person. pay accepts
one signed-int32 change and an authorized catalog recipe. It resolves the saved
current-account index, requires that person's owned account, adds with int32
wrapping and appends an independent visible/original raw type-1 log. The log has
the current date, source unknown, raw person name, suspicion zero and the rendered
historical description in data1; data2/data3 stay null. It changes no Player money,
credit, fine or account selector. Empty account lists are known absence, not
unknown financial history. links and codes each accept one request for the
captured mission's grants. Links prepend only new addresses and reveal every
referenced location. Codes use the shared native account-key replacement mechanism
and NPC storage bounds. Scripts cannot substitute a different recipient or mission.

The default pays half with division toward zero for status 1, or the full signed
payment for status 2, only when an account exists. It uses the existing
hacker-elite:mail.payment.description recipe, then grants links and codes
in that order. Custom rules may change/omit the advance or grants and draw RNG.
Those draws precede the dispatch provider's later attempt-delay draw. Module
calls, duplicate operations, foreign/unknown accounts, full logs/queues, malformed
codes, late errors, limits and cancellation reject the whole candidate. The
assignment budget is 1 MiB, 20000 instructions and 1024 host calls.

A later `npc-attempt` resolves the current queue head by the saved investigator
name.
The [Lua event handler](../../packs/hacker-elite/src/game/missions/npc_dispatch_event.lua)
runs as `hacker-elite:events.npc-dispatch`. Its owning declaration registers
`"event_effect": "npc-dispatch"`, which replacement handlers inherit. Packs
can register the same effect for their own stateless events. The recurrence
retains the queued event's owner and name.

Handlers declaring `pack-npc-dispatch-effects-v1`, `npc-mission-dispatch-v3` and
`pack-event-cadence-v1` can call `host.select_npc_dispatch(rule)` once.
The rule follows the [event cadence namespace rules](sessions.md#recurring-cadence).
The selected stateless provider supplies investigator and mission selection to
the uptake flow. The host operation reports whether it assigned a mission.
After an assignment, handlers declaring `pack-npc-dispatch-attempt-v1`
call `host.queue_npc_attempt(event)` exactly once. The name follows the same
namespace rules as the uptake rule and must register `"event_effect": "npc-attempt"`.
The host supplies the assigned investigator's name and the prepared deadline.
The target handler must accept the investigator payload before insertion.
Older handlers call `host.queue_npc_dispatch_attempt()` to queue the original
`hacker-elite:npc-attempt` event. Every prepared dispatch then calls
`host.complete_npc_dispatch()`, including when no offer is assigned.

The bundled handler selects `missions.npc-dispatch`, queues `npc-attempt`,
and uses `host.event_deadline(rule)` to requeue from the prior notification date.
The live scheduler identifies uptake by pack and event name. The dispatch
binding records the consumed event sequence and the deadline actually queued
on its completed observation.
Legacy handlers can use `host.prepare_npc_dispatch()` with
`npc-dispatch-effects-v1`, the combined `host.dispatch_npc_mission()` with
`host.npc_dispatch_deadline(date)`, or the original event's `host.apply()`
and `host.next_deadline()`. Starting in runtime v1253, these callbacks share
one lazy rule selection per dispatch from the stateless
[compatibility policy](../../packs/hacker-elite/src/game/missions/npc_dispatch_compatibility.lua).
It requires `npc-dispatch-rule-selector-v1` and exports `select() -> nil`.
Call `host.bind(rule)` once with a bare name in Hacker Elite or a qualified
name in Hacker Elite or the selector provider's pack. The bundled selector
binds `missions.npc-dispatch`. Each callback in a batch sees the board,
assignments and payments left by earlier callbacks.
Starting in runtime v1273, the immediate operations run the
[legacy NPC dispatch flow](../../packs/hacker-elite/src/game/missions/npc_dispatch_legacy_flow.lua).
It requires `legacy-npc-dispatch-flow-v1` and exports stateless `run() -> nil`.
It uses the bundled handler's assignment, attempt and completion sequence.
An incomplete dispatch rejects the world update before recurrence.
The [windowed opening replay](../evidence/session-start-date.md#npc-handoffs-around-registration)
checks nine live selections and deadlines before and after registration.
The shared dispatcher retains strict due boundaries and its bounded two passes.
Opening seeds a missing phase after the daily fine check and before expiry. The
default uses now for a new world and now plus eight hours for restored unknown
scheduling history. This restored delay is explicit standalone migration policy.
Known phases skip deadline activation, including under a failing replacement.

GameSession publishes board/queues, advances, grants, visibility, births, authority,
RNG and scheduling under one complete-world/access/security guard. Existing borrowed
host/computer/person/NPC owners keep their addresses. Stale commands, later event
failure, cancellation or failed Desktop preflight publish none of these effects.
Committed tracing records report IDs, operation counts, selected providers and
scheduled/actual dates without names, credentials or log data.
[Live default/custom and saved checks](../../tests/npc_mission_uptake.py) also
compare uninterrupted worlds with a process restart across three uptake boundaries.
They retain world/RNG/schedule/event order and display the resulting default/custom
balances through the [account overview](banking.md#account-overview). A catalog-only selection changes
its balance label without changing the captured world. This bounded advance
acceptance uses action 1. The staggered two-offer check reopens between dispatches
and retains both assignments, their separate advances and both named attempt
deadlines. A scheduled uptake of an authored record offer retains its ID and
typed objective in the NPC queue, with the advance and named attempt preserved
on reopen. Generated academic, Social Security and criminal-record offers stay
on the board at exactly seven days and move to the NPC queue on the next
dispatch. Reopening preserves the offer ID, objective and named attempt.
The default attempt consumes the queued offer after its deadline without
editing the record or paying out. The [combined Desktop journey](../evidence/access-log-tracing.md#combined-diagnostic-journey)
also composes actual bounces, deletion, admission, uptake and named attempts.
A custom dispatch selects a lower-ranked investigator excluded by native status
eligibility, changing recovery and attribution under the default trace rule.
Post-assignment reload retains that investigator and attempt under a failing
dispatch producer. Default/custom worlds agree across saved boundaries and
logging modes. Remaining mission families stay in the [mission plan](../MISSIONS_PLAN.md).
