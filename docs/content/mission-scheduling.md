# Mission scheduling and housekeeping

The saved world schedule orders recurring offer generation, expiry and other
world events. See [generation](mission-generation.md) for offer rules and
[fine dispatch](fines-and-investigations.md#known-daily-phase-dispatch) for the
separate daily due-check phase.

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
below `next_sequence`. The save format accepts up to 260 entries, including
retained [campaign scenes](sessions.md#campaign-scene-queue). The selected
[reservation behavior](../../packs/hacker-elite/src/game/world/scheduler_reservations.lua)
`hacker-elite:world.scheduler-reservations` exports `reserve() -> nil`
with a null state schema. With `world-scheduler-capacity-v1`, it calls
`host.ordinary_capacity(entries)` exactly once with a nonnegative integer.
Each `host.reserve_event(packId, eventName)` adds one slot for a distinct
stateless event ID. The ordinary allowance plus the reservations must fit
within 260. A retained campaign scene can claim its reservation even when its
handler is absent. The bundled rule declares 256 ordinary entries and
reserves the recent-hack check, membership fee, company growth and campaign
scene. Older reservation providers retain the 256 ordinary entries and may
declare up to four reservations. Only the first occurrence of each reserved
identity counts against its reservation.

The decoder and detached queue enforce structural limits, including the hard
capacity. The session record adapter converts older typed rows before the
opening candidate binds Lua policies. It preserves deadlines, sequences and
row order, and publishes the upgraded queue only after every row converts.
Read-only save inspection retains the original typed rows and validates them
with the legacy record codec. Live insertion validates named pack events and
their payloads before selecting a position. The stateless
[queue policy selector](../../packs/hacker-elite/src/game/world/queue_policy_selector.lua)
requires `queue-policy-selection-v1` and exports `select() -> nil`. It calls
`host.bind(policy)` once with a bare Hacker Elite behavior ID or a qualified
ID in Hacker Elite or the selector provider's pack. This choice applies
whenever a queue binds to an active content selection, including opening,
restore, and dispatch from an unbound queue.

The default selects the
[bundled queue policy](../../packs/hacker-elite/src/game/world/queue_policy.lua)
`hacker-elite:world.queue-policy`, which still supports direct replacements.
The selected policy requires `world-queue-policy-v1` and exports
stateless `select() -> nil`. It calls `host.bind(reservations, activeInsertion,
retainedInsertion)` once. Bare behavior IDs use the selector target's pack.
Qualified IDs can use that pack or the selected provider's pack. The host
resolves each rule through the active content selection and rejects invalid
contracts or a queue that exceeds the selected capacity. A failed selection
leaves the previous binding and queue intact. Reopening selects policies again
and preserves saved payloads, dates and insertion sequences. The recent-hack check
requires known canonical computers. The membership fee requires known actor
and financial domains and mail. Growth requires known company stock histories.
A complete queue has at least one interest event. Separate reset events retain
their own dates and insertion sequences.
Generation requires known company and board facts. Expiry requires a
known board. Generation and expiry can each have multiple pending events.
Queued events carry a pack owner and event name. Session validation uses
these IDs to check references. The [save reader](sessions.md#stateless-pack-events)
converts historical typed rows before they enter the queue.

New entries in prepared queues use the selected
[insertion behavior](../../packs/hacker-elite/src/game/world/scheduler_insertion.lua)
`hacker-elite:world.scheduler-insertion`. It has a null state schema and exports
`position(date: integer, count: integer) -> integer`. Return a one-based
insertion position from 1 through `count + 1`. Read existing dates with
`host.queued_date(index)`. `host.queued_first_on_tie(index)` reports whether
that row has a lower insertion sequence than the incoming entry.
The default places the new entry before the first later date and breaks
ties by insertion sequence. C++ checks the position and the queue's date
bound before publishing the entry or consuming a sequence.

The default [fast clock](sessions.md#session-clock) can shift the head one
second in place.
A subsequent insertion leaves existing rows in their original order. A new
event at the old deadline can precede the shifted row, while the older tied
event remains behind it. The scheduler detaches only the strictly due prefix,
so the shifted row can hold back that older event. Validation allows a row
to be at most one second earlier than the latest date preceding it.
Known queues restore exactly, including overdue events and insertion identities.
The prepared queue uses the active selection for future insertions.
Their wire `loan_interest_next` is null. The decoder derives the C++
`loanInterestNext` view from the first pending interest event in queue order,
including when the clock has shifted the head. With `world_schedule` null,
`loan_interest_next` retains its body-9/10 nonzero form for unprepared worlds
and tools. Bodies 1..10 decode without creating a queue, invoking Lua, advancing
time or writing storage.

### Opening registration

New sessions run the selected stateless
`hacker-elite:session.opening-schedule.prepare(campaign_available: boolean) -> nil`
with `opening-schedule-flow-v1`. The bundled flow calls
`prepare_interest_deadline()` and then `prepare_notifications()`. When mounted
resources support a fresh campaign, it then calls
`prepare_campaign(initializer)` to seed and admit the
[opening scenes](sessions.md#opening-campaign-state).
Flows declaring `opening-authored-events-flow-v1` then call
`seed_authored_opening_events()` to run the
[selected pack seeders](sessions.md#opening-stateless-events).
After an older flow returns from `prepare`, the stateless
[`hacker-elite:session.legacy-authored-opening`](../../packs/hacker-elite/src/game/session/legacy_authored_opening.lua)
provider runs the same step. It requires `legacy-authored-opening-v1` and
exports `run() -> nil`.
Each available step runs once on the private candidate. A missing, repeated
or out-of-order step rejects the opening. Restoring a save bypasses this flow
and applies the existing queue upgrade rules.

Creation and restore resolve the stateless
[registration selector](../../packs/hacker-elite/src/game/world/schedule_selector.lua)
before preparing the candidate queue. It requires `opening-schedule-selection-v1`
and exports `select() -> nil`. Call `host.bind(registration)` once with a bare
Hacker Elite behavior ID or a qualified ID in Hacker Elite or the selector
provider's pack. The default binds
[`hacker-elite:world.schedule`](../../packs/hacker-elite/src/game/world/schedule.lua),
which still supports direct replacements. The bound stateless provider
exports `prepare() -> nil`. It requests missing recurring events in insertion
order. A replacement can change ties or omit optional registrations. Existing
entries keep their dates and identities, including multiple entries of one kind.
Queue insertion, reservations and due dispatch use pack and event names.

For schedules older than `world-schedule-stateless-v9`, the stateless
[opening compatibility selector](../../packs/hacker-elite/src/game/world/opening_compatibility.lua)
`hacker-elite:world.opening-compatibility` exports `select() -> nil`.
It reads the selected schedule's declarations through
`host.has_feature(feature)` and calls `host.allow_named(event)` once for
each legacy event that uses named seeding. Other legacy events use
`host.register`. Unknown or duplicate selections reject preparation.
The host checks queue membership, eligibility, deadlines and insertion
identities for both routes.

Starting in runtime v1281, the stateless
[legacy eligibility flow](../../packs/hacker-elite/src/game/world/legacy_opening_eligibility.lua)
requires `legacy-opening-eligibility-v1` and exports `run() -> nil`.
It reads saved queue presence with `host.queued(event)` and allows missing
events through `host.allow(event)`. `host.fact(name)` exposes the booleans
`growth-facts-known`, `growth-seed-allowed`, `company-world`, `npc-world`,
`fine-phase-unknown`, and `membership-data`. The host rejects unknown or
duplicate allowances, queued events, reinitializing a known fine phase,
and membership registration with incomplete data. Schedules still choose
which eligible events to register and in what order.

When an older schedule queries `host.deadline` or registers without a date,
the [legacy deadline selector](../../packs/hacker-elite/src/game/world/legacy_opening_deadline.lua)
`hacker-elite:world.legacy-opening-deadline` supplies
`deadline(event, initial) -> integer`. It calls
`host.event_deadline(rule, initial)` for the shared cadence contract or
`host.event_initial_date(rule, initial)` to initialize the fine phase.
Rule names resolve in Hacker Elite or the selected deadline provider's pack.
`host.date()` supplies the opening date, and `host.interest_deadline()`
returns the prepared interest date. The bundled selector requests the
initial calendar cadence for recent hacks and membership fees even on
restore. Zero disables a missing fine phase. C++ rejects changes to the
prepared interest date and invalid deadlines.

The [opening capability policy](../../packs/hacker-elite/src/game/world/opening_capabilities.lua)
exports a stateless `run() -> nil` and requires `opening-host-capabilities-v1`.
It reads the selected schedule provider's declarations through
`host.has_feature(name)` and chooses capabilities with `host.enable(name)`.
The host validates each name, rejects duplicate or incompatible choices,
and supplies operations with their established signatures. The bundled
policy maps the historical schedule versions to the capabilities below.
When the policy omits stateless event seeding, the legacy adapter retains
registration for events that would otherwise use the named path.

The bundled schedule declares `world-schedule-stateless-v11`. It inherits the
registered event operations from `world-schedule-stateless-v9`, including
`host.missing(kind)`, `host.fact(name)`, `host.date()`,
`host.seed_event(name, payload, date)`, the cadence queries and the prepared
interest deadline described below. Registered event handlers define which
identities can be seeded. Lua decides which to seed using the available world
facts. The [pack scheduler](../../src/game/pack_simulation.cpp) resolves named
handlers, rejects duplicate requests and invokes cadence providers. The game
supplies world facts, calendar conversion and session-specific seed checks
before validating the candidate for publication.

After checking the event identity, duplicates and positive uint32 dates,
`seed_event` invokes the stateless
[`world.opening-event-admission`](../../packs/hacker-elite/src/game/world/opening_event_admission.lua)
rule for named events outside the mission-due phase. It requires
`opening-event-admission-v1` and exports
`run(owner, name, payload, deadline, opening_date) -> nil`. Raise an error to
reject the request before it enters the candidate queue. The bundled rule
requires complete membership facts via `host.require_membership_data()` and
keeps loan interest at `host.prepared_interest_deadline()` with an empty
payload. Other events must start on or after the opening date. The rule runs
only when seeding a new event and leaves saved deadlines intact on restore.

`host.missing(kind)` checks whether a recognized event is absent and has yet to
be requested. `host.fact(name)` supplies the booleans `company-world`,
`npc-world`, `fine-phase-unknown` and `new-world`. Either
saved setting of the mission due phase makes `fine-phase-unknown` false.

In v10, the schedule reads `host.mission_due_phase()` as `unknown`, `disabled`
or `enabled`. When the event is missing and the phase is unknown, Lua queries
the selected [initializer](fines-and-investigations.md#daily-phase-initialization-and-diagnostics)
and submits `host.initialize_mission_due_phase(enabled, date)`. The host checks
that an enabled phase has a positive uint32 deadline and a disabled phase has
zero. It rejects repeated requests and attempts to replace a known phase.
V10 and later require this operation for `mission-due-check`. Older schedules
can still submit it through `seed_event`.

V11 schedules complete the private queue with three calls. First,
`host.apply_recurring_events()` applies the staged requests in call order and
closes registration. Then `host.admit_campaign_scenes()` reconciles retained
and runnable scene entries against the selected admission rule. Finally,
`host.prepare_pack_simulations()` validates the resulting queue and prepares
each selected stateful simulation. The host rejects omitted, repeated and
out-of-order steps. If any step fails, the entire candidate is discarded.
Earlier schedule contracts hand the staged requests to
[`hacker-elite:world.legacy-opening-completion`](../../packs/hacker-elite/src/game/world/legacy_opening_completion.lua).
The stateless provider requires `legacy-opening-completion-v1` and exports
`run() -> nil`. The bundled provider and V11 schedule invoke the same Lua
completion module with the same checked operations.

When staged requests exist, both completion paths invoke
[`world.opening-queue-application`](../../packs/hacker-elite/src/game/world/opening_queue_application.lua).
The stateless rule requires `opening-queue-application-v1` and exports
`run(count: integer, needs_deadlines: boolean) -> nil`. The bundled rule calls
`host.apply_request(index)` in one-based registration order when the dates are
prepared. For requests missing dates it calls `host.apply_legacy_requests()`
once to run the legacy request flow below. A provider also declaring
`opening-queue-application-v2` can apply requests with prepared dates in any
order. This assigns insertion sequences in the chosen order and leaves the
requested dates intact. Legacy application and v1-only providers require
registration order. The host rejects duplicate and missing applications before
publishing the queue.

`world-schedule-seed-selection-v1` adds
`host.company_growth_seed_allowed(rule)`. Bare names resolve in Hacker
Elite. Qualified names may use Hacker Elite or the selected schedule
provider's pack. The host checks the [company growth rule](world.md#monthly-company-growth)
and supplies the company and stock-history counts. The bundled schedule
queries `world.company-growth` only when the event is missing.

`world-schedule-seed-selection-v2` includes the company-growth operation and
adds `host.membership_fee_seed_allowed(rule)` with the same rule namespace.
The bundled schedule queries `world.membership-fee-opening` for a missing
[fee event](financial-world.md#monthly-membership-fee).
`world-schedule-seed-selection-v3` adds `host.recent_hack_seed_allowed(rule)`
with the same namespace rules. The bundled schedule selects
`world.recent-hacks-opening` only when the
[recent-hack event](security.md#scheduled-recent-hack-updates) is missing.
`world-schedule-seed-selection-v4` adds
`host.mission_generation_seed_allowed(rule)` for missing
[mission-generation events](mission-generation.md#scheduled-offer-admission).
`world-schedule-seed-selection-v5` adds `host.npc_dispatch_seed_allowed(rule)`
for missing [NPC dispatch events](npc.md#opening-dispatch-eligibility).

Earlier schedules can still read the `growth-seed-allowed` and
`membership-data` facts.

The [opening event definitions](../../packs/hacker-elite/src/game/world/opening_events.lua)
supply event order, the first named-registration version, and cadence choices
to the bundled named schedule and legacy compatibility policies. Named
registration uses the selected security-reset policy. Legacy registration
uses the default reset rule ID.

`world.opening-event-inventory` requires
`opening-event-inventory-v1` and declares each name once through
`host.declare(name)` in a stateless `run() -> nil` export. Each name must resolve
to a registered stateless handler in the base event namespace. The named
selection and eligibility policies can query `host.declared(name)`. Omitting a
name removes it from the legacy registration API and leaves saved events intact.

Earlier providers declaring `world-schedule-facts-v1` use the same fact names
alongside this inventory. Older providers use
`host.available(kind)`, which combines absence with the original eligibility
checks. Both registration paths stage their requests in call order.

Providers declaring `world-schedule-deadlines-v1` get `host.date()`.
For event kinds still using legacy registration, `host.deadline(kind, initial)`
queries the selected cadence rule at the opening date with the supplied phase
flag. Submit the chosen date with `host.register(kind, date)`. Use a positive
32-bit unsigned date, or zero for `mission-due-check` to persist a disabled
phase. The `loan-interest` date must match its prepared deadline.

Older providers use `host.register(kind)`. The
[legacy request flow](../../packs/hacker-elite/src/game/world/legacy_opening_requests.lua)
runs after registration and requires `legacy-opening-requests-v1` with a
stateless `run(count) -> nil` export. It calls `host.resolve_deadline(index)`
once for each one-based request, using the selected legacy deadline rule.
It calls `host.apply_request(index)` in registration order after resolving
each date. The bundled flow resolves and applies each request before moving
to the next. A replacement may resolve dates in a different order.
The host rejects missing or out-of-order applications.

Both registration interfaces reject unknown or repeated events,
missing state required by a deadline operation and attempts to reset a known
fine phase. Registration order determines insertion order on the private queue.
Cancellation, a failed provider or a queue without interest discards the candidate.

Providers declaring `world-schedule-stateless-v1` can also seed a missing
stateless event. `host.event_deadline(behavior, initial)` invokes the
selected behavior's `next_deadline(date, initial)` using the opening date,
with no effect bindings. Both `host.event_deadline` and `host.event_initial_date`
accept a bare base-pack behavior name or a `pack-id:behavior` from the base pack
or the selected schedule provider's pack. A cadence must return a nonzero
uint32 date. An initial deadline may equal the opening date with the
two-argument signature. A later or calendar deadline must advance.
`host.seed_event(name, payload, date)` stages the named event for a positive
date at or after opening. A bare name refers to `hacker-elite`. Both
`host.missing` and `host.seed_event` accept `pack-id:event-name` for the base
pack or the pack providing the selected schedule. The two spellings of a
base event share the same identity. An authored event with a matching local
name has its own identity. The host validates the selected handlers and
payloads before publication and preserves requested insertion order.
The historical `world-schedule-stateless-v1` contract exposed company growth
and membership fees. The `world-schedule-stateless-v2` contract adds offer expiry.
The `world-schedule-stateless-v3` contract adds mission generation, which
requires company data. The `world-schedule-stateless-v4` contract adds security
reset. The `world-schedule-stateless-v5` contract adds NPC mission dispatch,
which requires NPC world data. The `world-schedule-stateless-v6` contract
adds `host.event_initial_date(behavior, initial)` to query the selected
`initialize(date, initial)` for the fine-check phase. Seeding
`mission-due-check` with an empty payload and zero records a disabled phase.
A positive uint32 date records an active phase and queues the check, even if
the date is overdue. A known phase cannot be seeded again.
The `world-schedule-stateless-v7` contract adds recent-hack checks and supports
`next_deadline(date, year, month, day, initial)` through `host.event_deadline`.
Calendar rules can convert fields with `host.date(year, month, day, hour,
minute, second)` during the deadline call and must return a later date.
The `world-schedule-stateless-v8` contract exposes the prepared interest
date as `host.interest_deadline()`. The schedule seeds `loan-interest` with
an empty payload and that exact date, including when overdue. Providers
with legacy event kinds can still use `host.register` for those events.
The complete named-seed contracts use `host.seed_event` for all built-in
kinds. A provider can declare v9 on its own. Preceding versions use the
incremental feature chain and retain their historical eligibility checks.

The default order follows [native notification registration](../evidence/proxy-disable.md#saved-breach-recurrence)
and uses the nine names in the Lua source. Registration reuses the
[prepared interest deadline](banking.md#persisted-loan-interest-schedule)
even when overdue. Missing generation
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

[Pack opening seeders](sessions.md#opening-stateless-events) can append
their own events during new-world preparation.

### Handler registration

The selected pack supplies handlers through the
[stateless event contract](sessions.md#stateless-pack-events).
These handlers can deliver [catalog-backed inbox notices](sessions.md#event-inbox-notices).
An event's saved owner and name select its `events.<name>` behavior through
the active content selection. The game supplies checked operations for
built-in event payloads and publishes their effects with the updated queue.
The owning declaration identifies [events requiring a prepared capture](sessions.md#stateless-pack-events)
so generic script scheduling can reject them without classifying game events.

`hacker-elite:world.event-handlers` remains a valid replacement target for
older pack manifests. The engine no longer activates that registry. Packs
can replace an event's handler or the rule it invokes through the manifest.

### Dispatch

After the strict world gate, the selected
[`hacker-elite:world.disconnected-admission`](../../packs/hacker-elite/src/game/world/sweep.lua)
answers whether to enter the disconnected sweep. Runtime v1085 calls
`admit_tick(activity, due_events, snapshot_requested, candidate_present, schedule_available, recipient_state_available, recipient_queue_nonempty, recipient_rules_active) -> boolean`.
`due_events` uses the strictly due prefix of the captured schedule. The default
admits for activity, due events, a snapshot request, an existing candidate, an
unavailable schedule or recipient work. Recipient work is a nonempty queue,
missing recipient state or inactive rules. The host rejects a decision that
would drop required work.

Earlier providers can expose
`admit_facts(activity, mail, due_events, snapshot_requested, candidate_present, schedule_available)`
or `admit(activity, mail, due_events, full_preparation)`. Both receive combined
recipient eligibility as `mail`. The four-argument export also receives snapshot,
candidate and missing-schedule eligibility combined as `full_preparation`.

An admitted tick invokes the
[disconnected sweep selector](../../packs/hacker-elite/src/game/world/disconnected_sweep_selector.lua).
It requires `disconnected-sweep-selection-v1`, declares no state schema and
exports `select() -> nil`. Call `host.bind(rule)` once with a bare Hacker Elite
behavior ID or a qualified ID in Hacker Elite or the selector provider's pack.
The selected behavior must be stateless and export `sweep() -> nil`.
An invalid selection rejects the tick before sweep operations start.

The bundled selector chooses
[`hacker-elite:world.disconnected-sweep`](../../packs/hacker-elite/src/game/world/sweep.lua).
The selected rule runs through the
[opening sweep's phase API](sessions.md#session-starting-date-and-world-warm-up).
After computer activity, the sweep reads `host.recipient_state_available()`,
`host.recipient_queue_nonempty()` and `host.recipient_rules_active()` from the
current candidate, or the live snapshot if no candidate exists. It uses the
same recipient decision as admission. The sweep requests `host.dispatch_due_events()`
for a requested snapshot, existing private candidate, unavailable schedule,
strictly due event or remaining recipient work. Earlier providers can still
read `host.has_recipient_mail()` and `host.dispatch_needs_candidate()` for combined
facts. The host validates recipient delivery, rejects omitted required dispatch
and checks duplicate requests. An unconditional dispatch request leaves the
progress-only path intact when there is no work.

An idle tick can publish the clock cursor without copying the world whether
admission skips the sweep or the sweep skips dispatch. RNG-only ticks retain
the same lightweight publication path. Inline and worker ticks use the
same providers.

The owner thread checks that a due, disconnected session has computer
activity, a due event or pending mail and can use isolated instances of the
bundled gameplay rules. It asks the selected
[`hacker-elite:world-worker-eligibility`](../../packs/hacker-elite/src/app/world_worker_eligibility.lua)
view whether to submit a job.
`eligible(speed, due_event, recipient_mail, computer_activity)` returns a
boolean. The bundled view admits Very Fast ticks with due events or mail.
A replacement may also admit activity-only work or select another running
speed without changing gameplay identity. A false result uses inline
evaluation. A policy error rejects that attempt and retires background
evaluation for the current update owner.

C++ captures the admitted state's speed and identity. A pause, speed change,
connection or retired session releases the clock hold and prevents a stale
worker result from publishing. Snapshot isolation and publication checks apply
to every placement decision.

An ordered connected tick asks the retained
[`hacker-elite:world.connected-admission`](../../packs/hacker-elite/src/game/world/connected_admission.lua)
behavior to admit preparation. Runtime v1081 prefers
`admit_facts(activity, monitor, actor_world_available) -> boolean`. The rule
can query `host.recipient_queue_nonempty()` during this callback. The host
reads the current queue lazily and reuses the result for admission and its validation.
The bundled rule admits activity or LAN monitoring immediately. Otherwise it
queries mail only when actor state is available. A replacement can request
preparation with all facts false.

Earlier providers can export `admit(activity, monitor, mail_only) -> boolean`.
For that signature, `mail_only` is true only for queued recipient mail in a
known actor world when activity and monitoring are both absent. The selected
security timer still decides whether the tick is due. The host rejects a
declined preparation when a due tick has required work.

An admitted, due tick invokes
[`hacker-elite:world.connected-preparation`](../../packs/hacker-elite/src/game/world/connected_preparation.lua)
through `prepare(activity_due: boolean) -> nil`. It runs
`host.computer_activity()` once when the host supplies that operation. Runtime
v1080 exposes `host.connected()`, `host.actor_world_available()` and
`host.recipient_queue_nonempty()` independently. The bundled Lua provider
checks the connection first, then actor-world availability and the queue.
Actor-world and queue reads require prior activity when activity is supplied.
The queue fact includes both actor inboxes and legacy pending submissions.
Earlier providers can use `host.has_recipient_mail()` for the combined check.

`host.deliver_recipient_mail()` captures recipient order on the private
candidate and runs the [pre-Player sweep](mail.md#canonical-employer-routing).
The host checks the activity and recipient prerequisites, rejects an omitted
required order, and skips the Player security step if activity disconnected
the route.
The [post-Player sweep](mail.md#canonical-employer-routing) reads the current
recipient facts and uses the same checked due-event queue operation as a
disconnected tick.

Opening and live dispatch resolve the stateless
[dispatch update selector](../../packs/hacker-elite/src/game/world/dispatch_update_selector.lua)
before detaching the queue. It requires `dispatch-update-selection-v1`
and exports `select() -> nil`. Call `host.bind(rule)` once with a bare Hacker
Elite behavior ID or a qualified ID in Hacker Elite or the selector provider's
pack. The default binds `hacker-elite:world.dispatch-update`, which still
accepts direct replacements.

The [dispatch update](../../packs/hacker-elite/src/game/world/dispatch_update.lua)
`hacker-elite:world.dispatch-update` requires `world-dispatch-update-v1`
and exports stateless `run() -> nil`. A provider with
`world-dispatch-cutoff-v1` can read the captured date using
`host.dispatch_date()` and call `host.dispatch_due_before(selector, cutoff)`.
Only the prefix with deadlines strictly before the selected cutoff runs.
The cutoff must be between zero and the captured date, inclusive. A smaller
cutoff can defer work without changing pending dates or sequence identities.
Both passes use the same cutoff. Dispatched events still see the actual
processing date. The bundled update uses the captured date as its cutoff.

`host.dispatch_due(selector)` retains the captured-date behavior for
existing providers. Call exactly one dispatch operation per update.
Both operations return whether a due prefix ran.
`host.is_terminal()` reads whether the current candidate has a terminal
report. After dispatch, the update can call `host.apply_speed(rule)` once.
Bare child behavior names resolve in Hacker Elite. Qualified names can also
refer to the selected update provider's pack.

The [pack scheduler](../../src/game/pack_simulation.cpp) uses the
[engine queue operation](../../src/engine/event_queue.h) to detach each
complete prefix for the chosen cutoff before invoking its callbacks.
Session security supplies the event callback and owns game effects and
publication. For a nonempty batch, the selected
[ordering behavior](../../packs/hacker-elite/src/game/world/scheduler_order.lua)
exports `order(count: integer) -> nil` with a null state schema. The provider
can read `host.event_key(index)` as an `owner:name` string and
`host.event_deadline(index)` as an integer date.
A provider declaring `world-scheduler-dispatch-v1` calls
`host.dispatch_event(index)` exactly once for every one-based index in the
batch. Each call executes the event against the private world candidate.
The bundled behavior visits the detached queue order, including equal-date
insertion order and a head shifted in place by the fast clock. The
[engine](../../src/engine/queue_order.cpp) rejects out-of-range or repeated
indexes at the call and checks completeness when the behavior returns. The
ordering flow preserves native host failure categories, including invalid
indices in metadata queries. A failed handler or malformed sequence discards
every staged effect and queue change from the update.

Older ordering providers call `host.append_event(index)`. The engine checks
their full permutation before executing the selected sequence.

For a nonempty due prefix, the [engine](../../src/engine/queue_flow.cpp)
activates the [dispatch selector](../../packs/hacker-elite/src/game/world/dispatch_policy.lua)
`hacker-elite:world.dispatch-policy`. The selector requires
`world-dispatch-policy-v1`, exports stateless `select() -> nil`, and calls
`host.bind(flow, order, pass)` once. Bare behavior names resolve in the
selector target's pack. Qualified names can also refer to the selected
selector provider's pack.

The selected flow exports stateless `run() -> nil`. It calls
`host.dispatch_batch()` for the first batch and can call
`host.follow_up_requested()` after it. The bound pass rule exports stateless
`second_pass(before, after) -> boolean`. The counts are taken immediately
after detaching the batch and after its callbacks. The bundled selector
binds `world.scheduler-flow`, `world.scheduler-order` and
[`world.scheduler-pass`](../../packs/hacker-elite/src/game/world/scheduler_pass.lua).
The bundled flow requests at most one follow-up batch, and only when the counts differ, matching
[EventScheduler::Update](../evidence/ordinary-missions.md).

With `world-scheduler-flow-rules-v1`, a flow can instead choose targets per
call with `host.dispatch_ordered_batch(order_rule)` and
`host.should_dispatch_follow_up(pass_rule)`. A bare name resolves in the
flow target's pack. A qualified name can also refer to the selected flow
provider's pack. A replacement flow can defer freshly due events or
dispatch the next batch directly.

With `world-scheduler-repeat-v1`, either dispatch operation returns a Boolean
indicating whether it found due events. The flow may dispatch further batches
within its host-call budget and consult the pass rule once after each call.
Each call detaches the next strict due prefix before running its callbacks.
Older flows receive `nil` from dispatch, can dispatch at most two batches,
and can consult the pass rule only once after the first batch. An empty
initial prefix skips the selector and flow. Invalid operations and failed
callbacks discard the entire update, including completed batches. The batch
flow and dispatch update expose host operations only during `run()`. They
preserve host failure categories and report script failures with dispatch
context, including invalid host calls during module initialization.

The bundled update selects `world.dispatch-policy` for batches. When a
batch ran or the candidate is terminal, it applies
[`world.post-dispatch-speed`](../../packs/hacker-elite/src/game/world/post_dispatch_speed.lua).
The speed rule exports stateless `select_speed(speed, terminal) -> integer`
and has no host operations. The bundled rule returns zero for a terminal
result and otherwise preserves the candidate speed. C++ accepts speeds 0
through 4 and publishes the result with the queue and its effects. An invalid
result or script failure rejects the entire candidate.

Newly generated jobs observe ranks changed by earlier mail. The default live rule consumes backdating draws and
publishes the current world date.
It skips shuffle/pack and their RNG draws when connected_address names the target.
The [Lua handler](../../packs/hacker-elite/src/game/missions/generation_event.lua)
runs as `hacker-elite:events.mission-generation`. The owning event registers
the mission-offer effect. The bundled handler selects `missions.generate`
and `missions.contact-facts` through
[separate checked operations](sessions.md#event-mission-offer-generation).
It reads its successor through the [shared cadence operation](sessions.md#recurring-cadence)
with `host.event_deadline("missions.generate")`.

Older handlers declaring `mission-generation-effects-v1` can still call
`host.prepare_mission_generation()` and then `host.complete_mission_generation()`
to capture Contact facts and mark the effects for publication.
Earlier handlers can use
`host.generate_mission_offer()` and `host.mission_generation_deadline(date)`
or the original event's `host.apply()` and `host.next_deadline()`.
Runtime v1248 uses the [generation compatibility selector](../../packs/hacker-elite/src/game/world/offer_generation_compatibility.lua)
for handlers without packed offer effects. Its `bind(owner, event, hasGeneration)`
receives whether the handler declares a supported mission-generation version.
The selector uses the [recurring compatibility operations](#legacy-recurring-operations).
Bind `mission-generation` for the named callbacks, with `original=true` to
add the original aliases for the bundled event. Bind
`mission-generation-staged` with `original=false` for preparation and
Contact completion.

Runtime v1249 selects providers for those callbacks through
[`missions.offer-compatibility-rules`](../../packs/hacker-elite/src/game/missions/offer_compatibility_rules.lua).
The stateless `select() -> nil` export requires `offer-compatibility-rules-v1`
and calls `host.bind(generation, contacts)` once. Bare names resolve in
Hacker Elite. Qualified names may belong to Hacker Elite or the selector's pack.
The bundled selector binds `missions.generate` and `missions.contact-facts`.
The selected generation provider also supplies the legacy successor date.
Packed v1 handlers still pass their own generation provider and use the
selector's Contact provider. Each event reuses one selection.

The live scheduler routes generation by pack and event name. Opening converts older
typed generation rows to [stateless pack events](sessions.md#stateless-pack-events)
in place, preserving their deadlines and insertion sequences. Each pending generation event gets one attempt on the state left by
the preceding callbacks. A no-offer result keeps its draws and schedules a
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
Each interest callback uses its own captured date. The Lua handler requests
the successor returned by that evaluation. After dispatch, the deadline view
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

### Legacy recurring operations

The [compatibility selector](../../packs/hacker-elite/src/game/world/recurring_compatibility.lua)
`hacker-elite:world.recurring-compatibility` exports stateless
`bind(owner, event) -> nil`. It runs before older handlers whose feature
sets could require compatibility bindings. `host.has_feature(feature)`
queries the selected handler. Call `host.bind(event, original)` once per
event to expose its historical named effect and cadence operations. The
available bindings are `recent-hack-check`, `mission-due-check`,
`security-reset`, `npc-dispatch`, `loan-interest` and `loan-interest-staged`.
An original binding also exposes
`apply()` and `next_deadline()` for the event's recorded date and is
available only when dispatching that exact Hacker Elite event. Interest
uses either its [staged or immediate interface](banking.md#loan-interest-candidates).

The bundled selector retains the named operations for compatible handlers
and the unqualified operations for the original event. It uses modern
features to omit superseded bindings. Invalid bindings reject the event.
Effects and successor dates still use the checked candidate, so dispatch
failure discards both.

## Authored assignment deadlines

The [stateless pack event](sessions.md#stateless-pack-events)
`hacker-elite:events.mission-deadline` carries the active authored assignment
ID as a canonical decimal unsigned 32-bit integer greater than zero. The
shared queue dispatches by pack and event name only after the due date.
The owning event declaration registers `"event_effect": "assignment-expiry"`
to receive the checked expiry operations. A pack can register the same
effect on its own stateless event with the same canonical payload format.
The Player assignment path activates the stateless
`hacker-elite:missions.assignment-scheduling` behavior with
`mission-assignment-scheduling-v1` and `run() -> nil`. Board and Contact
acceptance share this behavior. The bundled rule reads
`host.authored_deadline()`, which evaluates the definition's optional
`deadline` export at acceptance time and returns zero when it is absent.
It requests a nonzero date through
`host.queue_assignment_deadline("mission-deadline", date)`. A replacement can
omit the request, supply a different future date, or use a qualified event name
in its own pack. The host requires the event's `assignment-expiry` registration,
checks its date and payload, and binds it to the accepted assignment ID. One
assignment can have at most one deadline across all registered event names.
A script failure discards the request before queue insertion. Completion and
abandonment cancel the deadline by its declared effect and assignment ID.

`host.assignment_present()` reports whether the captured assignment exists at
the start of dispatch. The bundled handler
consumes the deadline without selecting a rule when the assignment is absent.
When present, it calls `host.select_assignment_expiry("missions.deadline")`
once under `pack-mission-deadline-rule-v1`. A bare name resolves in the
event's owning pack. A qualified name can refer to that pack or the selected
handler's pack. The selection operation still returns false for a missing
assignment if an earlier handler calls it directly.
For a still-active assignment, the host activates the named behavior with
`mission-deadline-v1`, `behaviors-v1`, and null state schema. Its single
export has no host operations.

```text
expire(assignment_id: integer, definition: string, date: integer, deadline: integer) -> boolean
```

The definition is qualified. The bundled handler calls
`host.expire_assignment()` only after a true result. The host removes the captured
assignment once and publishes the expiry with the world update. A false result
consumes the deadline and retains the assignment, if it still exists.
Earlier providers use `host.expiry_allowed()` or the combined `host.apply()`.
When one of those callbacks evaluates a present assignment, runtime v1246
activates the selected [compatibility rule](../../packs/hacker-elite/src/game/missions/deadline_compatibility.lua).
It requires `deadline-compatibility-v1` and exports `select() -> nil`.
Call `host.bind(rule)` once with a bare name in Hacker Elite or a qualified
name in Hacker Elite or the selector's pack. The bundled selector binds
`missions.deadline`. Named handlers select their own rule.
Starting in runtime v1270, `host.apply()` runs the stateless
[legacy expiry flow](../../packs/hacker-elite/src/game/missions/assignment_expiry_legacy.lua).
It requires `legacy-assignment-expiry-v1` and exports `run() -> nil`.
It calls `host.expiry_allowed()` once and requests `host.expire_assignment()`
after approval, using the same Lua sequence as the bundled handler. The
host rejects an omitted check or approved removal.
The default policy approves due assignments. An invalid result or script
failure discards the complete update, including any earlier expiry in the
due batch. Equal-date deadlines
keep insertion order, including after save and restore. The
[assignment contract](missions.md#mission-contribution-offer-preparation)
owns date selection and completion cleanup.
[Saved continuation scenario](../../tests/lua/scenarios/assignment_deadline.lua).

## Offer ageing and expiry

Selected `hacker-elite:missions.expire` requires `mission-expiry-v1`,
`behaviors-v1`, API 1, Lua 5.5 and a null state schema. The
[stateless pack event](sessions.md#stateless-pack-events) `offer-expiry`
uses its [Lua handler](../../packs/hacker-elite/src/game/missions/expiry_event.lua).
The bundled handler selects its rule through
[`host.prepare_board_housekeeping("missions.expire")`](sessions.md#event-board-housekeeping),
then applies log pruning, news pruning and offer removal in the recorded
native order. It reads its successor through the
[shared cadence operation](sessions.md#recurring-cadence) with
`host.event_deadline("missions.expire")`.

Older handlers declaring `offer-expiry-effects-v1` can still call
`host.prepare_offer_expiry()` followed by
`host.prune_offer_expiry_logs()`, `host.prune_offer_expiry_news()`
and `host.remove_expired_offers()` once each, in order.
Earlier handlers can use
`host.expire_offers()` and `host.offer_expiry_deadline(date)` or the original
event's `host.apply()` and `host.next_deadline()`. Runtime v1247 lets the
[offer-expiry compatibility selector](../../packs/hacker-elite/src/game/world/offer_expiry_compatibility.lua)
choose those bindings for handlers without packed housekeeping. It uses the
[recurring compatibility operations](#legacy-recurring-operations).
Bind `offer-expiry` for the named callbacks, with `original=true` to add the
original aliases for the bundled event. Bind `offer-expiry-staged` with
`original=false` to expose staged preparation and effects.

Runtime v1250 uses the stateless
[`missions.expiry-compatibility-rule`](../../packs/hacker-elite/src/game/missions/expiry_compatibility_rule.lua)
to select one provider per legacy event for effects and cadence.
The selector requires `offer-expiry-rule-selector-v1` and exports
`select() -> nil`. Call `host.bind(rule)` once with a bare name in Hacker Elite
or a qualified name in Hacker Elite or the selector's pack. The bundled
selector binds `missions.expire`. Packed handlers still name their own provider.

The live scheduler routes expiry by pack and event name. The
[save reader](sessions.md#saves-and-compatibility) converts typed expiry rows
with their saved deadlines and insertion sequences. The behavior exports
`expire(now: integer) -> nil` and `next_deadline(date: integer, initial: boolean) -> integer`.
Each command uses a fresh VM. The cadence query has no domain hosts; its result must be a nonzero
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

The owning `offer-expiry` event registers the
[board-housekeeping effect](sessions.md#event-board-housekeeping).

The [retention selector](../../packs/hacker-elite/src/game/missions/retention_policy.lua)
`hacker-elite:missions.retention-policy` requires `board-retention-selection-v1`
and exports stateless `select() -> nil`. It runs on the first bulk retention
request of each event and calls `host.bind(logRule, newsRule)` once. Bare IDs
refer to Hacker Elite. Qualified IDs can name its behaviors or those of the
selector provider. Both bulk operations share this selection for the event.
The bundled selector chooses the rules below, including any explicit
replacements for those rules. A selector or retention failure discards the
world update and its queue changes.

Providers declaring `world-log-selection-v1` alongside
`world-housekeeping-v1` can inspect captured computer log banks during
`expire` and choose a signed cutoff for each bank:

```text
log_bank_count() -> integer
log_bank_address(index: integer) -> string
expire_log_bank(index: integer, cutoff: integer) -> nil
```

Indices are one-based and follow the captured computer order. An uncaptured
bank has no index. The host rejects duplicate and out-of-range selections and
compacts selected banks in place, removing visible and original pairs whose
visible date is strictly below the requested cutoff. The bundled housekeeping
rule and earlier providers call `expire_logs(cutoff: integer) -> nil` once
instead of selecting individual banks. By default it invokes
[`hacker-elite:missions.log-bank-retention`](../../packs/hacker-elite/src/game/missions/log_bank_retention.lua).
The selected stateless rule requires `world-log-bank-retention-v1`, exports
`run(cutoff) -> nil`, and uses the same bank operations above. The bundled
rule passes the cutoff to every captured bank.

Providers also declaring `world-news-selection-v1` can inspect and select
entries from the captured archive during `expire`:

```text
news_count() -> integer
news_date(index: integer) -> integer
remove_news(index: integer) -> nil
```

Indices are one-based and remain stable until the selections are applied.
The host rejects duplicate and out-of-range selections and preserves survivor
order. An unknown archive has count zero and stays unknown.
The bundled housekeeping rule and earlier providers call
`expire_news(cutoff: integer, keep_first: boolean)` once instead of selecting
individual entries. By default it invokes
[`hacker-elite:missions.news-retention`](../../packs/hacker-elite/src/game/missions/news_retention.lua).
The selected stateless rule requires `world-news-retention-v1`, exports
`expire(cutoff, keep_first) -> nil` and uses the same checked archive
operations above. The bundled retention rule removes entries strictly older
than the cutoff and protects the first entry when requested.

The default Lua rule selects every captured log bank with a 40-day cutoff,
then scans news and offers backward with a strict 30-day boundary and skips
the first entry in each list.

These effects share the same private world update as earlier due work. A save
can retain multiple pending housekeeping events within ordinary queue capacity.
Each event runs against the current state and schedules a successor from its own
deadline. The default rule draws no RNG. Existing Logs pages
preflight replacement rows before the commit. The news archive refreshes from
the committed list. [Native evidence and checks](../evidence/ordinary-missions.md#type-8-log-and-news-housekeeping).
