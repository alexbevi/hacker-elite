# Software and challenges

[Content pack contracts](../CONTENT_PACKS.md)

## Installed software launch rule

[GameSession](../../src/game/game_session.cpp) resolves a Software menu launch
by the bound file ID and checks that the live file still has type 2, the
requested canonical title and exact version. Direct callers can look up an
installed program by title and exact version. Both paths invoke the selected
[`software.launch-routing`](../../packs/hacker-elite/src/game/software/launch_routing.lua)
provider with the installed title, version and integer category. The router
may call `host.select_provider(qualified_target)` up to 16 times per launch.
The host supplies the same installed file metadata to each selected provider,
using the provider's two- or three-argument signature. The router can query
`host.has_gateway_upgrade(installed_id)`. The bundled router skips the LAN
selector without LAN View and checks the upgrade for LAN capabilities from
any other provider. A delegated provider runs with no host bindings.
Self-delegation and incompatible contracts fail the launch.

The router and its providers require `software-launch-v1`, a null state
schema and one string-returning `select` export. A replacement router can
choose which providers to consult. A router declaring `software-lan-launch-v1`
also owns the prerequisite for the four LAN task capabilities. For earlier
routers, `software.launch-compatibility` receives the result through
`admit(capability) -> string`. The bundled compatibility rule shares the
bundled router's LAN View prerequisite and passes other results through.
The bundled router uses the order below.

| Provider | Inputs and bundled selection |
| --- | --- |
| [`software.password-tools`](../../packs/hacker-elite/src/game/software/password_tools.lua) | Title and version. Selects Password Breaker and version 1 of Dictionary Hacker. |
| [`software.security-disablers`](../../packs/hacker-elite/src/game/software/security_disablers.lua) | Title and version. Selects the Firewall and Proxy Disablers. |
| [`software.lan-tools`](../../packs/hacker-elite/src/game/software/lan_tools.lua) | Title and version. Selects LAN Scan, Probe, Spoof and Force when LAN View is installed. |
| [`software.tutorial`](../../packs/hacker-elite/src/game/software/tutorial.lua) | Title and version. Selects Tutorial from the installed file. |
| [`software.challenge-tools`](../../packs/hacker-elite/src/game/software/challenge_tools.lua) | Title and version. Maps Decrypter and Decypher to their typed tasks. |
| [`software.log-tools`](../../packs/hacker-elite/src/game/software/log_tools.lua) | Title and version. Maps Log Deleter, Log Undeleter, and Log Modifier to their typed tasks. |
| [`software.campaign-programs`](../../packs/hacker-elite/src/game/software/campaign_programs.lua) | Title and version. Selects `revelation-release` for Revelation and `faith` for Faith. |
| [`software.gateway-drivers`](../../packs/hacker-elite/src/game/software/gateway_drivers.lua) | Title, version and integer category. Admits version 1 in category 2 for `Motion_Sensor` and `Gateway_Nuke`. |
| [`software.launch`](../../packs/hacker-elite/src/game/software/launch.lua) | Title and version. Selects the general-purpose tools. |
| [`software.bypass-tools`](../../packs/hacker-elite/src/game/software/bypass_tools.lua) | Title and version. Selects Proxy, Firewall and Monitor Bypass. |

Return a capability to request the corresponding checked launch. A
replacement can select it for a different installed title. The task keeps
the installed title and binary32 version. Return `unavailable` to decline
or `legacy` to ask the next provider. A provider error fails the launch.

| Result | Checked action |
| --- | --- |
| `password-breaker`, `dictionary-hacker` | Start the corresponding [in-game password task](tasks.md#dictionary-hacker) with the installed title and version. |
| `firewall-disable`, `proxy-disable` | Start the corresponding [disabler task](security.md#playable-security-disabling-tools-on-canonical-targets). The CPU row identifies the installed program and the progress panel follows the task kind. |
| `lan-scan`, `lan-probe`, `lan-spoof`, `lan-force` | Start the corresponding [LAN task](tasks.md#lan-scan) after launch admission. The CPU row identifies the installed program and the progress panel follows the task kind. |
| `tutorial` | Start a [Tutorial task](tutorial.md) with the installed title and version. Onboarding uses its separate start action. |
| `decrypter`, `decypher` | Start the corresponding challenge task with its selected gameplay rule. |
| `log-deleter`, `log-undeleter`, `log-modifier` | Start the corresponding log task with its selected gameplay rule. |
| `revelation-release`, `faith` | Start the campaign task after checking the required gameplay provider. Desktop supplies the launch clock for Revelation. |
| `motion-sensor`, `self-destruct` | Start the corresponding Gateway device task. |
| `ip-lookup` | Start a Lookup task using the installed title and version. |
| `ip-probe` | Start a Probe task using the installed title and a whole-number version accepted by the Probe policy. |
| `file-copier` | Start a File Copier task with gateway definitions. |
| `voice-analyser` | Start a Voice Analyser task with gateway definitions. |
| `file-deleter` | Start a File Deleter task using the installed title and version. |
| `defrag` | Start a gateway compaction task using the installed title and version. |
| `agent-directory` | Prepare the directory projection and start its task. [Task startup](tasks.md#task-startup) can dispatch its campaign callback. |
| `revelation-tracker` | Start the Revelation Tracker task using the installed title and version. |
| `trace-tracker` | Start a Trace Tracker task using the installed title and a whole-number version from 1 through 4. |
| `unavailable` | Report an unsupported launch without starting a task. |
| `proxy-bypass`, `firewall-bypass`, `monitor-bypass` | Start the corresponding [in-game bypass task](#security-bypass-tasks) after checking Connection Analysis. |
| `legacy` | Continue to the next provider. If all providers return `legacy`, the launch is unsupported. |

File Copier and Voice Analyser share gateway-definition loading. At admission
the task retains supplied definitions when available, or loads them from the
mounted dataset if the session lacks a saved gateway snapshot.

The [default provider](../../packs/hacker-elite/src/game/software/launch.lua)
maps `IP_Probe` versions 1–3 and `Trace_Tracker` versions 1–4 to their
respective tasks. It also maps `IP_Lookup`, `File_Copier`, `Voice_Analyser`,
`File_Deleter`, `Defrag`, `Uplink_Agent_List`, and `Revelation_Tracker` to
their corresponding tasks. A replacement can choose any of these capabilities
for another installed title. Launch preserves the
[software menu's](runtime.md#software-launcher) notice and cue publication.

## Software market contract

The session activates `hacker-elite:software.market` through
`ContentSet::activate` and freezes one ordered catalogue before opening the shop.
Providers require `behaviors-v1`, `software-market-v1` and a null state schema.

```text
catalogue() -> nil
quote(offer: string, version, balance: integer, can_place: boolean, list_price: integer) -> string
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

The base declares both decision signatures as optional for replacement matching.
Each provider supplies at least one. A provider declaring `quote` requires
`software-market-quotes-v2` and `software-market-v1`. The engine selects
`quote` whenever declared. Its errors retire the market.

On page entry, selection, scrolling or a change in observed facts, the shop
requests prices for the visible offers and versions using one balance evaluation
for the page preview. Each v2 quote runs in a fresh VM when its cached facts
(balance, first-fit availability or
owned upgrade IDs) differ. The market retains at most one result per catalogue
version. Checkout checks the selected offer against current facts. A price change
refreshes the page and requires another click. Version selection prepares the
rows once. Caption reveal preflights the changing details text while retaining
the prepared rows and prices.

The final quote argument defaults to the frozen catalogue price. A selected
`hacker-elite:software.market-price` provider can change that input
without replacing the catalogue or purchase decision. It requires
`software-market-price-v1` and one stateless
`price(offer: string, version, listed_price: integer) -> integer` export
returning 0 through INT32_MAX. It can read `host.owns_upgrade(id)`. The base
provider returns the listed price. The engine runs this rule when a v2 quote
is recomputed, and passes its result into the existing quote callback. A
v1 purchase provider continues to use its listed price. Invalid prices and
script failures retire the market.

During quote evaluation,
`host.owns_upgrade(id)` reads current ownership. The rule must call
`host.price(credits)` exactly once with an integer from zero through INT32_MAX,
including for a decline. Its string result uses the purchase outcomes below.
The engine renders the quoted amount, dims rows above the selected total and
uses that same amount for the checked debit. Quotes have no RNG, clock, account
mutation or UI hosts. The quote VM starts with module state only. Catalogue
callbacks run separately.

A v1 provider omits `quote`. Browsing displays its catalogue price and never
calls its purchase callback. At checkout, `purchase` receives the captured total
balance, actual first-fit memory result and canonical HUD ownership. It returns exactly one semantic string: purchased,
memory, credits, connection-analysis, lan-view or denied. It cannot mutate files,
accounts, clocks, RNG or UI. Unknown offers/versions reject before rule execution.
Wrong results, script/host/budget errors or observed cancellation retire the
selected instance without default fallback. Default/custom providers use the
same declaration and purchase API.

Default data preserves all [27 products/73 versions](../../tests/fixtures/software-catalogue.json),
prices, categories, description bytes and [failure order](../evidence/software-market.md).
Repeated purchases remain allowed. Product upgrades select a supported mechanism
independently of their launcher category; defaults map native category 9 to HUD.
C++ does not own the price table or bypasser/LAN prerequisite decisions. A custom
provider may change prices and eligibility but cannot request invalid placement.
With captured financial history, affordability and displayed row dimming use
selected world.player-financial totals. Worlds without financial history retain
the existing single-account purchase adapter. Unknown links in a captured world
reject rather than substitute the primary balance. Additional-account opening
and current-account selection remain gated. The [test fixture](../../tests/fixtures/rule-packs/org.example.software-market/manifest.json)
changes two prices and owns its saved charge text.

### Checkout

GameSession requires current `software.purchase` permission and a matching
gameplay selection. A `purchased` decision from either market API runs the
selected [checkout rule](../../packs/hacker-elite/src/game/software/checkout.lua)
once in a fresh VM against a private candidate. Browsing, requoting and
declining never invoke it. The separate `hacker-elite:software.checkout`
target lets existing catalogue and pricing replacements share this rule.

Declare one stateless export under `behaviors-v1` with a null state schema.

```text
apply(offer: string, version: integer, upgrade: string, first_fit: integer, price: integer) -> nil
```

The arguments identify the selected offer and version, its declared HUD ID
(empty for a file), the first available zero-based slot (−1 if none) and
the accepted price. Request exactly one installation followed by one debit.

- `host.place(slot)` inserts the selected file with its full metadata into
  a free range. The default uses first fit. A [replacement](../../tests/fixtures/rule-packs/reserved-slot/src/game/software/checkout.lua)
  can choose another valid starting slot.
- `host.grant(upgrade)` grants only the selected nonempty HUD ID. A repeat
  purchase charges again and keeps a single ownership entry.
- `host.debit(price)` requires the exact quote and uses the market's charge
  description. The [balance rule](financial-world.md#selected-player-balance-changes)
  updates the current account using wrapped int32 arithmetic and logs even
  zero-cost transactions. Fines, assignments, IDs and RNG share the candidate.

A missing, repeated or invalid operation, capacity failure, cancellation or
script error discards the candidate, even after a debit. No other provider
runs in its place. The move-only `SessionSoftwarePurchase` preview exposes
the resulting state, outcome and optional new FileId until commit, move or
destruction. Catalogue references last until session reset or republication.

Commit consumes the handle and rechecks owner, session revision, access epoch,
the complete captured world, active market, content and current permission,
ignoring only storage generation. Validated no-throw swaps publish gateway,
account, assigned missions, board IDs and RNG without replacing other world
owners or rewinding save generation. Cancelled, stale, foreign, consumed or
failed candidates publish none of those effects.
The [shared list](../../src/app/view_list.cpp) preflights feedback and rows.
Desktop then prepares affected HUD notifications, Finance and any new
Connection Analysis or LAN View control before commit. Declines leave the
game state unchanged. The session API neither saves nor calls the UI.

### Connection Analysis

With `HUD_ConnectionAnalysis` installed, the [toolbar](runtime.md#hud-toolbar) opens the
[pack diagram](runtime.md#connection-analysis-pane) under the map. It connects
the gateway to the current target. Devices accept clicks while scanning.
The fourth whole-second boundary reveals their names and status, even
during pause. The same interval applies to later scans. Hover over a system to read its exact status.
Disconnect clears the remote endpoint and security indicators. The upgrade is
saved through `gateway.upgrades`. The open pane and scan are transient.
[Native analyser evidence](../evidence/software-market.md#connection-analysis-hud)

### Map Show Trace HUD

The installed `HUD_MapShowTrace` upgrade colors the route from the current
trace position toward the destination red on both maps. The compact map
also colors the route squares on that side of the current position. Both
maps use the active Player trace and keep the stipple phase across the
color change. Disconnect clears the highlight. Ownership uses the existing
saved gateway upgrades, and each map reads the current trace when it draws.
[Native map evidence](../evidence/map-handoff.md#map-show-trace).

### Security bypass tasks

Software → Bypassers launches installed Monitor, Proxy and Firewall Bypass
versions when the gateway owns `HUD_ConnectionAnalysis`. Launch selects the
task. The default Connection Analysis target policy sends the current host
and device ordinal to that task and consumes its selection. A matching target
moves the task panel to the device. The [desktop task router](runtime.md#desktop-task-window-routing)
handles clicks on the main icon and Close. By default the icon selects and
raises the task window, and Close retires it. Pause releases the device temporarily.
Disconnect releases bypasses on the old connection. The base rule retires
active and paused tasks.

In the [`security-bypass` frame phase](runtime.md#desktop-task-view-services),
Desktop delivers the pending Connection Analysis target before the
[shared canvas task host](../../src/app/canvas_task_window.cpp) updates the
panels. The host owns the controls and discards queued panel actions while a
modal is open.

[Development reload](runtime.md#development-reload) changes the visible panel
while keeping its task, selection, phase, position and any in-progress movement.
A rejected candidate leaves the accepted controls and their actions available.

The [Connection Analysis target view](../../packs/hacker-elite/src/ui/tasks/connection_analysis_target.lua)
receives `route(capability, endpoint, row, device_type)` after a device click
with a selected, live task. The row is one-based. The capability describes the
task presenter, or is `unpresented` when no native presenter is attached.
Security Bypass tasks supply `security-bypass` even before a panel is attached.
Return `target` to call the checked bypass task with the captured device,
`consume` to clear the selection without invoking a task, or an empty string
to ignore the click. The base policy targets Security Bypass and consumes
other task selections. An invalid or unavailable action reports an error and
leaves the selection and device unchanged. C++ validates the endpoint,
device row and task identity before applying a route.

The selected [Security Bypass view](../../packs/hacker-elite/src/ui/tasks/security_bypass.lua)
owns panel geometry, artwork, and tooltips. `open()` supplies the view state.
`compose(state, instance, kind)` uses canvas image controls and returns
`"window"`. The first control anchors the panel, and its height determines the
landing position at a device. The kind is 1 for Proxy, 2 for Firewall and 4 for
Monitor. `host.program_name(key)` supplies the catalog label used to format
`host.tooltip(key)` with the named `program` argument. Inputs can request
`select`, `pause`, or `close`. `host.image_switch()` selects the normal
image when the task is effective and the pressed image otherwise.

The [panel placement view](../../packs/hacker-elite/src/ui/tasks/security_bypass_placement.lua)
exports `placement(phase, selected, speed, analysis_visible)`. Phase is
`idle`, `active` or `paused`. It returns `hidden`, `fixed` or `follow`.
Fixed placement retains the origin or continues a pending move toward the
device. Follow uses the pointer when available. The base policy follows
selected tasks at nonzero speed. Otherwise it shows idle panels and panels
over Connection Analysis. C++ reuses the decision while its inputs match.
A bad policy rejects a launch or reload during preparation. A later failure
keeps the last published controls and position until a successful reload or
task retirement.

The [shared canvas host](../../src/app/canvas_task_window.cpp) applies the
selected panel placement and motion. The
[panel motion view](../../packs/hacker-elite/src/ui/tasks/security_bypass_motion.lua)
supplies `motion(kind) -> nil` during panel preparation. It declares
`host.motion(duration_ms, pickup_x, pickup_y)` once. The integer duration
is 1–60,000 ms. Integer pointer offsets are −1024 to 1024 pixels horizontally
and −768 to 768 vertically. `host.landing_edge("top" | "bottom")` aligns
the named edge of the panel with the same edge of the destination. The base
uses bottom alignment, a 1,000 ms move and a (3, 0) pickup offset. Older
views that omit the edge use bottom alignment. Reload accepts new parameters
for subsequent input. A move already in progress retains its original
destination and deadline.

`hacker-elite:tasks.security-bypass` declares `security-bypass-v1` and a
stateless `target(kind, device, level, version)` export with integer kind,
device and level plus a numeric version. It returns 0 to ignore the device,
1 to bind the device without bypassing it, or 2 to apply the bypass. Results
1 and 2 require a matched type. The default compares the device level with
the installed version. The Lua rule has no hosts. The C++ task validates
selection and endpoint scope before changing the selected security description.

The [transition rule](../../packs/hacker-elite/src/game/software/security_bypass_transition.lua)
is selected independently as `hacker-elite:tasks.security-bypass-transition`.
It also requires `security-bypass-v1`, uses no host functions, and exports
`toggle(kind, phase) -> string`. The phase is `idle`, `active` or `paused`.
The rule can return `pause` for an active bypass, `resume` for a paused one,
or an empty string to leave it alone. An invalid transition leaves the
task and device unchanged. C++ checks the live connection and bound device
before applying the result. Close clears the temporary flag immediately.

The [connection rule](../../packs/hacker-elite/src/game/software/security_bypass_connection.lua)
is independently replaceable as `hacker-elite:tasks.security-bypass-connection`.
It requires `security-bypass-v1` and exports
`connection_changed(kind, phase, event) -> boolean` without host functions.
The event is `disconnected`, `replaced` or `caught`. C++ clears the old
flag and queues the first unhandled event with the prior phase at publication.
The rule runs on the next task tick or before a retarget, and returns true
to retire the task. A surviving task starts idle, without a bound device.
A failed rule retires the task through normal task failure or at the next
tick if evaluated while targeting.

A bypass changes the transient flag used by existing file, log and monitor
rules. It leaves the saved device's enabled flag and level intact. Release
and pause restore enforcement. Retargeting a matching device first releases
the previous one. Connection Analysis reads the effective status on its normal
scan interval. The bypass and its task are omitted from saves.
[Native bypass evidence](../evidence/software-market.md#bypass-tasks)

Charges retain software.market producer authority for their catalog descriptions.
The [paired account-log contract](financial-world.md#player-account-storage) owns
storage and editing; the [fine contract](sessions.md#saved-fine-objectives) owns
saved objectives. Reopening assigned Player fines preserves their captured
destination, payer, terms, money, software, RNG and daily-check cursor without
regeneration. Fine offers and NPC queues remain unsupported in live opening.

### Software market view

The [selected Lua screen](../../packs/hacker-elite/src/ui/screens/software_market.lua)
owns layout, selection, versions, scrolling, feedback, audio and exit routing.
Replace `hacker-elite:software-market` independently of the catalogue and quote
rules. The [single-offer fixture](../../tests/fixtures/view-packs/shop/src/ui/screens/offer.lua)
uses Return to buy. Its [alternate entry](../../tests/fixtures/view-packs/shop/src/app/main.lua)
maps Space to that action. The [game entry](runtime.md#game-entry) requests
the `software` collection and maps the published list to the `software-sales`
tutorial observation. The [offer data](../../src/app/software_offers.cpp)
comes from the session's selected catalogue. F5 reopens the list without a
selection and retains the running quote and checkout rules.

Use the [table API](runtime.md#table-views) with these extensions.

- `handle(state, action, running, value, count, selected, version, versions)`
  receives the slot or scrollbar value, offer count, absolute selected index,
  version index and number of versions. Selection and version are one-based,
  or zero without a selection. Version indices follow declaration order.
  Keys send `escape` or `return`. Command `inspect` accepts `"index:version"`
  for a visible offer or the retained selection. Commands `purchase` and
  `close` take empty arguments. Changes to funds, storage or installed upgrades
  send `refresh`. The bundled view returns its current state to redraw.
  Returning an empty string defers the redraw. Checkout still validates the
  displayed quote. A changed price sends `requote` for a state refresh without
  a command or debit.
- `compose(state, address, initial, count, selected, changed, balance, outcome)`
  receives the list flags, total balance and an empty string or pending purchase
  outcome. Text fields are `name` and `description`. Integer fields are
  `version` (the actual number), `cost` (the current quote) and `size` (Gq
  consumed, zero for HUD upgrades). The selected offer uses its chosen
  version. Other rows start at their first version.
- On entry `host.cache(name)` requests a [WAV sample](../../src/app/view_audio.h)
  under `sounds/`.
  Only a pending purchase exposes `host.play(name, percent)`, with gain from
  0 to 100. Cues publish after checkout and are discarded on failure.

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
contracts. The view state is transient. The
[native evidence](../evidence/software-market.md#sales-view) describes the
reference geometry and input behavior.

## Decypher work candidates

`hacker-elite:tasks.decypher` requires `decypher-v1`, `behaviors-v1` and a null
state schema. Its exports are:

~~~text
target(difficulty: integer, monitor_running: boolean) -> nil
advance(required: integer, completed: integer, units: integer,
        version: number, locked: integer) -> nil
~~~

[DecypherRule](../../src/game/decypher.h) activates a fresh selected VM for each
query. Target evaluation first invokes `active() -> boolean` on the selected
[`tasks.decypher-monitor` behavior](../../packs/hacker-elite/src/game/software/decypher_monitor.lua),
which uses a null state schema. The selector reads up to 64
captured systems in target order through `system_count()`, `system_type(index)`,
`system_enabled(index)` and `system_bypassed(index)`. Indices start at zero.
The bundled behavior recognizes a type-4 Monitor with its enabled flag set and
bypass flag clear.

Target receives a nonnegative signed-32 difficulty, the selected Monitor
observation and a copied session RNG. It can call `random31()` and must call
`required(work, trace)` exactly once. Providers requiring
`decypher-target-systems-v1` can also read the same system snapshot during
target evaluation. Further system reads or RNG draws reject after `required`.
The owned result includes the final RNG candidate. Neither preparation nor discard
changes the input RNG or live session.

The default multiplies difficulty by 42, truncates to signed 32 bits and
evaluates native fifteen-percent variance with twelve ordered draws. It uses
the selected Monitor observation to request a trace. The checked task
coordinator owns trace publication.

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

These are rule candidates. C++ checks visibility, current-page identity,
and publication. No task, launcher, UI host, saved provider state, grant or
forced save is introduced by the work rule API.
The task/controller integration below consumes these candidates.
[Normal opening](records.md#criminal-session-opening) prepares their canonical targets.
[Native arithmetic and checks](../evidence/criminal-authentication.md#selected-decypher-candidates).

### Decypher task and current-page publication

The [installed software rule](#installed-software-launch-rule) selects the
Decypher task. GameSession verifies the installed title and exact binary32
version. The selected [Decypher window flow](../../packs/hacker-elite/src/game/software/decypher_window_flow.lua)
requires `decypher-window-flow-v1` and exports
`choose(phase, targeting, grid_active) -> string`. The phase is `idle`, `work`,
or `finished`. The rule chooses `hold`, `attach`, `confirm`, `update`, or `close`.
`hold` leaves task, window and selection intact. `attach` starts an idle selected
task on a live page. `confirm` consumes a repeated target click without restarting
work. `update` advances an active task, and `close` retires it on a visible tick.
The session checks task selection, phase and current page before applying actions.
File targets are ignored and drop selection.

The target operation captures canonical difficulty and Monitor state. Selected
Decypher RNG/required-work/trace candidates run first; requested tracing then
uses selected world.security with that candidate RNG. Window/caption preparation
and source/world/lifetime checks precede combined publication. Target failure
accepts no work, RNG, trace or movement. Targeting does not reset existing cells.

Each visible tick resolves the current DecypherGrid anew. The task retains its
required/completed work across page changes. The default flow updates a working
task on the current grid and closes it on a non-cypher page. It also closes a
finished task on its next visible tick. Hidden ticks defer updates and closure.
Window movement and caption reveal use presentation time.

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

The [desktop task router](runtime.md#desktop-task-window-routing) accepts or
ignores focus and close requests. The selected [Decypher view](../../packs/hacker-elite/src/ui/tasks/decypher.lua)
uses the [progress panel bindings](security.md#progress-tool-view) for its
four controls, artwork, tooltips and captions. The view declares the `title`
and `working` caption phases and can adjust control offsets when the window
follows the pointer or lands on the challenge. The
[shared task panel](../../src/app/task_panel.cpp) owns the live task and
control checks, progress width and caption publication, and the reload
transaction for Decypher, LAN and disabler panels. The
[Decypher adapter](../../src/app/decypher_panel.cpp) handles pointer samples,
motion and the current grid.

The [pointer-follow policy](../../packs/hacker-elite/src/ui/tasks/pointer_follow.lua)
receives `compose()` and returns `"pointer-follow"`. Call
`host.follow_when(mode, selection, dx, dy, raise)` once for each desired
pair of speed (`running` or `paused`) and task selection (`selected` or
`unselected`). The panel follows relative to the pointer. The movement raises
its controls when `raise` is true. Desktop's [overlay stacking policy](runtime.md#desktop-overlay-control-stacking)
also applies during task updates. The host bounds offsets to ±1024 horizontally and
±768 vertically and applies the accepted profile only when the pointer is
known and input is unblocked. Legacy `host.follow(mode, dx, dy)`
declares the selected case with raising enabled. The bundled policy
follows and raises the selected task at positive game speed with offset (3, 0).

The [selection policy](../../packs/hacker-elite/src/ui/tasks/decypher_selection.lua)
returns `cancel-and-raise`, `cancel`, `raise`, or `none` from `handle()` when
the panel is composed or reloaded. The selected reaction runs only after
the task router accepts a panel selection. The bundled policy cancels
the landing and raises the controls. Following the pointer still replaces
landing motion when a follow offset applies.

The [progress policy](../../packs/hacker-elite/src/ui/tasks/decypher_progress.lua)
receives `handle(work, landing, required, completed)` during prepared work or
target placement. It may set one signed 32-bit width with `host.set_width(width)`
and returns a declared caption or an empty string to keep the current one.
With a landing destination it may stage [progress-panel motion](security.md#progress-tool-view).
The bundled policy uses extended division and truncation for the 120-pixel
bar. On landing it selects the `working` caption and 1000 ms of
`float-rate` motion. The native adapter checks grid, work and panel publication.

With development reload enabled, F5 over the panel updates the layout and
its policies while preserving live work, progress width, motion timing and
challenge grid. The next update uses the accepted policies. A rejected candidate
leaves the accepted panel available.
Cell/work/window state is transient. Reopening restores disconnected, with no
task, cells or grant, while canonical challenge levels and the score retain
their existing save contract.

## High-security challenge policy

hacker-elite:world.high-security requires high-security-v3, behaviors-v1
and null state_schema. API 1/Lua 5.5 declares exactly:

~~~text
initialize(family: string, cypher_known: boolean) -> nil
review(returned_kind: string, security: integer, monitor_running: boolean) -> nil
finish() -> nil
satisfied(kind: string, security: integer) -> boolean
~~~

[The C++ query owner](../../src/game/high_security.h) activates a fresh selected VM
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

Older high-security-v1/v2 providers are rejected. A replacement declares v3 and
all four exports. The family input is `criminal` or `bank`; it identifies the
captured role without exposing a host address or choosing its requirements.

Initialization exposes only:

~~~text
require(kind: string, security: integer) -> nil
cypher(difficulty: integer) -> nil
~~~

Declarations append password/voice/cypher requirements in provider order, at most
once per kind and at most three rows. Levels are nonnegative signed-32 integers.
`cypher` supplies missing nonnegative signed-32 difficulty once; it rejects a
known value or a second write. A cypher requirement needs captured difficulty or
an earlier `cypher` write in that invocation. Returning without a requirement
deliberately prepares an empty set. The C++ result owns both requirements and
the retained or newly supplied difficulty.

Default criminal setup requires known cypher metadata and declares password/10
then cypher/10. Default bank setup supplies missing difficulty 300, then declares
password/10, voice/10 and cypher/10. Known difficulty, including zero, remains
unchanged. These defaults run through the same activation and host validation as
custom providers. Initialization has no live grant, score, trace or navigation
authority. The existing criminal controller rejects voice navigation explicitly;
the bank's live three-child controller remains unfinished.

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

At mainframe entry and child challenge return, the selected
[`world.high-security-monitor` behavior](../../packs/hacker-elite/src/game/security/high_security_monitor.lua)
receives the checked target snapshot in `active() -> boolean`. It exposes
`system_count()` and the zero-based `system_type(index)`, `system_enabled(index)`
and `system_bypassed(index)` reads. The default shares the pack's
[Monitor predicate](../../packs/hacker-elite/src/game/security/system_status.lua) with Decypher.
Its result supplies the existing `monitor_running` argument. Review providers
requiring `high-security-review-systems-v1` can also read the same snapshot.
Initialization, finish and satisfaction have no system observations.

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

The [body-22 storage contract](world.md#high-security-challenge-and-score-storage) owns
durable requirements/levels and the independent optional score. These queries
do not initialize or increment that score. Known saved facts are supplied to
review/finish directly; neither operation calls initialize. GameSession publishes
these candidates through the checked C++ mechanism below. The
[entry controller](#criminal-entry-presentation) presents those outcomes.
[Normal opening](records.md#criminal-session-opening) prepares canonical criminal roles.
[Native control flow and adaptations](../evidence/criminal-authentication.md).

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
returns retain the child's live password-page proof and prepared Login security
effects before parent trace requests; cypher returns retain their original
page/count proof and add no Login event. The child kind comes from this fresh operation. The separate review API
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
observation for the challenge list. The [purchased task](#decypher-task-and-current-page-publication)
consumes the selected work rule.

### High-security challenge view

The [game entry](runtime.md#game-entry) resolves `<site>.challenges` to
[`hacker-elite:remote-challenges`](../../packs/hacker-elite/src/ui/screens/remote_challenges.lua)
and requests the `challenges` collection. It maps control actions and reports
`none` to the tutorial. Each site keeps its own accepted list and grid routes.
The [host](../../src/app/high_security_page.cpp) checks the current connection,
offered children and proofs before committing any change. The view
chooses titles, indicators, dimming, hit areas, tooltips and actions.
It shares [remote titles and Proceed](../../packs/hacker-elite/src/ui/remote.lua)
with other forms.

- `open()` returns a nonempty state of at most 256 bytes.
  `compose(state, address, initial, count, selected, changed, site, name, ...)`
  receives the site (`criminal`, `bank`, `mainframe`, `lan-main-server` or
  `lan-authentication`), computer name for criminal or company otherwise,
  and up to three ordered pairs of kind and satisfied boolean. Each new
  composition starts with `initial` true and no selection. Return `"form"`.
- `handle(state, action, running)` may issue `command("challenge", kind)`
  for an offered `password`, `cypher` or `voice`, or `command("proceed", "")`
  to request the selected finish rule. Return the same state for a command
  and an empty string for an unhandled action. A requested child must be
  present even when a replacement supplies its own controls.
- [`hacker-elite:high-security-child-route`](../../packs/hacker-elite/src/app/high_security_child_route.lua)
  receives `handle(site, requested, ...)`. The request is `password`,
  `voice`, or `cypher`. Each following argument is an adapter for a challenge
  available on the current parent. Scoped password challenges offer
  `password`, and account challenges offer `userid`. Return an offered
  adapter, an offered adapter and registered operation separated by one
  space, or an empty string to keep the parent open. For example,
  `password bank.password.compact` selects a registered Bank form. The
  default picks the adapter for the requested challenge.
- [`hacker-elite:high-security-child`](../../packs/hacker-elite/src/app/high_security_child.lua)
  receives `handle(site, adapter)` when the route policy returns an adapter
  alone. The adapter is `userid`, `password`, `voice` or `cypher`. The default
  returns `<site>.<adapter>`. Operations are limited to 128 bytes.
- A route named directly by the route policy must declare the offered adapter
  with [`host.adapter`](runtime.md#game-entry). The host checks any declared
  adapter and validates the collection and bindings before publishing the
  child. F5 retains the selected operation and checks the adapter again
  for directly named routes. Legacy routes still reload against their
  original form contract. Failed preparation keeps the current page and
  progress.
- [`hacker-elite:high-security-entry`](../../packs/hacker-elite/src/app/challenge_list.lua)
  receives `handle(site, reason)` with `review` when a welcome, bank or LAN
  page opens its challenge list, or `security-reset` when a scheduled reset
  revokes Mainframe access. The default is `<site>.challenges`. For a
  [Mainframe connection](runtime.md#game-entry), the pack can select
  `mainframe.challenges` directly. The host invokes this selector with
  `connection` for the legacy token `challenges`, or when the default entry
  runs with an installed replacement for this selector. Return a registered
  operation of at most 128 bytes with the `challenges` collection. The host
  composes the chosen form before publishing the connection, review or reset.
- [`hacker-elite:authentication-return`](../../packs/hacker-elite/src/app/challenge_list.lua)
  receives `handle(site, method)` after the host prepares a valid UserID,
  Password, Voice or Cypher proof. Return a registered operation of at most
  128 bytes with the `challenges` collection. The default is
  `<site>.challenges`. The host composes the chosen list against the pending
  result before committing the proof. A rejected operation or failed layout
  leaves the child available for retry. F5 resolves the chosen operation again.
- A denial with unchanged levels preserves the controls. If the rule edits
  levels, prepare the replacement form against the candidate, then restore
  the original registrations for the final authority check before publishing
  the new controls. Failure keeps the old form and levels. [F5](runtime.md#development-reload) replaces only the
  presentation. A subsequent child return uses the accepted provider for the selected operation.

### Criminal entry presentation

Desktop routes the saved criminal role through RemoteComputerPage's welcome,
the [challenge list](#high-security-challenge-view) and its UserID and cypher
children. Final Proceed asks the [game entry](runtime.md#game-entry) for
`criminal.menu`. The [menu](authentication.md#remote-computer-menus) checks
each operation against the pending grant. The parent keeps selected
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

The English remote.criminal.* entry IDs cover title, welcome, child/parent/menu
captions, status, tooltips and explicit denied/unavailable feedback. The title
takes a named computer argument. Reference English uses retail status/Proceed
bitmaps. Changed captions use the existing text renderer. Catalog-only changes
retain gameplay identity.
Search Records uses the [criminal controller](records.md#criminal-record-presentation).
View Logs uses the [shared computer view](logs.md#remote-computer-logs).
[Security](security.md#remote-security-view) opens under the current grant.
All three return to the accepted criminal menu without repeating the challenge
or incrementing the score.
[Native mapping and checks](../evidence/criminal-authentication.md#entry-navigation).

### Cypher view

The [game entry](runtime.md#game-entry) resolves `<site>.cypher` to
[`hacker-elite:remote-cypher`](../../packs/hacker-elite/src/ui/screens/remote_cypher.lua)
for [challenge list](#high-security-challenge-view) children and standalone
Uplink administration. It maps control actions, requests no data and reports
`none` to the tutorial. The form shares heading and Proceed helpers
with the parent. It chooses the captions, controls and placement of the
[grid surface](runtime.md#view-execution).

- Use the parent’s `open`, `compose` and `handle` signatures. The form receives
  zero rows, no selection and no changes. Uplink receives site `internal` and
  the computer name. Place one surface. Decypher targets its lower edge,
  300 pixels from the right.
- `command("target", "")` offers the current grid to the selected task.
  `command("proceed", "")` requests authentication. A successful child returns
  to the parent for review. Uplink checks its own administrator grant directly.
- [F5](runtime.md#development-reload) replaces the controls and retires old
  page and lock proofs. The live grid retains its digits, locks, animation
  deadline and random stream. Decypher keeps its work and looks up the current
  grid on its next update. A rejected layout leaves the working page in place.

The cypher matrix uses CypherGrid's independent presentation stream and accurate
UI clock. Leaving and reopening the page creates fresh cells without clearing
captured challenge levels. Grid clicks can only request targeting.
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
