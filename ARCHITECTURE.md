# Standalone architecture

Hacker Elite is a C++20 application. [README](README.md) covers building/running;
[AUDIT](AUDIT.md) tracks capabilities; [STATUS](docs/STATUS.md) records open
acceptance; [the runtime inventory](docs/runtime-inventory.md) maps active rules,
owners and hosts. Read the contract for the affected module rather than a slice log.

Use the [pack guide](docs/CONTENT_PACKS.md) for feature contracts and
[Uplink architecture](UPLINK-ARCHITECTURE.md#native-contract-index) for native sources.

## Engine direction

The [Lua game plan](docs/ENGINE_PLAN.md) targets an engine that can run a
different game pack unchanged. A game author should be able to add a screen,
action, scheduled consequence and saved field using the same executable.
The sections below describe the running application. Migrate one owner at a time.

- Lua owns game and presentation decisions, including the application flow,
  screen composition, input routing, game events, durable data definitions
  and the choice of assets, messages and cues. Build shared widgets and
  game services as ordinary pack modules.
- C++ owns platform integration, bounded execution and resource lifetimes.
  Keep a primitive native when it needs device access, protects integrity or
  determinism, or eliminates measured overhead across a substantial batch.
  Give it a game-independent interface. Keep the policy that selects its
  inputs in Lua.
- Both executables use the native [SDL event pump](src/engine/event_pump.h)
  for blocking waits and ordered queue delivery. Lua decides what each event
  means and when the application next needs attention. Keep the simulation
  independent of the renderer, presentation time and input devices.

The [standalone entry point](docs/content/runtime.md#standalone-applications)
runs a single application pack. Configure `-DPACK_ENGINE_ONLY=ON` to build
[pack-engine](cmake/PackEngine.cmake) with SDL, the restricted Lua VM,
FreeType, HarfBuzz, ICU, JSON and hashing. The host needs no game target, retail data
or game-specific debug registry. Both applications share [SDL display ownership](src/engine/sdl_display.h),
[logical pointer conversion](src/engine/pointer_coordinates.h), the bounded VM, [view calls, input and command binding](src/engine/view.h) and
[record operations](src/engine/record_bindings.cpp). The game pack reader
and selection runtime take a
[caller-supplied pack contract](docs/content/manifest.md#manifest-and-plain-catalogs)
for feature validation, named behavior registrations and record identity.
Hacker Elite still starts in Frontend and owns its existing session format. The Lua
[game entry](docs/content/runtime.md#game-entry) chooses the first screen
for an admitted map or quick-link dial. Desktop checks the choice against
the host's capabilities before publishing the page and connection together.
The entry selects the view and maps
input for each registered operation. The [shared adapter](src/app/game_entry.h)
checks the data request and tutorial observation for forms and
[sparse lists](docs/content/runtime.md#sparse-lists).
[Editable forms](src/app/view_form.cpp) use this same route for account
registration, payments and stock quotes. They retain field values by role
across view changes. [Console](docs/content/security.md#console-view)
uses the same entry. During reload, the adapter replaces the controls
and retains the directory, output, command queue and deadlines.
[LoginInput](src/ui/login_input.cpp) keeps text editing and composition private.
[RemoteComputerPage](src/app/remote_computer.cpp) validates the connection
before showing a welcome or UserID form. [RemoteView](src/app/remote_view.cpp)
checks the current grant or a retained LAN choice.

## Runtime ownership

| Owner | Responsibility |
| --- | --- |
| [Application](src/app/main.cpp) | SDL lifetime, launch options, frame loop and platform integration. |
| [Frontend](src/app/frontend.cpp) | Login, onboarding, profile/session preparation and screen handoffs. Presents the [loading frame](docs/evidence/login-loading.md#loading-frame) before synchronous Login restore. |
| [Desktop](src/app/desktop.cpp) | HUD, maps, local/remote panes, task windows and presentation of committed effects. |
| [GameSession](src/game/game_session.cpp) | Canonical world, session clock/RNG, transient tasks, access authority and checked game operations. |
| [ContentSet](src/content/content_set.cpp) | Pack resolution, separate rule and view selection, and bounded Lua execution. |
| [Resources](src/resources/resources.cpp) | Retail archives, loose-file precedence and explicit dataset variants. |
| [UI](src/ui/) | Controls, input/focus, text/layout, rendering, animation and callback lifetime. |
| [Audio](src/audio/) | Decode/mix/output, music and UI cues. |

Lua owns game-state decisions, world data, gameplay timing and outcomes.
Migrate each screen from its C++ controller to an independently selected Lua
view. Keep the SDL pump, device resources and revocable control lifetimes native.
Simulation emits semantic results and has no access to views.
The [ownership contract](docs/script-boundary.md) defines this boundary.

Use values, standard containers and RAII. Prefer unique ownership; document
borrowed lifetimes. Keep module boundaries tied to callers and state ownership.
Do not add a service locator, an engine-wide context or a compatibility framework.

## State and publication

[SessionState](src/game/session_state.h) owns durable world facts. Prepared
operations capture their input values and authority, run the selected rule and
validate the candidate. Desktop prepares affected views and cues before one
checked publication. Failure, cancellation or stale authority leaves the accepted
world and views intact. Commit does not rerun Lua or consume more RNG.

New games use the pinned Linux game's glibc draw stream implemented in C++.
The candidate owns the generator state, and each prepared operation copies
it with the rest of its inputs. Standalone saves restore the original
per-session stream, including the xorshift stream in older saves.
[State and wire format](docs/content/sessions.md#session-random-stream).

The [Links and Records ADR](docs/adr/0001-links-and-records-publication.md)
records their borrowed lifetimes and the order of session and view publication.

### Session commands and presentation

[Session commands](src/game/session_command.h) are the Desktop entry point for
speed and pause, world dispatch, draft storage, mail submission, abandonment and document
delivery. A command owns its inputs. Preparation returns a move-only result tied
to the accepting session revision. Presentation may borrow the proposed state
until publication. Progress-only world ticks also require explicit commit, with
no replacement world or views. A terminal result commits through the checked
save-before-publication path.

Expanded Map prepares its controls against a validated `SessionRouteEdit` preview.
Commit checks the session revision, connection state and both routes before
swapping the edited route. Saving a route while connected leaves the live
connection and its access grants intact.

[Scheduled dispatch](src/game/scheduled_world_dispatch.cpp) borrows the session's rules
and detaches the candidate's queue while it evaluates due events. It restores
the queue and validates the candidate before returning effects. Opening and
live updates use the same dispatcher. The selected
[Lua schedule](docs/content/mission-scheduling.md#opening-registration) chooses
which missing recurring events to register and their insertion order. C++ resolves
the selected deadline providers and validates the resulting queue.

[World updates](src/game/session_world_updates.h) keep one prepared proposal
with a session revision and sequence. Desktop borrows its preview for
presentation and answers with acceptance or rejection. A duplicate or stale
reply leaves the accepted session and any newer proposal intact. Terminal
acceptance uses the same proposal identity and saves before publication.
The SDL owner prepares views and consumes replies. A single worker evaluates
due ticks at Very Fast while disconnected with bundled gameplay providers.
Each job captures the accepted world and security descriptions. The worker
uses private rule instances and returns a prepared result that requires
the original revision, security and access epochs, and current world facts
before presentation. Mounted readers serialize extraction within each archive
because miniz mutates its error state during reads. The clock holds its current date while the job is pending.
Connected, idle and replacement-provider ticks use their live rule owners.

Desktop prepares the affected Memory and remote views around one acceptance
callback. Remote controls are replaced after acceptance. Notification rows and
cues publish once the view handoff succeeds.

Desktop publishes [HUD state](src/game/session_hud_state.h) for the header and
notifications. The [pack header](docs/content/runtime.md#hud-header) declares
the controls, speed selection, pause response and logoff request. The canvas
updates bound captions and the pressed image from published values without
rerunning composition on each tick. Desktop applies speed changes through
checked session commands. The [toolbar](docs/content/runtime.md#hud-toolbar)
and notification strips propose actions. The [desktop route](docs/content/runtime.md#desktop-pane-routing)
chooses the destination, controls the independent launcher and decides whether
opening the map or gateway layout retires the local pane. Desktop checks
the captured identity and prepares controls before changing selection.
When the pane stays above the map, its controls keep their relative hit order.

The [software launcher](docs/content/runtime.md#software-launcher) reads the
installed files and chooses categories, programs, versions and launch cues
in Lua. The [menu renderer](src/app/view_menu.cpp) replaces a column and its
descendants together, retains live controls across animation and delivers
one-shot timers. The [adapter](src/app/software_launcher.cpp) checks the
released row against the current file bank. Desktop publishes launch sounds
only after the task and its window are installed.

[Connection Analysis](docs/content/runtime.md#connection-analysis-pane)
chooses scan deadlines, icons, labels, route geometry and device actions
in Lua. The [diagram renderer](src/app/view_diagram.cpp) retains controls
and textures across scans. The [adapter](src/app/connection_analysis_pane.cpp)
keeps device data fixed between scans while monitor updates can redraw
the outline. Desktop forwards the captured endpoint and ordinal for
session validation.

The [CPU widget](docs/content/runtime.md#hud-cpu)
composes controls when task identities change. C++ binds each row to a
live task handle and interpolates widths between updates.

The [notification view](docs/content/runtime.md#hud-notifications) defines two
ordered icon strips, hover text, movement, cues and click actions. Desktop
prepares controls and cues alongside world commands and publishes them after
commit. The [adapter](src/app/hud_notifications.cpp) binds each slot to an
accepted ID, formats private text and advances animation between updates.

The [compact](docs/content/runtime.md#compact-map) and
[expanded](docs/content/runtime.md#expanded-map) views declare their surfaces,
controls, actions and sound choices in Lua. The [compact adapter](src/app/compact_map.cpp)
projects the route. Both views share [route styling](docs/content/runtime.md#map-route-styling)
in Lua. The native line renderer receives colors, visible point count and
stipple spacing. Lua [selects markers and hover details](docs/content/runtime.md#map-locations).
The [expanded adapter](src/app/expanded_map.cpp) projects locations, measures
labels, retains controls and checks route edits. Desktop validates pending
requests and [switches maps](docs/evidence/map-handoff.md#standalone-ownership)
without resetting the route animation.

Desktop's [active remote page](src/app/desktop.h) owns its view and controls.
It shares the [presentation interface](src/ui/pane_presentation.h) with the
active local pane for drawing, control snapshots and animation. Each slot
retains typed access for its navigation requests and other specific operations.
[Early remote input](src/app/remote_page_input.h) runs before form dispatch.
Desktop routes password, computer and public-service input in their own phases
so modal priority and task refresh stay with the event loop. Lua composes
[service notices](docs/content/authentication.md#service-notice-view)
from site facts or saved text and selects the next screen for
[public welcomes](docs/content/authentication.md#public-welcome-view).
The pack registers [topic rows](docs/content/authentication.md#service-topic-indexes)
and [readers](docs/content/authentication.md#read-only-service-topics) from
one definition. Lua schedules the briefing and launcher captions. The engine
makes a delayed button clickable with its first visible grapheme. The adapter
checks the requested route, current view and access rights. The
[signal exercise](packs/hacker-elite/src/ui/screens/signal_exercise.lua)
schedules local effects separately from the command that ends the exercise.
[Mail Settings](docs/content/authentication.md#plot-personal-computer) uses a
snapshot of pending message IDs. Lua lays out the queue and chooses the
reader offset from measured line counts. Desktop prepares any replacement
controls before committing a cancellation or delivery to the session.
Lua composes [LAN status messages](docs/content/authentication.md#external-lan-router)
for each node before the adapter publishes a connection. Terminals and
modems each have a shared prompt without hints and a separate status
message for each password destination. Lua chooses the presentation for
a hop or reset during form preparation and selects status variants for
each admission phase. The session validates and commits the path before
the adapter presents those choices. Each body can appear immediately or
reveal over time. The status form declares buttons that request the next challenge
or operate locks and selects the confirmation text for prepared lock
changes. F5 replaces the labels and buttons while preserving the
connection, staged path and elapsed time.
[LAN View](docs/content/authentication.md#lan-view-labels-and-previews)
prepares the map areas, pursuit captions, navigation controls and node
labels in one Lua call to `compose`. The adapter projects each node once per
map change. Wire anchors, rendering, tool targeting and hit tests share
that position. Lua chooses the buttons for all eight combinations of
scale, path and selection. The adapter switches between prepared variants
without calling Lua again and reuses matching button IDs on reload.
The form's `handle` chooses inspection, selection, hop requests and tool
targeting. The session alone stores and validates the staged route. The
map borrows it for each input or draw and retains no span across a change.
The [radio form](docs/content/authentication.md#lan-radio) owns tuning
actions, captions and signal progression. The engine delivers timers
to the active form. Reloading replaces the handler while keeping the
pending deadlines and number of waits already scheduled.
The session validates the receiver selected by the gameplay provider.
A replacement prepares its controls and draws while the source page remains
alive. Once preparation succeeds, Desktop retires the old page and publishes
the new controls. For prepared pages with a non-throwing start, Desktop shares
the map and control replacement. Each installer owns any session commit
that must succeed before activation. A handler that changes pages must look up
the active page again before processing another request. During a LAN visit,
Desktop can retain the router separately while a child screen is active.
Returning to the router restores that same page and its navigation state.
The retained LAN view draws from its topology and preview state. The public
service page coordinates navigation and passes in pursuit display information.
Files, Logs and Console receive any pending authentication or retained LAN
menu choice directly from the entry handler. The password controls remain
registered until a pending LAN log-server grant commits. Password and
high-security entry each take a single typed source that identifies the
state to present and any session change to commit.

Desktop owns one active local pane. [Memory](docs/content/runtime.md#memory-pane)
uses the same list renderer as other scrollable views. Lua chooses the visible
slots, gradients, labels, group edges and row actions. The
[adapter](src/app/local_form_pane.cpp) resolves releases against the displayed
file bank and previews pending changes before committing a file target.

The [mail reader](docs/content/runtime.md#mail-reader) and
[mission details](docs/content/runtime.md#mission-details) use a shared
[Lua document](packs/hacker-elite/src/ui/panes/document.lua) for headers,
links, scrolling, polling and footer controls. The views choose actions and
reply templates. The [notification adapter](src/app/notification_document.cpp)
resolves saved text through its producer and checks the captured slot and ID
before deletion, abandonment or reply. The form renderer measures wrapped
text and handles clipping, scroll gestures and caption animation.

The [composer](docs/content/runtime.md#mail-composer) defines field order,
editing commands, reply timing and picker rows in Lua. Its
[adapter](src/app/mail_draft_editor.cpp) binds the form to SDL text input, keeps
IME previews separate from committed text and captures an owned draft for
[Send](docs/content/mail.md#composer-send). A picker keeps the raw value
behind each displayed label until selection or dismissal.

[Finance](docs/content/runtime.md#finance-pane)
uses the shared desktop form with a retained table. Lua schedules refreshes
and chooses row actions. The [adapter](src/app/local_form_pane.cpp) previews changes before the session
commits them. A preview leaves the displayed balances and refresh time intact.
The highlight follows the committed account immediately.

[Hardware](docs/content/runtime.md#hardware-pane), [Status](docs/content/runtime.md#status-pane)
and the [gateway overlay](docs/content/runtime.md#gateway-layout)
share an [inspection adapter](src/app/local_form_pane.cpp). Each Lua form reads
an entry snapshot, composes its controls and chooses actions. The adapter
checks session identity and owns control lifetime. The canvas publishes each
batch of revealed captions together. A proposed rating change previews Status
with the original completed objectives and restores the original controls
and reveal position even when the preview succeeds.
Replacing a pane stores the current Compose draft or Memory view state as
appropriate. The software launcher and gateway layout have independent
lifetimes. Desktop suspends the map while the gateway is visible and restores
the compact map on close, preserving any pane opened over that interval.

Desktop's [task windows](src/ui/task_windows.h) own the views for running tasks.
The collection reports whether any window is animating. Drawing and button
priority follow the same stacking order. Raising a window
leaves the order of task updates intact. Desktop services each window type in
turn and retires its inactive views after the callbacks return.

Desktop supplies [file-tool state](src/game/session_file_tool.h) to the shared
task window. The window owns its controls, animation and editor. Selection,
close and log-edit commands return through the session's revision and task
identity checks. Task results still preflight captions and affected world
views on the SDL thread before publishing their gameplay changes.

### Opening and world preparation

The selected [Lua new-world flow](docs/content/sessions.md#session-starting-date-and-world-warm-up)
sequences preparation after base world construction. The host validates step
prerequisites on a private candidate and publishes through the existing save
boundary. The opening calendar uses shared recipient, event and starter-mission
commands on the disconnected candidate.
Selected registration creates the account and Player records on the warmed
candidate. Delivery then uses its date, RNG and mail/board counters. First-save
retry retains that completed candidate.

Reserve [world capacity](docs/content/sessions.md#saved-world-capacity) before
views borrow host, computer or actor storage. Appending new owners must preserve
existing addresses. Stage security descriptions and refreshed authentication
with the new records and recheck capacity at publication.

GameSession's publication scope checks session ownership, lifetime, cancellation
and, for connection-bound work, the access epoch. The caller still checks its
provider, target and captured dependencies. Compare those values directly in
memory. Prefer the affected fields or bank for local changes. Keep a complete
typed comparison for effects spanning the world, ignoring storage generation.
Encoding belongs to the save boundary or an explicit capacity check before a
size-growing publication. It is not a freshness check.

### Orders, tools and scheduled effects

Publish the [hardware order](docs/content/services.md#hardware-upgrades)
and charge together. Dispatch applies the hardware and mail effects when it
consumes the order. A [gateway exchange](docs/content/services.md#gateway-exchanges)
has a separate ready slot. Dispatch fills it and opening applies it before
Desktop builds restored views. A [gateway instance](docs/content/sessions.md#gateway-instance-identity)
has its own identity independent of the installed hardware.

The session owns task progress and access grants. Windows own controls and
presentation. [Security tools](docs/content/software.md#security-bypass-tasks)
use the device ordinal for bypass tasks. Proxy and Firewall work share captured observations
and validated publication, while each provider chooses its budget and trace policy.

The dispatcher stages queue removal, effects and successors together. Warnings
own independent copies of [legal event payloads](docs/content/sessions.md#saved-person-legal-events-and-news).
Scheduling a [legal response](docs/content/security.md#person-legal-candidates)
alone does not implement the whole caught action.

### Boot and restore

Frontend owns one public-server screen at a time. About, Menu and Membership
keep their controller and view together and replace the active screen after
preparation succeeds.

The public server can prepare a private world with an unregistered Player.
The first menu update runs the clock before admitting a world sweep. The
frontend keeps the same world through Player registration and gateway setup.
A registration action in the input batch completes before the next frame
updates that world.
At the connected checkpoint, opening rebuilds authentication and security
before publishing the first save.

Desktop commits ordinary security progress through a scoped frame update without
copying the world. An admitted sweep with known empty recipient queues and no
strictly due event publishes its selected cursor directly. It needs no world
snapshot, complete validation or replacement views. A selected dispatch or caught
effect creates owned world snapshots and retains the presentation-preflight and
checked-publication boundary.
Authentication reuses validated account authority when record banks match by
value; changed banks still validate and compare their account projections.

Tasks, connection grants, tool windows and tutorial cursors are transient.
Restore shares one decoded storage snapshot between terminal/live routing and
session preparation. Publication re-reads slot bytes and decodes only changed
records, retaining generation, recovery and same-generation edit checks.
After a successful Login restore, [GameSession::publishLogin](src/game/game_session.cpp)
resets the world update cursor so the next eligible tick can run immediately.
Direct publication and quickload retain the prepared cursor.
Restore rebuilds transient owners from saved facts.
Callback retirement follows the owner lifetime; closed/replaced views cannot
publish through old callbacks. Views use presentation time for navigation and
animation. Game clocks and schedules belong to rules and saved world state.

### Authentication and identity

A principal's name and level do not determine its entry scope. A bank customer
cannot authorize [administrator operations](docs/evidence/password-administration.md#bank-parent-scope-and-state).
Partial password, voice and cypher proofs cannot authorize remote work. Bind a
proof to the connection and a weak reference to the unchanged page. Preflight
the destination before publishing the aggregate identity, trace and score.
Closing or replacing the page invalidates pending returns. Preserve duplicate
bank names in order. Authentication matches both name and password, while
customer reads resolve the first matching name.

Changing [LAN nodes](docs/content/authentication.md#lan-dial-up-entry) revokes
remote access without closing the physical connection or its discovery tasks.
Appending an account preserves an unchanged principal. Changing or removing
its credentials revokes that authority.

### Actor history and population

Population and mailbox records share canonical person identities. Preserve
the difference between missing history, a captured empty collection and an
explicitly disabled policy. Only an initializer with a defined migration rule
may fill missing facts. For example, [fine expiry](docs/content/fines-and-investigations.md#selected-fine-expiry)
starts immediately in a new world and one day later for unknown restored history.

Keep [incoming mail](docs/content/npc.md#non-player-incoming-mail-storage)
separate from Player submissions. Predecessor IDs establish their combined
order. Never invent an order for ambiguous old queues. Saved
[connections](docs/content/npc.md#non-player-connection-storage) are observations,
not live access grants.

### Storage, quicksaves and terminal reports

Profiles and session records use bounded formats, checksums, identity/reference
validation and generation-checked storage. Pure decode performs no Lua calls,
RNG draws or writes. Opening prepares missing facts and runs selected
[pack migrations](docs/content/sessions.md#pack-simulation) on a private world.
[Pack handlers](src/game/pack_simulation.cpp) share the ordered queue, stale
result checks and publication path with built-in events. The active selection
owns live rules. Gameplay fingerprints remain diagnostic. Native retail save
import and serialized Lua heaps remain unsupported. Exact versions and conversion
rules live in [Saves and compatibility](docs/content/sessions.md#saves-and-compatibility).
The [schedule codec](src/game/session_record_schedule.cpp) owns event payloads
and the version rules for scheduled and retained events.

Frontend captures the Desktop draft and an owned session snapshot on the main
thread. One background autosave job runs checked storage on that snapshot using
the immutable content selection. The main thread collects the result and updates
only the save generation, scheduler and notices. Explicit saves and session
replacement collect any pending job first. See the
[autosave contract](docs/content/sessions.md#background-autosave).

The [pack widget](docs/content/runtime.md#quicksave-widget) presents the
desktop and recovery slots and chooses desktop actions, prompts and
confirmation text. Frontend performs the selected operation against the
slot header captured on click. SessionStorage publishes
each quicksave separately from the primary slots, and GameSession reuses
checked restore while keeping the live primary generation.
Terminal recovery verifies the quicksave and the selected terminal record
before restoring gameplay with that record's generation.
[Quicksave contract](docs/content/sessions.md#quicksaves)

A fatal event freezes its [terminal result](docs/content/sessions.md#saved-seizures-and-terminal-results)
until another explicit fatal request. [Obituary capture](src/game/obituary.h)
requires known facts and changes no live state. Save the complete candidate
before retiring Desktop. Keep the source model alive until its views close.
The [timed endings](docs/content/runtime.md#timed-endings) and
[saved report](docs/content/runtime.md#saved-report) share a form host.
Lua chooses the narrative and schedules the reveal and Return. The host
prepares the whole page before saving and starts timers after publication.
[Makers](docs/content/runtime.md#makers) and Login Options use the same
form system. Lua selects the local page on input. The host replaces controls
and starts caption timers together after preparing the page.
Recovery controls remain available across report reloads.
[Player preparation](docs/content/sessions.md#player-runtime-preparation-and-gateway-value)
still defaults the initial high-security count to zero in C++.

### Access logs and bank transfers

[AccessLogBank](src/game/access_log.h) owns both visible and original evidence
for computers and financial accounts. A statement or [remote log view](docs/content/logs.md#remote-computer-logs)
is a projection. Resolve the actual account or computer before editing it.
Stage connection evidence with login or teardown and paired financial entries
with their transfer. Preserve the raw original independently of display text.

### Log tools and investigations

A prepared edit grants no authority. Bind the exact log owner to the current
grant, check Proxy permission and prepare Monitor effects only after tool
admission. Recheck the world, task and view before publishing edits and RNG.
[Live log tools](docs/content/logs.md#live-log-tools) address physical slots.
[Passive tracing](docs/content/logs.md#passive-log-lookup) scans visible
slots and can compare or restore originals. Manual and forced disconnects
pass [lost-login addresses](docs/evidence/connection-tracing.md#disconnected-lost-login-list)
to Desktop before commit. Desktop owns the one-use list and its reveal.

### Mission claims and generation

Opening and recurring [mission generation](docs/content/mission-generation.md) share
one transaction for offers, newly created hosts, files, accounts, RNG and the
next deadline. Restore never replays generation. A child provider runs at
the parent's current RNG position. Import its result without repeating draws.

[Deferred claims](docs/content/mail.md) compose eligibility, consequences,
payment and replies before removing pending mail. Distinguish a read-only
query from a published completion. [Paid ALL theft coverage](docs/evidence/all-file-theft.md#paid-desktop-continuation)
covers low-security targets. It leaves empty-pool fallback and broader paid
UI journeys open.

### NPC dispatch and uptake

[Dispatch](docs/content/npc.md#checked-npc-uptake) evaluates the whole cohort.
Creating a missing investigator does not repeat selection. Apply the assignment
and advance before drawing the attempt delay. Move the offer to the actor's
queue and schedule the named attempt in the same transaction. At execution,
resolve the actor's current queue head.
[Status and grants](docs/content/npc.md#npc-status-queues-and-attempt-storage)
belong to the canonical actor. [Attempt execution](docs/content/npc.md#saved-trace-attempt-execution)
refreshes authentication when a shutdown changes a computer's running state.

### Financial accounts and robbery events

The [current account](docs/content/financial-world.md#player-account-storage)
aliases the existing money and log owner. Additional accounts own their values.
[Balance preparation](src/game/player_financial.h) requires complete account
coverage. Unknown history cannot fall back to the primary account. Switching
accounts changes ownership and the security bank binding together, preserving
the connection, trace and customer authority. Advance the security command
epoch while retaining the session revision.

[Robbery admission](docs/content/financial-world.md#selected-bank-robbery-admission)
precedes settlement, so a refused transfer may still leave an investigation.
[Due dispatch](docs/content/financial-world.md#live-bank-robbery-dispatch)
uses captured original evidence. A failed or unsupported outcome rejects the
whole pass. Fatal outcomes use the terminal save path above.

## Scripts and content

[Pack loading](src/content/content_pack.cpp) validates feature prerequisites
before loading catalogs and behavior sources. The
[base manifest](packs/hacker-elite/manifest.json) owns the game's prerequisite
policy. The game adapter supplies the supported feature IDs.

The base pack is `hacker-elite`. Default and custom rules use
`ContentSet::activate`, explicit replacements, typed exports and the same host
validation. Provider errors never fall back silently to a default rule.
The selection lazily compiles provider source in memory and reuses immutable
chunks across fresh execution VMs. The
[activation contract](docs/content/runtime.md#selection-and-activation)
defines cache ownership and heap limits.
Game hosts expose semantic inputs and candidate outputs.
[Selected views](docs/runtime-inventory.md#selected-views) run in isolated
presentation VMs. [View calls](docs/content/runtime.md#view-execution)
compose scoped controls and propose commands without world access. For
purchases, the list renderer prepares the proposed rows and feedback before
Desktop publishes the transaction and HUD together. The [pack guide](docs/CONTENT_PACKS.md) owns
manifest structure, authoring APIs, schemas and compatibility.

Compose shared rules inside the parent's transaction. For example, the
[software market](docs/content/software.md#software-market-contract) uses one
selected quote for display and debit. The [Lua checkout](docs/content/software.md#checkout)
chooses file placement or a HUD grant and requests the debit. The host checks
the selected item, placement, operation order and amount. Purchases, mission
advances and deferred rewards use the same balance operation. Nested fines share the private world
and are bounded by list, log and ID capacity. A child failure discards the
whole transaction. Compare notification identities even when counts match.

The restricted Lua VM has bounded memory/instructions/host calls and no general
filesystem, networking, process or wall-clock access. Session RNG and recovered
numeric conversions are explicit mechanisms. Update `scriptRuntimeContract`
when VM/binding/numeric semantics change. [Task arithmetic](docs/evidence/task-arithmetic.md)
records binary80/binary32 requirements; do not substitute host floating-point
expressions where their stores or rounding differ.

C++ presentation randomness uses a UI-owned generator, separate from saved
gameplay RNG. World-map motion and the transient CypherGrid digit/lock mechanism
follow this ownership; Lua work and variance use the session RNG. This differs
from native Uplink's shared random stream so redraw and reveal history cannot
change later gameplay draws. The purchased Decypher uses weak current-page
resolution and staged cell/window publication. Its native one-second movement
does not suspend admitted work.

Only the English catalog ships. Stable semantic IDs and named arguments separate
display text from resource paths, save keys, button IDs and raw protocol values.
Persisted narrative references retain producer authority; catalog-only changes
do not redefine gameplay identity. Custom-provider fixtures live in tests and
are not installed as samples.

## Resources, text and audio

World, record and access-log validation share a strict UTF-8 scan in i18n, retaining
their own field-size and NUL constraints without allocating serialized text.

Retail resource precedence is independent of pack selection and host OS.
Windows/Linux and macOS datasets have separate identities; equal member names
do not imply equal bytes. Assets stay outside tracked files.
Mounted directory discovery retains archive traversal order and loose overrides
through the same reader. [Resource mounts](docs/evidence/resource-mounts.md#directory-discovery)
The C++ LAN decoder retains the geometry and legacy bytes declared by those
files for import into the world. [Mounted LAN definitions](docs/content/world.md#mounted-lan-definitions)

Legacy external formats retain their bytes. New text uses UTF-8, ICU boundaries
and formatting, and HarfBuzz/FreeType shaping and fallback. Reveal never exposes
partial UTF-8. Preparation validates glyphs and layout before replacing a view.
Native geometry and measured Unicode layout are separate presentation paths.

SDL owns device/window/event lifetime. MikMod decodes tracker music; the audio
owner mixes decoded data and applies preferences. Playback and cues remain C++
presentation mechanisms. Decoder tests do not establish audible quality.

The [pack entry](docs/content/runtime.md#first-time-startup) chooses the
startup screen and first-time flag. Frontend owns roster access, preference
storage and retry. Tutorial launches belong to the in-game Gateway Setup and
Software controls.

The [Login Options view](docs/content/runtime.md#login-options) selects the
controls, labels and edits. It shares [form rendering and input](src/app/form_screen.h)
with onboarding. Frontend validates the draft and owns the
[preference transaction](docs/evidence/audio-settings.md#options-screen).
It prepares a replacement Login with an immutable font set before saving
a font change. It releases the old screens before replacing their borrowed assets.

The application opens the real Frontend or an asset-free smoke window. Asset,
legacy-text, Unicode and static-login command-line previews are retired.
Developer probes own resource/text inspection; renderer contracts retain their
independent pixel checks. Explicit `--login` locations and bounded smoke runs
remain available for acceptance fixtures alongside normal data discovery.

## Build and dependencies

Ninja/Makefile builds optionally select ccache through CMake's C/C++ compiler
launchers before dependency targets are created. For GCC and Clang builds under
the checkout, the launcher sets `CCACHE_BASEDIR` to that checkout and the compiler
maps its debug directory to `.`. Matching worktree layouts can share cached
objects and depend on their own source and header files. Explicit launchers take
precedence, and `HACKER_ELITE_COMPILER_CACHE=OFF` disables automatic selection.
The configuration applies to the build without editing the user's ccache settings.

[CMake](CMakeLists.txt) defines targets around resource, UI, content, script,
profile, session, audio and frontend dependencies. Private headers stay private
unless another target consumes them. Third-party source archives and hashes
are pinned in [cmake](cmake/); their adapters and patches remain project-owned.
Builds require neither an external engine checkout nor Ghidra.

GitHub Actions restores pinned downloads into `HACKER_ELITE_DEPENDENCY_CACHE`.
CMake verifies the archives and extracts them into each job's build tree.
All three jobs also restore compiler outputs through ccache. Windows CI uses
the MSVC compiler with Ninja so CMake can invoke the compiler launcher.

The focused check helper derives test commands from generated CTest files and
executable artifacts from CMake's File API. CTest remains the execution owner;
the helper adds target selection and rejects builds from another checkout.

The main executable is standalone on Linux, Windows and macOS. Dependency and
minimum toolchain versions belong in [README](README.md) and CMake. MSVC
executables reserve an 8 MiB stack so nested Lua calls can reach the
[fine-assignment limit](docs/content/fines-and-investigations.md#selected-player-fine-assignment).
Installed packs contain manifests, scripts, catalogs and licenses. Evidence, test fixtures
and development tracking are repository-only. [NOTICE](NOTICE) and [LICENSES](LICENSES/)
retain attribution; preserve original notices in adapted code.

## Development verification

During development, test only on the local macOS host. Build/install and focused
checks suffice for a slice. Windows/Linux execution, other architectures,
containers/VMs, remote hosts and hosted CI need a new explicit user request.
Portable source and existing cross-platform build/CI configuration remain.
Deferred platform results do not block development.

Follow [test selection](docs/TESTING.md): identify the changed contract and owner,
build only required targets, run the smallest relevant checks, and stop once
they pass. Broaden only for changed shared contracts, failures or an explicit
acceptance checkpoint. Documentation changes need link/diff checks, not gameplay
suites. Report checks and limits; synthetic tests and builds do not prove native
visual, audible, physical-input or full gameplay parity.

## Diagnostics and evidence

`Debug::ErrorReport` carries safe failure causes and operation context across
task, thread and presentation boundaries. The module that detects the failure
supplies the cause. The recovery owner logs it once and gives the dialog the
same reference. The [logging contract](docs/DEBUG_LOGGING.md#error-references-and-operation-traces)
describes the first callers and the record format.

[Debug logging](docs/DEBUG_LOGGING.md) defines components and levels. Logging is
disabled by default. Log bounded transitions and failures, distinguish prepared
candidates from committed effects, and exclude secrets and entered text.
Dialogs emit their displayed title/body once on publication: normal messages at
v2 and explicit errors at v1. VM readiness is v3. Failed VM calls report safe
cause categories and source locations at v1; typed budget failures survive the
content/initialization boundary for actionable C++ startup feedback. Arbitrary
Lua error payloads stay private. Logging changes no VM bindings or saved schema.

[The native index](UPLINK-ARCHITECTURE.md) identifies the reference binary and
links recovered contracts under docs/evidence. Ghidra proves native behavior;
existing implementation and symbol names are leads. Keep observed facts,
deliberate adaptations and unresolved questions separate. Update current
contracts in place; Git retains retired APIs and per-slice history.
