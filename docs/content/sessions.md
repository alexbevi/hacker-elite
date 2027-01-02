# Session lifecycle and saves

[Content pack contracts](../CONTENT_PACKS.md)

Jump to [opening and warm-up](#session-starting-date-and-world-warm-up),
[campaign state](#opening-campaign-state), [session opening](#session-opening),
[quicksaves](#quicksaves), [pack simulation](#pack-simulation) or [save compatibility](#saves-and-compatibility).

## Session random stream

New games seed a per-session implementation of the pinned Linux game's glibc
stream from the platform's random device. The world owns the 31 words and
their ring position. A prepared operation copies that state, and commit
publishes the prepared state with its other effects. Opening, registration,
live callbacks and nested rule invocations carry the same stream.
[Native comparison](../evidence/session-start-date.md#generating-the-linux-opening-stream-from-a-seed).

`random(minimum, maximum)` retains inclusive int32 bounds. A valid call
advances one step even when both bounds are equal. The low 31 bits of the
sample match Linux `rand()` for the default rules' scaled draws. The remaining
bit supports the full int32 range for custom rules. Runtime v493 records
the addition of the Linux stream. Existing saves retain their legacy
xorshift stream.

## Session starting date and world warm-up

`hacker-elite:session.start-date` is a stateless rule requiring
`session-start-date-v1`. `choose() -> integer` supplies the date-only path for
tools and older replacements. The default adds one day, then draws hours
in -6..5 and minutes in 0..59 until it reaches 24 March 2010. The default
scales a 31-bit draw by the size of each range before truncating.

The stateless [opening mode rule](../../packs/hacker-elite/src/game/session/opening_mode.lua)
`hacker-elite:session.opening-mode` requires `session-opening-mode-v1`.
Its `mode(calendar_supports_warmup, starter_missions_supported) -> string`
receives whether the selected date and mission providers support warm-up.
Return `date-only` to start with the date rule's `choose()` path, or `warm-up`
when both providers support it. The default selects warm-up when both
capabilities are present and retains date-only setup for older replacements.
A selected date-only opening starts after gateway selection. The host rejects
an unavailable mode before it draws the winning-code mask or initializes
the world. A saved world bypasses mode selection.

After base world construction, the stateless
[`hacker-elite:session.new-world-data`](../../packs/hacker-elite/src/game/session/new_world_data.lua)
requires `new-session-world-data-v1` and exports `prepare() -> nil`. It queries
`host.needs_step(name)` and calls the selected operations for social security,
initialized computers, criminal and financial records, password challenges,
Player accounts and administration. The host checks availability and
prerequisites and requires each available operation once. Older base packs
without this behavior use the bundled order.

The stateless
`hacker-elite:session.new-world.prepare(has_late_world, has_warmup, has_contributions) -> nil`
flow under `new-session-world-v1` sequences the remaining phases on the private
candidate. It prepares actors, security and mail, initial missions, and company
officials. It then adds late world births when mounted resources are available,
prepares mission contacts and the schedule, runs warm-up and finalization when
selected, and adds pack mission contributions when present. Each available
phase runs once after its prerequisites. [Restored worlds](#restored-world-preparation)
use their own flow. Session publication occurs after preparation.

The default date rule declares `session-world-warm-up-v1` and two optional exports.
`opening() -> integer` gives the date and stages the Player's initial rank for
constructing the world and queue. `warm_up(date: integer) -> integer` runs on the
private world after the initial board attempts, company official assignment and
[mounted LAN startup](world.md#mounted-lan-definitions). Warm-up uses these
exports with a generation provider that declares `starter-missions-v1`.
A failed warm-up discards the private candidate.

Full new-game creation consumes four 31-bit samples before the initializer.
Each sample is multiplied by 254, divided by 2³¹ and truncated, then
increased by one. The first result occupies the least significant byte of
the winning-code mask. Reopening restores the mask from Body 129. Date-only
creation omits the mask draws.

During phased warm-up, the stateless
[`hacker-elite:world.opening-public-connection`](../../packs/hacker-elite/src/game/world/opening_public_connection.lua)
behavior requires `opening-public-connection-v1` and exports `connect() -> boolean`.
The default population script calls `open_public_connection() -> boolean`
after fixed services and before ordinary company generation. The host evaluates
`connect()` once. If it returns true, the [selected access-log writer](logs.md#selected-access-log-writes)
records the route from localhost to the Uplink public server at the opening
date, and gateway boot can close the route. The bundled connection rule returns
true. A replacement can return false, or a population script can skip the call.

Only a phased warm-up with a population provider that declares
`opening-public-route-v1` exposes the host. Earlier population
providers still get the selected connection as part of fixed-service
preparation. Date-only creation skips the route.

At gateway boot, if the route was opened, the stateless
[`hacker-elite:session.opening-route-handoff`](../../packs/hacker-elite/src/game/session/opening_route_handoff.lua)
behavior requires `opening-route-handoff-v1` and receives
`close(entry: string) -> boolean`. The entry is `menus` for an opening that
ran in the menus or `connected-checkpoint` when a checkpoint prepares and
opens its route at boot. A true result asks the same writer to record the
disconnect at the candidate's current date. The default returns true for both
entries. A replacement can return false to leave the opening logs as they are.
A retry reuses the completed candidate. The session stays disconnected until
the desktop opens a live route.
[Native boot handoff](../evidence/session-start-date.md#closing-the-opening-route-at-gateway-boot).

| Host operation | Contract |
| --- | --- |
| `random(minimum: integer, maximum: integer) -> integer` | Inclusive int32 bounds. A valid singleton consumes one draw. Unavailable during `opening`. |
| `date(year, month, day, hour, minute, second: integer) -> integer` | Signed int32 fields in the checked 360-day calendar. Month and day are one-based. |
| `opening_rank(rank: integer) -> nil` | One required call during `opening`. Supplies the Player's rank in 0..16 for initial and recurring generation and the other warm-up events. |
| `world_update(date: integer) -> integer` | Warm-up only. Advance to a nondecreasing game date, evaluate the selected world cursor, process supported recipient and due events, and return the candidate's date. |
| `starter(date: integer, deletion: boolean) -> nil` | Warm-up only. Advance to a nondecreasing game date and request one [starter attempt](mission-generation.md#opening-starter-missions). |

The default constructs the world at midnight on 24 February with Player rank
zero. Its first warm-up sweep begins one second later, matching the
[captured retail opening](../evidence/session-start-date.md#recorded-macos-opening-draws)
and making the midnight events due. Each iteration requests a world update,
advances a day with the hour/minute draws, then draws a separate one-in-five
gate for theft and deletion using the same scaled conversion. Both gates
run on the last iteration. [Calendar evidence](../evidence/session-start-date.md#scaled-opening-calendar).
After the first sweep, the default warm-up uses the calendar draws to
advance time. Retail can also add an elapsed second before a later
sweep. That second can change where scheduled offers sort relative to
a starter. [Clock and board comparison](../evidence/session-start-date.md#reopened-mission-boards-with-the-captured-sweep-clocks).
Each admitted warm-up or menu tick invokes the stateless
[`hacker-elite:world.opening-sweep-selector`](../../packs/hacker-elite/src/game/world/opening_sweep_selector.lua).
The selector requires `opening-sweep-selection-v1` and exports `select() -> nil`.
It calls `host.bind(rule)` once with a bare Hacker Elite behavior ID or a
qualified ID in Hacker Elite or the selector provider's pack. The default binds
[`hacker-elite:world.opening-sweep`](../../packs/hacker-elite/src/game/world/sweep.lua),
which still supports direct replacements. The bound rule must be stateless.
An invalid selection rejects the sweep before its cursor or effects are applied.
The rule exports `sweep() -> nil` and calls `host.computer_activity()` and
`host.dispatch_due_events()` once each. It can check `host.has_recipient_mail()` and call
`host.deliver_recipient_mail()` once when mail is present. The default runs
the [computer sweep](world.md#computer-activity), checks and delivers
recipient mail, then dispatches events. Opening always reports an existing
private candidate. The same Lua sweep uses the
[dispatch facts](mission-scheduling.md#dispatch) to select that operation on
live ticks.
The sweep and starter constructors share one candidate and session RNG stream.
Gameplay callbacks for the warm-up use the opening's world source for
placement and data files, including births from due events. The mounted
placement mask scales in bottom-up order before conversion to top-left map
coordinates. [Mask evidence](../evidence/session-start-date.md#placement-mask-filtering)
Ordered opening uses [the provisional localhost position](#session-creation)
during generation and warm-up.
An interactive opening keeps the warm-up's world cursor until the first
live menu update. The stateless
[`hacker-elite:session.opening-menu-update`](../../packs/hacker-elite/src/game/session/opening_menu_update.lua)
rule requires `opening-menu-update-v1`. Its `order() -> string` returns
`clock sweep` or `sweep clock`. The host validates the order before preparing
the menu world and reuses it until gateway boot. The default advances the
selected clock before checking the world gate, so a due callback sees the
frame's updated game date. A paused opening skips both operations. With the bundled
initializer and ordered world construction, the private world stays live
from the public server through the remaining menus, including idle frames.
`NEWAGENT` has an empty password and a pending bank until the form is
accepted. Accepting the form [registers the Player](#opening-player-registration)
on the current world date. It sets the registered rank and delivers the
welcome mail and test mission before the next frame checks the clock and
world gate. The world keeps its queue, banks and RNG across registration.
The selected gateway replaces the localhost reservation when its checkpoint
is written. The connected checkpoint admits the first world save. An existing
save takes precedence at connection. Returning to Login discards the private
world.
A checkpoint restored after a restart prepares a world at connection if it
has no saved world. Opening also prepares at connection when early preparation
fails or the initializer uses the selected gateway location during setup.
The selected stateless `hacker-elite:session.opening-finalization` rule
requires `opening-finalization-v1` and exports
`finish(at_checkpoint, first_sweep, selected_gateway, public_route_opened) -> nil`.
It calls `warm_up()` on the private candidate. At a connected checkpoint with
a pending Player account, `check_first_sweep()` checks the world gate at the
final warm-up date before `register_player()`. The flow then uses
`place_selected_gateway()` if preparation reserved a temporary location, and
`close_opening_route()` if the route was opened. For an opening in the menus,
the later menu actions handle registration, placement and the route. A missing,
duplicate or out-of-order finalization step rejects the private candidate.
The [retail timing](../evidence/session-start-date.md#world-changes-on-both-sides-of-registration)
records the sweeps on both sides of registration. During opening the bundled
[interest account admission rule](banking.md#loan-interest-candidates) consults the stateless
[`bank.opening-interest-accounts`](../../packs/hacker-elite/src/game/bank/opening_interest_accounts.lua)
policy. It requires `opening-interest-accounts-v1` and exports
`admit(warm_up: boolean, registered: boolean) -> boolean`. The bundled policy
admits accounts only on menu sweeps after registration. Returning false gives
the interest rule an empty account list and retains its recurring deadline
calculation.
The retail HUD uses the world RNG to [place labels before warm-up](../evidence/session-start-date.md#hud-label-draws-before-warm-up)
when enabled and [optimize labels between live sweeps](../evidence/session-start-date.md#map-layout-draws-between-opening-sweeps).
The standalone map uses its own UI seed.
The [continuous opening comparison](../evidence/session-start-date.md#continuous-standalone-opening-through-first-save)
measures the default and one-pass scheduler runs through the first save.
The [native evidence](../evidence/session-start-date.md#native-world-warm-up)
records the world, notification and plot update order.

All dates are nonzero uint32 serials. Hosts run only during their owning export.
A child error, invalid result, script limit or cancellation during preparation
discards the private opening. A failed menu sweep stops the clock and retains
the effects of the last completed sweep. The first save takes the resulting
date, world cursor, queue, board, files and RNG together. Save retry uses that
candidate, and restore never replays its warm-up. These hosts change the
runtime contract to v318 with pack version 0.1.0 and the current save schema.

## Opening campaign state

After plot-company startup, the
[Lua scheduling flow](mission-scheduling.md#opening-registration) prepares
initial notifications and selects the campaign initializer before warm-up.
With `opening-campaign-rule-v1`, `prepare_campaign(initializer)` takes a
behavior ID owned by Hacker Elite or the selected schedule provider. The
bundled flow names `hacker-elite:world.plot-opening`. For the zero-argument
call used by older flows, the host activates
[`hacker-elite:session.legacy-campaign-initializer`](../../packs/hacker-elite/src/game/session/opening_schedule.lua).
It requires `legacy-campaign-initializer-v1`. Its stateless `select() -> nil`
uses `host.bind(initializer)` once with an ID in Hacker Elite or the selector
provider's pack. The bundled selector shares the bundled flow's target.

The selected behavior is stateless, exports `initialize() -> nil` and
requires `plot-opening-v1` through `plot-opening-v4`, API 1 and `behaviors-v1`.
Versions 2 through 4 expose the scoped `campaign-state-v1` hosts. Version 4
exposes the named
[program version registry](#campaign-program-versions). The default stores the Revelation version as
binary32 `0.2f` and writes the opening alignment to its pack-owned state.
A fresh campaign starts Faith at `0.0f`. The default schedules Act 1 scene 2
for 25 March 2010 at an hour from 0 through 11. The opening and inquiry
callbacks through Act 2 scene 1 scale 31-bit draws for their
successor hours. The opening hour advances the same RNG used by warm-up.
[Native inquiry draws](../evidence/ordinary-missions.md#scaled-inquiry-draws).
New Game applies this opening directly and queues scene 2. An explicit
scene 1 deadline uses the [campaign scene queue](#campaign-scene-queue).

Opening versions 1 through 3 capture Revelation once with
`revelation_version(number)`. Before they run, stateless
[`hacker-elite:world.legacy-plot-opening-values`](../../packs/hacker-elite/src/game/campaign/plot_opening.lua)
requires `legacy-plot-opening-values-v1` and exports `run() -> nil`. It calls
`host.seed_defaults(faith, faction)` exactly once. The host applies Faith to
versions 1 through 3 and applies faction to version 1's base campaign state.
The bundled values are zero, with faction zero meaning unaligned. Version 4
starts with an empty program registry and initializes its own values.
`date(year, month, day, hour)` converts checked calendar fields to a serial
with zero minutes and seconds. `random(minimum, maximum)` uses inclusive
int32 bounds.
`schedule_scene(date, act, scene)` requires positive identifiers.
Version 3 also requires a captured Revelation version. Versions 3 and 4
can submit any number of opening scenes
within the scheduler's capacity, including zero. The selected scene
admission rule determines which saved deadlines run. The older
`schedule_scene_two(date)` host uses
[`hacker-elite:world.legacy-plot-opening-scene`](../../packs/hacker-elite/src/game/campaign/plot_opening.lua).
The stateless provider requires `legacy-plot-opening-scene-v1`, exports
`run() -> nil`, and calls `host.select_scene(act, scene)` exactly once.
The host queues that scene at the original deadline and accepts exactly
one scene per legacy initializer. The bundled selector chooses Act 1 scene 2.
The initialization publishes its versions, deadlines, insertion identities
and RNG together. Runtime v416 adds explicit opening scene selection.

Body 95 stores `plot_revelation_version` independently of each computer's
infection version and saves `world_schedule.pending_plot` with its date,
sequence, act and scene. Earlier bodies leave both facts unknown. Restoring
retains both captured values without activating the opening rule. The
base selection admits the opening deadline on creation and reopen. It also
admits earlier retained copies of that deadline with their saved dates and
insertion IDs. The event first runs on a strictly later world tick.
[Native opening sequence](../evidence/ordinary-missions.md#plot-company-opening)

#### First campaign scene

`plot-scene-v27` inherits version 26 and adds
`agent_home_available(agent_index) -> boolean`. It checks the saved Agent's
personal computer, ownership and layout. The default Act 1
scene 2 advances the phase, publishes a bulletin and ranks active Agents by
raw Uplink score. Later visits in the Agent traversal take priority on ties.
The scene saves the two IDs and real names as `opening-lead` and
`opening-runner-up`. The names support later inquiry lookups, home closure
and the [federal bulletin](#federal-investigation-bulletin).
The lead's home uses the existing password page and difficulty 50. It
keeps a saved bank and supplies a zero-capacity bank when none was allocated.
Scene 3 is scheduled for four days plus one hour draw from 0 through
11. If the home is unavailable,
the bulletin and roles persist and the Player receives a notice before any
successor draw. A short cohort also receives the notice. Runtime v401 adds
the availability query. The standalone bulletin, notice and fixed home
password use original content.

The saved opening inquiry replay ties scene 2 with the nine ordinary
notifications in both orders. It checks the equal-score ranking, both saved
names, the lead's home layout and file bank, and the scene 3 deadline on reopen.

`plot-scene-v28` inherits version 27 and adds
`agent_news(type, headline_key, details_key, saved_role) -> boolean`.
It resolves a saved role and captures the current Agent alias in the
`alias` details argument. An unavailable Agent or alias returns false.
`saved-agent-alias-v1` requires
`plot-agent-name-snapshot-v1`. For providers that opt in, `agent_news` and
`agent_pair_news` look up a captured real name first. A missing Agent for
that name yields false. A role with no name snapshot uses the saved Person
ID, as do providers that use the older alias hosts.

Act 1 scene 3 uses the saved runner-up and publishes an original bulletin.
It schedules scene 4 for two days plus one hour drawn from 0 through 11.
If the role is unavailable, it sends the inquiry notice. The phase still
advances. The notice path consumes no draw and schedules no successor.
The saved replay checks the available runner-up with only the saved name in
both orders against the nine ordinary notifications. It preserves the alias
on the bulletin and one scene 4 deadline after reopening.

#### Campaign scene queue

Bodies 95 through 97 retain the opening Act 1 scene 2 in `pending_plot`.
Bodies 98 through 113 can store any single positive act/scene pair as a
runnable event or in `pending_plot`. Body 114 supports multiple runnable
`plot-scene` events or multiple retained entries in `pending_plots`, ordered
by date and insertion sequence. Body 120 can store retained and runnable
scenes in the same schedule. The reader decodes historical runnable scenes
directly into pack events with their original act, scene and queue position.
The next save writes these events in the body 148 pack format.
Body 151 preserves retained scenes whose equal-date order differs from their
insertion sequence. Earlier bodies keep their existing date and sequence checks.

The selected `hacker-elite:world.retained-scene-insertion` behavior uses the
[position contract](mission-scheduling.md#scheduled-world-events) for new
retained scenes and for scenes moved out of the active queue. Retained dates
must remain nondecreasing. The bundled policy breaks ties by insertion
sequence. Opening and policy changes preserve the order of rows that remain
retained. Promoting a scene places it in the active queue with its original act,
scene, date and sequence. Runnable and retained scenes share one reserved slot.
Each additional scene counts toward ordinary event capacity.

The [admission selector](../../packs/hacker-elite/src/game/campaign/plot_admission_policy.lua)
`hacker-elite:world.plot-admission-policy` uses the stateless, host-free
`select_for_runner(requests_filter, runner_available) -> string` export from
`pack-plot-admission-policy-v2`. The first argument reports whether the available
runner declares `plot-scene-admission-v1`. Availability requires both a
supported runner and an event handler. Return a behavior ID owned by Hacker
Elite or the selected policy provider. Older selectors use
`select(requests_filter) -> string` under `pack-plot-admission-policy-v1` when
the runner is available and retain all scenes on the compatibility path otherwise.
The selected rule must declare `plot-scene-admission-v1` and export the
stateless, host-free `admits(act, scene) -> boolean`. The host resolves the
rule once per reconciliation and caches the admission for each queried scene.
False keeps the deadline outside the runnable list, even after it becomes overdue.

[`world.plot-scene-reconciliation`](../../packs/hacker-elite/src/game/campaign/plot_scene_reconciliation.lua)
requires `plot-scene-reconciliation-v1` and exports stateless `run(count) -> nil`.
Read the captured act, scene and runner approval with `host.act(index)`,
`host.scene(index)` and `host.admits(index)`. The host numbers distinct
scenes from one, in retained queue order followed by active queue order.
Each scene gets one `host.place(index, runnable)` decision, shared by all
queued occurrences. A replacement can keep an admitted scene retained. The
host rejects promotion without approval and applies a complete set of
decisions to the private queue with the original deadlines and sequences.
When the runner is unavailable, the modern selector still runs and the
reconciliation sees false approval for every scene.
The bundled flow follows the selected admission rule for every scene. Older
base packs without this flow apply the admission result directly.

The default selector uses `hacker-elite:world.plot-defer-all` while the runner is
unavailable. With a runner, it selects `hacker-elite:world.plot-scene-admission`
when requested and `hacker-elite:world.plot-admit-all` otherwise. Older selectors can still
return `admit-all` or `defer-all`. With the current base pack those aliases
resolve to `hacker-elite:world.plot-admit-all` and `hacker-elite:world.plot-defer-all`.
Older base packs retain their historical admission choices. The
[bundled filter](../../packs/hacker-elite/src/game/campaign/plot_scene_admission.lua)
admits Act 1 scenes 1 through 5, 7 and 8, Act 2 scenes 1 through 3, Act 3 scenes
1 through 4, Act 4 scenes 1 through 15, Act 5 scenes 1 through 7, Act 6 scenes
1 through 3, the directory assignment (12, 1) and its follow-up (13, 1).

When a provider declares multiple scene versions, its highest supported
version determines the cumulative host surface and phase behavior. Optional
features still require their own declarations.

The shared queue dispatches runnable scenes by pack and event name. The
[Lua handler](../../packs/hacker-elite/src/game/campaign/plot_scene_event.lua)
for `hacker-elite:events.plot-scene` reads the captured IDs through
`host.plot_act()` and `host.plot_scene()`. Its declaration registers
`"event_effect": "plot-scene"`, which replacements inherit. The host
requires the saved scene's canonical event identity. With `pack-plot-scene-rule-v1`,
the handler calls `host.select_plot_scene(rule)` with a qualified behavior ID
from the event owner or the selected handler provider. The host validates the
selected behavior's scene version and its stateless `run(date, act, scene) -> nil`
export, then runs it with the current world date and the captured IDs. The
scene rule uses its provider's private campaign state.
With `plot-event-admission-v1`, selection returns whether the
prepared scene added to the queue. Complete the scene once with
`host.complete_plot_scene(admission)`. Pass `"selected"` to use the session's
admission policy, or specify a stateless `plot-scene-admission-v1` behavior
with the `admits(act, scene) -> boolean` export from the event owner or
selected handler's pack. Pass an empty string to keep the current placement
when the scene did not add to the queue. Pass `"default"` for the shared
[completion policy](../../packs/hacker-elite/src/game/campaign/plot_scene_completion.lua),
or call `host.complete_plot_scene_with_policy(rule)` to select a completion
rule from the event owner or handler provider. The bundled handler selects
`world.plot-scene-completion`. A completion rule requires `plot-scene-completion-v1`
and exports stateless `select(queue_changed) -> string`. Its result can be
`"selected"`, an admission rule ID from the completion rule's owner or provider,
or an empty string when the queue did not change. The bundled policy requests the session's
admission rule when the queue changed. Admission evaluates the queued
campaign scenes and preserves their dates and sequences. On restore, the
session's admission policy evaluates the saved queue again. A rejected
completion discards the scene's effects and leaves the original event queued.

Earlier handlers calling `host.complete_plot_scene()` also use the shared
completion policy. Older handlers can use
`host.prepare_plot_scene(act, scene)` with `host.complete_plot_scene()` when
they declare `plot-scene-effects-v1`, or call `host.run_plot_scene(act, scene)`
or `host.apply()`. The immediate callbacks run the stateless
[`world.plot-scene-legacy-dispatch`](../../packs/hacker-elite/src/game/campaign/plot_scene_event.lua)
flow. It requires `legacy-plot-scene-dispatch-v1` and exports `run() -> nil`.
Call `host.prepare_plot_scene()` to prepare the saved scene, then
`host.complete_plot_scene()` to apply the shared completion policy. Both
callbacks must succeed before publication. All legacy paths use the
stateless [legacy scene selector](../../packs/hacker-elite/src/game/campaign/plot_scene_compatibility.lua).
It requires `plot-scene-rule-selector-v1` and exports
`select(act, scene) -> nil` with the saved IDs. Call `host.bind(rule)` once
with a bare name in Hacker Elite or a qualified name in Hacker Elite or the
selector provider's pack. The bundled selector binds `world.plot-scene`.
Only admitted scenes enter the strictly due prefix. Opening
selects runnable scenes before validating their payloads. If either the scene
event handler or the versioned scene runner is unavailable, all scenes keep
their date and sequence outside the runnable queue.
New deadlines go before the first queued event with a later date. The fast clock
can move an existing deadline forward without moving its row. A later insertion keeps that row ahead of
the events it was already blocking, even if the new event becomes the head.
The scheduler permits a second pass when dispatch changes the queue length
from its length immediately after detachment. It stops after two passes.
This follows the [pinned GOG Linux scheduler](../evidence/session-start-date.md#testing-the-second-pass-on-matched-opening-prefixes).

The queued opening replay admits a saved Act 1 scene 1 in both ordinary
notification orders. Scene 1 resets Revelation and draws a new scene 2
calendar deadline. The existing scene 2 keeps its date and insertion ID
through dispatch and reopening.

`random(minimum, maximum)` uses the session stream.
`news(type, headline_key, details_key)` prepends a dated story using qualified
catalog keys. Each call to `schedule_scene(date, act, scene)` inserts a
successor with positive uint32 fields. A callback can queue several by making
several calls. The event removal, news, RNG and successors publish together.
A callback failure leaves the live world and pending deadlines intact. If the
live queue changes after preparation, publication rejects the stale result. A
fresh update can dispatch the original due work from the current queue.
The startup check reopens a generated first save and observes the default
scene only after the deadline. A separate replacement-provider journey
checks both dispatches and uses the first scene's saved Agent role in a
successor after reopening.
[Native parallel deadlines](../evidence/ordinary-missions.md#parallel-campaign-scenes)

<a id="campaign-target-order"></a>

Scenes and [transmission rules](world.md#computer-activity) use the selected
[`world.plot-target-order` behavior](../../packs/hacker-elite/src/game/world/name_order.lua)
when a host exposes a name-index position. The behavior requires
`plot-target-order-v1` and exports stateless `run(count) -> nil`. It receives
the extent of the saved collection in insertion order. `name_compare(left,
right)` compares one-based entries bytewise, and `visit(index)` must emit
each index once. The default reconstructs the original tree preorder for
companies, computers, actors and location addresses. The host binds those
positions to the saved records.

With `plot-scene-calendar-v1` and `plot-scene-v41`, scenes can use the opening's
checked `date(year, month, day, hour)` conversion. Act 1 scene 1 sets the phase
and resets Revelation to `0.2f`. It draws one hour from 0 through 11 on 25 March 2010 and queues
scene 2 at that date. Each dispatch inserts a separate deadline, including
when scene 2 is already queued.

`plot-scene-v2` adds one-based Agent queries during a scene. `agent_count()`
and `agent_name(index)` enumerate saved non-Player Agents in actor-name tree
preorder. `agent_status(index)` and `agent_uplink_score(index)` read the saved
status and raw score and reject unknown history. Agent choice belongs to the
selected rule. `protect_agent_home(index, password, difficulty, capacity)`
installs a standalone password and the personal layout on that Agent's existing
type-16 computer. It validates ownership at the saved local address and
returns that address. `capacity` initializes a missing file bank. An existing
bank keeps its files and capacity. The scene's other effects and the updated
computer publish together. Password or layout changes at the connected site
retire its current authentication grant.

`plot-scene-v3` adds [notice delivery](npc.md#selected-incoming-notices-and-update-order)
for the Player and saved Agents. `notice(recipient, sender, from_key,
subject_key, body_key)` declares localized mail. Recipient zero is the Player.
Positive recipients use the Agent index. The return value is a one-based handle
for this scene. `notice_link(handle, address)` adds a known location.
`notice_code(handle, address, login, code)` adds a code for a known host. An
empty login selects the standalone-password protocol. The scheduler sends the
declared notices in order on the private world after a successful callback.
It imports grants into each recipient's saved banks and reveals granted
locations. An invalid delivery rejects the scene and its other effects.

`plot-scene-v4` adds saved Agent roles. `remember_agent(role, index)`
assigns or replaces a role using the Agent's stable Person ID. Role names
contain 1 to 64 ASCII letters, digits, periods, underscores or hyphens.
`remembered_agent(role)` returns the Agent's current one-based index, or
zero for an unassigned role. The selection survives changes in score and
actor order. Up to 256 roles publish with the callback's other effects.
Body 99 stores them as `plot_agents` rows with unique roles and known Agent
Person IDs. Older records have an empty role table.

`plot-scene-v5` adds `track_infection(address, version)`. The address must
name a saved computer with a captured zero or the same positive version. The
host stores the positive binary32 version and appends the address.
Starting from captured zero records the current world date. Adopting an
existing positive version retains its recorded date or its absence. Body
100 retains the ordered list as `plot_infections`, including a list emptied
by recovery. Earlier records leave this history unknown. A home replaced by
a [campaign notice](#closing-the-inquiry-home) can remain on the list at version
zero. Reinfection of a clean notice appends another address row. The cleanup
scan advances after removing a matching row, so an adjacent duplicate can
survive disinfection or a computer update. The existing save field preserves
those rows and their order.
The [offline sweep](security.md#selected-offline-recovery) uses the list on cleanup.

### Campaign program delivery

`plot-scene-v6` adds program delivery through the selected file-server factory.
`delivery_server(company)` returns the address of a generated or existing
running file server for a known company. The scene can also supply a known
file-server address directly to the following hosts.

- `format_delivery_bank(address)` formats the captured bank and retains its
  capacity, next file ID, and account records.
- `delivery_program(address, title, size, version, software_type)` inserts a
  type-2 file into its first free placement. It stores the binary32 executable
  version. A full bank rejects the scene.
- `delivery_account(address, login, password, security)` adds an account
  with a unique login name. A failed insertion rejects the scene.
- `append_delivery_account(address, login, password, security)` appends an
  ordered File Server account even if the login name or full credential
  pair already exists. Runtime v457 exposes the host with
  `repeatable-program-delivery-v1`. The bundled delivery scenes use this
  host after drawing the login. Assignment grants check Name and Password
  together, so a shared name can still use its issued password.

A scene can then grant the link and credentials using its notice hosts.
The host, files, account, mail, RNG and queue publish together. The existing
File Server and File Copier can retrieve the program after save and reopen.
Delivery uses the existing save fields. The base campaign uses it for the
[Tracer assignment](#tracer-assignment).
[File-server factory](world.md#selected-empty-file-servers)

`plot-scene-offline-delivery-v1` requires `plot-scene-v41` and lets
`delivery_server(company)` return an existing offline File Server. The
selected factory still supplies the address. The server keeps its running
state. The base pack uses this lookup for Tracer, Darwin and the Agent
Directory delivery assignment.

### Special assignments

`plot-scene-v7` inherits version 6 and adds the same special-assignment hosts
as `plot-reply-v4`.

| Host | Result |
| --- | --- |
| `special_completed(number) -> integer` | Read the saved bit for an objective numbered 0 through 31. Return 1 if complete, 0 if incomplete, or -1 if completion history is unknown. |
| `assign_special(number, difficulty, payment, contact, employer_key, description_key, details_key) -> nil` | Add a type-0 Player assignment with its own ID from the shared mission counter. The difficulty is an unsigned 16-bit value and payment is signed 32-bit. The briefing takes the named string argument `contact`. Assignment requires known progress and an objective that is neither assigned nor complete. |
| `complete_special(number, against, receipt_key) -> boolean` | Return false if the objective is absent or complete. Otherwise, with known progress, apply the saved payment and Uplink difficulty, remove the assignment, set the completion bit, and apply the same difficulty to Neuromancer. Boolean `against` selects a negative Neuromancer change. |

The selected rule decides when to assign or settle an objective. The C++ hosts
use the same balance and rating owners as ordinary settlement. The assignment,
account history, ratings and completion bit publish with the scene or reply.
A callback failure discards all of them. Notices can carry locations and codes
alongside an assignment.

Replies can supply [a variable award and independent rating changes](mail.md#variable-awards-for-delivery-replies)
when settlement depends on the delivered files.

With `special-assignment-contact-v1`, `plot-scene-v41` and
`plot-recovery-v6` providers can call
`special_assignment_contact(number) -> string` to read the saved contact of
the first matching assignment. It returns an empty string when the objective
is absent or already complete. CounterAttack recovery uses the same contact
comparison as the campaign mail rule. The query uses existing assignment data
and adds no save fields.

With `plot-scene-repeatable-award-v1`, `plot-scene-v41` providers replace
`complete_special` with
`complete_repeatable_special(number, against, receipt_key) -> boolean`.
With `special-assignment-contact-v1`, it also replaces
`special_assignment_contact` with
`repeatable_special_assignment_contact(number) -> string`. Both hosts use
the first matching assignment even if completion is already recorded. The
contact query returns an empty string and settlement returns false when no
assignment remains. Each victory callback can settle one issued GrandTour
assignment using its own terms. The callbacks share the terminal save
transaction.

`plot-scene-v25` inherits version 24 and adds
`special_assigned(number: integer) -> boolean`. It reads the Player's current
assignments by saved objective number 0 through 31. Board offers and completed
bits have separate owners. A scene can check this result and
`special_completed` before requesting RNG or creating delivery resources.
The query sees assignments made earlier in the same scene and uses the same
saved objective number after reopening.
[Native assignment guard](../evidence/session-start-date.md#opening-notifications-and-object-updates)

`plot-scene-v26` inherits version 25. It exposes the company count, one-based
tree preorder indices, raw company names and type values. `delivery_wordlist()`
reads the mounted password data. The selected rule owns employer and
password draws. The new
`assign_special_delivery(number, difficulty, payment, contact, employer_key, description_key, details_key, address, login, password)`
records the File Server as the assignment's completion target and grants
its link and issued account code to the Player. The employer catalog key
receives `company`. The briefing receives `address` and `contact`. The
assignment and grants publish with the scheduled
event and are restored from the existing mission fields. Version 26 changes
the current campaign phase only when its rule calls `set_campaign_phase`,
so a side assignment can leave the phase unchanged. Earlier providers keep
their existing dispatch behavior. Runtime v399 records the host changes.

Body 104 stores the unsigned `special_mission` number on each pending type-0
Player assignment. Body 136 also allows its existing `target` field to
reference a captured File Server independently of the navigation links.
Older bodies leave the completion target empty. Body 132 permits distinct
Player assignment IDs to share that number. Bodies 104 through 131 allow
one row per objective.
[Session progress](#current-progress-storage) records completion history
independently of the ordered mission list. Providers with
`special-objectives-v1` can use any unsigned 32-bit objective ID in the
assignment, offer, completion, expiry and Agent Directory hosts. Earlier providers retain IDs 0 through 31. Runtime v420 adds the wider
range.
[Native settlement](../evidence/ordinary-missions.md#special-assignment-settlement)

Confirmed Abandon can retire one of these assignments while preserving
its completion history. [Campaign abandonment](mission-contact.md#campaign-assignment-abandonment)

### Scheduled campaign expiry

`plot-scene-v14` inherits version 13 and adds
`expire_special(number) -> boolean`. It removes the first active Player
assignment with that objective number and returns true. The host returns
false if no match is assigned. The operation keeps payment, ratings,
notices, grants and the completion mask intact. A scene can publish its
own consequences alongside the removal. Manual Abandon uses its existing failure rule.

The selected scene chooses the deadline through `schedule_scene` and uses
the ordinary scheduler's strictly due dispatch. A rejected scene keeps the
assignment and deadline. Saves already retain the pending scene and mission
list, so expiry needs no new record fields.

Act 3 scene 1 expires the Player's objective 5, if assigned, before
publishing a type-0 bulletin. The Arunmor-aligned branch also sends a
warning from ARC and uses a different bulletin. Both branches schedule
Act 3 scene 2 at the current date plus a day and one scaled hour from 0
through 11. The Act 3 successors through the Act 4 handoff use the same
conversion. The startup check covers all three factions, the preserved
rewards and completion flags, and reopening after publication.
For each faction, the saved replay also places the incident before and after
the nine ordinary notifications. At deadline equality it keeps the assignment
and sends no warning. Both orders expire only objective 5 and retain one
version-report deadline, with unrelated mail preserved. Only the
Arunmor-aligned branch receives ARC's warning, which carries no access grants.
[Native scheduled expiry](../evidence/ordinary-missions.md#scheduled-campaign-expiry)

### Campaign board offers

`plot-scene-v8` inherits version 7 and adds the following hosts.

| Host | Result |
| --- | --- |
| `offer_special(number, difficulty, payment, contact, employer_key, description_key, details_key, public_key, minimum, acceptance) -> nil` | List a type-0 mission dated at the current world time. The offer uses the same objective fields and ID counter as `assign_special`. The board inserts it before the first older offer, passing any equal dates encountered in the scan. Viewing rank is 0 through 65,535. Automatic acceptance uses the same range, or -1 for Contact only. The initial maximum payment equals the listed payment. |
| `special_offer_link(number, address) -> nil` | Attach a known location to the numbered offer. |
| `special_offer_code(number, address, login, code) -> nil` | Attach an access code for a known host. An empty login selects the standalone-password protocol. |

`offer_special` requires an objective with no existing offer, assignment or
completed objective. The [repeatable delivery host](#tracer-assignment) can
issue a separate offer for the same objective. The selected board and
Contact rules move the accepted mission by ID and grant its access. Other
offers retain their own IDs and grants. Campaign reply rules can settle an
accepted assignment through the same host used for direct assignments. The
default NPC dispatch rule leaves type-0 offers on the board before
considering priority or age.

Body 105 retains type-0 offers and their terms and grants. Body 133 permits
an objective to appear in multiple offers or in both an offer and a Player
assignment. Each mission retains its own ID. Reopening restores the saved
board order and assignment list without running the issuing scene.
[Native offer placement](../evidence/ordinary-missions.md#campaign-board-placement)

### Campaign Agent status

`plot-scene-v9` inherits version 8 and adds
`set_agent_status(index, status) -> nil`. The index selects an Agent from the
same one-based scene cohort as `agent_status`. The signed 32-bit status is
visible to later operations in the scene. The selected scene decides which
Agent changes and when.

The host uses the existing status and administrator-replacement transaction.
The administrator rule sees the new status. It can appoint an existing person
or use the selected person factory for an empty pool. The scene continues
with the resulting RNG state. The Agent status, company administrators, any
new person and the scene's other effects publish together. Saves use the
existing actor and company fields.
[Status and administrator rules](records.md#selected-status-and-administrator-replacement)
[Native status change](../evidence/ordinary-missions.md#campaign-agent-status)

`plot-scene-v24` inherits version 23 and adds
`set_random_person_status(status: integer) -> integer`. Each call selects a
person through the [NPC investigator rule](npc.md#checked-npc-uptake), applies
the status through the existing administrator transaction and returns the
saved Person ID. This ID is independent of the one-based Agent index.

The default selector uses the current person-name tree and requires a
targetable person with positive Uplink rating and active status. It can
select an eligible person without Agent facts. An empty pool uses the
selected Agent factory. The next call sees the updated status, any
administrator replacements and any new people. A new Agent appends to an
already enumerated scene cohort, so previously returned Agent indices stay
valid. Selection, births and status changes use the scene's shared RNG and
publish with the whole scene. On the directory follow-up (13, 1), the
default rule makes five status-2 changes in sequence and publishes one
type-0 news item. The story reports a federal investigation into eight
deaths over two days. That event leaves the campaign phase and delivery
award as saved. Runtime v395 adds the status host.
[Native due callback](../evidence/session-start-date.md#directory-loss-report)

An already queued mission attempt can still execute for the retired Agent.
When it shares a deadline with the Directory follow-up, the scheduler uses
their saved insertion order. [Tied Directory callbacks](../evidence/ordinary-missions.md#directory-and-agent-attempt-at-one-deadline)

The full batch replay adds all nine ordinary notifications and supplies known
file history for the target bank. When retirement runs first, its newborn
Agents can open accounts at the still-running bank.
The due Agent attempt then stops the bank and the security sweep recovers it.
When the sweep and attempt come first, the bank stays offline during the
births. Both saved orders retain the Directory award and retirement bulletin.

### Campaign computer logs

`plot-scene-v10` inherits version 9 and adds these hosts.

| Host | Result |
| --- | --- |
| `location_count() -> integer` | Count the saved locations. |
| `location_address(index) -> string` | Read a one-based location in address-tree preorder. The scene chooses the index and can use the existing session RNG. |
| `append_scene_log(address, source, owner, detail_key) -> nil` | Append a type-1 entry with suspicious flag zero to a captured computer log bank. Use the current scene dispatch date. Keep the supplied raw source and owner and capture the catalog owner's default text as Data1. Data2 and Data3 are absent. |

The bank appends at its current extent and captures the independent original.
Existing slots retain their order and edited values. The scene and its log
writes publish together. An unavailable or full bank rejects the scene.
The existing log fields retain the captured text across save and reopen.

`plot-scene-v29` inherits version 28. It adds
`agent_pair_news(type, headline_key, details_key, lead_role, runner_role) -> boolean`.
It resolves the roles in argument order and captures their aliases as
`lead` and `runner` in the details. A role without a saved alias returns
false before publication. `scene_log_address(name) -> string` returns the
address of the first exact computer name when it has a captured log bank.
An absent computer or log bank returns an empty string.

In Act 1 scene 4 the default rule advances the phase and checks both roles.
When both resolve, it publishes the original bulletin and sets Revelation to
0.7 in the same update. A missing target then produces a notice and preserves
the bulletin and version without drawing RNG. The successful scene scales
three draws by the location count and appends three deletion entries
with original file names and the native log metadata. It draws one final hour and
schedules scene 5 for seven days plus that hour. The startup check covers both missing-input branches, draw order,
paired originals and reopening before dispatch and after publication.
[Native scene log writes](../evidence/ordinary-missions.md#campaign-computer-logs)

### Personal computer mail

`plot-scene-v11` inherits version 10 and adds these hosts.

| Host | Result |
| --- | --- |
| `queue_personal_mail(address, id, recipient, subject_key, body_key) -> nil` | Append a pending message to a saved personal computer. Its positive ID is unique to that computer, including after cancellation or delivery. The raw recipient is limited to 127 UTF-8 bytes. The subject and body are qualified catalog keys with default text limited to 127 and 4,096 bytes respectively. |
| `personal_mail_state(address, id) -> string` | Report `pending`, `cancelled` or `absent` for that computer and ID. The scene chooses which message to check. |

`plot-scene-v13` inherits version 12. It adds
`send_personal_mail(address, id, recipient_index, sender, sender_key) -> integer`.
The scene selects the Player with index zero or a captured Agent using the
same indices as `notice`. The stored raw recipient labels the outgoing row.
Delivery reuses the queued subject and body and the normal notice sender and
catalog-name inputs. The returned notice ID accepts `notice_link` and
`notice_code`. A row with no pending copy returns zero. An unknown row
rejects the scene. In version 13, `personal_mail_state` also returns `sent`.
Older scene providers see a sent row as absent and its ID stays reserved.

The queue holds up to four visible pending rows per computer and 256 total
records, counting each additional pending copy and each cancelled or sent row.
Delivery publishes the message, its grants and the sent status together.
A failed scene leaves the queue and inbox
untouched. [Mail Settings](authentication.md#plot-personal-computer) can
cancel a pending row on the current authenticated computer.

Body 106 preserves pending and cancelled rows with a boolean cancellation
field. Body 107 stores the explicit `pending`, `cancelled` or `sent` status
for every row when the queue contains a sent message. Both retain row order
and catalog references. Older bodies start with an empty queue.

Runtime v460 adds `queue_repeatable_personal_mail` for `plot-scene-v41`.
It takes the same arguments as `queue_personal_mail` and adds a pending copy
if the existing row has the same recipient and catalog references. Delivery
or cancellation consumes one pending copy. A cancellation stays recorded
and `personal_mail_state` reports it ahead of any remaining pending copies.
Otherwise a remaining copy reports `pending` even after an earlier send.
Mail Settings captures the pending rows when it opens and uses one control
set for all copies of each row. Cancellation or delivery removes that control
set for the current visit. Reopen Mail Settings to see newly queued rows or
remaining copies. A world update carries the computer and ID of each
delivered queue row to Desktop so it can prepare control retirement before
publishing the delivery. This covers a send and
replacement in the same update, even when the saved queue compares equal.
Body 134 adds a positive `additional_pending` count to rows with extra copies.
Omitting the count retains the original single-row interpretation.

`plot-scene-v31` adds these hosts in runtime v405.

| Host | Result |
| --- | --- |
| `personal_mail_address(id, recipient) -> string` | Find the computer for a unique match of the positive ID and raw recipient. An absent row returns an empty string. Ambiguous matches reject the call. |
| `agent_alias(index) -> string` | Read the saved alias of the indexed Agent. |
| `deliver_agent_mail(index, address, id, sender_key, subject_key, body_key) -> integer` | Stage a Player notice from the indexed Agent with the saved alias in the sender catalog argument. A supplied address must identify the Agent's own queued row. Consume one pending copy, or return zero if none remains. An empty address delivers directly. The scene supplies the final delivery text and can add links and codes to the returned notice. |
| `campaign_computer_address(name) -> string` | Return the address of the first exact saved computer name, or an empty string. This lookup also serves campaign replies. |

Runtime v461 adds `personal_mail_cancelled(id, recipient) -> boolean` for
`plot-scene-v41`. It matches a positive ID and exact raw recipient across
all homes and returns whether any matching row has saved cancellation.

Act 1 scene 5 appends a copy of rows 1 and 2 at the lead's home on each
dispatch. In scene 7 the base rule checks saved cancellation for row 2
and the warning recipient across homes before resolving the current lead
and the ARC mainframe. It sends the warning with the mainframe link and
code, using the current lead's saved alias and scene 2 personal password.
Delivery consumes one pending copy at the current lead's home when
available. Mail Settings displays any remaining copy on the next visit.
Delivery proceeds directly when that home has no pending copy.
Both the cancelled and delivered paths schedule scene 8 for
two hours plus one drawn hour from 0 through 11. An unavailable lead or
mainframe produces an inquiry notice before delivery.
An unavailable home produces the notice after delivery. Compatibility
failures exit before the successor draw.

The saved scene 7 replay starts with the pending warning from the inquiry
loss. It checks delivery and cancellation on either side of the nine ordinary
notifications. Delivery consumes one warning and grants the ARC link and
lead-derived code. Cancellation keeps the cancelled row. Both paths retain
unrelated messages and one scene 8 deadline after reopening.

Scene 8 reads the same saved cancellation. An uncancelled warning produces
one dated bulletin. Both branches draw one hour from 0 through 11 and
schedule Act 2 scene 1 at the current date plus three days and that hour.
The deadline runs through the same scheduler after reopening. The saved
replay checks both notification orders with and without the cancellation
marker. A cancelled warning leaves exactly the ordinary news and retains one
closure deadline.
[Native mail callbacks](../evidence/ordinary-missions.md#campaign-personal-mail)

### Campaign Agent actions

`plot-scene-v12` inherits version 11 and adds these hosts.

| Host | Result |
| --- | --- |
| `connect_agent(index, address) -> nil` | Run the selected [NPC connection rule](npc.md#npc-file-attempts-and-bounce-evidence) for the indexed Agent and a captured target computer. Consume the scene's current RNG and resume the scene from the rule's final RNG state. Publish the paired route logs and the Agent's final local connection state. |
| `deposit_agent_file(index, title, size, encryption, version, growth) -> nil` | Grow the indexed Agent's saved personal file bank by the supplied nonnegative memory count and insert a type-1 file at the first fit. Size is positive and independent of growth. Compression and software type are zero. The title is the stored filename. |

The scene chooses the Agent, target, metadata and order. Both operations
prepare against the scene's private world. An invalid target, rejected route
or failed file insertion rejects the scene. Publication preserves the
Player's connection and the existing file bank and IDs. The existing save
fields retain the Agent's final route, logs and file.

Runtime v470 adds `plot-scene-try-agent-file-v1` for version 41
providers. Providers declaring this feature receive
`try_deposit_agent_file(index, title, size, encryption, version, growth) -> boolean`
in place of `deposit_agent_file`, with the same inputs and validation.
It keeps the requested bank growth and returns false
when a valid file cannot be placed. An invalid target, metadata or growth
still rejects the scene. The default Act 1 scene 5 uses this operation so
the lead's mail, status, bulletin and scene 7 deadline survive a placement
miss.

`plot-scene-v30` adds `agent_personal_address(index) -> string`. It returns
the indexed Agent's own captured personal computer address when the computer
and its file bank are available. An unavailable home returns an empty string.


In Act 1 scene 5 the default rule connects the saved lead to ARC and appends
a separate paired copy log before checking the lead's home. A missing home
keeps those changes and sends the inquiry notice. Success grows the home
bank by five units and deposits `r7-manifest.dat` with size 3, encryption 5
and binary32 version 0.7. The rule queues both personal mail rows, sets the
lead's status to 2 through administrator replacement, and publishes a
bulletin with the saved alias. It schedules scene 7 for five days plus one
drawn hour from 0 through 11.
[Native connection and deposit](../evidence/ordinary-missions.md#campaign-agent-actions)

### Campaign program versions

`plot-scene-v15` and `plot-reply-v7` inherit their previous contracts and
add these hosts. `campaign-program-versions-v1` allows any program ID
using 1–64 ASCII letters, digits, periods, underscores or hyphens.
The session registry can hold up to 64 entries. Campaign callbacks share
these IDs. Earlier scene and reply providers accept `revelation` and `faith`.
Opening version 4 uses the same hosts.

| Host | Result |
| --- | --- |
| `campaign_program_version(program) -> number` | Return the saved binary32 value as a Lua number. Return -1 for an unknown historical value. |
| `set_campaign_program_version(program, version) -> nil` | Store a finite nonnegative number as binary32 in an initialized campaign. The scene or reply owns any prerequisites, upgrades and reductions. |

Each value is immediately visible to the current callback. Accepted
versions publish with the assignment, mail and any other scene effects.
A failed callback leaves both the prior version and the pending work intact.
Body 126 saves the named registry, including an initialized campaign with
no versions. The reader also accepts the dedicated Revelation and Faith
fields from bodies 95 and 108. The writer can use those fields when the
registry contains Revelation and has no other IDs besides Faith. A
missing Faith value stays unknown. Reopening preserves the registry
without calling the campaign initializer. Runtime v418 adds named IDs
and Lua-owned initial versions.
[Native version fields](../evidence/ordinary-missions.md#campaign-program-versions)

### Publishing the program version report

`plot-scene-v34` inherits version 33 and adds `publish_version_report(address) -> boolean`.
It returns false for an address outside the canonical Uplink Internal Services
role. Each successful call adds one menu entry and publishes the shared
report on that service.

A provider with `campaign-version-report-v1` stages up to four ordered rows
using `version_report_row(program, label_key)`. The program is an ID in the
named registry and the label is a qualified catalog key. Publication requires
at least one row. Each entry displays the current version or Unknown.
The base scene publishes Faith followed by Revelation.

A provider declaring `version-report-entries-v1` reads the current
total through `version_report_entries()` and calls
`publish_version_report(address, entries)` with the desired total. The host
requires a positive uint32 total for a successful publication. Lua adds one
entry in the bundled scene. Earlier providers keep the one-argument call,
which adds one entry. All entries use the latest rows.

Rows use the report record introduced in body 127. The total uses
`version-report-entries` in the `hacker-elite` campaign namespace. Reports
with rows and an absent total count as one entry. The reader maps the body
123 unlock to the default rows and adds one to the body 131
`campaign_version_report_extra_entries` field when importing the total.
The legacy extra count must be positive and fit the total range with rows
present. If both forms are present, they must agree.

Act 3 scene 2 publishes the Arunmor research story before the story announcing
the report. It resolves the Uplink service by its raw computer name and adds
the report entry, then schedules scene 3 for two days and one drawn hour from 0
through 11. An absent service leaves both stories and sends the compatibility
notice. A failed repeat keeps earlier report entries, row definitions and
findings deadlines. The scheduler consumes the failed scene without drawing
or adding another deadline. On success the event removal, stories, entry and
successor publish in the same world update.
The saved callback replay places the report on either side of the nine
ordinary notifications. Both orders preserve the two stories, the ordered
Faith and Revelation rows, and one findings deadline across reopening.
The [Internal Services page](services.md#campaign-program-version-report) displays
the saved versions on entry. [Native scene](../evidence/ordinary-missions.md#act-3-services-update)

### Arunmor's findings

Act 3 scene 3 publishes one type-0 bulletin. For an Arunmor-aligned Player, the
article describes the agents already working on the response. The other paths
mention planned board work and the remaining 48-hour window on the 25,000c
reward. The scene schedules Act 3 scene 4 for two days and one drawn hour from 0
through 11. The bulletin and successor publish in the same world update.
The saved callback replay ties findings with all nine ordinary notifications.
When findings runs first, housekeeping removes the aged story that the new
bulletin displaced. When housekeeping runs first, it retains that story. Both
orders preserve the bulletin and the federal investigation deadline on reopen.
[Native scene](../evidence/ordinary-missions.md#act-3-findings-bulletin)

### Federal investigation bulletin

`plot-scene-agent-name-news-v1` requires `plot-scene-v41` and adds
`agent_name_news(type, headline_key, details_key, saved_role) -> boolean`.
It can read the live Person name from a saved
Agent role and pass it as the `person` details argument. An unavailable name
returns false without publishing.

Runtime v466 adds `plot-agent-name-snapshot-v1`, which requires the news host
and adds `remember_agent_name(role, index) -> nil`. Providers that also opt
into [plot-person-name-v1](#arcs-jury-assignment) capture the name with
`remember_agent`. The name belongs to a saved role-to-name table. Body 137 stores up to 256
`plot_agent_names` rows with unique roles and nonempty Person names of up to
127 UTF-8 bytes. Names can persist independently of Person IDs. With this feature,
`agent_name_news` uses the saved name first, then falls back to the live
Person name for older saves.

Act 1 scene 2 captures the name for `opening-lead`. Act 3 scene 4 uses it for
the type-0 federal investigation bulletin. A save with neither a name nor a
known lead gets the general report. Already published alias-based reports
retain their original catalog key and argument.
Both paths draw one hour from 0 through 11 and schedule Act 4 scene 1 for
that offset after two days. Each saved findings or investigation deadline
publishes its own bulletin and successor, including equal-date findings.
The investigation replay also ties the scene with all nine ordinary
notifications. The report uses the captured name even when its Person role
is absent. Both callback orders retain the report and the Tracer deadline
on reopen.
[Paired deadline check](../evidence/ordinary-missions.md#paired-findings-and-federal-investigation-deadlines)

[Linux scene](../evidence/ordinary-missions.md#act-3-federal-investigation) ·
[macOS report and reload checks for all three factions](../evidence/ordinary-missions.md#macos-findings-and-federal-investigation)

### Tracer assignment

Act 4 scene 1 creates or reuses the Arunmor File Server and attempts to
place the 3 Gq RevelationTracer 1.0 executable, even if the server is
offline. If the executable cannot fit, the scene preserves the bank and
continues with the account, assignment and deadlines.
The mission links to ARC Internal Services and the delivery server in that
order. Only the delivery server gets a code. An Arunmor ally receives the
assignment and both grants immediately. Other players receive a board offer
with visibility rank 10 and automatic acceptance rank 99. Its base payment
is 10,000 credits and the saved Contact ceiling is 11,000.

The board path queues `(4, 13)` for seven days plus scaled R(2) hours. Both paths
queue `(4, 7)` for four days plus scaled R(5) hours, consuming this draw
after the board-only draw when both apply. Scene 7 runs the
[Darwin branch](#darwin-assignment). A missing ARC computer leaves the delivery
setup already performed and publishes the two compatibility notices.
The assignment, grants and deadlines use their existing saved forms.
The Tracer replay ties the scene with all nine ordinary notifications. Both
orders retain the delivery account and Darwin deadline on reopen. The ally
keeps the assignment and access grants. The board offer keeps its private
grant and separate expiry deadline.

`plot-scene-v35` inherits version 34 and exposes `campaign_computer_address`
and two delivery hosts in runtime v423.

| Host | Result |
| --- | --- |
| `issue_special_program_delivery(id, difficulty, payment, contact, employer_key, description_key, briefing_key, target, source, login, password, overview_key, minimum_rank, accept_rank)` | Issue a two-link objective using the known target and verified File Server account. The briefing receives `contact`, `computer`, `source` and `target`. Pass an empty overview for a direct assignment with immediate grants. Otherwise publish a board offer with the given overview and ranks, and grant access only on acceptance. |
| `special_contact_terms(objective, maximum_payment, money_key, target_key, security_key)` | Add the negotiated payment ceiling and three catalog answers to the first assignment for that objective, or the first offer if no assignment exists. |

`repeatable-program-delivery-v1` extends scene version 35 and later in runtime
v453. `issue_repeatable_program_delivery` takes the same arguments as
`issue_special_program_delivery` and returns the new mission ID. An earlier
assignment, offer or completion for the same objective still permits issue.
`special_mission_contact_terms(mission_id, maximum_payment, money_key, target_key, security_key)`
attaches Contact terms to that specific special mission. The base Tracer
scene uses these hosts. Each dispatch places a program when space permits,
creates its own account, and queues its own successors.

`plot-scene-v36` adds `expire_special_offer(objective) -> boolean` in runtime v424.
It removes the first matching board row if present. Existing assignments and
completion records stay as saved.

Act 4 scene 13 advances the phase and checks the board offer. If it removes
the row, it schedules scene 4 after scaled R(6) hours, sets the base
pack's `tracer-resolved` flag and raises known Faith by 1.0. It consumes no
draw when there is no matching board row. The expiry awards no
Player payment or objective credit. A [matching Player reply](mail.md#tracer-confirmation)
uses the same resolution flag with its own deadline and payment path.
The Tracer replay also stages a late tie with all nine ordinary callbacks.
The offer is 31 days old and in the second board row. If ordinary housekeeping
runs first, it removes the offer and scene 13 advances without raising Faith
or queuing the bulletin. If scene 13 runs first, it removes the offer and
publishes both effects. The results survive reopening.
Scene 4 publishes the report of an intrusion at ARC Internal Services. It
draws no random value and schedules no successor.

[Native scene and factory](../evidence/ordinary-missions.md#campaign-program-delivery)

### Darwin assignment

Act 4 scene 7 gives ARC allies objective 6, a direct assignment with difficulty
10 and payment of 15,000 credits. It creates or reuses the ARC File Server,
uses four scaled letter draws in reverse order for the `temp` account suffix, and adds the
account with security 3. The Player receives the Darwin LAN and File Server
links in that order. The code belongs to the File Server. The briefing names
both sites and includes the issued login and password.

The Darwin LAN receives nine type-1 fragments numbered 0 through 8, using
the first four bytes of its company name as the filename prefix. Each occupies
10 Gq and has encryption 5, compression 0, version 1.0 and software type 0.
A repeat dispatch appends an assignment, a login record and another nine
fragments. Each issue queues its own scene 2 deadline.
The bank grows by one fragment's size when there is no contiguous placement.
A missing LAN advances the phase, sends two compatibility notices and ends
the callback before any file, account, random draw or follow-up deadline.
[Failed Darwin issuance](../evidence/ordinary-missions.md#darwin-issuance-when-the-research-site-is-missing).

The other faction paths set the base pack's `darwin-resolved` key, raise known
Revelation by 2.0, and schedule `(4, 10)` after scaled R(6) hours. Both successful
paths then schedule `(4, 2)` four days later plus scaled R(12) hours. The [ARC delivery reply](mail.md#darwin-delivery-reply)
queues its own scene 10 deadline after settlement. Scene 10 publishes the
Digital Life research bulletin without drawing or scheduling another event.
Scene 2 prepares the [Arunmor assignment](#arunmors-controlled-test).
The saved Darwin replay ties issue with all nine ordinary notifications. In
both orders the ARC branch retains the nine fragments, assignment and access
grants. The Arunmor branch retains its Revelation update and research bulletin
deadline. Both retain the controlled-test deadline across reopening.

`plot-scene-v37` inherits version 36 and adds three hosts in runtime v425.

| Host | Result |
| --- | --- |
| `campaign_computer_company(address)` | Return the captured computer's raw company name. |
| `deposit_mission_data(address, title, size, encryption)` | Put a nonzero-size data file in the existing computer bank, growing by the file size only when placement needs it. The file uses type 1, compression 0, version 1.0 and software type 0. |
| `assign_special_data_delivery(id, difficulty, payment, contact, employer_key, description_key, briefing_key, target, source, login, password)` | Give a direct assignment linking the collection site and the verified File Server, with the code for the latter. The briefing receives `contact`, `computer`, `target`, `source_computer`, `source`, `login` and `password`. |

The base rule uses the repeatable credentialed delivery host with an
empty overview to issue each assignment directly to the Player.
[Native Darwin scene and factory](../evidence/ordinary-missions.md#darwin-assignment).
[Paired Darwin assignments](../evidence/ordinary-missions.md#paired-darwin-assignments).

### Arunmor's controlled test

Act 4 scene 2 resolves Arunmor Internal Services and the File Server used by
Tracer. It adds a 3 Gq Revelation 1.0 executable if the existing bank has room.
The scene scales four letter draws in reverse order for the `temp` login suffix and
records an account with security 3. It issues objective 2 with difficulty 10,
payment of 30,000 credits and a Contact ceiling of 33,000. The two mission
links and briefing identify the target and the File Server, with one code for
the File Server. The brief includes the source login and password.

Arunmor allies receive the assignment and access immediately. Other factions
get a board offer with visibility rank 10 and automatic acceptance rank 99.
That path schedules `(4, 14)` seven days later plus scaled R(2) hours. Both
paths then schedule `(4, 8)` four days later plus scaled R(5) hours.
The saved handoff replay ties the controlled-test scene with all nine ordinary
notifications. Both orders preserve Tracer's offer, account and program while
adding the new delivery. The allied assignment publishes the new access. The
board offer keeps it private and retains its separate expiry deadline after
reopening.

An absent target or delivery server produces two compatibility notices before
the deposit, account or draws. [Delivery failure and reopening](../evidence/ordinary-missions.md#leader-and-infiltration-when-a-delivery-site-is-missing).

A full existing bank still allows the account, objective and deadlines.
Each repeated dispatch attempts another program
deposit and gives its new assignment or offer a separate login and deadline.

[The reply](mail.md#arunmors-controlled-test-reply) can settle objective 2
and queue scene 5. Scene 14 advances the phase and removes a matching board
offer if it remains unaccepted. A removal records `leader-resolved`, adds
1.0 to known Faith and queues scene 5 after a draw of 0 to 5 hours. It pays
nothing and leaves accepted assignments and objective credit alone. A
successful reply before acceptance leaves the offer on the board. If it
expires there, scene 14 adds another 1.0 to Faith and queues a second
arrest bulletin. Scene 5 advances the phase and publishes the bulletin
as type-0 news.
The separate [scene 8 deadline](#arcs-jury-assignment) runs regardless of this outcome.
The saved expiry replay stages a 31-day-old controlled-test offer. Ordinary
housekeeping leaves the first row alone and can remove the controlled-test
row first. That order advances the campaign phase without a Faith increase,
bulletin deadline, or RNG draw. Campaign expiry first adds 1.0 Faith and
queues the arrest bulletin. Both outcomes survive reopening.

`plot-scene-v38` inherits version 37 in runtime v427.

| Host | Result |
| --- | --- |
| `try_delivery_program(address, title, size, version, software_type) -> boolean` | Use the same file placement as `delivery_program`. An unavailable placement returns false and leaves the bank intact. Runtime v494 accepts version zero through this host. |
| `issue_credentialed_program_delivery(objective, difficulty, payment, contact, employer_key, description_key, briefing_key, target, source, login, password, overview_key, minimum_rank, accept_rank)` | Issue the same direct assignment or board offer as `issue_special_program_delivery`. The briefing also receives `source_computer`, `login` and `password`. |

With `repeatable-program-delivery-v1`, runtime v454 adds
`issue_repeatable_credentialed_delivery` for scene version 38 and later.
It takes the same arguments and returns the new mission ID with credential
arguments in the briefing. The base Leader and Infiltration scenes attach
Contact terms to that ID using `special_mission_contact_terms`. Existing
offers or assignments can share the objective and retain their own login.

[Native Act 4 scene 2](../evidence/ordinary-missions.md#arunmor-controlled-test)

### ARC's jury assignment

Act 4 scene 8 issues objective 7 to ARC allies. It selects a targetable
person with status zero, checks their personal computer, then selects a
running, targetable type-mask-8 computer outside Government. Both scaled draws
use name-index preorder. An empty eligible person pool creates an ordinary
person. An empty bank pool draws a company from the full company name index,
retrying excluded and type-zero companies, then creates a public bank.
An unavailable personal computer or fallback owner produces a compatibility
notice and ends the scene before scheduling a successor. When the home is
missing, the selected name and any previous bank address survive saving.
[Native missing-home assertion](../evidence/ordinary-missions.md#jury-issuance-when-the-selected-home-is-missing).

The direct assignment pays 20,000 credits at difficulty 10 and grants links
to the bank and home, in that order. It grants no access codes. The base
provider captures the selected person's real name under `jury-target`
before checking the home. It keeps the ID in the campaign state under the
same key for compatibility. The bank address is stored as text under
`jury-bank` in the same namespace. The reply adapter can read older
four-chunk captures (`jury-bank-1` through `jury-bank-4`). Earlier scene
providers retain the `scene_address_chunk` host. Each successful
dispatch appends an assignment with its own briefing, links and scene 3
deadline. The [reply](mail.md#arcs-jury-reply) resolves the latest selection.
The saved Jury replay ties the scene with all nine ordinary notifications
from empty candidate pools. Jury first creates an ordinary target and NPC
dispatch then creates an Agent. Dispatch first creates one Agent that Jury
selects. Both outcomes retain the selected name, bank and links on reopen.

For the other factions, the scene marks `jury-resolved`, subtracts 1.0 from
known Faith with a 0.2 floor, and draws scaled R(3) hours for scene 11. Both
successful paths queue scene 3 four days later plus scaled R(12) hours.
Scene 11 advances the phase and publishes the arrest of Arunmor's technical
director as type-0 news. It draws no successor. The separate [scene 3 deadline](#arunmors-revelation-research-assignment) issues the next assignment.

`plot-scene-v39` inherits version 38 in runtime v428. It adds these hosts.

| Host | Result |
| --- | --- |
| `scene_person_count()`, `scene_computer_count()` | Refresh the corresponding name-index preorder and return its length. Positions start at 1. |
| `scene_person_id(position)`, `scene_person_targetable(position)`, `scene_person_status(position)` | Read the person ID, targetability or saved status. A non-person entry has ID 0. An unknown status produces an error. |
| `scene_person_has_home(person)`, `create_scene_person()` | Check the captured personal computer or create an ordinary person through the selected factory and return the new ID. |
| `scene_computer_text(position, field)`, `scene_computer_type(position)`, `scene_computer_available(position)` | Read raw `name`, `company` or `address`, type mask or running and targetability facts. |
| `scene_address_chunk(address, chunk)` | Read chunk 1 through 4 of a captured location key as six raw bytes in a nonnegative integer. The first byte occupies the least significant eight bits. Missing bytes are zero. |
| `create_scene_public_bank(company)` | Create and return the address of a bank through the selected public bank factory. |
| `assign_special_person_at(id, difficulty, payment, contact, employer_key, description_key, briefing_key, person, address)` | Give a direct objective linking the specified site and the person's home with no codes. The briefing receives `person`, `home`, `computer`, `target` and `contact`. |

Runtime v458 adds `assign_repeatable_special_person_at` for `plot-scene-v41`
with `repeatable-special-v1`. It takes the same arguments as
`assign_special_person_at` and can append an assignment for an already
assigned or completed objective. A matching board offer still blocks issuance.

Runtime v469 adds `plot-person-name-v1`. A `plot-scene-v41` provider can call
`remember_scene_person_name(role, person_id) -> nil` to capture a Person
name under a saved plot role. A zero ID clears the role's name. With both
`plot-person-name-v1` and `plot-agent-name-snapshot-v1`, the existing
`remember_agent` host captures the Agent's name as part of assigning the
role. That binding takes over from `remember_agent_name`. All names use
the existing [body 137 table](#federal-investigation-bulletin).

[Native assignment and faction split](../evidence/ordinary-missions.md#arc-jury-assignment)
[Paired Jury assignments](../evidence/ordinary-missions.md#paired-jury-assignments)

### Arunmor's Revelation research assignment

Act 4 scene 3 resolves ARC's LAN and the existing Arunmor File Server in
that order. If either is absent, it posts two compatibility notices and
ends the scene before consuming draws. [Delivery failure and reopening](../evidence/ordinary-missions.md#leader-and-infiltration-when-a-delivery-site-is-missing).

It scales four letter draws in reverse order for the temporary File Server
login and adds the `infiltrate` account
with security 3. It deposits the nine 10 Gq encrypted Revelation fragments
with indices 0 through 8 into the existing ARC LAN bank. Each file grows the
bank by 10 Gq only if it cannot fit. It leaves the File Server's data intact.

Objective 3 has difficulty 10, payment of 30,000 credits and a Contact
ceiling of 33,000. The assignment grants the LAN and File Server links and
only the File Server access code. Arunmor allies receive it directly. Other
players get a board offer with visibility rank 10 and automatic acceptance
rank 99. The board path queues scene 15 after seven days plus scaled R(2) hours.
Both successful paths queue scene 9 after four days plus scaled R(5) hours.
The expiry draw comes first when present.
The [delivery reply](mail.md#revelation-research-delivery-reply) can settle
objective 3 and queue scene 6. Scene 15 advances the phase and removes the
board offer if it remains unaccepted. A removal marks `infiltration-resolved`,
adds 2.0 to known Faith and queues scene 6 after 0 to 5 drawn hours, without
paying or awarding the objective. Scene 6 publishes a type-0 story about
the ARC mainframe and queues no successor. The [scene 9 deadline](#shinyhammer-assignment) is separate.
Each repeated dispatch deposits all nine fragments, creates a separate
File Server login and keeps its own mission and deadlines.
The saved expiry replay also ties scene 15 with all nine ordinary callbacks
on a 31-day-old Infiltration offer. Either order removes the offer. Faith
increases by 2.0 and the ARC-mainframe bulletin is queued only when scene 15
runs first. Both outcomes survive reopening.
The saved Infiltration replay ties issue with all nine ordinary notifications.
Both orders retain the new ARC fragments and login alongside the previous data
on each site. The allied assignment publishes access immediately. The board
offer leaves existing access unchanged and retains its own expiry. Both retain
the ShinyHammer deadline on reopen.

`plot-scene-v40` inherits version 39 in runtime v430. Its
`delivery_account(address, login, password, security)` also accepts a
captured File Server that is offline. It updates the records without
starting the server. File placement still uses the existing checks.

[Native assignment and deadlines](../evidence/ordinary-missions.md#arc-infiltration-assignment)

### ShinyHammer assignment

Act 4 scene 9 issues objective 8 directly to ARC allies. It resolves the
existing Arunmor LAN and deposits ten Faith files, indexed 0 through 9.
Each uses the first four bytes of the computer owner's raw name as its
prefix. It draws 1 plus scaled R(10) Gq for the size, then scaled R(5) for encryption.
A placement miss grows the existing bank by the incoming file's size.
The assignment pays 30,000 credits at difficulty 15. The briefing names
the target and the requested disruption. It grants no link or access code.
Each ARC dispatch appends another assignment and another ten files with
the same numbered names, while retaining earlier files and assignments.
A missing LAN produces two compatibility notices and ends the scene
before any draws or deadlines.

For other factions, the scene records `shiny-hammer-resolved`, subtracts
1.0 from known Faith with a 0.2 floor, and draws scaled R(3) hours for scene 12.
This path uses the saved faction and Faith regardless of the LAN's presence.
Both successful paths queue Act 5 scene 1 ten days later plus a separate
scaled R(12) hour draw. The [ShinyHammer reply](mail.md#shinyhammer-reply)
can also queue scene 12. That scene advances the phase and publishes a
type-0 report on the disruption at Arunmor's LAN. It schedules no successor.
[Act 5 scene 1](#revelation-launch-warning) is a separate deadline.
The saved ShinyHammer replay ties issue with all nine ordinary notifications.
Both orders preserve the ARC assignment and its ten new Faith files, or the
Arunmor Faith floor and report deadline. The launch warning and existing access
survive reopening in all four branches.

[Native scene and factory](../evidence/ordinary-missions.md#shiny-hammer-assignment)
[Paired ShinyHammer assignments](../evidence/ordinary-missions.md#paired-shinyhammer-assignments)
[Missing LAN by faction](../evidence/ordinary-missions.md#shinyhammer-issuance-without-the-arunmor-lan).

### Revelation launch warning

Act 5 scene 1 advances the campaign phase and publishes one type-0
article about a possible Revelation launch. It draws scaled R(6) hours and
saves Act 5 scene 2 as a separate deadline. All factions
follow the same path. Scene 2 starts the [faction-specific launch](#revelation-launch).
The saved replay checks the warning before and after the nine ordinary
notifications. When the warning runs first, housekeeping removes the aged
story it displaced. When the warning runs last, the surrounding news matches
an ordinary-only replay, including any recovery reports. A zero-hour launch
remains pending at the warning tick and survives reopening.

[Native warning and deadline](../evidence/ordinary-missions.md#revelation-launch-warning)

### Revelation launch

Act 5 scene 2 retires the first active assignment for each of objectives
1, 2, 3, 6, 7 and 8 in that order. Another assignment for the same objective
remains until a later launch or other outcome removes it. Board offers,
ratings and balance are preserved. Unaligned players keep their speed and
queue scene 4 after scaled R(2) hours.
[Repeated ARC retirement](../evidence/ordinary-missions.md#act-5-retirement-of-repeated-arc-assignments)
covers the saved assignments across two launches.

ARC allies receive the 3 Gq Revelation Tracker v1.0 attachment followed
by the 3 Gq executable at the known Revelation version. Each notice retains
its attachment if there is no contiguous space to install its file. With
one free 3 Gq run, only the tracker installs. The personalized
GrandTour assignment has objective 9, difficulty 20, a 50,000-credit
payment and no site grants. The scene sets normal speed. It queues
scene 5 after `truncate(3 - (Faith - Revelation))` minutes and scene 6
independently after 15 minutes. Each ARC launch appends another assignment
with its own ID, sends both notices and schedules its own two deadlines.
The first defeat leaves later events pending in the frozen standalone save.
The launch reads Faith at dispatch. A co-due Infiltration offer expiry
affects the first outbreak deadline when the expiry runs first.
[Saved callback order](../evidence/ordinary-missions.md#infiltration-expiry-at-the-arc-launch-deadline).
The [launch notification check](../../tests/session_startup_campaign_endings.cpp)
reopens a saved launch before and after the batch of nine equal-date ordinary
callbacks. Both cases retain the GrandTour assignment and the insertion order
of the campaign and recurring successors.
The [earned GrandTour replay](../testing/recipes.md#grand-tour-resume) also
opens a branch with one free 3 Gq run immediately before launch. It retains
both attachments, the installed tracker and the unfinished assignment through
reopening and the defeat deadline.

Arunmor allies use the existing File Server. The scene formats its bank,
tries to place the tracker and known Faith executable in that order,
and adds a temporary `faithinchaos` account with security 3. It issues
objective 4 with the same difficulty and payment, grants the File Server
link and code, and sets normal speed. It draws three targets through
the selected mask-6 chooser. A running infected site can be drawn again.
A clean site records the infection and its date. Revelation versions up
to 1.0 take the site offline, format its files, clear its logs and
publish a type-6 article about damage to the target and nearby systems.
The article uses the same exposure-2 details as the Act 2 launch and
Console. Later versions defer those effects. These seeds leave the Player's
attempt count unchanged. The scene then
queues scene 5 after `truncate(3 - (Revelation - Faith))` minutes and
scene 6 independently after 10 minutes. Each Arunmor launch replaces the
File Server's files and appends an assignment with its own credentials and
deadlines. Earlier File Server accounts remain usable, including when a
new draw repeats a login. Each briefing retains its own password. The
remembered code follows the latest grant for a shared login at that server.
CounterAttack also issues at Faith 0.0. Its delivery bank retains the exact
version through saving and reopening. At Revelation 3.0, that launch queues
scene 5 at the launch date and scene 6 ten minutes later.
[Zero-Faith replay](../evidence/ordinary-missions.md#counterattack-with-faith-00).

Both allied branches keep signed minute offsets. A zero-minute first tick
stays pending at the launch date. An overdue tick can run on the conditional
second pass of that update. The recurrence interval has a one-minute minimum.
An absent Arunmor File Server produces two compatibility notices before
equipment, speed or further deadlines. A save lacking required versions receives a
compatibility notice. The [recurring outbreak](#recurring-revelation-outbreak)
uses the scene 5 deadline. The [tracker](tasks.md#revelation-tracker) opens
from Software after installation. The [aftermath scenes](#revelation-aftermath)
publish the resulting news.

`plot-scene-v41` inherits version 40 in runtime v431 and uses the shared extended arithmetic hosts.

| Host | Result |
| --- | --- |
| `set_campaign_speed(speed)` | Set the staged session speed from 0 to 4. Existing HUD controls present the committed speed. |
| `assign_special_for_player(id, difficulty, payment, contact, employer_key, description_key, briefing_key)` | Give a direct assignment and supply `player` alongside `contact` in the briefing. |
| `assign_special_delivery_with_credentials(id, difficulty, payment, contact, employer_key, description_key, briefing_key, address, login, password)` | Give a direct assignment with a File Server completion target, link and checked code. Supply `address`, `login`, `password` and `contact` in its briefing. |

Under version 41, `format_delivery_bank` and `try_delivery_program` can
operate on a captured offline File Server without restarting it.

With `repeatable-special-v1` and `plot-scene-v41`,
`assign_repeatable_special_for_player`,
`assign_repeatable_special_delivery_with_credentials` and
`assign_repeatable_special` take the same arguments as
their original hosts. Each appends a distinct assignment even if the
objective is already assigned or completed. A board offer for the same
objective still conflicts. The base scene uses these
operations for GrandTour, CounterAttack and ShinyHammer. Each assignment
uses the existing save schema.

[Native launch and faction branches](../evidence/ordinary-missions.md#revelation-launch).
[Paired ARC launches](../evidence/ordinary-missions.md#paired-arc-launches).
[Paired Arunmor launches](../evidence/ordinary-missions.md#paired-arunmor-launches).

### Recurring Revelation outbreak

Act 5 scene 5 makes one direct Revelation launch at a mask-6 target during
CounterAttack. An already infected target consumes the selection. During
GrandTour it multiplies a fraction from the 31-bit session stream by the
tracked list length, truncates to a zero-based position, and runs Faith
at the campaign version. The position can name a stopped computer or a
clean campaign notice. An empty list consumes no draws. Both branches
queue one repeat after
`max(1, truncate(3 - (active version - opposing version)))` minutes.
The unaligned branch ends the tick without queuing a repeat. An armed
`skip-outbreak-tick` campaign key is cleared and the tick ends before any
draw. The [Act 5 deadline](#revelation-deadline-and-counterattack-recovery)
arms that key.

The [scheduled Faith check](../../tests/console_page.cpp) reopens an outbreak
tied with NPC dispatch. Investigator selection consumes its draw even when the
board is empty. When NPC dispatch runs first, Faith sees the next sample and
can select a different infection. Both recurring successors retain their
insertion order across reopening.

Runtime v432 adds `plot-scene-faith-v1` for scene providers with
`plot-scene-v41`. `tracked_infection_count() -> integer` returns the stored
list length, or zero if the history is unknown. `run_tracked_faith(index, version) -> nil`
takes a one-based position in the live list and a finite nonnegative
version in binary32 range. It invokes the selected `world.plot-program`
cleanup provider with title `Faith` and idle trace on the same world, queue
and RNG stream. That invocation exposes cleanup operations, including
disinfection of a stopped target. Recovery callbacks receive the
`program` phase and the remaining list length. An unavailable provider or
failed callback rejects the candidate.

[Native recurring outbreak](../evidence/ordinary-missions.md#recurring-revelation-outbreak)

### Revelation aftermath

Act 5 scene 3 advances the phase and publishes the containment report.
Scene 4 publishes the widespread-damage report and advances to its own
phase. Both add a single type-0 article and queue Act 6 scene 1 two days
later plus scaled R(12) hours. These scenes leave awards and
infection state to the rules that scheduled them.

The unaligned launch schedules scene 4. The saved unaligned replay ties that
report with the nine ordinary notifications in both orders. The outbreak
article and first Act 6 investigation deadline survive reopening. The
[CounterAttack recovery](#revelation-deadline-and-counterattack-recovery)
schedules scene 3. The earned recovery check reopens separate saves with the
containment report before and after the nine ordinary notifications at the same
deadline. It checks the report, successor order and retained victory after reload.

[Native aftermath dispatch](../evidence/ordinary-missions.md#revelation-aftermath)

### Revelation deadline and CounterAttack recovery

Act 5 scene 6 sets the campaign phase, arms the saved recovery gate and
marks the next recurring outbreak tick to stop. ARC players receive a
terminal report. Arunmor players receive a raid notice and keep playing.
The saved closure replay places scene 6 before and after all nine ordinary
notifications. The ARC report captures the balance at closure, and its checked
save includes the rest of the batch. The Arunmor raid notice retains its
order relative to the fee receipt. Both outcomes retain the next outbreak
deadline and stop flag.
Each raid sets the same outbreak-stop flag. If two raids occur before the
next outbreak, one tick consumes the flag. A later tick can spread the
infection again.
The [paired recovery check](../../tests/console_page.cpp) reopens with the
second raid's stop flag armed and again after the first outbreak consumes it.
The remaining outbreak continues from its saved deadline after reopening.
The [earned recovery journey](../../tests/session_startup.cpp) also reopens
after the first cleanup. It retains the remaining infections and the pending
assignment through the save, then checks the award when the last infection
clears. The focused replay also consumes the raid's stop flag before the
remaining cleanup. Reopening with the flag cleared keeps recovery armed and
leaves the award pending until the last infection clears.
Separate copies of the partial recovery tie the outbreak to all nine ordinary
notifications in both saved orders. The outbreak clears the stop flag and
advances the plot phase. Against a control that runs only the ordinary
notifications, the resulting world and RNG are otherwise identical.
The base scene uses the existing terminal message and checked save.
ARC defeat opens the [campaign interstitial](#selected-campaign-endings).
The campaign startup checks reopen both a paired launch and a separate
branch of the launch earned through ShinyHammer. They process the saved
outbreak ticks and publish defeat after the 15-minute deadline. Reopening
the terminal save preserves the report, unfinished assignment and balance.
The paired launch also preserves its later deadline.
[Paired Linux defeat replay](../evidence/ordinary-missions.md#linux-grandtour-launch-through-arc-defeat)

After infection cleanup, the base recovery rule checks the remaining
list, gate, Arunmor faction and unfinished objective 4. Once eligible it
publishes Arunmor's notice before settling the first matching assignment
in list order. It records the victory using the `ARU` code prefix and
queues the containment report three hours later. An absent assignment
leaves balance, ratings and the completion bit alone. With the gate still
armed and the objective incomplete, clearing a fresh outbreak can send
another notice and queue another report. So can restarting a host whose
timed shutdown already removed its address from the list. The offline
sweep still sees the saved positive infection version and calls recovery
before clearing it. Once completion is recorded, a later cleanup leaves
any other assignment and the original award and report intact. The victory
leaves the session playable.

[Native deadline and recovery](../evidence/ordinary-missions.md#campaign-recovery-reward).
[Paired raids and recovery](../evidence/ordinary-missions.md#paired-counterattack-raids-and-recovery).
[Recovery without an assignment](../evidence/ordinary-missions.md#counterattack-recovery-without-an-assignment).
[Restart after timed shutdown](../evidence/ordinary-missions.md#counterattack-settlement-on-timed-shutdown).

### GrandTour victory

A new tracked infection that leaves at least 20 hosts queues Act 5 scene 7
after ten game seconds and sets `revelation-released` in the base campaign
state. Each eligible append queues its own deadline. The observer checks
the count regardless of faction and consumes no RNG. The release flag
persists as soon as the outbreak update publishes. Later cleanup can
lower the count below 20 while the issued deadlines stay pending.
[Cleanup before victory](../evidence/ordinary-missions.md#cleanup-before-the-queued-grandtour-victory).

Scene 7 sets the same flag and settles the first assigned objective 9
using its saved award and contact. Each queued copy in the due batch can
settle one assignment even after an earlier copy records completion. A
copy without an assignment leaves the account and ratings alone. Scene 7
records the victory using the `ARC` code prefix. The checked terminal save
retains the victory, all settlements and the frozen report.
The earned victory replay ties scene 7 with all nine ordinary notifications
in both orders. It checks that the obituary captures the balance at the
victory callback, while the terminal save retains the single award, the
ordinary fee effects and the later outbreak and defeat deadlines.

Each new deadline starts the [Revelation release task](tasks.md#revelation-release)
when its insertion publishes. The terminal scene opens the
[campaign interstitial](#selected-campaign-endings).
[Native threshold and GrandTour outcome](../evidence/ordinary-missions.md#grand-tour-victory)
[Paired Linux victory replay](../evidence/ordinary-missions.md#linux-grandtour-launch-through-arc-victory)
[Reopened tied defeat and victory queue](../evidence/ordinary-missions.md#linux-continuation-with-tied-arc-deadlines)
[Tied victories with two assignments](../evidence/ordinary-missions.md#tied-victories-with-two-grandtour-assignments)

### Revelation investigation reports

Act 6 publishes the Andromeda leader's statement, the federal verdict and a
retrospective in that order. Each scene sets the campaign phase and adds a
dated type-0 article. Scene 1 queues scene 2 after seven days plus scaled
R(12) hours. Scene 2 queues scene 3 after four days plus a separate scaled
R(12) draw. Scene 3 adds only its article and phase. The reports
use the same schedule for all factions.
The saved unaligned replay ties each report with the nine ordinary
notifications in both orders. The statement and verdict retain their next
deadlines after reopening. The final report leaves no plot deadline and
matches the ordinary-only replay's RNG and world state apart from its
article, phase and the article's effect on news expiry.

[Native investigation reports](../evidence/ordinary-missions.md#revelation-investigation-reports)

### Campaign faction

The base Lua initializer stores `faction = 0` under `hacker-elite`
in [pack-owned campaign state](#pack-owned-campaign-state). Base scenes read
that key and interpret -1 as ARC, 0 as unaligned and 1 as Arunmor. A
replacement campaign can use its own state keys and faction values.

Body 125 stores the faction with other pack-owned state. Readers migrate a
captured `plot_faction` field from Bodies 110 through 124. An older save with no
captured faction leaves the key absent. Runtime v415 adds pack-owned state to
the opening rule and uses it for the default alignment.

The v1 opening adapter seeds the base unaligned value for existing providers.
The legacy hosts use the stateless
[`hacker-elite:world.legacy-campaign-faction`](../../packs/hacker-elite/src/game/campaign/legacy_faction.lua)
behavior with `legacy-campaign-faction-v1`. For `campaign_faction()`,
`name(captured, alignment) -> string` receives the stored integer or zero if
absent, with a flag that distinguishes absence from unaligned. The bundled
rule returns `arc`, `unaligned`, `arunmor` or `unknown`. For
`set_campaign_faction(faction)`, `alignment(faction) -> integer` maps a name
to the value written to the base key. The bundled rule accepts `arc` and
`arunmor`. The host requires an initialized campaign. The reply rule owns
the objective and phase checks for selecting a side.

The value publishes with the reply's other effects and the consumed
submission. A rejected candidate leaves the saved faction and submission
intact. A later scene can use the result when it chooses its own effects.
The [Maiden Flight replies](mail.md#maiden-flight-contact-and-counteroffer)
select ARC on confirmation of an infected target or Arunmor on delivery of
the ARC executable during the counteroffer.
[Native faction evidence](../evidence/ordinary-missions.md#campaign-faction)

### Current campaign phase

Body 111 stores `plot_phase` as an object with unsigned 32-bit `act` and
`scene`. A new campaign initializes both to zero. Saves without a captured
phase start with unknown history. The scheduler stores upcoming events
separately from the current phase.

The dispatcher passes the event's act and scene to `run(date, act, scene)`.
For scene providers through `plot-scene-v25`, it also copies those IDs into
the candidate phase before calling Lua. With `plot-scene-v26` and later,
the scene selects any phase change by calling
`set_campaign_phase(act, scene) -> nil`. A side scene can leave the phase
as it found it.

`campaign_act() -> integer` and `campaign_scene() -> integer` read the
candidate phase, returning -1 for unknown history. Scenes get these queries
from `plot-scene-v18`. Replies get both queries and the setter from
`plot-reply-v9`.

The setter requires positive uint32 IDs and an initialized campaign. Its
write is immediately visible to the callback. `schedule_scene` only queues a
future event. Phase changes
publish with the other effects. A failed callback or rejected publication
leaves the saved phase, queue and other effects intact.
[Native phase evidence](../evidence/ordinary-missions.md#campaign-phase)

Act 4 scenes 4–6 and 10–12 publish the results of Tracer, Leader,
Infiltration, Darwin, Jury and ShinyHammer. Each changes the phase and
publishes one story without creating another plot deadline. The saved replay
checks both orders against the nine ordinary notifications, with a later
plot scene retained. It checks the dated story, phase and the unchanged
later scene against the ordinary-only result, including the RNG state.

### Pack-owned campaign state

`campaign-state-v1` adds `campaign_state_get(key, default) -> integer` and
`campaign_state_set(key, value) -> nil` to selected opening, scene, reply,
site-visit and recovery callbacks. The selected provider's pack ID supplies the namespace. Lua chooses
keys and meanings, and behaviors in the same pack share values. Keys contain
1–64 ASCII letters, digits, periods, underscores or hyphens. Each session can
retain 35 namespaces with up to 67 signed 64-bit integer values each. This
allows import of the legacy faction, recovery gate and version report count
when earlier limits are full.
A missing key returns the caller's default. Zero is a stored value.

With `campaign-state-text-v1`, the same namespace also supports
`campaign_state_get_text(key, default) -> string` and
`campaign_state_set_text(key, value) -> nil`. Text and defaults are NUL-free
UTF-8 up to 255 bytes. Empty text is a stored value. A key retains its
original type. Reading or overwriting it with the other type fails the rule.
Values share the same namespace and key limits as integers.

Body 144 stores mixed text and integer values. Older bodies retain their
integer-only representation. C++ applies host writes to the same
private transaction as the rest of the callback. A failed transaction leaves
saved values intact. Returning false from a site visit or from a version 14
reply discards its writes. An inactive pack's values remain in the save and
become available when that pack is selected again. Lua VM locals remain
transient.

### Campaign site visits

`plot-site-visit-v2` selects `hacker-elite:world.plot-site-visit` and
requires `campaign-state-v1`. `visits(company) -> boolean` receives the
admitted Player connection's destination company. Lua writes the facts it
needs and returns true to publish on connection commit, before authentication.
The base rule records `site-visited = 1` once, when the raw company is `ARC`.
Act 2 scene 1 asks `campaign_site_visited()` when the Player lacks the
manifest and the warning was uncancelled. Old and current scenes use the
same stateless
[`hacker-elite:world.plot-site-visit-fact`](../../packs/hacker-elite/src/game/campaign/plot_site_visit.lua)
with `plot-site-visit-fact-v1` and `visited(marker: integer) -> boolean`.
The host passes the saved marker or zero when absent. The bundled Lua rule
treats every nonzero marker as a visit.

Version 1 visit providers have no hosts. The stateless
[`hacker-elite:world.legacy-plot-site-visit`](../../packs/hacker-elite/src/game/campaign/plot_site_visit.lua)
adapter requires `legacy-plot-site-visit-v1` and exports `run() -> nil`.
It reads the base pack's saved marker with `host.visit_marker()`. The bundled
adapter checks `host.legacy_company_matches()` only when the marker is zero
and records a match with `host.set_visit_marker(1)`. The host stages writes
with the connection and discards them on failure. Bodies 121 through 123
migrate a true `plot_site_visited` flag to the same key. An absent flag leaves
the key absent.
[Native visit and branch](../evidence/ordinary-missions.md#act-2-inquiry-transition)

### Closing the inquiry home

`plot-scene-v32` adds these hosts in runtime v407.

| Host | Result |
| --- | --- |
| `close_agent_home(index, title_key, subtitle_key, body_key) -> boolean` | Replace the captured Agent's compatible home at the same address and location. Install a catalog-backed public notice and fresh file, log and record banks. Clear its password and personal mail rows. Return false when the home is unavailable. |
| `gateway_has_file(title) -> boolean` | Compare the filename exactly against the Player gateway's file bank, independent of encryption and file type. |
| `campaign_site_visited() -> boolean` | Apply the selected [visit rule](#campaign-site-visits) to the saved marker. |
| `campaign_player_notice(sender, sender_key, subject_key, body_key, agent_index) -> integer` | Stage a Player notice with the Player's registration name as `player` in the body. A nonzero Agent index also supplies `alias`. The returned ID accepts the existing notice grants. |

`campaign-agent-home-effects-v1` replaces the closure host with
`close_agent_home_effects(index, effects, title_key, subtitle_key, body_key) -> boolean`.
Closing always installs the notice and retires password and target access.
Lua chooses which data to discard using these mask bits.

| Bit | Effect |
| --- | --- |
| 1 | Replace the file bank with an empty one |
| 2 | Replace the log bank with an empty one |
| 4 | Replace the record bank with an empty one |
| 8 | Clear recent hacks |
| 16 | Remove personal mail rows |
| 32 | Clear infection history and remove the address from the tracked list |

The personal-mail bit is required when the site has personal mail rows. Those
rows reference the personal layout that closure retires. The earlier host
uses all six effects for compatibility. Runtime v417 adds explicit closure
effects. Runtime v451 allows both closure hosts to replace a compatible
home again if the requested notice matches its saved title, subtitle and
body references. The host applies the requested cleanup again. A different valid
notice returns false. `agent_home_available` and `protect_agent_home`
still require an open home.

Runtime v467 adds `saved-agent-home-v1` for providers requiring both
`plot-agent-name-snapshot-v1` and `campaign-agent-home-effects-v1`.
`close_saved_agent_home(role, effects, title_key, subtitle_key, body_key) -> boolean`
uses the captured name to find the exact named personal computer and applies
the same closure effects to a compatible home. An older save with only an
Agent ID uses that Agent's home address. `remembered_agent_by_name(role) -> integer`
looks for the captured name in the current Agent cohort and returns its
one-based index, or zero if unavailable. Older saves use the Agent resolved
from the saved ID. Act 1 scenes 5 and 7 use this lookup before requesting
the lead's actions or warning delivery.

Runtime v489 adds `saved-agent-home-v2` on top of `saved-agent-home-v1`.
The saved-name host accepts bit 64 together with bit 32 to clear infection
history while keeping existing address rows in place. The other closure hosts
use their documented cleanup effects.

Act 2 scene 1 closes the named lead's home, keeps any tracked address rows,
then sets Revelation to `1.0f`. The base scene checks for an exact gateway
copy of the manifest, then warning cancellation, then the saved ARC visit. When none
apply, only the successor is scheduled. The cancellation reply needs the
Agent's alias. If that lookup fails, the scene keeps the closure and version
change, sends the inquiry notice and queues no successor. An unavailable home takes the inquiry notice branch before the
version change and successor draw. Successful branches schedule Act 2 scene 2
at the current date plus seven days and a drawn hour from 0 through 11. Each
queued scene 1 reapplies these checks and effects.

When closure discards a cancelled warning row, the base scene saves
`inquiry-warning-cancelled = 1` in pack-owned campaign state. A queued
scene 7 or 8 can still suppress the warning or bulletin after reopening
and schedule its own successor. Older saves with an already-closed home
and no cancellation record supply no cancellation to these scenes.
The saved cancellation replay ties closure with the nine ordinary notifications
in both orders. It verifies the closed home, retained infection tracking, the
cancellation marker and ARC reply, and the successor's scheduling window after
reopening. It also checks that closure adds no news or grants.

Body 122 saves the `site_notice` title, subtitle and body on the computer.
The [notice view](authentication.md#closed-campaign-site) uses these saved
catalog references when the same address is already open or dialed again.
[Native transition](../evidence/ordinary-missions.md#act-2-inquiry-transition)

### Selected campaign endings

`plot-scene-v19` inherits version 18 and adds
`end_campaign(reason_key) -> nil` to a live scheduled scene. The scene
chooses when to end and supplies a qualified catalog key for the result.
The host captures the [canonical obituary](security.md#canonical-obituary-capture)
at the call, using the current balance, ratings and completed objectives.
Capture requires the usual saved report facts. A scene can settle an
assignment before requesting the ending. The scheduler finishes the
detached due batch, so each subsequent ending in that batch replaces the
report using the facts at its call. The final report and successful effects
publish together under the existing terminal save path.

Frontend opens the [timed ending form](runtime.md#timed-endings) after
the terminal save succeeds.
GrandTour victory uses a taller narrative region than ARC defeat. When the
release flag is already set, the base ARC deadline uses the GrandTour
presentation and caption. If scene 7 is still pending, the saved report keeps
the deadline reason and the assignment remains active. If both scenes
run in one batch, the last scene sets the reason and scene 7 still
settles GrandTour and records victory. A twentieth tracked infection
ten seconds before the ARC deadline produces a tie with defeat first.
[Generated ending tie](../evidence/ordinary-missions.md#tied-endings-from-launch-and-infection)

In the [saved ending check](../../tests/session_startup_campaign_endings.cpp),
a monthly membership fee follows victory at the same deadline. The terminal
save retains the fee and its recurring successor. The obituary keeps the
balance captured when victory ran.

Other selected endings use their authored captions. The caption starts
when the presentation clock's whole-second reading advances by more than
four. The reveal duration uses 50 ms per byte and keeps UTF-8 characters
intact. Return appears after a second strict four-second gate measured
from reveal start,
regardless of reveal completion. Return opens Login. Reopening the
terminal save opens its [frozen report](#saved-obituary-presentation).
Scene failure, presentation failure or a rejected save keep the live
session and queue. Terminal publication checks the current save generation.
Once a completed autosave is acknowledged, the same prepared ending can be
retried if its gameplay inputs are still current.
[ARC defeat](#revelation-deadline-and-counterattack-recovery) and
[GrandTour victory](#grandtour-victory) both use this path.
[Native ending control flow](../evidence/ordinary-missions.md#campaign-endings)

### Campaign victory

`plot-scene-v20` and `plot-recovery-v4` inherit their previous contracts and
add `record_campaign_victory(description_key, code) -> nil`. The description
uses a qualified catalog key. A nonempty code is an opaque authored UTF-8
value of up to 127 bytes. An empty argument records victory with an absent
code. A later call replaces the description and code together.

Recording a victory leaves the session playable. A recovery rule can send a
[Player notice](security.md#selected-offline-recovery) and schedule the next
scene on the same candidate. A scene can also request an
[ending](#selected-campaign-endings) with a victory already recorded.
Body 112 saves the result in `plot_victory` with a typed description and a
nullable code. It restores separately from the terminal report. Earlier
records leave the victory unknown.

Runtime v435 adds `campaign-winning-code-v1` to the scene and recovery
victory contracts. `record_campaign_win_code(description_key, suffix) -> nil`
records the description and derives the code from the saved mask. The
suffix appears first in the result and accepts up to 111 UTF-8 bytes without
NUL. An empty string produces the code alone. An unknown mask records the
victory with an absent code and consumes no draws. CounterAttack and
GrandTour use `ARU` and `ARC` respectively. Authored and previously saved
codes retain their stored values.
[Native victory storage and continuation](../evidence/ordinary-missions.md#campaign-victory)

### Campaign recovery rewards

The default campaign stores `recovery-gate` in the
[`hacker-elite` campaign namespace](#pack-owned-campaign-state).
The Lua initializer sets it to 0. The cleanup scene sets it to 1 and the
recovery rule reads it. Replacement scene and recovery rules in the same
pack can share their own gate through the same state operations.
Opening providers declaring `campaign-recovery-state-v1` own initialization
through `campaign_state_set`. Earlier opening providers receive a clear gate
in the base namespace.

The save reader imports the optional boolean `plot_recovery_gate` from
body 113 and later into the base namespace as 0 or 1. An absent legacy field
leaves the key absent. When both forms are present they must agree. New saves
write the campaign-state key.

The compatibility bindings from `plot-scene-v21` and `plot-recovery-v5`
operate on the same base key. `arm_campaign_recovery() -> nil` sets it to 1
for an initialized campaign. `campaign_recovery_gate() -> integer` returns
-1 for an absent key, 0 for clear or 1 for armed.
`plot-recovery-v5` also exposes `campaign_faction()`, `special_completed(number)`
and `complete_special(number, adverse, receipt_key)` from the
[special-assignment contract](#special-assignments). The selected recovery
rule decides whether the phase, faction, remaining infection count and
objective qualify. It can settle an existing assignment, publish its notice
and victory and schedule a successor on the cleanup candidate.

`plot-recovery-v6` inherits version 5 and adds `publish_notice(handle) -> nil`
in runtime v433. It delivers the staged Player notices up to that handle on
the private candidate, before any later settlement or its rating messages.
Unpublished notices are delivered when the callback returns.

Settlement uses the selected balance and rating rules. The award, receipt,
scoring, completion bit, assignment removal and any selected fine publish
with the recovery. A failed callback leaves the infection, assignment and
other effects in the prior state. The
[base CounterAttack rule](#revelation-deadline-and-counterattack-recovery)
uses version 6.
[Native recovery gate and award](../evidence/ordinary-missions.md#campaign-recovery-reward)

### Campaign scene infection launches

`plot-scene-v22` inherits version 21 and adds two invocation-only hosts.

| Host | Result |
| --- | --- |
| `infect_computer(address, version, immediate) -> boolean` | Start an infection on a saved computer with a captured clean version. Record the binary32 version and the current world date, add the address to the tracked list and invoke the selected outbreak rule. With `immediate` set, take the computer offline and clear its file and log banks before that callback. A computer with a positive captured version returns false. Unknown required history rejects. |
| `count_infection_attempt() -> nil` | Increment the saved attempt count in an initialized campaign when the count is known. Older saves with unknown counts retain that history. |

The scene owns target selection, timing, and whether to count an attempt. It
can count before launching, so the outbreak rule can observe the updated total.
Immediate shutdown uses the same bank operations as a console launch. The
Player's active connection is preserved. Both commands publish with the scene's
other effects and queue. Runtime v377 records the host additions.

`plot-scene-v23` inherits version 22 and adds
`choose_infection_target(mask: integer) -> string`. The mask must be 2 or 6
and the campaign must have a captured Revelation version. The host calls
the selected [transmission rule's chooser](world.md#computer-activity) and
returns the chosen address. An empty pool can create an Internal Services
computer. A running, already infected computer can be drawn again.
The draw and any new computer publish with the scene's other effects.
Runtime v378 records the host addition.

`plot-scene-v33` adds `infection_attempts() -> integer`. It reads the saved
total, or returns -1 for older saves with unknown history.
`infect_computer_with_news(address, version, immediate, headline_key, details_key) -> boolean`
uses the same application as `infect_computer`. A successful launch also
publishes a type-6 story with the target address and the `company` and
`computer` detail arguments. The console uses the same bulletin publisher.
Runtime v408 records the host additions.

`campaign-infection-effects-v1` replaces those scene launch bindings with
`infect_computer_effects(address, version, effects) -> boolean` and, for
scene version 33 and newer,
`infect_computer_effects_with_news(address, version, effects, headline_key, details_key) -> boolean`.
Lua combines `1` to stop the computer, `2` to format the file bank, and `4`
to clear the log bank. `0` starts an infection without those immediate
changes. The engine validates the selected banks and applies the effects
before the outbreak callback. The same effect mask applies to the
[console launch](security.md#selected-console-programs). Runtime v412
adds these bindings. With `campaign-infection-headlines-v1`, the
infection-with-news host takes the same trailing company flag as
[Console](security.md#revelation-report-headlines).

Act 2 scene 2 counts one attempt and launches Revelation 1.0 at Arunmor
Internal Services when the stored faction is zero. The branch also runs
when an older record lacks the faction key. An existing infection keeps
its version and banks. A clean target is shut down with the original
partial-exposure bulletin. Both paths set Faith to `0.2f` and schedule
Act 3 scene 1 at the current date plus one scaled hour from 0 through 11.
The scene advances the phase for any faction. It skips the launch effects
when the faction is nonzero, including after a reply in the same world update.
A missing named target still counts the attempt and sends the inquiry notice.
The scene ends before changing Faith, drawing a delay or scheduling Act 3.
Older records keep unknown faction and attempt history.

In the saved tie replay, a security sweep after the first launch brings
Arunmor back online and removes the active infection. A sweep before the
launch leaves Arunmor offline and tracked. Both orders preserve the launch
bulletin, the updated Faith version and the Act 3 deadline on reopen.

[Native direct launch](../evidence/ordinary-missions.md#scene-infection-launch),
[missing world entries](../evidence/ordinary-missions.md#arunmor-launch-with-missing-world-entries).

### Saved campaign observations

Body 102 stores `plot_infection_attempts` as an unsigned 32-bit total. Campaign
opening captures zero. Older records leave the total unknown, including after
new attempts. The selected transmission rule reports both successful and
resisted attempts through the computer activity hosts.
[Transmission and outbreak rules](world.md#computer-activity)

Body 103 records the last tracer run as `plot_tracer_address`. The value is
the canonical address of a saved computer and is limited to 23 bytes. Earlier
records restore with this observation absent. A later run replaces the address.
[Console program rules](security.md#selected-console-programs)

[Selected campaign replies](mail.md#campaign-replies) use the same gameplay
hosts at the recipient update and can schedule a scene on that update's
private queue.

<a id="implemented-m9a3-session-creation"></a>

## Session creation

The initialized session owns values produced by the selected rules. The host
inventory below starts with the original creation phases. Later phases add
[gateway files](files.md#gateway-file-bank-contract),
[raw senders](mail.md#raw-sender-facts) and [opening delivery](#opening-delivery).
For replacements, use the active
[base manifest](../../packs/hacker-elite/manifest.json) for the feature
and export declarations, and [save compatibility](#saves-and-compatibility) for
restore policy.

`hacker-elite:world.gateway-locations` exports exactly
`coordinate(index: integer, defcon: boolean, axis: string) -> integer`.
It receives no hosts, RNG, locale or time. The engine queries x/y for indices 0..7,
checks x 0..593/y 0..314 and caches the values for the consumer. The default two
native tables now live only in this behavior. Both the map and candidate creation
resolve it through ContentSet::activate. Custom providers must return deterministic
coordinates for a given snapshot. Failed providers have no fallback. Changing
physical slot meaning requires replacing this behavior. The
[map view](runtime.md#nearest-gateway) receives the resolved points. F5 can
replace the view without rerunning the coordinate provider.

The stateless [provisional localhost rule](../../packs/hacker-elite/src/game/world/opening_localhost.lua)
`hacker-elite:world.opening-localhost` requires `opening-localhost-v1` and
exports `coordinate(defcon: boolean, axis: string) -> integer`. During
ordered warm-up, it supplies x and y within the same map bounds. The
default returns `(284, 73)` for either map, as recorded in the
[native opening evidence](../evidence/session-start-date.md#native-world-warm-up).
The chosen gateway position takes over when the player selects a gateway
or when creation from a connected checkpoint completes warm-up. A rejected
coordinate discards the candidate before world generation.

`hacker-elite:session.initialize` owns both `initialize()` and
`deliver()`. Date-only session creation calls them in the same VM with the
selected date policy between them. The full opening can use the
[separate delivery phase](#opening-delivery). The engine validates the candidate
before returning it to the caller.
The engine resets initial connection to localhost and retains boot-incomplete,
generation-zero and empty-draft lifecycle values. Rules supply all player/hardware/
account defaults explicitly. Limits/ranges/counts are engine integrity constraints,
not replaceable defaults.

After initialization, the selected
[`hacker-elite:session.candidate-finalization`](../../packs/hacker-elite/src/game/session/candidate_finalization.lua)
rule composes the private candidate. It requires `session-finalization-v1`,
a null state schema and a single export
`finalize(prepare_remote_files: boolean, prepare_starter_contacts: boolean) -> nil`.

The bundled rule calls `host.prepare_files()` when file banks are needed now,
then `host.prepare_mail()`, `host.prepare_board()` and `host.prepare_interest()`.
It calls `host.prepare_contacts()` for a starter candidate. Every enabled
operation is required once. Contact preparation requires the mission board so
it can see both assigned missions and offers. Ordered world opening prepares
remote files later, and PendingWorld creation leaves Contact facts to the
opening pipeline. A failed, repeated, unavailable or missing operation rejects
the private candidate. Saved sessions with known prepared facts bypass the
new-session finalizer.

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
subset. See [evidence](../evidence/session-creation.md) for exact defaults and differences.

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

For custom starting content, replace `session.initialize` with matching
exports and declare `session-initialize-v6` and the base dependency. Use owned
keys or direct dependency namespaces with matching formatter signatures.
Coordinate and date policies are separate replacements.

### Opening Player registration

The full opening uses `opening-registration-v1` when the selected session
initializer, fixed-computer initializer, population, criminal and financial
providers declare it and the selected initializer defers delivery. Other
selections retain the earlier account preparation. The private opening has
a Player bank address and no Player account, links to that account or Player
records during warm-up. The bank's creation seeds its cursor. The financial
initializer carries that cursor into the empty bank's canonical account tree.
In [ordered fixed-site opening](world.md#fixed-services-during-session-opening),
the provisional account has an empty bank address until the services phase calls
`player_bank(address: string) -> nil`. Other providers with deferred registration
receive `opening_bank(address: string) -> nil` during bootstrap in place of the
early account declaration. `seed_player_bank(cursor: integer) -> nil` captures
the newly created bank's signed cursor once. The population and database
initializers see `registration_pending() -> boolean` and defer their Player records.

The stateless [registration flow](../../packs/hacker-elite/src/game/session/registration_flow.lua)
`hacker-elite:session.registration-flow` requires `opening-registration-flow-v1`
and exports `register(pending_bank: boolean) -> nil`. The default calls
`host.open_account()` when the bank is pending, then `host.set_rank()` and
`host.deliver()`. The account operation runs the selected registration and
links the Player account. The rank operation applies the initializer's
captured rank. Delivery runs the selected opening initializer's deferred mail
and mission step when supported.

A replacement may set rank before opening the account. Each required operation
must run once. Delivery requires the rank and any pending account. A failed,
duplicate or missing step discards the changes, including the candidate RNG
and staged mail. The same flow runs when the Player registers in the menus
and when a connected checkpoint prepares its world at boot.

The selected stateless `hacker-elite:session.registration` supplies the
account operation through `register() -> nil`. It receives these hosts.

| Host operation | Contract |
| --- | --- |
| `bank_cursor() -> integer`, `bank_has(number: integer) -> boolean` | Read the opening bank's signed cursor and check exact account occupancy. |
| `random(minimum, maximum: integer) -> integer` | Draw from the candidate RNG. Bounds are inclusive signed int32. |
| `open_account(number, balance, loan, security: integer) -> nil` | Once. Insert the current account and sorted numeric credential record, advance the cursor, prepend a new bank link and add the profile-derived access code. Security must be nonnegative. |
| `date_part(part: string) -> integer` | Read year, month, day, hour, minute or second from the candidate's registration date. |
| `register_services(security: integer, created: string) -> nil` | Once after the account. Add the linked Internal Services record and its profile-derived code. |
| `register_record(kind: string) -> nil` | Once per social, criminal and academic role after Internal Services. Run the selected registered-person rule, insert by Name and carry its RNG forward. |

The default seeds the cursor at bank birth using a
[scaled draw below 999999](../evidence/financial-missions.md#scaled-account-number-draws).
At registration it adds scaled draws with signed 32-bit wrapping until it
finds an unused number. The current account has a balance and loan of 3000.
The default orders the registered records social, criminal, then academic. The selected
Player financial policy links the new current account. First save includes the
account, records, credentials, links and the RNG carried through registration
and the remaining menus. An incomplete registration stays private. VM contract
v320 records the registration hosts.
The save schema and base pack version stay at their current versions.

### Opening delivery

An initializer that declares `opening-delivery-v1` runs `deliver()` in a
fresh VM after the full world warm-up and registered rank assignment. Delivery
uses the date at registration, the candidate RNG and prepared access codes.
Initialization locals are unavailable in this VM. Date-only openings and
earlier initializer providers retain their shared initialize/deliver VM.

In the deferred phase, the IDs passed to the delivery hosts are local to that
invocation. A link, code attachment, record objective or Contact term can
refer only to a message or mission just created there. C++ assigns saved IDs
in emission order using the candidate's mail and board counters. The sender
query sees the saved message ID. Existing mail, offers and assignments keep
their positions and IDs. Duplicate local IDs, exhausted counters, a failed
provider or invalid content discards the candidate.

Player mail and assignments grant their attached access. Each unseen link goes
to the front of the remembered links and reveals its host on the map. The
default sends the welcome message with the Internal Services link and code,
then assigns the test mission with the Test Machine link. This leaves the Test
Machine, Internal Services and bank ahead of the original InterNIC and public
server links.
The [registration evidence](../evidence/session-start-date.md#registration-delivery)
establishes the order and message timestamp. First-save retry retains both
deliveries, their grants and resulting RNG. Restore reads them from storage.
VM contract v319 introduced the deferred invocation and ID semantics. v464
records when the opening links enter the Player's list.

<a id="implemented-m9b1-session-records"></a>

## Session records

HESESS01 stores session state as UTF-8 JSON, with an eight-byte magic prefix
and a little-endian CRC32 over the preceding bytes. The
[codec](../../src/game/session_record.cpp) enforces the 4 MiB record limit.
[Save compatibility](#saves-and-compatibility) defines the supported bodies and how the active selection applies on restore.
The record stores typed catalog references, not rendered text.

The decoder validates the record without selecting a slot, running Lua or
writing files. The profile payload uses the HEONBD01 codec. Inspection output
redacts credentials. See [codec evidence](../evidence/session-record.md) for the
original record layout and verification limits.

<a id="implemented-m9b2-session-storage"></a>

## Session storage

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

The C++ storage mechanism owns filesystem access. See
[saves and compatibility](#saves-and-compatibility) for provider state and restore policy.

The directory must exist and be quiescent; snapshot checks are not cross-process
locking. Symbolic/nonregular entries, multiple hard links and ASCII case aliases
are rejected. POSIX files/staging use 0600/0700; Windows inherits the directory ACL.
No ACL management, fsync/power-loss or concurrent-writer guarantee is claimed.
See [storage evidence](../evidence/session-storage.md) for publication guidance,
source/native differences and checks, and [session opening](#implemented-m9c1-session-opening)
for live restore and boot.

<a id="implemented-m9c1-session-opening"></a>

## Session opening

Frontend loads one compatible storage snapshot for terminal/live routing and passes
it into prepareLoadedSession. Other callers can ask prepareSession to load its own
snapshot. It invokes a synchronous engine-owned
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
The [selected game entry](runtime.md#hud-header) receives the saved speed
before the restored desktop is published.

GameSession publication rechecks a restored canonical snapshot or saves a new
candidate before transferring live ownership. The captured snapshot retains both
slots' validated bytes, generations and damage status. Publication re-reads both
files and decodes only changed bytes; unchanged timestamps alone never establish
freshness. Changed peers still undergo normal compatibility, conflict and recovery
checks. A retained immutable selection token binds cached validation to gameplay
and catalogs without borrowing the ContentSet lifetime. A newly loaded selection
decodes both slots again. Terminal
report publication uses the same recheck. Restore rejects changed saved state,
including same-generation field edits, and performs no writes. New publication
advances generation through storage only. Failure preserves pending and old live
state; success consumes the preparation once. No allocation or validation follows
a successful first save. Reset releases memory and preserves files.

Cancellation applies before commit; a completed save is not reported cancelled.
Storage remains quiescent. Main-thread callers prepare their destination before
publish and install it through a nonthrowing handoff afterward. The installed --open
probe exercises the owner, with lazy mask/seed arguments and redacted output. See
[startup and boot evidence](../evidence/session-startup.md) for the frontend
handoff and [opening evidence](../evidence/session-opening.md) for verification.

### Restored world preparation

After decoding, the
[Lua repair flow](../../packs/hacker-elite/src/game/session/restore_repairs.lua)
`hacker-elite:session.restore-repairs` runs on the private candidate under
`restore-world-repairs-v1`. Its stateless export,
`prepare(has_world_source, registered_player) -> nil`, can query the opening
snapshot through `host.has_saved_fact(name)`. The names are `remote_files`,
`companies`, `population`, `social_security`, `initialized_computers`,
`criminal_records` and `financial_records`.

The bundled flow calls the corresponding `host.repair_*` operation for each
missing fact when its resources are available. The legacy file repair works
without a world source. Mounted repairs honor prerequisites for company,
population and computer facts, followed by password-challenge preparation.
The flow then recovers existing service roles, prepares the registered Player's
accounts when applicable, and checks administration state. The host rejects
attempts to repair known facts or to use a missing resource source. Storage
inspection still only decodes the save.

`host.recover_service_roles()` runs the stateless
[service-role flow](../../packs/hacker-elite/src/game/session/restore_service_roles.lua)
under `restore-service-roles-v1`. Its `run() -> nil` calls
`recover_stock_market()`, `recover_fixed_notices()`, `recover_introversion()`
and `recover_protovision()` once each. The bundled flow uses that order.
Replacement flows can reorder the checks. With `restore-service-role-rules-v1`,
`recover_stock_market(rule)` and `recover_introversion(rule)` also select
their stateless address query. It exports `recover() -> string`, returning
an eligible address or an empty string. Bare IDs belong to Hacker Elite.
Qualified IDs can use Hacker Elite or the selected flow provider's pack.
The bundled flow names `world.stock-market` and `world.introversion`.
Earlier flows use those same rules through the zero-argument operations.

Each check sees roles recovered earlier in the candidate and preserves
captured roles. Repeated or missing steps reject the restore before the
candidate can publish.

After those repairs, the [Lua restore flow](../../packs/hacker-elite/src/game/session/restore_world.lua)
`hacker-elite:session.restore-world` runs on the private candidate. It
requires `restore-session-world-v1` and exports stateless
`prepare(needs_npc_facts: boolean) -> nil`.

The actor steps share the [opening actor contract](npc.md#opening-actor-history-ownership).
`host.prepare_security_and_mail()` completes that candidate after all available
actor steps. Gateway recovery and board preparation both require those services.
Company official assignment and repair require the board, and contact
preparation follows the officials. `host.restore_schedule()` requires
contacts and gateway recovery. It prepares missing schedule facts, retains
known deadlines, and resets the live connection while keeping the saved route.

Each available step runs once. A missing, repeated, or premature step or
any provider failure discards the candidate. C++ validates the result,
rechecks the saved snapshot and transfers live ownership on successful
publication. The flow works from the supplied saved state, with storage
access and new-world generation owned by the session host.

## Gateway instance identity

Body 34 permits optional gateway.instance_id, a raw signed-int32 value independent
of the gateway definition, hardware, files and registered gateway-selection slot.
Missing or null means unknown. Normal encoding omits unknown identity; zero is a
known value. Negative values and both int32 extremes round-trip unchanged. Other
types, out-of-range values and extra gateway fields reject atomically. Bodies
1..33 reject the new key, including null, while their existing gateway data decodes
with unknown identity. No counter is inferred from the definition or save generation.

SessionGateway owns the optional value and complete-world comparison includes it.
Pure codec/storage inspection runs no Lua, reads no world resources, consumes no
RNG and writes nothing. The read-only probes report instance_id only when known.
Known identity survives ordinary slot publication, failures/retries and reload
under changed/erroring providers. There is no provider-state or VM contract change.

This is storage for the [native gateway counter](../evidence/gateway-seizure.md),
not a rule for assigning or advancing it. [Selected new-session preparation](#player-runtime-preparation-and-gateway-value)
now captures missing construction facts. Replacement/destruction and live
seizure/terminal outcomes remain separate work.
[Body 36](#saved-seizures-and-terminal-results) retains captured events, proximity
and terminal snapshots. None of those values is inferred by loading a known ID.

## Saved seizures and terminal results

Body 36 permits optional gateway.proximity, a raw signed-int32 counter. Missing/null
means unknown; encoding omits it. Zero, negatives and int32 extremes remain known
facts. Loading never initializes or increments proximity.

The world queue gains gateway-seizure and gateway-seizure-warning. Each requires
a seizure object containing raw name, signed-int32 gateway_id and a SessionText
reason. Names are nonempty UTF-8 without NUL, at most 127 bytes. They are captured
lookup names, independent of current actor presence. Decoding resolves no victim
and never substitutes the current gateway ID. Reason retains producer/catalog
references and arguments rather than rendered English.

Warnings additionally permit wrapped_date, the nonzero uint32 run date of their
wrapped seizure. Missing/null retains unknown wrapped metadata. It is independent
of the warning's own deadline and forbidden on a primary seizure. Every entry owns
its payload; no parent pointer, pairing requirement or shared mutable object is
introduced. Repeated captures and equal-date events are valid. Date/sequence order,
strict due comparison, head shifting and the 256-event bound remain unchanged.
Other event kinds reject seizure payloads; legal events reject NPC agent payloads.
Invalid insertion cannot consume sequence or change the queue.

The optional top-level obituary is a captured terminal result. Missing/null means
no captured result; encoding omits it. A known object contains exactly:

```text
handle, date, reason,
money, uplink, neuromancer, special_missions, lives_ruined,
systems_destroyed, high_security_hacks, score, demo, warez
```

Handle is nonempty raw UTF-8 without NUL, at most 127 bytes, independent of the
current profile handle. Date is a nonzero uint32 fatal-processing date, not the
nominal event deadline. This explicit clock fact is a standalone adaptation;
native reason text already captures the processing date. Reason is SessionText.
The eight statistics are raw signed int32 and the two flags are strict booleans.
These are point-in-time results, not additional current-statistic owners. Decoding
never caps money, derives score, copies current ratings or reevaluates a snapshot.
Complete-world comparison and checked saves include every captured field.

Bodies 1..35 reject the new keys/kinds, including null keys. Their prior data retains
absent facts without Lua, world resources, RNG or writes. Read-only probes report
known proximity and obituary fields using their existing compact reason inspection
format. Gameplay opening rejects a captured terminal result before remote-file or
world-rule preparation. Frontend uses the separate saved-report route below. Due
[seizure/warning execution](security.md#pending-seizure-execution-and-ordinary-endings)
uses the checked world candidate and ordinary terminal handoff. Unsupported
branches discard the whole update, including earlier due work.

[Native mapping](../evidence/gateway-seizure.md) establishes this data boundary.
Record, slot/restart, opening and world-update checks cover strict fields, old
bodies, independent warnings, frozen results, rollback and changed providers.
This adds no Lua API, provider-state schema or runtime-contract change. The shared
SessionText value moved to session_text.h for queue/session use; its authority and
formatting semantics are unchanged.

## Saved obituary presentation

Frontend checks for a captured obituary before preparing a live session. C++
TerminalSessionOpening copies the frozen report and selected record bytes without
activating game rules or preparing a world, clock, tasks or autosave. The
[pack](runtime.md#saved-report) selects the route and prepares the layout,
catalog text and images privately. The host rechecks the checkpoint, slots and
exact bytes before replacing Login. Preparation or freshness failure retains
Login and saves. A different active gameplay selection is allowed, but it
must remain the same selection throughout this preparation.
Existing required-provider-state and storage integrity gates remain in effect.

The report reads the captured handle/reason/statistics, never current world values
or world.obituary. Its low 16 award bits display in order, with the native total 12.
Unsupported raw rating indices reject presentation; storage preserves them. Return
opens Login, and closing or updating the report does not save or advance gameplay.
The π button opens Makers from the saved report. Hovering over a contributor
reveals their details. Exit returns to Login, where the same retired profile
can be reopened.

Text uses the English obituary.* catalog entries and the existing status rating
labels. Live ordinary game-over first saves its complete candidate and uses
the separate timed Disavowed interstitial. Return opens Login. A later load
opens this report.
[Native mapping and limits](../evidence/obituary-ui.md).

## Current progress storage

The optional progress object captures signed int32 lives-ruined and
systems-destroyed counters and a set of completed objective IDs. Missing or
null progress means those facts are unknown. A present object with an empty
completion set is known progress.

Body 128 stores `completed_objectives` as an array of unique unsigned 32-bit
IDs. It also supports IDs above 31 on pending assignments and board offers.
Earlier bodies use the signed int32 `special_missions` mask introduced by
Body 37. Each set bit converts to its corresponding objective ID, including
bit 31. The writer uses that layout when every objective fits it. The native
ending report captures the 32-bit award projection for display. Session
inspection includes the legacy projection and lists the full completion set
when it contains IDs above 31.

[SessionProgress](../../src/game/session_state.h) owns these current facts.
The existing optional high_security_hacks remains its separate current owner.
The obituary's corresponding fields remain an independent point-in-time result.
Neither owner initializes, overwrites or recomputes the other during decoding,
inspection or saving. Complete-world guards include progress changes. Pure storage
runs no Lua, reads no world resources and supplies no constructor defaults.
Bodies 1..36 reject progress, including a null key; conversion leaves it unknown.

[Native storage](../evidence/gateway-seizure.md#current-progress-inputs) is recovered.
Record validation and slot/restart checks cover unknown/known/extreme values,
strict version/field boundaries, frozen results, failed writes and changed-provider
inspection. The compact probe reports known progress verbatim. This adds no
behavior, host operation, provider state or runtime-contract change. Selected new-session preparation is described below; live terminal collection
remains unfinished.

### Completed missions in Status

The [Status view](runtime.md#status-pane) receives the completion set when the
pane opens. It lists completed objectives 0 through 15 in order with the same
catalog names as the ending report. The section appears when at least one of
those IDs is complete. Reopen Status to see a completion earned while it was
open. Saved custom objective IDs remain available to their owning packs.
[Retail Status evidence](../evidence/ordinary-missions.md#completed-missions-in-retail-status)

## Player runtime preparation and gateway value

Body 38 permits optional gateway.definition_value, the raw signed-int32 value
of the captured current gateway definition. Missing/null means unknown; encoding
omits it. Known zero, negatives and extremes survive pure decoding and inspection.
It is independent of the definition key, hardware and purchase quotes. Bodies
1..37 reject the key, including null. Complete-world guards and saves include it.
No resource or rule lookup occurs in the codec.

The stateless hacker-elite:world.player-runtime behavior requires
player-runtime-v1 and exports prepare(new_session: boolean) -> nil. Normal opening
calls [preparePlayerRuntime](../../src/game/player_runtime.h) after its terminal
rejection and before remote-file/world preparation. The origin supplies construction
versus restore context; a save generation is not used to infer new construction.
Each query activates the selected provider through ContentSet::activate, including
when facts are known. This permits the native gateway-load normalization.

Invocation-only hosts are:

```text
known(name: string) -> boolean
value(name: string) -> integer
definition_key() -> string
definition_available() -> boolean
definition_value() -> integer
set(name: string, value: integer) -> nil
progress(lives_ruined, systems_destroyed, special_missions: integer) -> nil
```

Scalar selectors are instance_id, proximity and definition_value. Progress getters
are lives_ruined, systems_destroyed and special_missions; known also accepts the
whole progress group. Unknown getters fail. Observations always describe the
input snapshot, including after a staged write. Set accepts only the three scalar
selectors, at most once each. A provider can stage one progress write.
The legacy `progress(lives, systems, mask)` host replaces the counters and
objectives 0 through 31. A provider with `special-objectives-v1` can call
`progress_counters(lives, systems)` to write the counters and preserve all
completed objectives. The base provider uses this host. All writes require
signed int32. The provider must return nil. It can emit no
changes, populate missing fields or replace known facts as explicit game policy.
It cannot mutate other session fields or the frozen obituary.

The default fills only missing instance ID, proximity and progress with native
constructor zeroes for a new session. It preserves known values. When the current
definition value is missing and a source is configured, it captures that value.
A source-less partial caller retains unknown value. The normal application supplies
a mounted runtime reader and therefore captures the definition value or fails the
whole preparation. An available source that throws is not treated as absent.

For restored sessions, the default retains missing historical facts as unknown.
It changes a known negative definition value to zero, matching GatewayDef::Load;
other known values are preserved. No native constructor history is invented for
older standalone saves. Custom providers can choose a different migration or
normalization policy. Raw inspection and saving still run no rule and keep the
stored negative value until a prepared live state is saved.

The definition key retains its raw padding. Definition availability reports whether
a source is configured, not whether its lookup succeeds. Normal opening derives
that capability from Resources::Reader::mounted and decodes data/gatewaydefs.txt
with the existing decoder. This is separate from the company-generation source.
The C++ adapter looks up the exact current key and observes its cost; it does not
quote an exchange. Existing read-only gateway catalogue quotes still use their
resource snapshot; exchange/trade-in use of this retained value is later work.
The first requested value is cached for the query, so repeated reads do not reload assets. Defaults never request the source during restore or
when a new session already has a known value.

A custom provider can supply its own values without a resource source. The base
budget is 1 MiB, 10000 instructions and 64 host calls, with null provider state.
There is no RNG, clock mutation, connection, storage or UI host. Module-load calls,
invalid/duplicate writes, wrong returns, late errors, budgets and cancellation
discard the whole private candidate without fallback. Script failure categories
survive diagnostic redaction. C++ validates the resulting state; normal opening
publishes it through the existing checked session boundary.

This adds runtime contract v198. The existing high-security count remains its
separate owner; its raw creation-time zero in createSession is still C++ policy
and remains extraction work. This provider does not add a second rule for it.
Identity advance/exchange and caught-hack event admission remain unfinished.
Canonical capture and supported pending-seizure execution use the separate
[terminal boundary](security.md#pending-seizure-execution-and-ordinary-endings).

[Native mapping](../evidence/gateway-seizure.md#player-runtime-preparation) and
[focused vectors](../../tests/player_runtime.py) cover new/restore context,
unknown/known/extreme facts, custom replacement, cached sources, frozen results
and failed candidates. Opening checks cover mounted value capture, known values
after source removal, negative-value restore, fresh-process reselection and
unchanged saved slots. These are startup and persistence checks, not live seizure
or terminal UI acceptance.

## Saved world capacity

Body 53 permits up to 512 physical hosts and matching canonical computers.
Bodies 1..52 retain their 256-entry host/computer array bounds. Other collection
and byte limits are unchanged, including companies, people, banks, routes and the
4 MiB record envelope. This raises a standalone storage limit without changing
native target selection, RNG or game timing. The full synthetic startup has
252 hosts before ordinary missions; per-employer delivery creation exceeds 256.

C++ defines the shared limit in [world_limits.h](../../src/game/world_limits.h).
World birth, authentication, reset, log lookup and actor-connection captures use
that bound. Session publication reserves stable host/computer storage before a
view borrows it. Preparation and publication both reject growth beyond available
stable capacity. Known old data decodes without Lua or RNG and resaves as body 61;
there is no population or layout migration during inspection.

[Wire checks](../../tests/session_record.py) accept 512 entries in body 53, reject
513 and retain body 52's smaller boundary. [Slot checks](../../tests/session_storage.py)
preserve the complete graph, RNG and absence of writes through fresh processes
and alternating saves. [Live generation](mission-generation.md#live-all-theft-generation)
checks the larger world with checked birth, grants, login and recurrence.

## Saved computer layout

Body 52 adds optional layout to each canonical computer. Its only supported
value is the string file-server, representing the dedicated UserID-to-file-bank
screen set with no file-page return destination. Omission means unknown metadata;
null, other strings and non-string kinds reject. Bodies 1..51 reject the key and
retain unknown layout without examining type, name, files or mission references.

Same-company type-0 File Servers can share a name. Their addresses stay
distinct and own their files, account records, links and access codes.
The computer list retains its order across reload, so an exact-name lookup
continues to select the first match.
[Native save and lookup comparison](../evidence/ordinary-missions.md#campaign-delivery-bank-name-order)

The factory's C++ mechanism captures the fact for a new server. Lua can choose
its game fields but does not declare or navigate screens. Exact-name reuse and
pure inspection/resaving preserve the original fact, including unknown layout.
Full-world equality, authentication snapshots and existing publication gates
include the field. A changed layout retires old authority instead of allowing a
page to act through a different screen set. No Lua state or provider is added.

[Wire validation](../../tests/session_record.py) covers kinds, unknown/known values
and the body-51 boundary. [Slot/reselection checks](../../tests/session_storage.py)
preserve the exact value and absence through fresh processes without running the
factory or rewriting during inspection. [Live UI](authentication.md#dedicated-file-server-interface)
retains the explicit old-layout gate. Retail save import remains unsupported.

## Saved ALL file-theft objectives

Body 49 adds an optional `all_file_theft` object to type-1 missions whose raw
`data` marker is exactly `ALL`. It belongs to the mission value in assignments,
board offers and ordered NPC queues. Omission means unknown objective history;
null is invalid. Bodies 1..48 reject this field and retain unknown history without
parsing display text, choosing a server, scanning files or running a rule.

```json
{
  "delivery": "captured-host",
  "file_count": 10,
  "total_size": 100,
  "category": "SOFTWARE"
}
```

All four fields are required and extra fields reject. Delivery is a nonempty
UTF-8/NUL-free host address up to 63 bytes and must resolve to a canonical host.
Its computer or file bank may be unavailable. Count and total size retain signed
int32 values, including zero and negative values; storage does not allocate from
count or impose generation policy. Category is raw UTF-8/NUL-free text up to
63 bytes, including empty or unsupported values. The selected query owns category
and count eligibility. Wrong scalar kinds, range overflow, missing fields, null,
unknown hosts, named-file markers or other mission types reject the whole record.
The objective cannot coexist with record, financial, account-change, fine or
trace objectives. Generic description/details, payment, Contact and grant bounds
continue to apply.

Known typed ALL objectives retain contact and target state in their protocol
fields. Their native full instructions need not repeat contact or target_file
arguments in the display recipe. Other mission forms, including older ALL jobs
with unknown objectives, retain their existing recipe-field checks. Catalog
authority, formatting and bounded UTF-8 text still validate.

SessionMission.target retains the source host. Payment stays in the existing
generic signed payment field. The source company name and delivery bank are
observations resolved for a later query, not duplicated snapshots inside the
objective. This preserves the native distinction between captured destination,
count/total/category and current source-company/delivery-file facts. The typed
object is a standalone adaptation of the native completion fields, not a retail
save importer or a copy of its raw `%d %d` buffer.

Codec, complete-world equality, read-only inspection and explicit two-slot saves
retain known and unknown objectives and owner order. Inspection/resaving neither
run the selected delivery rule nor consume RNG, process queued claims/events or
rewrite captured facts after provider reselection. CLI assigned-mission output
includes the raw objective. No Lua API, provider state, catalog or base/runtime
version changes with this storage extension.

Live opening retains its existing behavior. Automatic and Contact admission now
accept known typed ALL theft objectives and preserve them with terms/grants in
the assigned mission. Older offers without this payload remain unsupported.
The default named-file query still returns unsupported for ALL; world-mail-v12
dispatches typed ALL assignments
through the selected delivery query instead. [Deferred mail](mail.md#all-theft-completion-mail)
now publishes partial notices, rewards/removal, news and investigations together.
Inspection/resaving do not run that live path.
[Delivery query](file-tools.md#all-file-theft-delivery-query),
[native mapping](../evidence/all-file-theft.md#saved-objective-mapping),
[codec and restored-query checks](../../tests/session_record.cpp),
[wire checks](../../tests/session_record.py) and
[slot/reselection checks](../../tests/session_storage.py).

## Saved frame-user objectives

Body 62 admits type 5 in assigned, offered and NPC-queued missions. `data`
retains the exact person name up to 63 UTF-8 bytes. Empty names and `PLAYER`
reject. `frame_user_crime` holds `HACKING`, `FINANCIAL` or `DESTROYALL`. For
`HACKING`, `target` is empty. The other crimes require a canonical computer
address in `target` and the corresponding entry in `links`. When the local
address is also the requested site, both entries are retained. Display file and
codes are empty. The name can outlive the person. Earlier bodies reject type 5
and all other kinds reject the new crime field. Encoding and loading preserve
the objective without evaluating the [deferred claim](mail.md#frame-user-completion-mail).

## Saved remove-user objectives

Body 61 admits type 10 in assigned, offered and NPC-queued missions. The existing
`data` field holds the raw person name, bounded to 63 UTF-8 bytes without NULs.
`PLAYER` and empty names are invalid. The computer target, display file, links
and codes are empty. The name can outlive the person because the completion
predicate uses ordered arrest news. Older bodies reject the new kind. Encoding
and reading a record preserve the objective without consulting a rule.
[Deferred claims](mail.md#remove-user-completion-mail) use the saved name.

## Saved Revelation observations

Body 60 adds optional `revelation_version` to each canonical computer. It maps
to `SessionComputer::revelationVersion`. The [campaign list](#opening-campaign-state)
records separate plot membership. A supplied version must be an exact finite
binary32 number in 0..1000, using the software-version bound with zero
additionally permitted.
Observed zero means clean. Missing means uncaptured history and stays missing
when resaved. Null, booleans, strings, nonfinite values, out-of-range numbers
and decimal values not exactly representable as binary32 reject. Bodies 1..59
reject the new key and decode its absence as unknown, without inferring zero.

The optional C++ member starts unknown. Selected
[computer birth rules](world.md#computer-revelation-birth-observations) now capture
native zero explicitly; restored existing computers keep their observations.
Storage does not infect a computer, evaluate recovery or perform storyline
operations. The selected [offline reset](security.md#selected-offline-recovery)
uses captured version and deletion history. A positive version also requires
known campaign membership and a selected recovery rule. Decoding and
resaving leave the observations and campaign membership intact.

Body 101 adds the optional `revelation_date` to each computer. The date
is a positive game timestamp at or before the saved world date. Bodies
101 through 129 require a positive version when the date is present.
Body 130 also permits a retained date with a known zero version after
Faith or offline recovery. Bodies before 101 leave the date unknown.
The [running update](world.md#computer-activity) uses the date of a
positive infection to time shutdown. A fresh infection records the
current game date. Encoding and inspection preserve both observations
without running the activity rule.
[Native recovery](../evidence/ordinary-missions.md#infection-dates-after-recovery),
[record checks](../../tests/session_record.cpp) and
[slot/restart checks](../../tests/session_storage.py).

## Saved shutdown missions

Body 56 extends the shared mission kind set with type 8 for Player assignments,
board offers and ordered NPC queues. It adds no key. The raw data field is a
nonempty UTF-8/NUL-free location address of at most 23 bytes. A primary
address or saved dial-up modem must resolve to its owning computer. Display
text, generic target and links remain separate captured values.
The common ID, catalog authority and owner/queue invariants still apply. Other
typed objective payloads are forbidden for this kind. Bodies 1..55 reject type 8;
records without it retain their captured facts when converted to the current body.

Computer running flags retain their existing saved owner. Pure decoding,
inspection and resaving neither shut down a computer nor run any rule, connection,
reward or RNG operation. Opening preserves known queues and flags. Saved named
attempts resolve the current head only when actually due. Computer addresses
stay unique. Type-4 computers of the same company may share a raw name. The
codec preserves both rows in creation order, with distinct addresses and state.
Captured Player assignments support [deferred claims](mail.md#remove-computer-completion-mail)
against delivery-time news. [Default generation and admission](mission-generation.md#remove-computer-generation)
and [offline recovery](security.md#selected-offline-recovery) own live changes.
[NPC execution](npc.md#npc-file-attempts-and-bounce-evidence)
and [native mapping](../evidence/npc-trace-publication.md#npc-shutdown-attempts)
define the live supported caller. Record checks cover all three owners, raw target
validation, offline facts and the older-body rejection gate. Saved recurring
[default/custom checks](../../tests/npc_shutdown_attempt.py) cover process restart,
provider reselection without replay and the existing offline UI.

## Saved ALL deletion categories

Body 55 adds optional all_deletion_category to the shared mission representation
used by Player assignments, board offers and ordered NPC queues. It is valid only
on type-2 missions whose raw data field is ALL. Missing means unknown, including
when decoding older records; an empty string is a known raw value. Neither the
description, generated filenames, existing news nor current rules infer it.
Bodies 1..54 reject the new field while preserving absent history.

The value is UTF-8, at most 63 bytes, without NUL. Storage does not restrict it to
the four default native tokens or normalize custom values. The typed category
keeps protocol state independent of the older contact/target_file argument copies;
each display recipe still validates against its selected catalog. Shared mission
equality includes it, so changing any owner's category invalidates complete-world
preparations. No Lua instance, timing or RNG work runs in the codec.

[Native recovery](../evidence/file-deleter.md#all-generation-and-destruction-news)
locates the category passed to Mission::SetCompletion. The record and wire checks
cover assignment/offer/NPC preservation, unknown older history, malformed and
mixed-family fields. This storage adds no generator, news producer or new
completion rule. Authored/restored ALL deletion still uses its
[existing news predicate](file-tools.md#file-deletion-mission-claims).

## Saved fine objectives

Body 47 admits type-20 missions with a required fine object on Player assignments,
offers and ordered NPC queues. Other families reject that object; bodies 1..46
reject type 20 and decode their existing missions without inventing fine facts.
The strict shape is:

```json
{
  "destination": {"bank": "captured-host", "number": 50},
  "payer": "Captured payer",
  "amount": 1000,
  "due_date": 12345,
  "offence": {"behavior": "producer", "key": "catalog-id", "arguments": {}, "references": {}}
}
```

FineObjective owns the destination reference, captured payer, signed-int32 amount,
nonzero uint32 due date and independent SessionText offence. Bank addresses are
nonempty UTF-8 up to 23 bytes; payer names are nonempty UTF-8 up to 63 bytes, both
without NUL. Account numbers retain signed int32. Offence recipes use the normal
producer, argument, reference and catalog validation. Missing/null/extra fields,
wrong scalar kinds, out-of-range values and mixed objective families reject.

SessionMission.target remains the destination host and must equal fine.destination.bank.
This is the standalone host-reference contract; the native completion-name field
maps to fine.payer. The captured name need not resolve to a current actor or equal
the current Player handle. The bank must remain a known host, while the account
and financial history may be unresolved. Pure storage performs no account/person
lookup, receipt scan, time comparison, deadline normalization or Lua/RNG work.
Zero/negative amounts and past/maximum dates remain raw captured facts. Existing
mission description and full details retain presentation text; offence stores the
separate short details needed by confirmation and failure callers. Generic mission
payment, difficulty, grants and Contact bounds remain unchanged; native generation
constants are not C++ storage policy.

Codec, complete-world equality, read-only CLI inspection and explicit two-slot
resaving preserve these fields. CLI assigned-mission output includes the objective
and rendered offence without credentials. Saved fingerprints remain diagnostic;
provider reselection does not regenerate fines or daily events. No new Lua API,
base-pack version or script runtime contract is introduced by this storage change.

Live opening permits saved Player type-20 assignments without regenerating them.
Fine offers and NPC queues still reject before preparation. Automatic/Contact
admission also rejects fines; direct assignment through software overdraft
composition uses the selected factory and assignment rules.
[Explicit abandonment](mission-contact.md#explicit-fine-abandonment) now composes
selected rating, legal-request and failure-mail consequences for an assigned fine.
The [selected factory](fines-and-investigations.md#selected-fine-generation) returns a private mission/RNG
candidate. [Queued confirmation](mail.md#fine-confirmation-mail) composes selected
receipt queries, replies and removal without ordinary rewards. Assignment
composition and daily due processing are implemented. Complete earned
payment/confirmation/failure UI acceptance remains unfinished.
[Native mapping](../evidence/fines.md#standalone-fine-storage),
[codec checks](../../tests/session_record.cpp), [independent wire checks](../../tests/session_record.py),
[slot/reselection checks](../../tests/session_storage.py), [opening](../../tests/session_opening.cpp),
[admission](../../tests/mission_contact.cpp), [abandonment](../../tests/session_mail.cpp).

## Saved mission due-check phase

Body 48 adds optional `mission_due_enabled` to `world_schedule` and the payload-free
`mission-due-check` event. Omission means unknown history, false means an explicitly
disabled phase, and true requires at least one event in a complete SessionState.
Unknown or disabled phases must have none. The flag must be a JSON boolean when
present; null, numeric values and extra event fields reject. Bodies 1..47 reject
both additions and retain unknown history when decoded. A missing queue also
leaves the phase unknown.

Each event owns its deadline. The nonzero uint32 dates, insertion sequences,
queue positions and next-sequence counter survive decoding and explicit
resaving unchanged, including past and maximum dates. No initializer, deadline
query, expiry scan, account lookup or RNG runs during storage or inspection.
Complete-world guards compare the flag and queue together. WorldSchedule's
structural validation permits a temporarily detached event; SessionState
validation enforces the complete phase cardinality.

Read-only CLI output includes `mission_due` only for a known phase, with `enabled`
and nullable `event`. Enabled output uses the first pending check in queue
order, with its raw date and sequence. When multiple checks are pending,
`events` lists all of them in queue order. Disabled output has a null
`event`. The save reader decodes typed rows as
[stateless pack events](#stateless-pack-events), the format used on resave.
Selected [initialization](fines-and-investigations.md#daily-phase-initialization-and-diagnostics) prepares
only unknown history, with explicit new/restored policy. The
[dispatcher](fines-and-investigations.md#known-daily-phase-dispatch) executes saved enabled events
through selected expiry and legal requests.
The selected [expiry rule](fines-and-investigations.md#selected-fine-expiry) already owns due-list
policy and prior-event cadence. fine-expiry-v2 now also selects unknown-phase
initialization; the existing wire shape is unchanged. Full fine admission/caught
composition and recurring UI acceptance remain open.
[Native mapping](../evidence/fines.md#saved-daily-phase),
[codec and world guards](../../tests/session_record.cpp),
[independent wire/inspection](../../tests/session_record.py),
[two-slot resaving](../../tests/session_storage.py),
[opening](../../tests/session_opening.cpp).

## Saved person legal events and news

Body 46 introduced typed arrest, arrest-warning, shot-by-feds and
shot-by-feds-warning rows in [WorldSchedule](../../src/game/world_schedule.h).
They now use the [stateless pack event format](#stateless-pack-events). The
payload requires a raw name and a SessionText reason. Arrest payloads also
require address, either null or a raw string. Shooting payloads reject that
field even when null. Warning payloads may
retain a separate wrapped_date; omitted/null means unknown. Terminal payloads
reject wrapped_date, including null. A known wrapped date is nonzero uint32.

Names are nonempty, NUL-free UTF-8 up to 127 bytes. Known addresses are NUL-free
UTF-8 up to 23 bytes; an allocated empty address differs from null. These are
captured event facts: storage does not resolve the person or computer, infer a
current name/address or require a matching pending terminal event. Reasons use
the existing producer-authorized catalog recipe and one-level reference rules.
The existing queue's 256-event bound, unique insertion sequences, date ordering
and strict-due semantics apply. Invalid insertLegal calls leave the queue and
next sequence unchanged. Seizure, agent and person-legal payloads are exclusive.

SessionState separately owns optional ordered news. Omitted/null state.news is
unknown history; an empty array is known empty. Each item requires exactly:

```text
date: nonzero uint32
type: signed int32
data1, data2: NUL-free UTF-8, at most 127 bytes each
headline: literal UTF-8 string or SessionText object
details: null, literal UTF-8 string or SessionText object
```

The raw metadata is independent of rendered text and need not resolve to a live
person or host. One ASCII space, empty strings and repeated metadata survive
unchanged. Null details retain native pointer absence independently of allocated
empty text. Literal headline/details preserve bytes. Recipes retain producer,
qualified key, typed arguments and references; subsequent inspection formats
them through the current selected catalog without rerunning a game rule.
The selected English headline must fit 127 bytes and details 16383 bytes; literal
text has the same bounds. Oversize text rejects instead of native byte truncation.
Native news storage is an unbounded linked list;
the standalone 4096-item limit and outer 4-MiB record bound are integrity bounds.
Storage preserves list order, repeated entries, signed types and independent
dates without sorting, deduplication, expiry or regeneration.

Bodies 1..45 reject the new event kinds and news key, including a null key.
Older records retain unknown news; encoding writes no fabricated empty list.
Complete-world comparison includes every payload and news value. Ordinary world
publication swaps the news value with the checked candidate. Encoding, decoding,
slot selection, read-only inspection and resaving run no Lua, consume no RNG and
change no status, administrator or accepted queue. The CLI exposes captured
legal events and known news for inspection while retaining literal/recipe/null
distinctions.

[Protovision Close](authentication.md#protovision-game-server) lets Lua
choose an objective and prepends its article in the same connection change.
The base provider chooses objective 11.

Selected [person legal preparation](security.md#person-legal-candidates) now
captures known-empty news for new sessions and explicitly prepares missing old
history. The default preserves unknown old news; known facts skip initialization.
Private legal candidates compose selected status/administrator and news effects.
[Checked pending publication](security.md#pending-person-legal-publication) now
executes existing saved legal events and publishes queue removal, complete world
effects and RNG atomically. Normal opening retains the captured legal/news facts;
failed execution leaves the accepted world and due entries intact. Selected
[ordinary/fast request candidates](security.md#caught-legal-request-candidates)
are implemented; the complete caught transaction remains required before live
mission callers can publish those requests.
[Native evidence](../evidence/caught-legal-events.md),
[codec check](../../tests/session_record.cpp),
[wire check](../../tests/session_record.py),
[slot/restart check](../../tests/session_storage.py).

## Background autosave

The background write returns failure information with its operation reference.
The frontend logs the storage stage and safe cause, then defers the
[pack-selected notice](runtime.md#session-save-feedback) until the current
modal closes. See [error references](../DEBUG_LOGGING.md#error-references-and-operation-traces).

During session preparation, the stateless [autosave interval rule](../../packs/hacker-elite/src/game/session/autosave_interval.lua)
`hacker-elite:session.autosave-interval` requires `session-autosave-interval-v1`
and exports `interval() -> integer`. Return the number of whole seconds
between clock readings, from 1 to 2,147,483. The default interval is 61,
matching the native check for a difference greater than 60. A rejected
declaration discards the session candidate. The accepted interval is held
for the session and resolved again when reopening a save.

Autosave starts after session publication, including during pause and unfinished
boot. The timer rebases on completion of each attempt, including failures.
A pending job prevents another dispatch. The event loop checks for completion
without waiting on disk.

Frontend captures the draft and session snapshot. The worker validates, encodes
and publishes it through the normal generation-checked two-slot transaction.
The main thread collects success or failure. Success advances only the live save
generation, preserving gameplay changes since capture. Failures retain the live
state and defer their notice if a dialog is already open.

Close, logoff, boot completion and terminal saves collect a pending autosave
before writing the newer state. These explicit boundaries can wait for storage.
Session replacement collects the job before changing profiles. The interval is
transient. See [native cadence](../evidence/session-autosave.md#native-and-source-evidence).

## Quicksaves

The [quicksave widget](runtime.md#quicksave-widget) displays five agent-specific
slots to the left of the compact map.
An empty slot saves the current state and shows its in-game timestamp. A filled
slot offers Load, Save, Delete, and Cancel. Hover shows the in-game time and the
calendar date the file was saved, in UTC.

SessionStorage places these files below `saves` in the selected profile
directory. The agent directory uses the name and the immutable registration
file's modification time to distinguish a new agent that reuses a retired
name. Each numbered file holds a small `HEQSAV01` header with the in-game
date and UTC seconds, followed by an ordinary checksummed session record.
The header lets the HUD read timestamps without decoding the world. Empty
slots require no files. Save and replace stage a complete file in the same
directory and publish by rename. Opening a desktop dialog captures a fresh
slot header. Load, replace and delete check it again when the player chooses
an action. A damaged record cannot replace live state.

Frontend captures the current draft with the snapshot. Quickload collects any
pending autosave and prepares the restored session and desktop before replacing
the live owners. It returns to the gateway, retires transient tasks and
connections, and retains the current primary save generation. Writing,
deleting, and loading a quicksave leave the primary slot files untouched.
Normal autosave, logoff, and quit can later save the loaded state.

When a retired agent has an available quicksave, the Disavowed screen and
saved score report show the five slots at the bottom right. Click a filled
slot to load it. Empty slots and unreadable headers are inactive.
Recovery checks both the selected quicksave and the current terminal
record before publishing a new desktop.
It uses the terminal record's generation so ordinary saving can continue.
A stale or damaged slot leaves the report and primary save intact.

## Pack simulation

A pack can declare one local behavior named `simulation` with a positive
`state_schema`. Its qualified target owns its record and events. A replacement
cannot take over another pack's simulation. This standalone API lets a pack
introduce fields and event names without changing the engine. See the
[example declaration](../../tests/fixtures/rule-packs/dispatch-test/manifest.json)
and [delivery rule](../../tests/fixtures/rule-packs/dispatch-test/src/game/delivery.lua).

| Export | Contract |
| --- | --- |
| `migrate(previous, now) -> nil` | Called for a missing record (version zero) or an older schema. Convert to the declared version in one call. A newer record blocks opening. |
| `validate() -> boolean` | Check the record after opening or dispatch. False rejects the candidate. |
| `accepts(name, payload) -> boolean` | Recognize an event and validate its payload, including any retained from an older schema. Reject an unknown handler. |
| `dispatch(name, payload, deadline, now) -> nil` | Apply one strictly due event using its queued date and the current game date. |

The [engine](../../src/engine/stateful_event.cpp) checks the declared schema
and exports and invokes the handler against the game's private candidate
record. The host exposes only the calling pack's fields. Use `host.has(key)` before
`host.integer(key)` or `host.text(key)` for optional data. A missing or wrongly
typed read fails. Only migration and dispatch may call `host.set_integer(key, value)`,
`host.set_text(key, value)`, `host.remove(key)` or
`host.schedule(name, payload, date)`. A migration may schedule at or after
`now`. A handler schedules strictly after its own deadline. Dates are nonzero
unsigned 32-bit game seconds. Both runtimes use the same
[deadline check](../../src/engine/event_queue.h) with the earliest date for the
current operation. The [world queue](mission-scheduling.md#dispatch) supplies
insertion order, capacity limits and the shared two-pass gate.

Opening visits active simulation targets in qualified ID order after built-in
registration. Migrations and handlers use fresh instances. A separate instance
checks the resulting record and pending events before publication. Failure
discards all staged changes. Opening an existing save writes nothing. An inactive
pack's records survive saves, but a pending event requires its owner at opening.
Pure record inspection never activates Lua.

Body 147 stores `world_schedule.records` by pack ID with a schema and fields.
A `pack` queue entry carries its owner, name and text payload alongside the
usual deadline and sequence. Up to 32 owners can each store 64 signed 64-bit
integers or text values. Field and event names allow 1–64 ASCII letters, digits,
dots, underscores or hyphens. Text and payloads allow up to 1,024 UTF-8 bytes
without NUL. A record must exist for every queued owner and every simulation
declared in the saved profile, at least at its original version. Worlds without
these records retain their earlier wire version.

The [restart check](../../tests/pack_simulation.py) runs with
`python3 tools/check.py pack-simulation-contract`. It covers old worlds,
schema upgrades, equal dates, rejected updates, independent owners and
reactivation after saving with a pack disabled.

### Stateless pack events

Body 148 adds `pack-stateless` entries with the same owner, name, payload,
deadline and sequence fields as other pack events. They use
`owner:events.name` and require no pack record. An explicit compatible manifest
replacement may provide the behavior. The saved owner and name identify the
declared target across provider changes. The behavior exports
`accepts(payload) -> boolean` and
`dispatch(payload, deadline, now) -> nil`. The
[engine validates the same handler signature](../../src/engine/stateless_event.cpp)
for queue reservations and payload admission. Opening checks every pending
payload. The engine checks it again in a separate VM before invoking the
handler with operations supplied by the game. The handler may request one
strictly later deadline with `host.reschedule(date)`. After successful
invocation the game requeues the same owner, name and payload with that
deadline and a new insertion sequence. A stateless event declaration
with `"one_shot": true` omits the reschedule operation. Replacements inherit
the owning declaration's policy and may omit the field. Hardware delivery,
Gateway exchange and seizure, scheduled legal events, bank robbery, and plot
scenes use this policy. An event can declare an `event_effect` ID to request
a checked operation from the game host when it dispatches. Replacements inherit
the owning declaration's effect and may omit the field. A replacement cannot
change the effect, and dispatch rejects effects the host does not support.
An owning declaration can set `"requires_capture": true` to reserve insertion
for a checked game operation. Ordinary Lua action scheduling, authored opening
seeds and the named opening registration API reject these events. A replacement
inherits the requirement from the target. It only affects insertion through
these script APIs. Saved rows and checked game operations still use the same
payload and world validation.
Handlers using registered offer generation or board housekeeping use their
effect declaration. The corresponding legacy selectors run for handlers
using the older interfaces.

A provider can require `pack-event-queue-only-v1` for stateless events
whose owning declarations specify neither an effect nor a required capture.
These handlers receive the saved payload, deadline and dispatch date plus
`host.reschedule(date)` for recurring events. Dispatch skips the game's
effect bindings, cadence hosts and legacy selectors. Events with a declared
effect or capture continue to use their game bindings under the same provider.
`pack-event-queue-only-v2` also permits [inbox notices](#event-inbox-notices)
when the provider declares a notice feature. The handler chooses whether to
deliver a notice and schedule another occurrence without invoking the game's
effect or legacy selection code. Both versions use the existing save fields
and can be selected when reopening an older checkpoint.

Native bindings that require a world change record completion after staging
the effect and its required notices. Missing or duplicate effects discard the
update. This check also rejects successors for
required effects in older declarations. Save records keep the same event fields.

Gateway delivery payloads have a 32 KiB JSON
limit to fit the purchased definition. Bank robbery payloads have a 4 KiB limit to preserve escaped keys.
Other event payloads retain the 1 KiB limit. Body 149 adds a structured
`seizure` field to gateway seizure pack events. Body 150 adds a structured
`legal` field to person-legal pack events. Both retain the full captured
reason and identifiers within the session record limits. The save reader
converts historical typed rows into these pack events, preserving their
payloads and queue positions. Lua receives the `v1` payload marker. World
effects and the successor publish together
through the existing world update. Shared recurring events apply effects
before reading the successor deadline. A nested rule failure retains its
typed failure and aborts the event. Stateful `pack` entries retain the body 147 format.

Stateless handlers can use [loan-interest preparation and settlement](banking.md#loan-interest-candidates)
through the selected provider's declared capabilities. Settlement uses the
active event's deadline and leaves other queue entries intact.

#### Recurring cadence

Event operations that take a behavior name use the same pack scope. A bare
name such as `world.recent-hacks` resolves in the event's owning pack. A
qualified `pack-id:behavior` can name a rule in that pack or the selected
handler provider's pack. A name outside this scope rejects the candidate.

A stateless handler declaring `pack-event-cadence-v1` can call
`host.event_deadline(name)`. The selected stateless behavior exports
`next_deadline(date, initial) -> integer` or
`next_deadline(date, year, month, day, initial) -> integer`. The host passes the
queued deadline and `initial = false`. For the calendar signature, the game
supplies calendar fields and `host.date(year, month, day, hour, minute, second)`.
The [engine](../../src/engine/event_cadence.cpp) calls the selected rule and
requires its result to be later than the queued deadline and within the saved
game calendar. The handler
passes the result to `host.reschedule(date)` to queue its successor.
The same signatures supply cadence during [opening registration](mission-scheduling.md#opening-registration).

#### Legacy recurring handlers

Older handlers can call the named combined effect and cadence operations
documented for their event. The game supplies those operations to the
[engine's binding](../../src/engine/legacy_recurring_event.cpp). For the
original event identity, the binding also exposes `host.apply()` and
`host.next_deadline()`. Both aliases use the game's preparation state. The original deadline
query requires a started effect and uses the event's saved date. The
named deadline query can run independently for a handler that defers its
effect. A handler can start the effect once through either the combined
call or the staged calls. A duplicate, mixed or incomplete effect rejects
the candidate.

Legacy deadlines for recent-hack updates, mission generation, offer expiry,
security reset and NPC dispatch use the same checked cadence invocation
after validating the selected domain rule.

#### Event actor account effects

A stateless event can register `"event_effect": "actor-account-settlement"`.
A replacement uses the registration of the event it replaces.
A handler declaring `pack-actor-account-effects-v3` calls
`host.settle_actor_accounts(behavior) -> nil` once. The host applies the
selected rule's effects in request order to the private world candidate
before the handler requests its successor.
Names use the same pack scope as recurring cadence. The
selected stateless behavior exports `collect(actor_count) -> nil`. It sees
the signed rank and current account availability and can request one debit
and one catalog notice per actor.

A rule declaring `actor-account-indices-v1` receives one-based indices in
saved actor order. Call `host.actor_compare(first, second) -> integer` to
compare the captured names in native byte order. The sign gives their
ordering. Lua chooses which actors to settle and in what order.

Rules declaring the earlier `actor-account-order-v1` call
`host.actor_order(order)` once to select `name-preorder` or `storage` before
reading or settling any actor. Earlier rules without either feature receive
name preorder automatically.

Both legacy name-order paths use
[`world.actor-account-traversal`](../../packs/hacker-elite/src/game/world/actor_name_traversal.lua).
It requires `actor-account-traversal-v1` and exports stateless
`run(actor_count) -> nil`. The Lua rule compares names by captured index
with `host.actor_compare(first, second)` and passes every index to
`host.visit(index)` exactly once in the desired order. Invalid or incomplete
orders reject the pending settlement.

Rules declaring `actor-account-balance-v1` can inspect and replace the balance
of an NPC's selected account during collection:

```text
is_player(index: integer) -> boolean
person_balance(index: integer) -> integer
set_person_balance(index: integer, balance: integer, receipt: string) -> nil
```

The bundled rule declares `actor-account-split-debit-v1` and uses
`host.debit_player(index, amount, receipt)` for a Player charge or
`host.debit_person(rule, index, amount, receipt)` for an NPC charge. The
NPC operation reads the captured account balance and calls the named rule.
The name uses the same pack scope as recurring cadence. Declare
`actor-account-debit-v1` with a null state schema and
`subtract(balance: integer, fee: integer) -> integer` on the selected
calculator. Each calculator is activated on its first use in a preparation.

The bundled [calculator](../../packs/hacker-elite/src/game/world/actor_account_debit.lua)
`world.actor-account-debit` subtracts with signed 32-bit wrapping. Older
`host.debit` and combined `host.charge` calls select this behavior for NPCs.
Player debits use the selected overdraft rule.

An NPC balance write requires the owner of the selected account and
counts as the actor's one debit. Preparation captures the account and its
original balance and stages a signed 32-bit replacement with a receipt.
Application checks the selection and original balance again, then writes
the balance and appends the paired receipt at the dispatch date.

Earlier handlers declaring `pack-actor-account-effects-v2` use the same
registration to access the staged operations. Handlers declaring
`pack-actor-account-effects-v1` alone retain feature-based access.
`host.prepare_actor_account_effects(behavior) -> integer` validates recipients,
charges and text authority, then returns the number of staged effects.
`host.apply_actor_account_effect()` applies
the next effect in request order to the private world candidate. The handler
can request a successor after applying all effects. Earlier handlers can
still call `host.collect_actor_account_effects(behavior)` once to prepare and
apply the full batch. Starting in runtime v1278, that callback and earlier
membership settlement operations run the
[legacy Lua flow](../../packs/hacker-elite/src/game/world/actor_account_legacy_flow.lua).
It requires `legacy-actor-account-flow-v1` and exports stateless `run() -> nil`.
The host binds the selected behavior for preparation and the flow applies each
effect in request order. A duplicate, mixed or incomplete settlement rejects
the candidate. Effects and successors publish together.

#### Event company stock effects

A stateless event can register `"event_effect": "company-stock"`.
A handler with `pack-company-stock-effects-v4` calls
`host.update_company_stock(growth, stock)` once to run the selected growth
and stock rules against the private world candidate. The first rule chooses
companies and their order. The second calculates each stock update using the
dispatch date and candidate RNG. C++ records the final RNG after all requested
updates complete. Both rule names use the same pack scope as recurring cadence.

For earlier handlers, `pack-company-stock-effects-v2` exposes the named
operations through effect registration. The v1 feature retains feature-based
access. `host.prepare_company_stock_effects(growth, stock) -> integer` returns
the number of staged updates. `host.apply_company_stock_effect()`
applies the next update after checking the company and captured history.
`host.publish_company_growth_rng()` requires all updates applied and the
original RNG still current. An incomplete batch or early RNG publication
rejects the candidate.

Earlier handlers can still call `host.apply_company_stock_effects(growth, stock)`
to prepare and apply the full batch, including RNG, in one checked call.
Starting in runtime v1277, this callback and the earlier monthly-growth
operations run the [legacy Lua flow](../../packs/hacker-elite/src/game/world/company_growth_legacy_flow.lua).
It requires `legacy-company-growth-flow-v1` and exports stateless `run() -> nil`.
The flow applies the staged updates and RNG after the host binds the selected
growth and stock rules. Company changes, RNG and the successor publish
together with the world update.

#### Event board housekeeping

A stateless event can register `"event_effect": "board-housekeeping"`. For
handlers declaring `pack-board-housekeeping-v3`, this registration exposes
the named housekeeping operations. Handlers using earlier features retain
feature-based access. Call `host.prepare_board_housekeeping(behavior)` once
with v2 or v3. The name uses the same
pack scope as recurring cadence. The selected [expiry behavior](mission-scheduling.md#offer-ageing-and-expiry)
reads captured offer dates and identities and requests removals. A behavior
with housekeeping access may also set log and news retention.

After preparing, call `host.prune_offer_expiry_logs()`,
`host.prune_offer_expiry_news()`, and `host.remove_expired_offers()` once
each in the handler's chosen order to apply the requests to the private
world candidate. Duplicate or incomplete housekeeping rejects the world update.
A handler can defer all housekeeping by rescheduling without preparing.
The completed effects and any successor publish together.

Handlers declaring `pack-board-housekeeping-v1` can still call
`host.apply_board_housekeeping(behavior)` to prepare and apply the effects
in log, news and offer order. Starting in runtime v1279, this callback and
earlier offer-expiry operations run the
[legacy Lua flow](../../packs/hacker-elite/src/game/missions/board_housekeeping_legacy_flow.lua).
It requires `legacy-board-housekeeping-v1` and exports stateless
`run() -> nil`. The flow shares the bundled handler's sequence. The host
binds the selected expiry provider and requires all three effects to finish.

#### Event mission offer generation

A stateless event can register `"event_effect": "mission-offer-generation"`.
For handlers declaring `pack-mission-offer-effects-v3`, this registration
exposes the named offer operations. Earlier features retain feature-based
access. A handler using v2 or v3 calls `host.prepare_mission_offers(generation)`
then `host.capture_offer_contacts(contacts)` to generate offers and fill missing
[Contact facts](mission-contact.md#contact-fact-preparation). Each name uses
the same pack scope as recurring cadence. The two operations run once per
attempt against the private candidate. Duplicate or incomplete work rejects
the update. The host stamps each text reference with its producing behavior
target. Offers, Contact terms, people, files, RNG and any successor publish
together.

Handlers declaring `pack-mission-offer-effects-v1` can still call
`host.apply_mission_offer_generation(generation)` to prepare the offers and
capture facts with the Contact provider selected by the
[compatibility rule](mission-scheduling.md#dispatch). Starting in runtime
v1280, this callback and the earlier combined generation operations use the
[legacy Lua flow](../../packs/hacker-elite/src/game/missions/offer_generation_legacy_flow.lua).
It requires `legacy-mission-offer-flow-v1` and exports stateless `run() -> nil`.
The host binds the selected providers and the flow uses the bundled handler's
preparation and Contact capture sequence.

#### Event inbox notices

Stateless handlers declaring `pack-event-notice-v1` can call
`host.deliver_notice(from_key, subject_key, body_key)` during dispatch with
qualified catalog keys that format without arguments. Use
`pack-event-notice-v2` to supply named arguments before that same call.
`host.notice_text(field, name, value)` and
`host.notice_integer(field, name, value)` bind values to `from`, `subject`
or `body` on the next notice. Each field accepts up to 32 distinct names
of up to 64 ASCII letters, digits or underscores. Text values must be valid
UTF-8, contain no NUL bytes and fit within 32,768 bytes. Delivery consumes
the arguments, so a second delivery starts with empty fields.

The host stamps the event's behavior as the text producer and checks its
catalog authority and argument signatures before publishing. The Player
receives a notice with no reply address, grants or attachment. Saves store
the qualified keys, producer and typed arguments. A full inbox, invalid text,
unused arguments or failed handler rejects the candidate, including the
event removal and any successor.

The [mail reader scenario](../../tests/lua/scenarios/mail_reader.lua)
opens a pack notice from the ordinary inbox after dispatch and restore.

#### Opening stateless events

A pack declaring `pack-opening-events-v1` may export `seed(now) -> nil`
from its stateless `opening-events` behavior. The
[new-session scheduling flow](mission-scheduling.md#opening-registration)
asks `hacker-elite:session.opening-seeder-order` to order the selected seeders
before invoking any of them. The bundled policy visits them by qualified
behavior ID. Base packs predating this policy use the same ID order.
A replacement requires `opening-seeder-order-v1` and a stateless
`run(count: integer) -> nil`. It can compare IDs with
`host.name_compare(left, right)` and must call `host.visit(index)` once per
one-based index. The host validates the complete order before running seeders.

Use `host.schedule(name, payload, date)` to queue the pack's own
`events.<name>` handler at or after `now`. The
[engine](../../src/engine/event_scheduling.cpp) offers scheduling only during
the selected export and validates the requested date. The game derives the
owner from the behavior target, enforces queue and payload limits, and checks
the selected handler's `accepts` export before accepting the world.
Seeders cannot replace another owner's opening behavior or create built-in
event rows.

Restore loads the existing queue and skips seeding, including after a
one-shot event has fired or a pack was added to an existing world.
The [Lua restart check](../../tests/lua/scenarios/opening_seeder_order.lua)
compares queue sequence across restore for the bundled and a replacement order.

#### Pack actions

A pack declaring `pack-session-actions-v1` may provide stateless
`actions.<name>` behaviors with an export `run(now) -> nil`. A checked
action may use `host.schedule(name, payload, date)` with the same owner,
handler, payload and date rules as an opening seeder. The action owns a
private queue until the host verifies the live session, date, queue and
gameplay selection. The accepted queue uses the ordinary save format.

[Gateway forms](runtime.md#pack-actions-from-gateway-forms) and
[registered local panes](runtime.md#independently-registered-desktop-forms)
can request actions from their selected view provider. The
[local pane replay](../../tests/lua/scenarios/local_pack_action.lua) checks
provider selection, rejection, and notice delivery after a process restart.

## Saves and compatibility

In-memory profile validation reuses the last exact validated gameplay identity on
the same thread. An identity with changed canonical bytes, digest, schema metadata
or release metadata goes through complete validation. Registration and gateway
fields are checked on every call. The cache holds no credentials or save bytes.

Standalone records retain their original gameplay selection, SHA-256 and
release metadata for diagnostics. Restore validates that metadata within each
record and checks the format, version, checksum, agent and gateway. A different
fingerprint in the current installation is allowed. Login leaves the records
intact, and subsequent saves use the normal two-slot publication path.

After checksum and profile validation the record reader maps the exact owner
`org.hackerelite.base` to `hacker-elite` in behavior and catalog references
(including nested text), campaign namespaces and mission definitions on jobs
and offers. A record containing both campaign owners is ambiguous and fails.
Ordinary strings, drafts, other packs and the captured profile identity stay
unchanged. The next successful save writes current references. Quicksaves
use the same decoder.

`legacy-pack-contract` exercises [synthetic files](../../tests/fixtures/legacy-pack.zip)
from the pre-rename writer at `53847d4c`. The editable-pack driver saved
a quicksave and a second normal generation at the same pending interest
boundary. Keep these inputs independent of the current writer.

Current pack resolution selects the providers for the live session. Known saved
world values are restored without rerunning initialization or delivery.
Before Login publishes a restored profile, the stateless
[hacker-elite:session.login-world-cursor](../../packs/hacker-elite/src/game/session/login_world_cursor.lua)
rule calls `select(date, saved_cursor) -> integer`. It has no game host
operations. Its unsigned 32-bit result becomes the live cursor only after
successful publication. A failed rule or invalid result leaves the
preparation and save intact.

The default selects zero. The world can sweep at the saved date on the first
unpaused update. Later sweeps require the game date to be strictly later than
the live cursor. The recorded cursor stays in storage and is used for direct
restore and quickload. Login carries through the saved date, RNG and event
order.
Checkpoint preparation and quickload continue from the recorded cursor. The [retail comparison](../evidence/session-start-date.md#checking-the-first-world-update-after-reopen)
maps the native constructor and update gate.

Structural conversion accepts bodies 1 through 151. [Body 151](#campaign-scene-queue)
preserves custom order for retained scene ties. [Body 148](#stateless-pack-events)
adds stateless pack events. [Body 147](#pack-simulation) adds pack records and
scheduled events. Body 146 can store a
`definition_snapshot` in the pending order, the Ready transfer or the installed
gateway. It preserves the purchased definition's resource keys, costs,
limits and slot coordinates. The snapshot supplies retained model metadata
without embedding artwork. [Gateway exchange](services.md#gateway-exchanges)
owns capture, installation and use of the snapshot.

Body 145 permits a
legacy-encoded gateway model key in the installed gateway, a pending exchange
or a ready transfer. Their existing `definition` field stores a UTF-8 string
or an array of 1–127 unsigned bytes. An array must contain no NUL and must
represent a name that is invalid UTF-8. A legacy key in any of those locations
requires at least body 145. Older records use their existing string form. Resource lookup
uses the original bytes, including padding. [Gateway exchange](services.md#gateway-exchanges)
owns installation and presentation.

Body 143 introduced typed `mission-deadline` events with a Player assignment
ID. The save decoder reads these rows as stateless pack events, preserving
the assignment ID, due date and insertion sequence. Subsequent saves write
the pack event format introduced in body 148. There is at most one deadline
per active authored assignment. The [deadline rule](mission-scheduling.md#authored-assignment-deadlines)
owns expiry at dispatch.

Body 142 can store one
signed 64-bit `rule_state` on an accepted authored mission. Each instance owns
its value. Absence is distinct from zero. An offer or a built-in assignment
cannot carry this field. Body 141 can store
`definition` on a Player mission or board offer. It retains the qualified
[mission definition ID](manifest.md#mission-declarations) alongside the existing
numeric instance ID. Multiple instances can use one definition. Older jobs
have no definition field. Body 141 accepts either existing RNG representation.
Restore requires each saved definition in the active selection. A missing ID
rejects opening with the qualified name before resolving mission text. Restore
the pack or a compatible release that declares the ID and retry. This failure
does not recover an older slot or mutate the saved files.

Body 140 stores
`random_state` as an object with algorithm `linux-glibc`, ring index
`oldest` in 0..30, and exactly 31 unsigned 32-bit `words`. The words
cannot all be zero. Bodies 1 through 139 store `random_state` as the nonzero
unsigned 32-bit xorshift state. Body 139 keeps the
native name on a later opening bank company when an earlier company
already has that name. Computers, mailbox actors and stock holdings
reference the saved company key. Body 138 retains
event order when an insertion leaves a shifted event away from the head.
Earlier orderings still use the lowest body that holds the record's facts.
The queue allows a deadline to precede an event dated up to one second earlier.
Body 137 stores
[campaign Person names captured at selection](#federal-investigation-bulletin).
Body 136 retains a
[File Server completion target on special assignments](#special-assignments).
Body 135 retains
[LAN File Server nodes without an entry page](authentication.md#saved-lan-file-server-without-an-entry-page).
Body 134 retains
[repeated personal mail copies](#personal-computer-mail). Body 133 retains
[repeated special offers](#campaign-board-offers). Body 132 retains
[repeated special assignments](#special-assignments). Body 131 retains
[additional report entries](#publishing-the-program-version-report).
Body 130 keeps the
[last infection date after recovery](#saved-revelation-observations).
Body 129 stores the optional
`winning_code_mask` as an unsigned 32-bit value with each byte in 1..254.
Older bodies leave the mask unknown. Body 128 stores
[extended objective IDs](#current-progress-storage). Body 127 stores
[Lua-selected report rows](#publishing-the-program-version-report). Body 126 stores [named campaign
program versions](#campaign-program-versions). Body 125 stores faction in the
expanded [pack-owned campaign state](#pack-owned-campaign-state) introduced
by Body 124. Body 123 retains the [program version
report unlock](#publishing-the-program-version-report). Body 122 retains the
[closed campaign site notice](#closing-the-inquiry-home). Body 121 retains the [campaign site
visit](#campaign-site-visits). Body 120 supports [campaign queues
with retained and runnable deadlines](#campaign-scene-queue). Body 119 retains
the selected gateway definition, capacity and value in a scheduled exchange or
ready transfer. The save reader converts typed scheduled exchanges to stateless
pack events with the same order, date and sequence. Subsequent saves use the
body-148 event format.
[Gateway exchange](services.md#gateway-exchanges) owns the transition between
these phases and the login-time install. Body 118 preserves the
`gateway.self_destructed` flag. Body 117 adds the security
device category to pending [hardware orders](services.md#selected-hardware-market).
Body 116 accepts parallel and loopback LAN links in the existing ordered link
array. Body 115 retains
[authored main-server security](authentication.md#main-server-guard-locks) in
`main_server_security` on each applicable node. The Player's remembered
password can carry a `lan_node` slot referencing that node. Earlier bodies
retain single-server challenges on the computer. Body 114 retains multiple
[campaign scenes](#campaign-scene-queue). Body 113 retains the
[campaign recovery gate](#campaign-recovery-rewards). Body 112 retains the
[campaign victory](#campaign-victory). Body 111 retains the
[current campaign phase](#current-campaign-phase). Body 110 retains the
[campaign faction](#campaign-faction). Body 109 retains
[Player mail attachments](mail.md#incoming-campaign-programs). Body 108 retains the
[Faith version](#campaign-program-versions). Bodies 106 and 107 retain
[personal computer mail](#personal-computer-mail), including sent rows in body 107. Body 105 retains
[campaign board offers](#campaign-board-offers). Body 104 retains pending
[special assignments](#special-assignments). Body 103 retains the latest
tracer address. Body 102 retains known campaign infection attempt totals.
[Body 101](#saved-revelation-observations) retains
infection dates. Body 100 retains tracked infected computers.
Body 99 retains Agent roles, and Body 98
retains runnable plot events. Body 97 retains
the entered holder of a [Player bank account](financial-world.md#player-account-storage).
The `protovision` and `introversion`
roles require bodies 94 and 93 respectively, with captured standalone password
challenges. Notice roles `ocp-notice`,
`sjgames-notice` and `uplink-credits` require body 92. An older body can
[recover them during session opening](world.md#fixed-services-during-session-opening).
Stock holdings require body 91.
That body stores `stock_holdings` as unique known company names with signed
32-bit `shares` and `paid` values. A sold-out position may remain in the
array. Earlier bodies open with no holdings. Blank or duplicate stock market
credentials require body 90. The captured `stock-market` computer role
requires body 89. An untunable radio receiver requires
body 88. Authored notes on routers, hubs, locks,
modems or receivers require body 87. Terminal and fax notes use at least body
86. Authored link anchors use at least body 85. Negative company sizes
use at least body 84. A company with
[captured stock history](world.md#company-stock-initialization) uses at least body 83.
The decoder reads historical [daily mission-due checks](#saved-mission-due-check-phase)
from body 48, [recent-hack checks](security.md#scheduled-recent-hack-updates)
from body 81, [membership fees](financial-world.md#monthly-membership-fee) from
body 82 and [company growth](world.md#monthly-company-growth) from body 84 as
stateless pack events. It preserves deadlines and insertion sequences.
A LAN with a fax printer or session key server uses at least body 80.
A LAN with a dedicated log server uses at least body 79.
A captured access terminal uses at least body
78. Multiple terminal radio clues use at least body 77. Main-server guard
references use at least body 76.
LAN radio nodes use at least body 75.
LAN terminal dial-up notes use at least body 74.
Restricted LAN nodes use at least body 73.
LAN isolation bridges use at least body 72.
LAN authentication servers and locks use at least body 71. A LAN terminal uses
at least body 70.
A world with a captured LAN dial-up location uses at least body 69. A topology
with a captured main server uses at least body 68. A topology with captured
`probe` parameters uses at least body 67.
A topology with only `scan` parameters uses body 66.
Other saved topologies use body 65. Pending hardware
orders otherwise use body 64. A captured
`lan-router` layout alone uses body 63, and other saves use body 62. The router
layout requires exact TYPE `0x40`. An omitted layout stays unknown, including on
older TYPE `0x40` computers. Bodies 9 and 10 require a nonzero uint32
`loan_interest_next`. Earlier bodies retain unknown until preparation.
Body 88 allows `radio-receiver` nodes to omit `receiver_frequency` when they
cannot be tuned. Their links, visibility and status notes still use their saved
fields. Frequency clues on terminals require a receiver with a tunable frequency.
Body 86 adds optional `authored_note` text to terminals and fax printers. It
holds nonempty UTF-8 up to 4,096 bytes. Terminal notes appear after the node's
password gate. Fax notes appear on the node's status page.
Body 87 accepts the same field on routers, hubs, locks, modems and radio
receivers. A direct dial shows the modem note as part of the welcome. A wired
entry shows it after the modem's password gate.
Body 85 allows `anchors` on a LAN link. Its `from` and `to` arrays each hold an
X/Y pair of binary32 fractions in the inclusive range 0 to 1. Saving keeps both
endpoints with their ordered node references. A link without `anchors` uses the
existing center-based presentation. [LAN View](authentication.md#external-lan-router)
Body 80 adds `fax-printer` and `session-key-server` LAN nodes. A fax printer
can carry a `fax_note` display recipe owned by the selected `world.lan` provider.
The recipe takes no arguments or references and resolves against the live
catalog. Opening the save leaves LAN navigation and message reveal transient.
Body 79 adds the `log-server` LAN node. Its required `log_server_password`
captures the node-local password and difficulty 300. The log bank still belongs
to the physical computer. The current node, granted access and pursuit remain
transient on restore.
Body 78 adds the `access-terminal` layout tag. It requires an untargetable
type-0 computer. Two terminals of the same company may have the same
raw name and retain distinct host and computer addresses. Older bodies reject
the tag and retain their recorded layouts. Login restores saved terminals and
their logs without generating another terminal or granting access.
Body 77 adds `terminal_radios`, an ordered array of two or three distinct
receiver IDs in the same topology. The field belongs only to terminals.
A single reference still uses `terminal_radio`, and each terminal uses at
most one of the two fields.
Body 76 adds the optional `main_server_guards` field on main servers.
It holds three ordered nullable lock IDs in the same topology. The lock
flags keep their existing schema. Older bodies omit the field, giving the
main server no guard references.
Body 75 adds the `radio-transmitter` and `radio-receiver` kinds. Bodies 75–87
require `receiver_frequency` on every receiver. It is an integer in tenths of a
GHz. A terminal can carry `terminal_radio`, the ID of a receiver in the same LAN. Node visibility
uses the existing saved field. The tuned frequency, pending test and
extended path are transient.
Body 74 adds a terminal node's `terminal_dial_up` field. It names a modem
node ID on the same LAN. Its number comes from that modem's dial-up location.
Password acceptance and the status caption remain transient.
Body 73 adds a node's ordered `valid_subnets` array. Every entry is a
node ID in the same topology. An empty or omitted array allows any subnet.
The active LAN spoof ID is transient.
Body 72 adds the `isolation-bridge` kind and its `isolation_locks` field. The
field contains two ordered nullable lock IDs in the same topology. Older bodies
reject the kind. The staged path, access and open page remain transient.
Body 71 adds the `authentication` and `lock` node kinds. Each authentication
node stores the password, password and cypher difficulties, both requirement
levels and three nullable sparse lock IDs. Every assigned ID names a lock in
the same topology. Locks keep their primary enabled and auxiliary flags
independently. Older bodies reject both kinds. The granted identity, selected
page and path remain transient.
Body 70 adds the `terminal` node kind with its own `terminal_password` at
difficulty 75. Earlier bodies reject the terminal kind. Terminal status and
granted authority are transient.
Body 69 adds the `modem` node kind with a separate `modem_password` at difficulty
200. Each modem has one unlisted host with `lan_dial_up` naming the owning LAN
computer and the sparse node ID. The location has no independent file bank,
computer or mission-target eligibility. Older bodies reject the modem and
location fields. The active dial-up route and guard are transient.
Body 68 adds the `main-server` node kind. One main server can be captured per
LAN computer, using that computer's separate password challenge at difficulty
500 and its ordered password/voice requirements and levels. Older bodies reject
the node kind. Active node, path and authentication are transient.
Body 67 preserves each available link `probe` record with an unsigned threshold
from 0 through 1023 and signed 32-bit difficulty. Older links retain unknown
probe parameters. Discovered endpoints use the existing link visibility field.
Body 66 preserves each available `scan` record with an unsigned threshold
from 0 through 1023 and signed 32-bit difficulty. Older nodes retain unknown
scan parameters. Visibility updates use the existing node field. Scan tasks
and work counters are transient.
Body 65 preserves up to 128 router/hub nodes and 512 links on a captured router.
Nodes use strictly increasing sparse IDs, signed coordinates and visibility 0
through 2. Links retain ordered endpoints and visibility 0 through 3. Validation
requires at least one router and existing endpoints. Bodies 65 through 115
require distinct endpoints and one link per pair of nodes. Body 116 retains
each parallel or loopback link as its own entry. The LAN View path, selected
node and active screen are transient.
Body 64 adds `hardware-warning` and `hardware-install` world events with a required
`hardware` object containing category, amount and paid price. The event date and
sequence retain each stage's position. Body 117 permits security-device orders.
The save reader decodes these rows directly into pack events and leaves both
stages queued at the paid price. The next save writes the captured order in
the pack payload. See the
[hardware upgrades contract](services.md#hardware-upgrades).
Body 62 preserves [frame-user objectives](#saved-frame-user-objectives).
Body 61 preserves [remove-user objectives](#saved-remove-user-objectives).
Body 60 preserves [optional Revelation observations](#saved-revelation-observations),
including known zero separately from unknown history.
Body 59 preserves [known empty trace receivers](record-missions.md#investigation-receiver-storage)
independently of omitted unknown history. Bodies 31..58 retain their nonempty-only
receiver validation; earlier bodies still reject that field.
Body 58 permits signed current account numbers/loans and retains the starting
bank independently of [current-account selection](financial-world.md#current-account-selection-candidates).
Earlier bodies retain their nonnegative current fields and starting-bank match.
Body 57 gives [all Player-owned histories](financial-world.md#player-account-storage)
the same mixed catalog/raw shape and 4,096-slot bound. Bodies 39..56 retain their
raw-only additional-account shape; older current-account histories retain their
256-slot wire limit. Conversion preserves slots, recipes and originals without
executing rules. The financial-world contract owns current-account selection and
the permissions for opening additional accounts.
Body 56 adds [stored shutdown missions](#saved-shutdown-missions).
Body 55 adds [optional ALL-deletion categories](#saved-all-deletion-categories).
Body 54 adds optional canonical mailbox remote-host observations. Missing/null
remains unknown, and older bodies reject the field. It records the accepted
[non-Player disconnect result](security.md#caught-warning-and-code-change-candidates)
without reconstructing old connection history.
Body 53 increases physical host/computer capacity to 512; earlier bodies retain
256-entry arrays. Body 52 adds optional dedicated file-server layouts.
Body 51 adds [saved bank robbery events](financial-world.md#saved-bank-robbery-events).
Body 50 adds [paired current-account log storage](financial-world.md#current-account-log-storage).
Body 49 adds [saved ALL file-theft objectives](#saved-all-file-theft-objectives).
Body 48 adds the [saved mission due-check phase](#saved-mission-due-check-phase).
Body 47 adds [saved fine objectives](#saved-fine-objectives).
Body 46 adds [saved person legal events and news](#saved-person-legal-events-and-news).
Body 45 preserves canonical nullable non-Player connection history independently
of granted links and local/remote hosts. Raw trace bytes, signed cursors and
ordered routes survive inspection/resaving and opening without initialization
or an invented NPC trace update. [Connection storage](npc.md#non-player-connection-storage)
owns the shape, integrity bounds and admission scope.
Body 44 adds optional raw company managing-director names. Earlier bodies retain
unknown directors without selection or RNG. [Company identity storage](records.md#company-administrator-storage)
defines bounds and preparation separately from decoding.
Body 41 gives population/mailbox people canonical nullable rating fields and moves
retained old agent ranks/financial credits without deriving missing history.
[Canonical ratings](npc.md#canonical-non-player-ratings) owns the strict field shapes.
Body 42 preserves independently unknown or ordered population/mailbox incoming
queues with local message counters. Body 43 captures pending submissions' relative
notice order without moving their owned Data/claims. Incoming PLAYER evaluation
and unknown mixed history remain unavailable to live opening. [The incoming-mail contract](npc.md#non-player-incoming-mail-storage)
defines ownership, bounds and the difference from pending Player submissions.
Body 11 adds the [ordered event queue](mission-scheduling.md#scheduled-world-events), with that same
nonzero field only when the queue is unknown. Known queues encode the compatibility
field as null and derive it from the canonical interest event on decode. Body 12
adds the typed offer-expiry row. The save reader converts it into a stateless
pack event with its saved date and sequence. Body 11 rejects the tag.
Pure decoding leaves missing expiry unknown. Selected opening preparation adds
it without reseeding known events or changing their insertion IDs. Body 13 adds optional Contact terms
and player-conviction facts as described below; older records leave them unknown.
Body 14 admits types 1/2 on assignments/offers without new fields. Bodies 1..13
remain type-1-only; see [named deletion storage](file-tools.md#named-file-deletion-missions).
Body 15 replaces typed computer accounts with [record banks](records.md#computer-record-banks).
Body 16 adds [generated-person facts](records.md#generated-person-and-service-storage) and
permits explicitly absent company services.
Body 17 adds [typed record-change objectives](record-missions.md#record-change-objective-storage)
for type-4 assignments/offers; it retains the other body-16 fields.
Body 18 adds the independent [social-security preparation fact](records.md#social-security-role-storage).
Body 19 adds the typed [security-reset event](security.md#scheduled-security-resets).
The save reader decodes it as a stateless pack event. Body 18 rejects the tag
and leaves missing resets for selected opening preparation.
Body 20 adds the independent [initialized-computer preparation fact](records.md#initialized-computer-role-storage).
Body 21 adds the independent [criminal role and cypher metadata](world.md#criminal-database-role-and-cypher-storage).
Body 22 adds [high-security requirements, partial levels and score](world.md#high-security-challenge-and-score-storage).
Body 23 adds the independent [financial world](financial-world.md#financial-world-storage).
Body 24 adds [typed financial objectives](record-missions.md#financial-mission-objectives-and-claims)
for type-3 assignments/offers. Older bodies retain their existing families.
Body 25 adds optional [computer access-log banks](logs.md#computer-access-log-storage);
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
Body 28 adds optional [NPC status, queues, grants and named attempt events](npc.md#npc-status-queues-and-attempt-storage).
Older records leave these facts unknown. The reader converts typed NPC dispatch
rows to named pack events, preserving their deadlines and insertion order.
Decoding never initializes status or assigns a pending mission.
Body 29 adds [typed account-change objectives](record-missions.md#account-change-objective-storage)
for type-7 player assignments, offers and NPC queues. Earlier bodies reject type 7;
their existing mission families decode without inventing an objective.
Body 30 adds [captured password-only challenges](records.md#password-only-challenge-storage).
Earlier bodies retain unknown challenge facts without generating a secret.
Body 31 adds the optional [captured investigation receiver](record-missions.md#investigation-receiver-storage)
to type-6 player assignments, offers and NPC queues. Older bodies preserve absent
receivers without consulting current financial owners or running rules.
Body 32 adds optional [canonical actor cohort storage](npc.md#canonical-actor-cohort-storage),
with Player/population/mailbox references and explicit unknown mailbox facts.
Earlier bodies leave it unknown. Decoding never chooses an actor insertion order.
Body 33 adds optional [company administrator names](records.md#company-administrator-storage).
Earlier bodies leave them unknown. Decoding preserves raw names without resolving
people, generating defaults or running replacement policy.
Body 34 adds optional [gateway instance identity](#gateway-instance-identity),
independent of definition/hardware. Earlier bodies retain unknown identity.
Body 35 adds optional [person naming pools](records.md#person-naming-pool-storage),
preserving consumed pool order and known exhaustion independently of population.
Earlier bodies leave the pools unknown. Decoding does not load names or run a factory.
Body 36 adds [saved seizure and terminal state](#saved-seizures-and-terminal-results),
including proximity, independent warning payloads and frozen obituary results.
Body 37 adds [current progress](#current-progress-storage), preserving raw counters
and the special-mission mask independently of terminal results.
Body 38 adds [captured gateway definition value](#player-runtime-preparation-and-gateway-value),
independently of resource lookup and active startup normalization.
Body 39 adds [Player-owned financial values and ordered links](financial-world.md#player-account-storage),
independently of the current-account alias. Earlier bodies leave the Player list
unknown and cannot carry the new raw owner kind.
Body 40 adds the `voice` high-security requirement kind and a three-row limit.
[Challenge storage](world.md#high-security-challenge-and-score-storage) preserves
order and levels without running setup; older bodies reject voice tags.
Selected session preparation may initialize explicitly missing domain facts,
including the board and [interest schedule](banking.md#l3b2-persisted-loan-interest-schedule),
in memory; codec/storage inspection invokes no rules and writes nothing. Any
referenced catalog entry still needs to resolve with the expected arguments and producer
authority. A missing pack matters when it leaves a required reference unresolved.
Required provider schemas outside the simulation entry point reject as
`UnsupportedState`. Legacy records require explicit import.

The gameplay fingerprint covers scripts, gameplay data, relevant manifest/API
contracts and resolved providers/dependencies. Catalog bytes, chosen locale,
display metadata and translation-only packs are tracked separately. The live
session uses a fixed gameplay selection. Pack edits take effect on the next open.

<a id="implemented-m9d-session-clock"></a>

## Session clock

The bundled `hacker-elite:session.clock` uses `session-clock-v3`, API 1/Lua 5.5
and a null state schema. Its sole export is
`advance(speed, elapsed, date, head_date: integer) -> nil`. The head is zero when
the queue is absent or empty. `host.step(seconds, head_delay, world_lag)`
declares at most one candidate. Each argument is an integer in 0..UINT32_MAX.
A nonzero head delay adds seconds to the live head in place. A nonzero world
lag sets the cursor to the resulting date minus the lag. Zero leaves the
corresponding fact alone. No declaration or a zero step preserves elapsed time.
A zero step requires both offsets to be zero. A positive step consumes now
even at the date limit, where date addition saturates.

Replacement providers declaring only `session-clock-v2` keep
`step(seconds, shift_head, force_world)` with boolean flags. Each true flag
supplies an offset of one second.

C++ creates one clock instance before session publication and invokes it only
after boot completion. Speed is 0..4; elapsed wraps as uint32 milliseconds from
the last positive step, initially zero. Date/speed persist; elapsed and VM locals
reset on open. A proposed head delay requires a real head, a representable date
and a valid queue in its existing order. A world lag requires a cursor and
cannot exceed the resulting date. Date, head, interest view and cursor publish
together after validation. Errors, wrong types or ranges, budgets and
cancellation preserve those facts and retire the clock. There is no fallback
after custom failure or suppression.

The default preserves strict elapsed >1000 at speed 1 and >150 at speeds 2..4,
with steps 1/303/3903/86583. Pause declares no step. Normal speed ignores events.
Fast speed takes its full step unless the head is strictly before the proposed
saturated date. An already overdue head gives a one-second step and forces the
world. Otherwise it shifts the pending head by one and advances to its original
date+2, then forces the world. At equality it takes the full step without a
shift/force; strict dispatch leaves that event pending. This reproduces the
native mutable-head pointer, including recurrence phase changes. Runtime
v480 uses native first-later insertion even when the clock left the queue
one second out of order. The saved order holds across reload. Dispatch
stops at the first deadline that is equal to or later than the current date.
[Native insertion and reload](../evidence/session-clock.md#insertion-after-a-fast-clock-shift)

A custom slower clock uses the same interface:

```lua
return {advance=function(speed, elapsed, date, head)
  if speed > 0 and elapsed > 2000 then host.step(1, 0, 0) end
  return nil
end}
```

This is a game-clock command, not a general tick callback or UI presentation
host. No clock step itself delivers mail, creates jobs or writes storage. The
[scheduled-event evidence](../evidence/ordinary-missions.md#ms5a-scheduled-generation)
extends the earlier [no-event clock checks](../evidence/session-clock.md).
