# Lua execution and replacement

[Content pack contracts](../CONTENT_PACKS.md)

## Standalone applications

`pack-engine PACK SAVE` starts a single application from
[`PACK/manifest.json`](../../tests/fixtures/engine-packs/greenhouse/manifest.json).
Use a separate save file in an existing writable directory.
[Build and test](../TESTING.md#standalone-pack-engine) the executable independently.
The Hacker Elite executable continues to use its [content manifest](manifest.md)
and [session format](sessions.md#saves-and-compatibility).

Version 1 requires exactly `format_version`, `id`, `entry` and `simulation`.
The ID starts with a lowercase letter. IDs, field keys, commands and event names
use 1–64 ASCII letters, digits, dots, hyphens or underscores. Both modules
specify a `script` under `src/` ending in `.lua`. Links and parent traversal
are rejected. Each script is limited to 1 MiB. The entry specifies `width` and
`height` in pixels (1–4096). Simulation declares a positive `state_schema`.

### Application entry

The [entry script](../../tests/fixtures/engine-packs/greenhouse/src/app/main.lua)
returns three functions. Each invocation starts with a fresh bounded VM.
The UI retains one string between calls. Read the current record through
`host.has(key)`, `host.integer(key)` and `host.text(key)`. Read the game clock
and earliest deadline with `host.now()` and `host.deadline()` (zero if none).

The optional `entry.imports` object maps up to 16 local identifiers to Lua
paths inside the pack's `src/` tree. Paths are distinct from each other and
from the entry script. The entry and its imports share a 1 MiB source budget.
Each imported script returns an exports table. The entry receives the tables
by name in its first chunk argument, for example `local controls = (...).controls`.
Imports are scoped to the entry and have no further imports. The host caches
compiled code and creates fresh module tables for each invocation.

The optional `entry.images` object maps up to 32 IDs to files inside
`assets/`. IDs use the field key syntax. Images share a 12 MiB file budget.
The host accepts uncompressed 24-bit bottom-up `.bmp` files with a 40-byte
DIB header and dimensions from 1 to 2048 pixels per axis. Links and parent
traversal are rejected. The host validates and uploads declared images before
opening the application.

The optional `entry.fonts` object maps up to four IDs to declarations such as
`{"file": "assets/body.ttf", "pixels": 16}`. Use scalable TrueType fonts with
Unicode character maps and sizes from 1 to 128 pixels. Font paths follow the
same confinement rules as images and share a separate 4 MiB file budget. The
host opens each face at startup and caches monochrome glyphs for the renderer.

The optional `entry.catalog` names a single English catalog under `locales/`,
for example `"locales/en.json"`. Use the [shared catalog format](manifest.md#manifest-and-plain-catalogs),
including plain entries and [ICU messages](catalogs.md#formatted-catalogs).
Links and parent traversal are rejected. The catalog must contain messages and
is limited to 1 MiB. A restart picks up catalog edits without changing gameplay identity.

- `open() -> string` chooses the initial screen after restore and validation.
  Call `host.pointer_events()` here to receive pointer gestures for this run.
- `handle(screen, event, key, x, y) -> string` handles a key press (`key`,
  SDL key name), left release (`click`, canvas coordinates), `wake` or `quit`.
  Live clicks outside the logical canvas are discarded. Replay click coordinates
  for release-only entries are already logical and go directly to the pack.
  Absent values are the empty string and zero. Submit at most one
  `host.command(name, payload)` or `host.advance(positiveTicks)`.
  `host.close()` requests save and exit. The pack decides when to accept quit.
  Call `host.defer_frame()` to keep the last display list for this event.
  The host still applies and validates requested commands and clock advances.
- `compose(screen) -> nil` draws the resulting state. Submit
  `host.rect(x, y, width, height, rgb)` and `host.image(id, x, y, width, height)`
  in paint order over black. Both must fit the canvas. Colors are 24-bit RGB
  integers. Images use a declared ID and scale to the destination rectangle
  with nearest-neighbor filtering.
  Declare up to 128 hit regions with `host.region(id, x, y, width, height)`.
  Region IDs follow the field key syntax and are unique within a frame.
  Bounds use the same rules as rectangles. Region declarations draw nothing.

During composition, `host.format(key)` returns text for a local catalog ID.
For a formatted entry, stage its named arguments with
`host.string_arg(name, value)`, `host.integer_arg(name, value)` or
`host.number_arg(name, value)`. Formatting consumes those arguments. Arguments
must exactly match the entry's names and types, and are limited to 64 names
and 4096 bytes per string. Plain entries take no arguments. Unknown IDs,
duplicate or unused arguments and more than 64 KiB of catalog output reject
the frame.

During composition, use `host.font_ascent(font)` for the distance above the
baseline and `host.font_height(font)` for the line height, both in pixels.
`host.text_width(font, text, direction, script, language)` returns the shaped
horizontal advance rounded up to whole pixels. It measures the pen movement.
Glyphs can extend beyond that width. Draw the same run with
`host.draw_text(font, text, direction, script, language, x, baseline, rgb, clipX, clipY, clipW, clipH)`.
The clip rectangle must fit the canvas. The origin is the left baseline of
the visual run and can sit up to one canvas width or height outside the top
or left edge. Text shares paint order with rectangles and images.

Supply one UTF-8 run with a uniform script and full font coverage. Set the
direction to `ltr` or `rtl`, supply a four-letter ISO 15924 script such as
`Latn`, and use a lowercase language tag such as `en`. Lua chooses the run,
font, line breaks, and position. Tabs and line separators are rejected.
Measurement and drawing share limits of 512 bytes per run and 4096 bytes
and shaped glyphs per frame.

An entry that opts into pointer gestures receives `press` for a left press
inside the canvas and `move` for motion inside it, including hover.
`click` is the in-canvas release of an accepted press. Releasing outside or
losing focus sends `cancel` once for an accepted press, with coordinates zero.
A press outside the canvas cannot start a gesture. Replay applies the same
clipping and press ownership to logical `press`, `move` and `click` coordinates.
Replay `cancel` simulates losing focus.

During `handle`, `host.hit_region()` returns the last declared region
containing the current press, move or click position. Left and top edges
are inclusive. Right and bottom edges are exclusive. A miss, a cancellation
or a non-pointer event returns an empty string. Hit tests use the last
presented frame for both live input and replay. A deferred frame keeps those
regions until the pack presents a replacement. The [greenhouse controls fixture](../../tests/fixtures/engine-packs/greenhouse/src/app/controls.lua)
uses one [Lua component](../../tests/fixtures/engine-packs/greenhouse/src/ui/controls.lua)
for the main and help panels. The entry retains focus in its screen state
and uses the same command for Enter on the focused control and a click on
that control's visible region.

Both open and handle may call `host.wake(delayMs)` to replace the pending
monotonic wake. Zero cancels it. SDL waits while idle, drains input before
a due wake and stops on accepted close. A wake alone leaves game time unchanged.
Opening always composes a frame. Each handled event composes and presents by
default. A deferred event skips composition and presentation. Window exposure
and renderer repaint use the last validated display list, even when the pack
has since changed screen or simulation state.

### Application simulation and storage

The [simulation](../../tests/fixtures/engine-packs/greenhouse/src/game/garden.lua)
uses the [pack record operations](sessions.md#pack-simulation), including
`migrate`, `validate`, `accepts` and `dispatch`, and adds
`command(name, payload, now) -> nil`. Commands can write fields and schedule
at or after the current clock. Migration starts at version zero for a new
record. Only migration, command and dispatch have write access.

The standalone clock starts at zero. Lua chooses the unit and increment.
Dates are positive 32-bit unsigned ticks. An advance takes one snapshot of
events strictly before the new clock, ordered by deadline then insertion.
New events wait for another advance. A handler must schedule beyond its own
deadline. Limits are 64 fields, 64 queued events and 1024 bytes per text
value or payload. Unknown pending handlers and newer schemas reject opening.

The engine prepares changes on a private copy and validates simulation
changes. When a new frame is requested, the engine validates and draws it
before publication. An accepted close writes the record,
clock and ordered events to a temporary sibling directory and checks the
original bytes before renaming the file. Another writer or changed save
rejects the write. A failed save leaves the interactive application open.
The diagnostic gameplay digest covers the runtime, pack ID, simulation
declaration and code. An entry edit leaves it unchanged. Restart to load
edits. Saved events use the selected rule after migration and validation.

## Lua module design

Give each module one responsibility and a small public interface. A caller
should be able to use it without knowing its storage layout or host bindings.

### State and dependencies

- Keep calculations such as a loan rate as functions of explicit inputs.
  Use an object when several operations share state with a common lifetime.
  A local constructor can return a table of named operations that close over
  private state. Create a fresh instance per owner. The [restricted VM](../../src/scripts/detail/context.c)
  omits metatable access, so use composition and plain Lua tables.
- Pass only the data and operations a component needs. Keep mutable state out
  of globals and shared module tables. Keep durable facts in the session.
  A rejected command must leave the next call observing the accepted state.
- Separate reading inputs, deciding an outcome and applying effects. Keep
  calculations free of host writes. Put ordering and state transitions in one
  coordinating operation. Preserve the exact order of RNG draws and effects.
  Route replaceable rules through the selected provider.

### Functions and reuse

- Group constants and local data first, then private helpers near their
  callers, then public operations. Return a small table of named exports at
  the end. Keep constructors beside the operations they assemble.
- Use descriptive `snake_case` names and verbs for actions. Use two spaces
  per indent, one statement per line and blank lines between functions and
  logical steps. Keep guards beside the work they protect. Extract a named
  function when a branch or callback hides a distinct decision.
- Give each policy one implementation. For example, account display and
  interest calculation should both use the selected loan terms. Keep expected
  rates in tests independent of the implementation.
- Share common behavior when callers change for the same reason. Keep a
  helper local until a second module needs it. Name shared code for the
  domain it serves. Avoid generic utility collections, inheritance frameworks
  and functions that select unrelated operations through boolean flags.

## Script debug logging

To call `host.debug(component, level, message) -> nil`, declare
`debug-log-v1` alongside `behaviors-v1`.

Component is a name from [the central registry](../../src/debug/components.def).
Level must be an integer 1..5 without coercion, and message must contain 1..1024
bytes. Validation applies even when output is disabled. Messages share the C++
verbosity/component filter and stderr stream, with host-owned behavior, provider,
script and export fields. Control bytes are escaped. The host does not parse a
Lua message as a format string and does not expose file/console libraries.

The debug name is reserved. Each VM retains capacity for 64 caller bindings plus
this common binding. Calls are allowed only during exported invocations, consume
the usual host-call/instruction budgets and preserve cancellation checks. A bad
call fails the selected provider through the existing host-error path, without
default fallback. Diagnostic formatting/output uses bounded stack storage and
cannot unwind a valid operation. Default and custom providers use the same API.

Logging options do not enter saved state or gameplay identity.
See [logging policy](../DEBUG_LOGGING.md) for the level/component inventory and
the ban on entered text, credentials, payloads and repeated per-tick output.

Base tutorial diagnostics report candidate lesson/suspend outcomes through
`host.debug("tutorial", 2, ...)`. The C++ progression owner logs accepted publication
separately. Diagnostic messages contain semantic IDs, not localized narrative.
They do not change lesson IDs, exports or persistent state.

Base file-mission diagnostics use the `mission` component for bounded candidate
reasons. C++ adds the mission ID to validated evaluation records and reports
completion IDs, remaining missions and scores only after world publication.
Offers prepared during initialization are labeled candidates. Registration does
not add mission acceptance, generation or campaign progression.

## Selection and replacement

[ContentSet](#implemented-m5b2-selection-and-activation) resolves providers
before play. Keep the selection fixed for the session. A provider error must
never silently invoke the default rule.

`CatalogSet` resolves text. C++ `Resources` handles retail archives and loose
files independently of pack order. For example, padded names in
[gateway definitions](../evidence/gateway-definitions.md) are resource keys,
not display strings. Packs access resources only through declared host operations.

## Host API and mission lifecycle

C++ owns session state, validation, persistence, devices and resources. Scripts
receive stable IDs/checked handles, query supported state and request validated
operations. Isolate globals and module caches per execution owner. Obtain
time and RNG from the session host. Keep queries free of side effects and
stage compound mutations so a failed callback cannot leave a partial reward.

Give each mission instance its own namespaced serializable state. Cancellation
or owner teardown removes pending work and callbacks. Save stable state and
scheduled-event descriptions where needed; reconstruct execution on load.
Do not serialize closures, VM stacks, object pointers or arbitrary Lua objects.
Record API/state migrations before changing persisted contracts.

<a id="implemented-m5a-execution-boundary"></a>

## Execution boundary

[ScriptProgram](../../src/scripts/program.h) owns one isolated VM per
execution owner. Source modules return a table of named
exports; host calls are unavailable during initialization. Synchronous export
calls accept up to 16 primitive values and return one primitive. Bindings declare
exact kinds/arity and expose no Lua state or C++ object pointers. Each context
accepts at most 160 host functions. Per-invocation host-call budgets apply
independently. Strings preserve
bytes; future host operations must validate text/IDs and catalog ownership.

[Runtime evidence](../evidence/lua-runtime.md) defines limits, supported libraries,
source-only loading and C/C++ error separation. A failure or cancellation closes
the context, and reentry rejects. There is no default-provider fallback, rollback
of prior host effects, coroutine serialization or live replacement of a running
rule. Stage compound mutations in the relevant host operation. Time and RNG
are absent from the script surface. Gameplay ordering must be independent of
unspecified `pairs` order.

The pinned Lua 5.5.1 build and its two upstream numeric fixes are part of
the [runtime contract](../../src/game/pack_features.cpp) used in gameplay fingerprints.

## Presentation views

Add `views-v1` to `requires` and declare 1 to 512 named local views. A view-only
pack uses the same `catalogs-v1`, `dependencies`, `script_api: 1` and `lua: "5.5"`
fields as a rule pack. It can use empty catalogs and a null default locale.

```json
{
  "views": {
    "guide": {"script": "src/ui/screens/guide.lua", "replaces": "hacker-elite:help"}
  }
}
```

Omit `replaces` to provide a new target. Replacements must name a view in
an exact direct dependency. Missing targets, competing providers, chains and
reuse of a source path across roles fail selection, except for a
[shared leaf module](#private-behavior-modules). View sources use the
same contained paths, UTF-8 text and byte budgets as rules. Discovery
snapshots them without executing Lua. Inspect the selected view providers
with `hacker-elite-pack-probe --selection`.

View selection is separate from `ContentSet::activate`. View declarations,
scripts and view-only packs stay outside the gameplay record. In a mixed
pack, dependencies on other gameplay packs still count toward gameplay
identity. Use a view-only pack for a purely visual replacement.

### Game entry

A game pack with `views-v1` can declare `"entry": {"script": "src/app/main.lua"}`.
This creates the replaceable view `<pack-id>:entry`. It supports the same
private imports and path checks as other views. Declaring a second view
named `entry` in that pack is an error.

The [game entry](../../packs/hacker-elite/src/app/main.lua) uses the
[standalone calls](../../src/engine/view.h) with an operation as context.
Desktop supplies the canvas, the session and a key repeat flag.

After [admission](authentication.md#connection-admission), Desktop calls
`handle("connect", "site", site, 0, 0, false)` once for a map or quick-link
dial. A replacement entry must handle every site it supports. The
[default choices](../../packs/hacker-elite/src/app/remote_landings.lua)
are private to the game pack.

| Site | Default | Other accepted choice |
| --- | --- | --- |
| `gateway` | `gateway.links` | |
| `public-server` | `public-server.about` | `public-server.menu` |
| `phone` | `phone.call` | |
| `internal`, `company`, `files` | `<site>.userid` | registered `<site>.welcome` |
| `test`, `academic`, `social-security`, `criminal` | `<site>.welcome` | `<site>.userid` when no challenge is required |
| `mainframe` | `mainframe.challenges` | |
| `protovision`, `plot-personal` | `<site>.password` | |
| `bank` | `bank.public-menu` | |
| `internic`, `stock-market` | `<site>.public-welcome` | `<site>.public-menu` |
| `company-public` | `company.public-welcome` | |
| `lan-router` | `lan.status` | |
| `access-terminal`, `fixed-notice` | `service.notice` | |
| `introversion`, `andromeda` | `public-welcome` through the [topic form selector](authentication.md#read-only-service-topics) | `<site>.public-welcome` |

The site describes the dialled host. For example, `company-public` opens
`company.public-welcome`, while `company` identifies its internal server.
After the entry returns a choice, the selected
[landing view](../../packs/hacker-elite/src/app/remote_landing.lua) receives
`handle(site, requested, legacy_challenges)`. The boolean reports whether
the default entry has a replacement for the older Mainframe challenge
selector. The selected view returns an empty string and calls
`host.present(adapter, operation, audio)` exactly once to propose a landing.

The adapters are `computer`, `public-service`, `public-server`, `links`,
`timed-form`, `password` and `challenges`. The bundled resolver expresses the
site-scoped aliases for older entry packs, including `about`, `menu`,
`welcome`, `userid`, `public-welcome`, `public-menu`, `links`, `call` and
`password`. Topic sites use the `public-welcome` operation to delegate
form selection. The `challenges` operation invokes the
[legacy challenge selector](software.md#high-security-challenge-view).
Full operation IDs select the registered form directly.

The public-service definitions supply both the entry defaults and the
resolver's welcome and menu choices. Desktop checks the adapter and operation
against the admitted destination, including its public form contract, before
staging audio or preparing the page.
UserID requires that no challenge be pending. The selected form must
prepare successfully before the connection is committed. An empty,
incompatible or failed choice preserves the previous page and route.
Rejected dials use the [rejection policy](authentication.md#connection-admission).
An admitted account shortcut uses its own checked bank transition.

A pack can select `timed-form` for an admitted remote connection and return
any registered [caption-cue view](#caption-cues) from `entry.open(operation)`.
It can request `host.snapshot("voice-phone")` for a canonical voice-phone
computer. With no snapshot, the form receives only its normal view arguments,
including the destination address. Collections, parent menus and other snapshots
are unavailable on this adapter. Displaying the form grants no authority. The
operation and snapshot remain fixed during F5 reload.

After validation, the
[landing audio policy](../../packs/hacker-elite/src/app/remote_landing_audio.lua)
receives `handle(site, landing)`, where `landing` is the selected audio
category. It can request `host.cache(file)` with a canonical relative WAV
name under `sounds/`, then returns an empty string. The default preloads
`login.wav` for Welcome, UserID and Challenges. Desktop releases the staged
requests after the connection and view publish. Continuing or reloading a
page uses the published form's operation.

The entry decides which routes exist. An empty result for any of these
requests cancels navigation and preserves the current screen and grant.
During login, the main menu must compose with the operations collection
before Desktop commits the pending grant.
The [Internal Services challenge](authentication.md#internal-services-presentation)
prepares `internal.admin` with a new grant. [Company](authentication.md#ordinary-target-interface)
and [Stock Market](authentication.md#stock-market-administration) administration
use the existing grant. Each menu reloads independently.

`open(operation)` returns a qualified view target. An empty string delegates
to a built-in handler when one exists. An invalid target or failed provider
aborts navigation. Before returning a nonempty target, the entry can request
one data source for the authorized operation. It may also declare
`host.adapter(name)` once, with a nonempty adapter name and a nonempty view
target. A checked host can use this metadata to resolve a pack-defined
operation to an existing adapter. The host validates the adapter and current
access before opening the destination. See [customer bank pages](authentication.md#customer-bank-pages),
[remote computer menus](authentication.md#remote-computer-menus) and
[high-security challenges](software.md#high-security-challenge-view) for the
supported adapters.

| Operation | Screen | Data request |
| --- | --- | --- |
| `test.welcome`, `academic.welcome`, `social-security.welcome`, `criminal.welcome` | [Remote welcomes](authentication.md#remote-welcome-screens) | None |
| `internal.userid`, `test.userid`, `company.userid`, `files.userid`, `academic.userid`, `social-security.userid`, `criminal.userid`, `mainframe.userid`, `bank.userid`, `stock-market.userid` | [UserID](authentication.md#remote-userid-form) | `host.collection("codes")` |
| `internic.password`, `introversion.password`, `protovision.password`, `plot-personal.password`, `bank.password`, `lan-main-server.password`, `lan-authentication.password`, `lan-modem.password`, `lan-terminal.password`, `lan-log-server.password` | [Password](authentication.md#remote-password-form) | `host.collection("codes")` |
| `criminal.challenges`, `bank.challenges`, `mainframe.challenges`, `lan-main-server.challenges`, `lan-authentication.challenges` | [Challenge list](software.md#high-security-challenge-view) | `host.collection("challenges")` |
| `lan.preview` | [LAN View layout](authentication.md#lan-view-labels-and-previews), [controls](authentication.md#lan-view-navigation) and [node input](authentication.md#lan-node-input) | None |
| `lan.radio` | [Radio transmitter](authentication.md#lan-radio) | None |
| `lan.status` | [LAN status messages](authentication.md#external-lan-router) | None |
| `service.notice` | [Read-only service notice](authentication.md#service-notice-view) | None |
| `company.public-welcome`, `internic.public-welcome`, `stock-market.public-welcome`, `introversion.public-welcome`, `andromeda.public-welcome` | [Public welcomes](authentication.md#public-welcome-view) | None |
| `introversion.topic-index`, `andromeda.topic-index`, `protovision.topic-index`, `plot-personal.topic-index` | [Service topic indexes](authentication.md#service-topic-indexes) | None |
| `introversion.topic.<id>`, `andromeda.topic.<id>`, `protovision.topic.hints`, `protovision.topic.briefing` | [Service topics](authentication.md#read-only-service-topics) | None |
| `plot-personal.topic.mail` | [Mail Settings](authentication.md#plot-personal-computer) | None |
| `protovision.exercise` | [Signal exercise](authentication.md#protovision-game-server) | None |
| `bank.public-menu`, `internic.public-menu`, `stock-market.public-menu`, `bank.public-admin`, `internic.public-admin` | [Public service menus](authentication.md#public-service-menus) | None |
| `bank.registration`, `stock-market.registration` | [Account registration](authentication.md#account-registration-view) | None |
| `stock-market.quotes` | [Quote list, history and trading](authentication.md#stock-market-quotes) | None |
| `bank.customer-menu` | [Customer menu](authentication.md#customer-bank-pages) | None |
| `bank.account-overview` | [Account overview](banking.md#account-overview) | None |
| `login` | [Login screen](#login-screen) | None |
| `desktop.panes` | [Desktop pane routing](#desktop-pane-routing) | None |
| `pane.mail` | [Mail reader](#mail-reader) | None |
| `hud.cpu` | [HUD CPU](#hud-cpu) | None |
| `hud.header` | [HUD header](#hud-header) | None |
| `hud.notifications` | [HUD notifications](#hud-notifications) | None |
| `hud.toolbar` | [HUD toolbar](#hud-toolbar) | None |
| `quicksaves` | [Quicksave widget](#quicksave-widget) | `host.collection("slots")` |
| `login.options` | [Login Options](#login-options) | None |
| `ending`, `gateway.loss` | [Timed endings](#timed-endings) | None |
| `report` | [Saved report](#saved-report) | None |
| `credits` | [Makers](#makers) | None |
| `profile.loading` | [Profile loading frame](#profile-loading-frame) | None |
| `profile.feedback` | [Profile feedback](#profile-feedback) | None |
| `public-server.about` | [Uplink public server About](#uplink-public-server-about) | None |
| `public-server.menu` | [Uplink public server menu](#uplink-public-server-menu) | None |
| `public-server.membership` | [Uplink public server Membership](#uplink-public-server-membership) | None |
| `public-server.registration` | [Agent registration](#agent-registration) | None |
| `onboarding.connect`, `gateway.connect`, `gateway.startup` | [Connection sequences](#connection-sequences) | None |
| `loading.controls` | [Loading controls](#loading-controls) | None |
| `gateway.select` | [Nearest gateway](#nearest-gateway) | None |
| `gateway.selected` | [Gateway explanation](#gateway-explanation) | None |
| `gateway.boot`, `gateway.setup`, `gateway.restore` | [Local dialogs](#gateway-dialogs) | None |
| `gateway.upgrade` | [Upgrade complete](services.md#gateway-upgrade-notice) | None |
| `gateway.connection-failure` | [Rejected dial](authentication.md#connection-admission) | None |
| `gateway.disconnected` | [Disconnection notice](security.md#disconnection-notice) | None |
| `gateway.links`, `internic.directory`, `links.list` | [Saved and remote Links](authentication.md#links-browser) | `host.collection("links")` |
| `records.read` | [Bank and company records](records.md#record-browser-view) | `host.snapshot("record")` |
| `console.open` | [Console](security.md#console-view) | None |
| `files.list` | [File Server](security.md#authorized-remote-file-server) | None |
| `logs.read`, `bank.statement.read` | [Computer logs and statements](logs.md#remote-computer-logs) | None |
| `bank.payment`, `bank.loan-borrowing`, `bank.loan-repayment` | [Transfers, repayments and borrowing](financial-world.md#customer-transfer-controls) | None |
| `company.contacts`, `bank.contacts` | [Company contacts](authentication.md#company-contact-discovery) | None |
| `phone.call` | [Phone call](authentication.md#voice-phone-calls) | `host.snapshot("voice-phone")` |
| `bank.voice`, `mainframe.voice`, `lan-main-server.voice`, `computer.voice` | [Voice challenge](authentication.md#voice-child-and-playback-publication) | None |
| `criminal.cypher`, `bank.cypher`, `mainframe.cypher`, `lan-main-server.cypher`, `lan-authentication.cypher`, `internal.cypher` | [Cypher grid](software.md#cypher-view) | None |
| `internal.menu`, `internal.admin`, `test.menu`, `company.menu`, `company.admin`, `stock-market.menu`, `stock-market.admin`, `academic.menu`, `social-security.menu`, `criminal.menu`, `mainframe.menu`, `lan-main-server.menu` | [Service menus](authentication.md#remote-computer-menus) | `host.collection("operations")` |
| `internal.security`, `company.security`, `criminal.security` | [Security](security.md#remote-security-view) | `host.collection("devices")` |
| `help.read` | [Help](services.md#internal-services-help) | None |
| `news.read` | [News](services.md#internal-services-news-reader) | `host.collection("news")` |
| `missions.list` | [Mission Board](missions.md#mission-board-presentation) | `host.collection("missions")` |
| `missions.contact` | [Contact](mission-contact.md#contact-presentation) | `host.collection("replies")` |
| `hardware.purchase` | [Hardware Market](services.md#hardware-market-view) | `host.collection("hardware")` |
| `software.purchase` | [Software Market](software.md#software-market-view) | `host.collection("software")` |
| `gateway.exchange` | [Gateway Catalogue](services.md#gateway-catalogue-presentation) | `host.collection("gateways")` |
| `rankings.read` | [Agent Rankings](services.md#agent-rankings) | `host.snapshot("rankings")` |
| `campaign.versions.read` | [Version report](services.md#campaign-program-version-report) | `host.snapshot("campaign.versions")` |

Security routes also require one `host.parent(name)` during `open`. Use
`"main"` for the current computer's main menu or `"administration"` for
its administrator submenu. The criminal database has only a main menu.
Other routes reject this declaration. A missing or invalid parent prevents
publication, including during F5 reload.

The board alone can open `missions.contact` for an admitted offer.
This route uses the parent grant and keeps its own F5 selection.
The form receives button actions and ignores Return and Escape.

Collections supply live rows. For snapshots, F5 keeps the current selection,
rejects a change of source and never repeats entry effects.
Closing the view releases the snapshot.

- `handle(operation, kind, key, x, y, repeated)` maps a bound control
  (`action`) or SDL key name (`key`) to the selected view's action. Coordinates
  are zero. Only repeated keydowns set `repeated` to true. Row clicks and
  scrolls keep their numeric value when the entry maps the action. An archive change sends the action `refresh`.
  Return an empty string to pass the event on. On login, UserID, password, challenge
  list, cypher, voice and Console forms the entry receives only bound control
  actions. Text and IME composition stay in the input controller. Return
  activates the submit control on login, UserID and Console and inserts a newline
  in a focused single password field.
- `compose(operation, role)` maps the selected view's role to a tutorial
  observation, such as `other`. It must succeed before publication.

A welcome can only request continuation on its current connection. For
authenticated routes the [remote view](../../src/app/remote_view.cpp) checks
the grant before running the [selected screen](#view-execution). Only the
screen can query or submit commands. F5 resolves the operation again and
retains the last accepted selection per operation. A missing route during
reload leaves the old view live.

### Initial window

Before creating the SDL window, the executable resolves the pack's
`hacker-elite:application-window` presentation entry. The selected [window view](../../packs/hacker-elite/src/app/frontend/window.lua)
exports `compose()`, calls `host.window(title_key, width, height)` once and
returns nil. The title uses a plain, nonempty catalog string with a limit of
256 bytes and no ASCII control characters. Each initial window dimension is an
integer from 1 through 4096.

The physical window size can change while the logical canvas stays at
1024 × 768 with letterboxing. A window configuration is read on process
launch. Older packs without this view use the bootstrap defaults. An invalid
declaration fails startup before creating the game window.

### First-time startup

When application settings are enabled, Frontend prepares Login and calls
`handle("startup", kind, key, 0, 0, false)` on the [game entry](#game-entry).
The [startup module](../../packs/hacker-elite/src/app/startup.lua) owns the
default decisions. An entry replacement must handle these events.

| Kind | Keys | Default results in key order |
| --- | --- | --- |
| `saved` | `first-time`, `returning` | `onboarding.connect`, `login` |
| `roster` | `empty`, `populated` | `onboarding.connect`, `login` |
| `published` | `new-user` | `first-time` |
| `published` | `login`, `resume`, `gateway-connected`, `gateway-booted`, `logoff` | `returning` |
| `published-form` | Operation of the standalone startup form | Defined by the replacement entry |

Only an absent flag triggers the roster query for this decision. The entry
receives the flag or roster category and returns a startup operation. The
[adapter policy](../../packs/hacker-elite/src/app/frontend/startup_adapter.lua)
receives `handle(operation)` and returns `login`, `loading` or `form`.
The default maps `login` to the prepared Login, `onboarding.connect` to the
initial loading sequence, and other operations to registered
[standalone forms](#standalone-forms).

A replacement can select `loading` for a different operation registered by
the entry. The loading view supplies that operation's sequence, and the
entry receives the same operation on Return or completion. A read, listing,
selection or preparation error leaves Login open and preserves the old
flag. Retry reads fresh inputs.

After the destination is live, `published` or `published-form` asks which
flag to save. Initial Login and an explicit return to Login both send
`login`. Initial loading and the New User button both send `new-user`.
Return `first-time` for true or `returning` for false. A `published-form`
handler can return `keep` to leave preferences untouched. A failed decision
or write retains the live screen. Retry repeats only the failed decision or
the pending write. A later transition supersedes the pending update.
Invalid results never select a default. See [native behavior and adaptations](../evidence/startup-routing.md).

### Login screen

The entry route `login` selects [hacker-elite:login](../../packs/hacker-elite/src/ui/screens/login.lua).
Each screen resolves its layout once. Relaunch or use
[development reload](#development-reload) to pick up edits. Lua receives
no credentials, profile names or paths.

- `open()` declares `host.message(slot, qualifiedKey)` and one
  `host.reveal(slot, msPerGrapheme, referenceLines)`, then returns `"ready"`.
  The host resolves each message in the selected view's catalog scope.
  Reference rendering requires base English ASCII messages, the expected
  help line count, locale `en` and no forced localization.
- `compose(reference)` returns `""`. Register each rectangle once with
  `host.area(id, mode, tooltipKey, x, y, w, h)`. Use an empty key to omit a
  tooltip. A `button` takes its caption from the matching message slot.
  A `passive` area participates in hit testing and `paint` only draws.
  The host reserves `msgbox_*` for dialogs.
- Choose one background per area with `host.image(id, normal, hover, pressed)`
  or `host.fill(id, color, border, trimRight, hoverOnlyBorder)`. Image names
  are relative to `graphics/`. Empty state names reuse the normal TIFF.
  The screen allows 24 distinct images and 16 MiB of decoded pixels.
- Captions draw over backgrounds. `host.text(id, slot, role, align, ink,
  inset, baseline, spacing)` uses offsets for legacy text. Positive spacing
  clips lines to the area. Localized layout fits the region using the chosen
  font role or a smaller one and `start`, `center` or `right` alignment.
  Declare up to 48 each of areas, messages and captions.
- `host.roster(tooltipKey, x, y, w, h, stride, action, msPerGrapheme)`
  declares the first row, vertical step, selection action and reveal pace.
  Supply an action identifier and a pace from 0 to 2147483647. A zero
  duration completes after one millisecond. The optional
  `host.roster_style(role, inset, baseline, spacing, ink, background, highlight)`
  selects the font role, left inset, legacy baseline and line spacing, and
  theme keys for text, fill and the highlighted or pressed border. An empty
  highlight omits the border. Localized rows retain measured vertical
  centering and RTL alignment. Existing views that omit this call retain
  the default row style. F5 checks bounds and row rendering before replacement.
  Row releases go through the entry's action mapping. The view receives
  `handle("ready", action, row)` with a one-based position in the current
  listing. Return the same state. Issue one `host.command("fill", filler)` or leave both fields
  alone. Only this call accepts `fill`. A row cannot submit navigation.
  The host pairs the live row caption with the masked filler and checks both
  targets before replacing any [field animation](../evidence/field-captions.md).
  Refresh invalidates old rows and preserves an accepted reveal. A rejected
  selection disables further row selections until the screen closes.
- During composition, `host.bind(id, action)` assigns one action identifier
  to an existing button. Several buttons can share an action. Bind
  `userid_proceed` for pointer release. The host reserves `userid_name` and
  `userid_code` for editing.
- `host.bind_key(key, action)` declares a key-down binding by SDL key name.
  Login accepts up to 48 distinct keys per composition. Bindings run after
  window focus and IME checks, before the editor's default commands. An empty
  action consumes the key. The bundled view binds Return and Keypad Enter to
  the Proceed action. Unbound Return and Keypad Enter use the editor's
  default Proceed control. Older views can use `host.bind_return(main, keypad)`
  to register both keys. Unknown keys or duplicate bindings reject preparation.
- The entry maps these button and keyboard actions before the view receives
  `handle("ready", action)`. Return the same state and issue at most one
  `host.command(destination, effect)`. Destinations are `restore`, `new-user`,
  `options` and `exit`. Use `""` for no effect or `"clear-tooltip"` to dismiss the
  current tooltip with the accepted request. Only restore snapshots Name.
  New User calls `select()` on the
  [active Login selection's loading policy](../../packs/hacker-elite/src/app/frontend/new_user_loading.lua).
  It returns a registered initial-loading operation. The default is
  `onboarding.connect`. Frontend prepares that sequence through the same
  content selection and writes the first-time flag after publication.
  Selection or preparation failure keeps Login and its fields available.
  Issue `host.command("open", operation)` to open a [standalone form](#standalone-forms).
  This request carries only the operation. Frontend keeps Login, its focus
  and both fields if preparation fails. A successful handoff retires Login
  after drawing the destination's first frame.
- For [retirement](../evidence/login-retirement.md) use
  `host.bind_profile(id, action, bytes)` instead of `bind`. The entry maps
  the action before any profile lookup. The host clamps Name to the requested
  1–255 bytes at a grapheme boundary. The view receives
  `handle("ready", action, found, available)` with two booleans for exact
  membership in a fresh listing and configured storage.
  Return `"ready"` and optionally stage one `host.dialog(kind, titleKey, bodyKey)`.
  Both keys use the selected view's catalog scope. The title is plain.
  Use `"error"` for a plain body or `"reject"` for a body formatted with
  `agent`. A `"confirm"` dialog offers Yes and No with a formatted body.
  It requires both booleans and rejects a custom limit below the native
  255 bytes if that limit shortened Name. Only a live Yes can retire the
  current Name.
  Profile actions cannot submit navigation or supply a name or path.

The latest navigation request wins until the frontend consumes it, except that
a pending [Exit](../evidence/login-exit.md) rejects further activation. F12
and window close remain available even if a pack omits the Exit controls.
An empty entry action or a handler without a command leaves the request alone.
A failed action keeps the previous request, shows a catalog error and disables
that action across its bindings for the screen's lifetime. See the
[native navigation contract](../evidence/login-navigation.md).

See the [replacement view](../../tests/fixtures/view-packs/lobby/src/ui/screens/lobby.lua)
and [reference layout](../evidence/catalog-login-preview.md).

### Login Options

The Login `options` request opens `login.options`. Entry replacements must
route this operation and provide the `form` observation. The default entry
selects [hacker-elite:options](../../packs/hacker-elite/src/ui/screens/options.lua)
and maps Escape to `escape` and Return or keypad Enter to `return`. It ignores
key repeats. A modal dialog blocks these shortcuts.

Use the [form](#sheets-and-forms) calls. `open()` returns a nonempty state.
Both `compose(state, "", true, 0, false, false, ...)` and
`handle(state, action, ...)` receive the same six trailing values in order.

| Value | Type | Command |
| --- | --- | --- |
| Window preset | Zero-based index | `resolution` |
| Font preset | 0 small, 1 standard, 2 large | `font-size` |
| Button animation | Boolean | `button-animation` |
| Music | Boolean | `music-enabled` |
| Sound effects | Boolean | `sound-enabled` |
| Window preset count | Integer | Read only |

During composition, `host.coordinate(index, "x")` and `"y"` give the width
and height of a window preset. The
[preset view](../../packs/hacker-elite/src/app/frontend/window_resolutions.lua)
`hacker-elite:options-resolutions` declares the order via
`host.preset(width, height)` and returns nil from `compose()`. Declare one
to 32 distinct sizes with dimensions from 1 through 4096. Preferences store
width and height. Options appends the current draft size when the selected
list omits it, including when a saved size came from another pack.

Register at least one control and return
`"form"`. On input, return the current state and optionally issue one
`host.command(name, value)`. Use decimal indices or `"true"` and `"false"`.
Each edit prepares a new form with the candidate values. A rejected command
or composition keeps the previous controls and draft.

The [font preset view](../../packs/hacker-elite/src/app/frontend/login_font_preset.lua)
`hacker-elite:login-font-preset` receives `select(preset)` with the saved font
index. Call `host.points(small, medium, large)` once with point sizes from
1 through 256 and return nil. Frontend uses this view on startup and uses the
active Options selection on Apply. The selected fonts must fit the Login
layout before Frontend publishes the change. A rejected startup preset
leaves the bootstrap fonts available for Login and its Retry dialog.

Send `cancel` or `apply` with an empty argument to discard or
[save the draft](../evidence/audio-settings.md#options-screen). With
[development reload](#development-reload), F5 reloads the Options layout
and its preset views. It preserves unsaved values, including the selected
dimensions when presets change order.
Reopening Options uses the last accepted view and the active settings.
See the [replacement](../../tests/fixtures/view-packs/settings/src/ui/screens/settings.lua)
and [screen journey](../../tests/lua/scenarios/options.lua).

### Timed endings

The selected [live ending destination](../../packs/hacker-elite/src/app/live_ending_destination.lua)
receives `handle(kind, reason_key)` before the save. The kind is `fatal`
or `gateway-loss`. The reason is the frozen catalog key for a fatal
ending and empty for gateway loss. Return a registered form operation.
The prepared outcome supplies the save path, the form's inputs and recovery
eligibility. After selecting the destination, Frontend calls the
[live ending recovery view](../../packs/hacker-elite/src/app/live_ending_recovery.lua)
with `handle(operation, eligibility)`. The operation is the selected form.
Eligibility is `eligible` for an ordinary fatal ending and `unavailable` for
gateway loss. Return `show` to mount the recovery controls for an eligible
ending or `hide` to omit them. The default shows controls for eligible endings.
The first decision is made before the save. A missing route, invalid
recovery decision or failed first frame rejects publication. F5 reruns the
policy with the candidate layout and retains both current views if either
preparation fails. Showing the widget again uses the slot identities
captured when the ending was prepared. Recovery checks the selected slot
and the current saved ending before restoring an agent.

The default destination selects `ending` or `gateway.loss`, and the entry routes both to
[hacker-elite:ending](../../packs/hacker-elite/src/ui/screens/ending.lua).
Both use the [local navigation contract](#standalone-forms) and the `form` observation.
Return issues `host.command("open", "login")`.

- For a fatal ending, `compose` receives the captured reason's producer ID,
  qualified key and the Revelation release flag after the six standard form
  arguments. Use `host.cell(0, "reason")` for the producer-authorized text.
  The pack chooses the [campaign presentation](sessions.md#selected-campaign-endings)
  independently of the saved report. When mounted, the
  [quicksave widget](#quicksave-widget) sits above the page, including delayed
  controls.
- For gateway loss, `compose` receives just the six standard arguments.
  The [saved replacement](services.md#gateway-device-drivers) remains playable.

These forms schedule work in declaration order during composition.

| Operation | Effect |
| --- | --- |
| `host.reveal_after(delay, unit, duration)` | Start the preceding clipped body or centered label with a single space. After the delay, reveal whole graphemes over 1 to 3,600,000 ms. |
| `host.show_after(delay, unit)` | Preload the preceding image, then draw it and enable its control together after the delay. |

Use an integer delay of 1 to 60,000 ms and a positive clock unit in ms
that divides the delay. The first wait starts after successful save publication.
Each later wait starts on the update that fired the previous timer, even
if the reveal is still running. The clock rounds each reading down to a
whole unit. For example, a 5,000 ms delay with a 1,000 ms unit starting at
1,750 ms becomes eligible at 6,000 ms. An update fires at most one timer.

[Development reload](#development-reload) replaces the page and restarts its
timers from the reload time without saving again. See the
[short replacement](../../tests/fixtures/view-packs/brief-ending/src/ui/screens/ending.lua)
and [timing checks](../../tests/lua/scenarios/ending.lua).

### Saved report

Before composing the report, the selected
[terminal destination](../../packs/hacker-elite/src/app/terminal_session_destination.lua)
receives `handle(may_recover, retrying)`. The host determines recovery
eligibility from the frozen demo and warez flags. Return `report` to open
the score, `recoverable-report` to also offer eligible quicksaves, or
`stay` to retain the active screen for an explicit retry. The host
rejects recovery when `may_recover` is false.

The `report` operation selects [hacker-elite:obituary](../../packs/hacker-elite/src/ui/screens/obituary.lua)
with the `form` observation. It uses the [local navigation contract](#standalone-forms)
and can issue `host.command("open", destination)`. The default sends Return
to `login` and the pi control to `credits`.

- `compose(state, "", true, 0, false, false, handle)` receives the saved agent
  name. Read the captured reason with `host.cell(0, "reason")`. This text
  reference resolves against the selected catalogs on each composition.
- `host.number(0, field)` reads a signed statistic. Fields are `money`,
  `uplink`, `neuromancer`, `special_missions`, `high_security`, `systems`,
  `lives` and `score`. The pack maps raw ratings and mission bits to labels.
- Leave room for the [quicksave widget](#quicksave-widget) in the footer.

See the [replacement view](../../tests/fixtures/view-packs/short-report/src/ui/screens/report.lua)
and [save checks](sessions.md#saved-obituary-presentation).

### Desktop map selection

[`hacker-elite:desktop-map-form`](../../packs/hacker-elite/src/app/desktop/map_form.lua)
receives `handle(kind, connection)` during desktop preparation for the
`compact` map and on the first opening of the `expanded` map. Connection
is `connected` or `disconnected`. Return a qualified form ID registered
with the corresponding `compact-map` or `expanded-map` snapshot. The bundled
policy selects `hacker-elite:compact-map` and `hacker-elite:expanded-map`.

The first expansion uses the accepted desktop pack, including changes
accepted through **Shift+Alt+F5**. Collapse and reopening reuse the
prepared expanded form. Expanded-map **F5** and compact-map **Ctrl+F5**
run the candidate selector with the current connection and prepare the
selected form before publication. The host preserves route animation
according to the map's animation policy, and restores the expanded camera
and available marker focus during a successful reload. A failed expansion or reload preserves the current map
and local pane, including any editable draft.

### Map route styling

The [compact](#compact-map) and [expanded](#expanded-map) views share
[route composition](../../packs/hacker-elite/src/ui/widgets/map_controls.lua).
Both implement `compose(state, "route", connected, count, cursor)`. The route
starts at localhost and includes up to 256 points. The trace cursor counts
back from the destination, starting at zero. A missing trace or a prepared
view without a live session supplies −1.

Query `host.has_upgrade(id)` by protocol name. Call
`host.route_style(visible, prefix, base, accent, factor)` once and return
`"form"`. Show the first `visible` points (1 through `count`). The first
`prefix` of those points (1 through `visible`) use the base RGB color.
Each segment uses its destination's color. The rest use the accent RGB
color. The stipple pattern advances once per `factor` pixels (1–256).
Compact squares follow the same colors. Expanded location markers have
[their own style](#map-locations).

The [adapter](../../src/app/map_route_view.h) reuses the result while the
connection flag, route length, cursor and installed upgrades match. Camera
movement and stipple animation reuse the style. The expanded view checks a
proposed route's style before publishing the edit. See the
[trace rule](../evidence/map-handoff.md#map-show-trace) and a
[replacement](../../tests/fixtures/view-packs/alternate-map/src/ui/widgets/route.lua).

### Map route animation

Both maps select [hacker-elite:map-route-animation](../../packs/hacker-elite/src/ui/widgets/map_route_animation.lua).
Each view retains its own policy instance and supplies the current zero-based
phase, elapsed milliseconds since its last phase change, the form's interval,
the running flag and the number of available stipple patterns.

`advance(phase, elapsed, interval, running, count)` returns `-1` to retain the
phase and time boundary, or an integer phase in `[0, count)` to start a new
boundary at the sampled time. Keep the function free of hidden state so the
same phase and boundary work across maps and reloads. The bundled policy
advances one phase only when running and elapsed time exceeds the interval.
C++ validates the result and draws the selected pattern.

### Map failure feedback

The [bundled feedback script](../../packs/hacker-elite/src/ui/widgets/map_failure.lua)
serves two replaceable views. Both export `compose()`.
`hacker-elite:compact-map-failure` requires feedback for `"action"`,
`"route-drawing"` and `"update"`. `hacker-elite:expanded-map-failure`
also requires `"hover"` and `"request"`.

Call `host.feedback(phase, titleKey, bodyKey)` once per required phase
with qualified catalog keys, then return `nil`. The host resolves all keys
while preparing the map. If reload fails, Desktop reports the error and
keeps the active map. For a live failure, the shared control owner opens
the selected dialog and retires it with the map. Technical diagnostics
stay in the host.

### Compact map

The bundled pack selects the registered
[hacker-elite:compact-map](../../packs/hacker-elite/src/ui/widgets/compact_map.lua)
with its `compact-map` snapshot. Desktop calls `open()` for the state and
`compose(state, width, defcon)` once on creation. Return `"form"`. Register
up to 16 regions with unique IDs, including one map and one connection button.
The shared canvas registers regions and binds their tooltips and pointer
callbacks. The map supplies the viewport limits and connection state.

| Operation | Contract |
| --- | --- |
| `host.region(id, x, y, w, h, action, tipKey)` | Declare a hit area and its action. An empty tooltip key omits hover text. Keep `worldmap_smallmap` and `worldmap_connect` for tutorial highlights. |
| `host.route_map(image, intervalMs, radius, border, highlight)` | Use the preceding region for an opaque TIFF from `graphics/` and the route overlay. Set the phase threshold in ms (0–60000), marker radius (0–8 pixels) and two RGB integers. |
| `host.transition_sound(sample, percent)` | Optional WAV under `sounds/` with gain 0–100. Play once after a successful expansion. |
| `host.connected_button(labelKey)` | Bind a catalog caption and shared button painter to the preceding region. The button draws and accepts input only while connected. |
| `host.restore_animation(retain)` | Optional single Boolean choice for live reload. `true` carries the current phase and time boundary. `false` starts the initial pattern at reload time. The bundled view and older views that omit the call retain both values. |

The [surface view](../../packs/hacker-elite/src/ui/widgets/compact_map_surface.lua)
`hacker-elite:compact-map-surface` exports
`compose(width, height, border, highlight)`. Its arguments describe the
bitmap size and the two colors declared by `host.route_map`. Declare up to
nine layers in draw order, then return `nil`.

- Declare exactly one `host.image_clip(x, y, w, h)` and one `host.route()`.
  The image is opaque. Route markers can extend past the bitmap edge.
- Declare `host.border(x, y, w, h, normal, highlight)` for any strokes.
  The highlight color applies during hover or press. Rectangles use
  positive dimensions and coordinates relative to the bitmap. They must
  fit inside it.

The bundled view draws the bitmap, route and then the border. Both map
surfaces use the shared canvas to validate rectangles and draw the declared
layers. The route overlay uses the caller's clip.

The [projection view](../../packs/hacker-elite/src/ui/widgets/compact_map_projection.lua)
exports `compose(world_width, world_height)`. Call `host.extent(width, height)`
once and return `nil`. Each integer extent must cover the corresponding world
dimension so every valid route can be drawn. C++ caches the accepted pair and
scales route points to the bitmap bounds with truncation. The bundled rule
uses the whole 594×315 world. A replacement can pair a larger extent with
corresponding artwork. Reload validates the extent before replacing the map.

[Switching maps](../evidence/map-handoff.md#standalone-ownership) preserves the
[animation](#map-route-animation) phase and time boundary. On release the selected form receives
`handle(state, action, connected)`. Return the same state with one
`host.command("expand", "")` or `host.command("disconnect", "")`, or omit
the command to ignore input. Disconnect requires a live connection. Requests
expire on route, connection or session changes. The
[replacement](../../tests/fixtures/view-packs/alternate-map/src/ui/widgets/compact_map.lua)
changes the artwork, animation, button placement and actions.

**Ctrl+F5** reloads the visible compact map independently of the desktop page.
The `hacker-elite:compact-map-failure` view uses the shared
[map feedback contract](#map-failure-feedback).
The new layout uses the current route, connection and trace cursor, and keeps
the animation phase and time boundary. Expansion and collapse carry that phase
between views. A failed reload leaves the compact controls usable.

### Expanded map

The bundled pack selects the registered
[hacker-elite:expanded-map](../../packs/hacker-elite/src/ui/widgets/expanded_map.lua)
with its `expanded-map` snapshot. On first expansion Desktop calls `open()`
and `compose(state, width, defcon)`.
Return `"form"` after declaring one surface followed by up to 32 controls.
Include one status field and one button with connected labels. IDs must be
unique among registered controls. The prefixes `worldmap ` and
`worldmaptempcon ` are reserved for marker IDs. Use qualified catalog keys
for text.

| Operation | Contract |
| --- | --- |
| `host.surface(id, image, x, y, w, h, action, intervalMs)` | Opaque TIFF under `graphics/`, at least 32×32 logical pixels. The action supplies the default for legacy remote markers. The route animation advances when elapsed time exceeds the threshold (0–60000 ms). |
| `host.surface_with_localhost(id, image, x, y, w, h, action, intervalMs, localhostId)` | Declare the same surface and register localhost with the given ID before the toolbar. The legacy `host.surface` uses `worldmap 127.0.0.1`. |
| `host.status_field(id, themeColor, x, y, w, h, rate)` | Fill the field with the named theme color and wrap and clip its caption in the shared canvas. Reveal feedback at 1–60000 ms per grapheme, including while paused. The older `host.status(id, x, y, w, h, rate)` uses the `Background` theme color. |
| `host.text(id, labelKey, "centered-clipped-button", x, y, w, h, action, tipKey)` | Register a centered toolbar caption and button through the shared canvas. The older `host.button(id, x, y, w, h, action, labelKey, tipKey)` uses the same drawing path. |
| `host.connected(labelKey, tipKey)` | Replace the preceding button's label and tooltip while connected. |
| `host.slider(id, x, y, w, h, action, labelKey, tipKey, step)` | Optional zoom slider. Set the increment in hundredths (1–300). |
| `host.image(id, normal, hover, pressed, x, y, w, h, opacity, action, tipKey)` | Fit three TIFFs under `graphics/` to the control and blend them at opacity 0–100. The shared canvas selects artwork from the live button state. |
| `host.hover(topKey, topField, bottomKey, bottomField, start, endColor, border, ink, dx, dy)` | Declare one two-row [location panel](#map-locations). Supply four packed RGB colors and offsets from the marker control in logical pixels (±1024 horizontally, ±768 vertically). |
| `host.account_poll(ms)` | Arm one interval (1–60000 ms) for refreshing remembered account levels. |
| `host.transition_sound(sample, percent)`, `host.edit_sound(sample, percent)` | Optional WAVs under `sounds/` with gain 0–100. Play after explicit close or a successful append/remove, respectively. Omit for silence. |

The [surface drawing view](../../packs/hacker-elite/src/ui/widgets/map_surface.lua)
exports `compose(width, height)` for the logical surface size. Declare one
`host.image_clip(x, y, w, h)` and up to eight `host.border(x, y, w, h, rgb)`
rectangles, then return `nil`. Rectangles must fit inside the surface and
use surface-relative coordinates. The clip reveals the corresponding part
of the camera image. It does not move or resize the image, marker hit areas,
or other map layers. The shared canvas draws in declaration order and
intersects each draw with the caller's clip. The bundled view draws the full
camera image followed by a blue border. F5 checks the new drawing before
replacing the active surface.

On release, `handle(state, action, connected, planned, saved, routed)` sees
whether the current route extends beyond localhost, a saved route exists
and the clicked address is on the current route. Return the same state
and issue at most one `host.command(name, argument)`. Omit it to ignore input.

- `save` snapshots the current route even while connected. Both `save` and
  `status` take a feedback key. All other commands take an empty string.
- `append` and `remove` require a clicked remote address. These
  [edits](../evidence/route-edits.md), `load` and `reset` require a disconnected
  session.
- `zoom`, `zoom-in` and `zoom-out` require a slider.
- `close`, `connect` and `disconnect` request a Desktop transition. The
  [handoff](../evidence/map-handoff.md#standalone-ownership) retains the
  camera and clears transient feedback on reopen.

The [route edit planner](../../packs/hacker-elite/src/ui/widgets/map_route_edit.lua)
exports `plan(action, count, clicked)`. It runs on an edit after the command
and session have been checked. Read source hops with `host.address(i)` and
emit them in the proposed order with `host.keep(i)`. Indices start at one
and address the saved route for `load` and the current route otherwise.
For `append`, `host.insert_clicked()` can add the clicked address. Return
`"route"` after emitting the proposal. The bundled planner appends or
removes the clicked address while preserving other hops, loads the saved
order, and resets to localhost. The session validates that proposals start
at localhost and contain at most 256 unique, known hops. Route and control
changes publish together. Save validates its caption before committing the
snapshot and starts the shared canvas reveal after the commit. Reload keeps
the visible prefix and the original reveal deadline. Closing and reopening
the expanded map clears the caption.

The [camera view](../../packs/hacker-elite/src/ui/widgets/map_camera.lua)
exports `compose(width, height)` for the logical viewport size. Call
`host.camera(world_width, world_height, min_zoom, max_zoom)` once, then
return `nil`. The world extent uses positive integers and must contain the
locations being projected. Use finite floating-point zoom factors with
`1 <= min_zoom < max_zoom`. C++ checks the largest scaled texture against
the image budget before loading resources. The bundled camera uses
594×315 world units and a 1–4 zoom range. Labels keep their 1× layout
coordinates even when the camera starts at a higher minimum.

The [zoom view](../../packs/hacker-elite/src/ui/widgets/map_zoom.lua)
exports `select(action, current, pointer_offset, width, step, min_zoom, max_zoom)`
when the map has a slider. Offset is the logical distance from the slider's
left edge, or `nil` without a pointer. Step is the configured zoom increment.
Return a finite number representable by the camera or `nil` to keep the
current zoom. The camera clamps the request to the configured range.
The bundled rule maps the slider across that range and adds or subtracts
the configured step.

The [map failure views](#map-failure-feedback) select feedback for checked
failures after the map is active.

The [slider paint view](../../packs/hacker-elite/src/ui/widgets/map_slider.lua)
exports `paint(x, width, height, zoom, min_zoom, max_zoom)`. The adapter calls
it with the slider's logical left edge, size, clamped zoom and range.
Emit up to 64 filled rectangles with
`host.rect(left, top, width, height, rgb)` in slider-relative coordinates,
then return `nil`. The rectangles must fit inside the slider. They draw
in declaration order over its background. The camera and prepared slider
drawing publish together. F5 restores the current camera into the new
configuration. If its zoom falls outside the new range, the camera clamps
it and keeps the view centered where possible. Earlier zoom and paint views
can omit the trailing range arguments.

The [expanded-map motion view](../../packs/hacker-elite/src/ui/widgets/expanded_map_motion.lua)
exports `select(running, has_pointer)`. Return an integer mask with bit values
`1` for label layout, `2` for edge panning, and `4` to pass `running = true`
to the [route animation policy](#map-route-animation). Return `0` to admit none.
Panning requires a logical pointer. The adapter evaluates all four combinations
once when preparing the view and uses the results for updates and redraw
activity. The bundled view admits motion while the game runs. Caption reveal
continues while paused.

The [edge pan view](../../packs/hacker-elite/src/ui/widgets/map_edge_pan.lua)
exports `select(x, y, width, height, elapsed)`. It receives the logical
pointer relative to the map, viewport dimensions and unsigned milliseconds
since the last accepted step. The motion view must admit panning before
Desktop samples this policy. Call `host.scroll(dx, dy)` at most once with
finite floating-point fractions between −1 and 1, then return `nil`.
A scroll request advances the pan clock even if clamping prevents movement
or the delta is zero. Omit it to leave both camera and clock alone. The
bundled rule samples points inside the inclusive viewport after strictly
more than 20 ms and applies a single step proportional to edge distance.
F5 checks the replacement at the bottom-right edge during preparation
and retains the current camera and pan clock.

The [draw layer view](../../packs/hacker-elite/src/ui/widgets/map_layers.lua)
exports `order()`. Call `host.layer(name)` once for each of `surface`,
`labels`, `markers`, `route`, `details` and `controls` in back-to-front
order, then return `nil`. The bundled pack uses the order listed here.
`details` draws account outlines and hover panels. The adapter prepares
the sequence on open and reload. Each layer gets the caller's clip, then
applies its own map or control clipping.

With the expanded map active, **F5** stages the new Lua layout, motion,
zoom policy, route style, marker geometry, label placement and draw order. It
preserves the route, zoom, pan, route animation phase and pending feedback.
The highlighted location follows its address if the replacement draws it.
Failed preparation leaves the previous controls active.

#### Map locations

The [location order view](../../packs/hacker-elite/src/ui/widgets/map_location_order.lua)
exports `select(route_count, link_count)`. Read one-based addresses with
`host.route(i)` and `host.link(i)`. A saved link with no known host returns
an empty string. Call `host.include(address)` once for every known location
in either list, starting with localhost, then return `"ordered"`. The bundled
view lists route hops first, followed by the remaining known saved links in
link order.

The [location module](../../packs/hacker-elite/src/ui/widgets/map_locations.lua)
selects markers through `compose(state, width, defcon, first, last, temporary_count)`.
On the initial call without indices, configure the surface and controls above.
Subsequent calls cover one-based inclusive ranges of up to 96 locations in
the selected order and receive the number of temporary markers declared in
earlier batches. Return `"form"` from each call.

- Read the current range with `host.localhost(i)`, `host.saved(i)`,
  `host.routed(i)`, `host.display(i)` and `host.access(i)`. Display is
  0, 1 or 2. Access is the selected remembered-account security level or −1.
- `host.mail_link(i)` and `host.mission_link(i)` report whether any current
  message or mission links to the location, respectively. The bundled view
  uses either source to give the marker green priority. Existing views can
  still use `host.referenced(i)` for the combined fact.
- Emit `host.marker_control(i, temporary, rgb, outline, captionKey, tipKey, tipField, action, id)`
  in ascending index order. Include localhost as a permanent marker. Skip
  other indices to hide them. Temporary controls follow the selected order
  and can be relaid without moving permanent labels. Outline is `""`, `"solid"` or
  `"dashed"`. An empty caption key uses the address.
- Read the location's address with `host.address(i)`. A marker ID is a
  nonempty string of at most 256 bytes without NUL. It cannot duplicate a
  marker or another control. The localhost marker uses the ID registered
  by the surface. The bundled script keeps the existing saved-address and
  temporary-sequence IDs. Legacy `host.marker` and `host.marker_with_action`
  receive the same default IDs from the host.
- The marker's action goes to the form's release handler. Use a string of at
  most 128 bytes without NUL, or `""` for hover only. The bundled view assigns
  `"location"` to remote markers and leaves localhost hover-only. Existing
  views can call `host.marker(i, temporary, rgb, outline, captionKey, tipKey, tipField)`
  to use the surface's default action for remote markers. Localhost can
  invoke form actions but cannot be the target of a route append or remove.
- Each hover row and tooltip takes a qualified catalog key and a field.
  Use `""` for plain text, or `"address"`, `"name"` or `"owner"` for a
  string argument of that name.

The [marker geometry view](../../packs/hacker-elite/src/ui/widgets/map_marker_geometry.lua)
exports `compose()` during expanded-map preparation. Declare one
`host.hit_bounds(dx, dy, width, height)` relative to the projected world
point, and one `host.hover_margin(x, y)` in pixels from 0 to 32.
The margin is an input to the hover visibility policy. Declare up to eight
`host.fill(dx, dy, width, height)` rectangles from the painted marker's top left,
then return `nil`. Hit and
fill offsets are within ±32 pixels. Hit dimensions are 1–32 pixels and fill
dimensions are 1–64 pixels. The renderer uses the marker's selected color,
keeps the caller's clip and paints in declaration order. The bundled policy
uses a centered 7×7 hit and fill with a two-pixel hover margin.
The camera preserves the separate control and marker projections at zoom.

The [label candidate view](../../packs/hacker-elite/src/ui/widgets/map_label_candidates.lua)
exports `candidates(x, y, w, h, label_w, label_h, map_x, map_y, map_w, map_h)`.
The arguments give the unzoomed marker rectangle, measured label size and
unzoomed viewport in logical pixels. Call `host.candidate(dx, dy)` up to
32 times with signed 32-bit offsets from the marker's top left, then return
`nil`. Declaration order feeds the seeded search. Omit all candidates to hide
the label. C++ discards rectangles outside the viewport and uses occupancy
to choose among those that fit. Temporary-only refreshes keep permanent
placements. Invalid output during preparation leaves the active map in place.

The [label clearance view](../../packs/hacker-elite/src/ui/widgets/map_label_clearance.lua)
exports `compose(width, height)` with the logical marker size. Call
`host.reserve(dx, dy, width, height)` up to eight times, then return `nil`.
Offsets from the marker's top left are between −1024 and 1024 pixels.
Dimensions are between 1 and 128 pixels. The adapter prepares one set of
rectangles for all markers in the map. C++ clips each reservation to the
viewport and counts overlapping reservations separately. The bundled view
reserves the marker and a halo extending by one marker size on each side.
Omit all reservations to score only label overlaps.

The [account outline view](../../packs/hacker-elite/src/ui/widgets/map_outline.lua)
exports `compose(style, width, height)` during map preparation. The adapter
calls it for `solid` and `dashed` using the logical marker size. Call
`host.point(x, y)` for two to 16 path vertices in marker-relative coordinates
and `host.stroke(rgb, animated)` once, then return `nil`. Points can extend
32 pixels beyond the marker dimensions. The bundled path traces the left,
top and right edges. The renderer draws one-pixel samples with a continuous
stipple phase when animated. It draws the outline only if the path bounds
fit inside the map viewport.

The [hover visibility view](../../packs/hacker-elite/src/ui/widgets/map_hover_visibility.lua)
exports `visible(left, top, right, bottom, margin_x, margin_y) -> boolean`.
The first four inputs are signed clearances in pixels from the marker hit
rectangle to the viewport edges. The bundled policy shows a panel only when
each edge has the requested clearance. Keep the decision a function of its
inputs. The adapter caches the result with the placement until the marker
bounds, viewport, panel size or map view changes.

The [hover placement view](../../packs/hacker-elite/src/ui/widgets/map_hover.lua)
exports `place(x, y, w, h, panel_w, panel_h, map_x, map_y, map_w, map_h, dx, dy)`.
The first rectangle describes the marker control. The remaining values give
the measured panel size, viewport and offsets from `host.hover`. Call
`host.place(left, top)` once with logical coordinates, then return `nil`.
The adapter keeps the marker's hit bounds and clips the panel to the map.
The bundled rule applies the configured offsets and caps the panel at
the right and bottom edges. The adapter reuses the origin while the
marker bounds and panel size stay the same.

The [hover paint view](../../packs/hacker-elite/src/ui/widgets/map_hover_panel.lua)
exports `paint(first, last, startColor, endColor, borderColor, ink)`.
Indices cover a prepared batch of up to 96 panels. Read the measured size
with `host.width(i)` and `host.height(i)`. Read a line's metrics with
`host.row_height(i, row)`, `host.baseline(i, row)` and `host.legacy(i, row)`.
Rows 1 and 2 are the configured top and bottom fields.
Emit up to 16 elements per panel, in drawing order, then return `nil`.

- `host.gradient(i, firstColor, lastColor)` fills the panel with one corner gradient.
- `host.border(i, x, y, w, h, rgb)` outlines a rectangle in panel-relative
  pixels. The border may include one extra pixel on the right and bottom.
- `host.text(i, row, x, y, w, h, baseline, rgb)` draws an existing measured
  row inside the given panel-relative clip. The baseline is relative to
  the panel origin.

The adapter prepares drawing before publishing marker controls. Invalid output
rejects the candidate, and frame drawing uses the prepared elements.

The [marker order view](../../packs/hacker-elite/src/ui/widgets/map_marker_order.lua)
exports `select(count)` for markers that need a new control. Indices start at
one and follow the selected location order. Read `host.temporary(i)` and
`host.link_rank(i)`, which returns the saved-link position or zero. Call
`host.include(i)` once for each new marker in back-to-front order and
return `"ordered"`. The bundled rule registers saved permanent markers in
link order, then the other markers in location order. Existing controls
keep their relative registration order during route edits. Localhost keeps
its fixed hover registration.

The [account level view](../../packs/hacker-elite/src/ui/widgets/map_account_level.lua)
exports `select(count)` for a remote location with one or more matched levels.
Read each signed numeric level with `host.level(i)`, using one-based indices
in remembered-code order. Return a matched index or zero for no level.
The bundled rule skips the −1 sentinel and selects the lowest remaining
level, retaining the first index on ties. An invalid index rejects the
candidate. C++ keeps credentials and account records private and offers only
parsed numeric levels from matched accounts.

The adapter samples account levels when location inputs change and when the
map resumes. For a recurring sample on the live map, the selected
[account poll policy](../../packs/hacker-elite/src/ui/widgets/map_account_poll.lua)
receives `ready(speed, elapsed_ms, interval_ms)` and returns a boolean.
The bundled rule admits a poll at positive speed once the interval elapses.
Elapsed time uses unsigned UI milliseconds. Reload validates the candidate
policy and retains the last sample time for the recurring timer.

The adapter recomposes only when location inputs or account levels change.
The shared view owner tracks the surface, toolbar and markers. A route edit
stages control registration and ownership together, retaining controls whose
address and ID still match. Closing the map detaches its controls for reuse
on reopen. Reload restores focus by address even if the marker ID changes.
Invalid output leaves the previous route and controls intact. See the [replacement view](../../tests/fixtures/view-packs/alternate-map/src/ui/widgets/expanded_map.lua).

### Desktop pane routing

Every desktop entry script must route `desktop.panes` to a view with no
collection or parent and the `form` observation. The base entry selects
[hacker-elite:desktop-panes](../../packs/hacker-elite/src/app/desktop/panes.lua).
At desktop preparation, `open()` supplies the state. Return `"form"` from
`compose(state)`. An optional `host.close_sound(sample, percent)` applies
when a close request has no current pane or closes a registered desktop form
without a snapshot. Inspection forms and native pane adapters supply their
own cues.

`handle(state, action, launcher, current, overlay)` receives a routed
action, a launcher visibility flag, the current pane and the overlay
(`compact`, `expanded` or `layout`). The current pane is a
[qualified toolbar form ID](#hud-toolbar), `mission`, `message` or `none`. Return
`""` to keep the current presentation or issue one
`host.command(name, argument)` and return the same state.

| Incoming action | Default command | Effect |
| --- | --- | --- |
| Registered toolbar form ID | `show`, ID | Prepare a fresh pane. The current toolbar must offer the destination. |
| Toolbar `none` or view `close` | `close`, `""` | Retire the local pane and clear its selection. |
| Registered launcher ID | `launcher`, ID or `""` | Open the registered launcher, or close it with an empty argument. The local pane stays open. |
| `message` or `mission` | `notification`, `""` | Open the captured entry after checking the slot and ID. |
| `reply` | `reply`, registered form ID | Open the composer with the current reader's prepared fields and claims. |
| `expand` | `expand`, `retire` | Open the expanded map and capture the outgoing draft or Memory position. |
| `layout` | `layout`, registered form ID | Suspend the map and open the Gateway diagram. Use `layout-keep` with the same ID to preserve the current local pane. |
| `collapse` or `close-layout` | `compact`, `""` | Restore the compact map and preserve any local pane. |

The route can redirect an action to another pane. It cannot manufacture a
notification identity or reply. Once the route chooses a local pane,
[`hacker-elite:desktop-pane-form`](../../packs/hacker-elite/src/app/desktop/pane_form.lua)
receives `handle(pane, reason)` with the qualified form ID and `show` or
`reply`. It returns the qualified ID of a
[registered desktop form](#independently-registered-desktop-forms), up to
257 bytes. The registration's snapshot selects the adapter and available
commands. Toolbar selection follows the destination chosen by the pane route.
Reply requires a captured reader request and a form registered for the
`mail-draft` snapshot. If its destination has a toolbar button, Desktop
selects it. A form registered for `connection-systems` requires the
[toolbar's accepted Connection Analysis upgrade](#hud-toolbar), including
when another button routes to it.

**Shift+Alt+F5** prepares the pane router and its fallback close cue with
the desktop layer and input policies. A failed `open` or `compose` keeps the
active router and controls. A successful reload uses the accepted pack's
form selector for subsequent pane opens. New registrations can supply forms
when no form-specific or toolbar selection supplies them. Open panes keep
their accepted form and commands until replaced or reloaded.

Pane-targeted F5 resolves the captured form ID against its registration. The
open pane requires its original snapshot. A conflicting declaration rejects
reload and keeps the current controls.

When preparing a registered local pane, the [retention policy](../../packs/hacker-elite/src/app/desktop/pane_retention.lua)
receives `handle(operation, snapshot)` in the selected content. Return `draft`
for a `mail-draft` snapshot, `memory` for `gateway-files`, or `discard` for
any snapshot. The bundled policy retains the composer fields and Memory
viewport. The host validates the choice before replacing the pane and uses
it during ordinary retirement or replacement by another pane of the same
kind. `discard` keeps the last accepted session draft or cached viewport.
The choice lives with the open pane through layout reloads. Save and Send
continue to use their own draft publication rules.

[`hacker-elite:desktop-overlay-form`](../../packs/hacker-elite/src/app/desktop/overlay_form.lua)
receives `handle(destination, overlay)` when opening the launcher or
Gateway layout. The overlay argument is the current `compact`, `expanded`,
or `layout` presentation. Return a qualified form ID registered for the
overlay's snapshot. The default returns the requested ID. **Shift+Alt+F5**
updates the selector and available registrations for subsequent opens. An
open overlay retains its accepted form. Overlay-targeted F5 reloads that
form ID.
A failed form leaves the overlay stack and local pane intact, and the
player can dismiss the error and retry.

An invalid command or failed preparation leaves the previous controls and
draft in place and reports a navigation error. The
[replacement](../../tests/fixtures/view-packs/alternate-panes/src/app/desktop/panes.lua)
can keep the local pane open when opening an overlay. The editor stays above the expanded
map and underneath the gateway layout. Its controls retain their identity
and Tab order across both handoffs.

### Local pane commands

The active [local pane](../../src/app/local_pane.h) owns pending commands
from its view. On installation, the selected
[`hacker-elite:desktop-pane-phase`](../../packs/hacker-elite/src/app/desktop/pane_phase.lua)
view receives `handle(operation, snapshot)` with the pane's registered form
ID or notification entry operation and its snapshot name. Desktop resolves
the policy with the pane's selected content. The snapshot is empty for a
form without a snapshot and for notification readers. Return
`shell`, `before-layout` or `after-layout`. The default sends
`connection-systems` to the shell's `connection-analysis` slot, `player-accounts`
before the gateway layout and other panes after it.

Desktop retains the accepted phase for the life of the pane, including F5
layout reloads. It takes typed commands from the current owner when that
phase runs. An invalid phase rejects the candidate and preserves the existing
pane and draft. A pane replacement drops the previous owner's pending
commands. Reply and abandonment still validate the captured notification.
Draft publication uses the checked session transaction. Modal delivery
preserves each owner's existing behavior.

### Gateway-loss pane policy

When gateway replacement keeps Desktop open, the selected
[`hacker-elite:gateway-loss-pane`](../../packs/hacker-elite/src/app/desktop/gateway_loss_pane.lua)
receives `handle(snapshot, connection)` for the active local pane. The snapshot
is the registered name described above. The connection is `connected` or
`disconnected` from the candidate session. Return `keep` or `close`. The default
closes the old hardware snapshot and disconnected Connection Analysis.
Other panes retain their existing controls. The toolbar clears a selection
whose required section was removed.

Desktop checks the decision before publishing the replacement gateway or
changing controls. A script error or invalid decision leaves the old gateway
and pane intact.

### Gateway-loss overlay policy

Before publishing a replacement gateway in a live Desktop, the selected
[`hacker-elite:gateway-loss-overlay`](../../packs/hacker-elite/src/app/desktop/gateway_loss_overlay.lua)
receives `handle(snapshot, operation)` for each open overlay. The snapshot
identifies `gateway-layout` or `installed-software`. The operation is the
overlay's registered form ID. Return `close` or `reopen`. The default closes
both overlays. Closing the gateway layout restores the compact map controls.

Reopening prepares the same form against the candidate hardware or file bank.
The launcher opens at its top level with the replacement inventory. The old
controls retire when the gateway change is accepted. A rejected decision,
overlay preparation or disconnect preserves the live gateway and overlays.

### Desktop overlay control stacking

The [stacking view](../../packs/hacker-elite/src/app/desktop/overlay_stacking.lua)
supplies `order(phase)` when Desktop opens. Return a space-separated list of
`gateway-layout`, `launcher`, `dialler`, `task-windows`, `local-pane` and
`map`. Each name can appear once per phase. Omitted groups keep their current
relative order.
The named groups rise from first to last.

| Phase | Default order |
| --- | --- |
| `navigation` | Gateway layout, launcher, dialler |
| `launcher-requests` | Launcher, dialler |
| `gateway` | Gateway layout, launcher |
| `tasks` | Task windows |

The [map stacking view](../../packs/hacker-elite/src/app/desktop/map_stacking.lua)
supplies `order(mode)` for `expanded` and `compact`. It uses the same group
names. Desktop applies that order after a map mode change, including when the
launcher raises its controls during request delivery. The default expanded
order raises the retained local pane, launcher and dialler over the map.
The compact order raises the dialler. The existing
[map handoff](../evidence/map-handoff.md#standalone-ownership) preserves the
animation cursor and restores the registered controls.

The [overlay event view](../../packs/hacker-elite/src/app/desktop/overlay_events.lua)
chooses which phases to apply during navigation, request delivery, gateway
presentation and task service. Its
`order(event, launcher, gateway_layout, expanded_map, map_changed)` export
receives one of `navigation`, `launcher-requests`, `requests`, `gateway` or
`tasks`, followed by four booleans. `gateway` follows publication of the
replacement gateway presentation. `tasks` follows the task view services.
Existing replacement views can return those two IDs unchanged to preserve
their default phases.
Return phase IDs in application order, with no repeats. Desktop validates and
caches the orders for every fact combination before accepting the view.

If startup rejects any of these orders, Desktop reports the failure and uses
the selected [recovery view](../../packs/hacker-elite/src/app/desktop/overlay_recovery.lua).
It exports `order(phase)` for all six phases and
`event(event, launcher, gateway_layout, expanded_map, map_changed)` for their
triggers. The bundled recovery shares the normal defaults through a private Lua
module. If recovery also fails, Desktop keeps the controls' registration order
and still raises modal controls. Each raise resolves the current owner and
its live registrations.
On [layer reload](#development-reload), the
[reload stacking view](../../packs/hacker-elite/src/app/desktop/reload_stacking.lua)
receives `order(launcher, gateway_layout, expanded_map)`. The booleans
describe live overlays and map mode. Return space-separated phase IDs from
the table and the two map modes, in application order, with no repeats.
The bundled view applies navigation, launcher requests when the launcher
exists, the current map phase when the gateway layout is closed, and tasks.
The host validates the phase sequence before changing controls and accepts it
with the candidate draw policy.
This policy orders pointer controls. The [draw order](#desktop-layer-order)
controls their presentation.

### Desktop request order

The [request order view](../../packs/hacker-elite/src/app/desktop/requests.lua)
supplies `order()` when Desktop opens. Return a space-separated string with
each operation in the module exactly once. Desktop uses the selected sequence
after input and when frame services drain queued actions. An invalid startup
order reports an error and uses the recovery sequence. During [layer
reload](#desktop-layer-order), Desktop validates the Desktop, shell and remote
request orders from the candidate pack together. An accepted reload uses the
new orders on the next delivery. A rejection preserves all three active orders.

The default first delivers remote requests, collects view errors and runs
shell requests. It visits the bank menu and account, local forms on either
side of gateway layout delivery, then Links and the public form. Finally it
applies the launcher-request stacking order when Software is open. Delivery finds the
current owner at each step. If an earlier step retires a pane, its pending
command goes with it. C++ retains typed commands, modal checks and transaction
publication.

### Desktop remote requests

The [remote request order view](../../packs/hacker-elite/src/app/desktop/remote_requests.lua)
supplies `order()` for the `remote` step of the Desktop request order.
It lists each operation in the module once. Desktop resolves the current
remote page for each operation. The retained LAN view has its own delivery
step even while another page is visible.

In the default order, remote view selection runs before checked command
publication, error delivery, menu return and page transition. Returning to
the menu first retires the child and discards its undelivered requests.
Diagnostics and typed request validation stay with their native owners.
An invalid startup order reports an error and uses the recovery order.

The [remote exit view](../../packs/hacker-elite/src/app/desktop/remote_exit.lua)
maps the `menu` and `disconnect` intents from remote panes and the Console.
Its `handle(intent)` returns `menu`, `disconnect`, or an empty string to keep
the pane open. Desktop validates both routes during preparation and layer
reload. A rejected reload preserves the active routes. The selected operation
uses the usual modal checks and checked navigation.

### Desktop shell requests

[The shell request view](../../packs/hacker-elite/src/app/desktop/shell_requests.lua)
supplies `order()` when Desktop opens. List each operation once. The default
runs `logoff toolbar lan-view connection-analysis notifications compact-map
expanded-map`. Desktop visits those owners at the `shell` step of the
[request order](#desktop-request-order). Each operation checks and consumes
its current pending request.

C++ validates navigation against the current owners and notification slot
and ID before publication. An invalid startup order reports an error and
uses the default order for recovery.

[`hacker-elite:desktop-map-requests`](../../packs/hacker-elite/src/app/desktop/map_requests.lua)
exports `handle(source, overlay)`. Desktop evaluates both sources (`compact`
and `expanded`) for all three overlays (`compact`, `expanded`, and `layout`)
at startup and on shell reload. Return `"deliver"` to allow a current request
or `""` to discard it. The default admits requests from the visible map.
The host still checks captured controls and route identity. A stale or
declined request is consumed and cannot replay when the overlay changes.
An invalid result rejects startup or the reload candidate before it takes
effect.

[`hacker-elite:desktop-lan-view-request`](../../packs/hacker-elite/src/app/desktop/lan_view_request.lua)
receives `handle(modal, retained, remote, retained_open, remote_open)`
when the toolbar submits a LAN View request. The availability flags identify
a current LAN view held behind another page or active in the remote pane.
Runtime v1091 adds the open flags and allows explicit actions such as
`"retained:open"` or `"remote:close"`. Asking for its current state leaves a
view and its inspection intact. Returning `""` discards the request. Earlier
policies can still return a bare `"retained"` or `"remote"` to toggle that view.

The bundled rule declines under a modal dialog and otherwise toggles the
retained view if available, or the remote view. Desktop checks the upgrade,
rejects an unavailable target or a request under a dialog, and consumes the
request once. The policy VM belongs to Desktop and is replaced with the
other request policies on shell reload.

### Connection Analysis pane

The toolbar's upgrade section selects
[hacker-elite:connection-analysis](../../packs/hacker-elite/src/ui/panes/connection_analysis.lua)
with the registered `connection-systems` snapshot. The shared desktop form
owns its diagram controls, action delivery, reload and retirement.
Return an initial phase from `open()` and `"diagram"` from
`compose(phase, initial, started_ms, connected, name, available, count, monitor, flagged)`.
The presentation clock runs during pause. A new endpoint or change in
whether its security description fits the declared capacity starts a new
scan at the initial phase. Monitor updates keep the scan start time and
device snapshot. The flagged device ordinal is zero-based.

The [scan refresh view](../../packs/hacker-elite/src/ui/panes/connection_analysis_refresh.lua)
exports `select(connection_changed, timer_due, indicator_changed)`.
The host checks the returned action for each combination when preparing or
reloading the pane, then retains the choices for frame updates.

- `restart` is required when the endpoint or its security availability changes,
  including the first capture.
- `advance` requires an elapsed scan deadline and samples the next phase.
- `redraw` requires a changed monitor indicator and reuses the sampled devices.
- `hold` keeps the previous scan, including any pending deadline.

The bundled view checks for restart, advance and redraw in that order.
A replacement can defer a due scan or an indicator redraw.

On first composition declare the frame, optional `close_sound` and
`host.capacity(1..64)`. Register up to 64 controls with `host.node(id, action)`.
Use `host.icon_set(name, normal, hover, pressed, border_key)` for up to
24 TIFF textures under `graphics/`. Empty hover or pressed paths reuse
the normal image. An empty key draws opaque pixels. A theme color key
clears only matching pixels connected to an edge.

Each composition replaces the dynamic layer. Omitted nodes lose their hit
regions, captions and tips. Retained controls keep their identity.

| Operation | Contract |
| --- | --- |
| `host.device_type(row)`, `host.enabled(row)`, `host.bypassed(row)` | Read a one-based row from the effective security snapshot. |
| `host.place(id, icon, x, y, w, h, row)` | Position a node and set its hit bounds. Use row zero for a non-device. Images draw at decoded size. |
| `host.legend(id, key, x, y, w, h, arg, value, tip, tipArg)` | Draw clipped catalog text and set the node caption. Empty ID draws text alone. Optional string argument and tooltip keys may be empty. A tooltip receives the caption as its named argument. |
| `host.dash(x1, y1, x2, y2, rgb, period, length, offset, ms)` | Animate a horizontal or vertical segment behind nodes. Distances are pixels and the interval advances one pixel. Up to 64 segments and 64 labels. |
| `host.after(ms, phase)` | Request one new snapshot after 1–3,600,000 ms from the scan start. Omit to stop polling. |

`handle(state, action, false, row)` may ignore input or request `close` or
`target` with an empty argument. Only a current device row can target a
[selected task](software.md#security-bypass-tasks). The [replacement](../../tests/fixtures/view-packs/alternate-analysis/src/ui/panes/connection_analysis.lua)
changes the deadline and maps two controls to the same device.

[Development reload](#development-reload) keeps the live endpoint, sampled
devices, and the current scan deadline. The new view declares its frame with
`initial` set and receives the current phase. An opening phase uses the new
view's `open()` result. Keep names stable for phases already reached during
a scan. For a pending deadline, supply `host.after` in the replacement
composition to choose the next phase. Its delay applies on subsequent scans.
Reload validates the new refresh choices with the diagram. A rejected
candidate leaves the accepted diagram, policy and deadline in place.

### Notification documents

Mail and mission views return a nonempty state from `open()` and `"form"`
from `compose`. Both can use the [document widget](../../packs/hacker-elite/src/ui/panes/document.lua).
The shared desktop form owns each reader's controls, reveal, scrolling and
reload. Composition permits 7,168 host calls and two million instructions for
formatting and ordering rows.

Call `host.named_fields()` once in `open()` to read only the fields the view
requests. The named interface uses `compose(state, _, initial, count, _, _)`.
Read `host.field_text(name)` through the captured entry's text producers and
`host.number(0, field)` for numeric facts. F5 negotiates the interface with
the selected replacement. Views that omit `host.named_fields()` still
receive the original positional arguments.

Call `host.compose_reply()` once in `open()` to compose draft text on Reply.
After the reader requests the checked `reply` command, the host invokes
`compose(state, "reply")`. That call can read the captured entry with
`host.field_text(name)` and format authorized strings with `host.string_arg`
and `host.format`. Submit the subject and body once with
`host.reply_text(subject, body)` and return `"reply"`. With
`notification-reply-prefill-v1`, call `host.reply_prefill(recipient, claim)`
once to select `source` or `blank` for the recipient and `mission` or `none`
for the claim. Only a mission reader can request a claim. C++ uses the captured
sender or contact and the captured mission identity. Readers that omit the call
retain the original prefill. Invalid choices or missing text leave the reader
and current draft in place.

- `host.value(i, "link", 0)` resolves the one-based link's host name
  through its text producer. The limit is 256 links.
- After `host.document(id, x, y, width, height, up, track, down)`, call
  `host.wrap(ref)` once. It returns the measured line count for shaped text
  or the outer-width count for legacy text. `host.measured_lines()` distinguishes
  the two. Use `host.line_pitch()` in pixels to compute the visible window.
  Set `host.scroll_range(count, window)` once. The renderer clips and handles
  pointer input, including dragging outside the track.
- `host.poll(seconds, whilePaused)` arms reader polling at a whole-second
  interval. The [poll policy](../../packs/hacker-elite/src/ui/panes/notification_poll.lua)
  receives `ready(speed, elapsed_seconds, interval_seconds, first, while_paused)`.
  It returns a boolean. The bundled rule admits the first eligible update and
  subsequent updates once the interval elapses. At zero speed it requires
  `while_paused`. A reader poll can only request closure. Header reveals
  continue during pause. A modal defers the close.
- `host.close_sound(file, gain)` selects the close cue and percentage gain.
  The default views use `close.wav` at 25 percent.

[`hacker-elite:notification-reader-form`](../../packs/hacker-elite/src/app/notification_reader_form.lua)
receives `handle(kind, currentPane)` before opening a captured `message` or
`mission`. The current pane uses the [desktop routing](#desktop-pane-routing)
names. Return a registered game-entry operation of at most 128 bytes with
no collection, snapshot or parent. The defaults are `pane.mail` and
`pane.mission`. After **Shift+Alt+F5**, subsequent opens use the accepted
desktop pack's selector and game-entry routes. A reader-specific reload
still supplies the form for its operation when one is available. The host
retains the captured identity and the chosen operation. A rejected form
keeps the current reader and its available actions.

The third argument of a reader view's `handle` reports whether the captured
index and ID still match. Default views close on a stale entry. Commands take an empty
argument. The [adapter](../../src/app/notification_document.cpp) checks identity
again before a mutation or reply handoff. **F5** recomposes the same entry
and retains the last poll time. Desktop validates the candidate poll policy
before it replaces the live reader. Caption reveal and document scrolling
start from the new layout. The [mission view](#mission-details) controls
restoration of its alternate caption.

### Mail reader

`pane.mail` selects [hacker-elite:mail-reader](../../packs/hacker-elite/src/ui/panes/mail_reader.lua).
Read `from`, `subject`, `body` and `attachment` through `host.field_text`.
The attachment title is empty when absent. Read `links`, `codes` and `date`
through `host.number(0, field)`. The composition's `count` is the larger of
the link and code counts. Format the timestamp with `host.date`. Legacy views
receive six extra arguments in order: `from`, `subject`, `body`, `attachment`,
`links`, `codes`.

- The [document interface](#notification-documents) also exposes up to 256
  codes through `host.value(i, field, 0)` with fields `address`, `host` and `code`.
- The adapter supplies the [stored recipient](mail.md#raw-sender-facts)
  independently of the displayed From. The default Lua reply quotes the
  captured subject. Legacy views can declare
  `host.reply_template(subjectKey, bodyKey, argument, value)` during layout.
  The [shared Lua formatter](../../packs/hacker-elite/src/ui/panes/document.lua)
  composes the reply in the declaring reader's catalog scope.

`handle(state, action, current, knownSender)` can ignore the action or issue
`close`, `delete`, `reply` or `missing-sender`. The default keeps the reader
open when the sender is unknown. Delete submits the captured inbox entry
through the [active pane](#local-pane-commands) and a checked session command.
The [deletion handoff](mail.md#mail-pane-handoff) selects the next pane
from the proposed inbox. The bundled view closes the reader with its
close cue. Desktop stages the pane, notification rows and cue before
committing the deletion. Replacing the reader discards its pending request.
A stale inbox entry can close its reader without deleting another message.
A rejected handoff keeps the inbox, reader and selection.
The [replacement](../../tests/fixtures/view-packs/alternate-mail/src/ui/panes/mail_reader.lua)
shows only the subject and changes the poll interval, reply template
and close cue. See [native behavior](../evidence/mail-reader.md).

### Mail composer

Compose and Reply select the registered
[hacker-elite:mail-composer](../../packs/hacker-elite/src/ui/panes/mail_composer.lua)
with its `mail-draft` snapshot. Compose restores the saved or active draft.
Reply supplies the captured fields and claims.
Return `"form"` from `compose(state, "form", reply, toBytes, subjectBytes, bodyBytes)`.
The shared desktop form owns canvas controls, action delivery and reload.
The draft editor fits reply targets to whole graphemes before reporting byte
counts. It keeps draft text, claims and the attachment in the session or editor.

- Declare both headers with `host.field(name, id, x, y, w, h, tooltip)` using
  `to` and `subject`. Declare one `host.editor(prefix, x, y, w, h, up, track, down)`
  for the body, including its scrollbar and three tooltip keys.
  Declaration order sets Tab order.
- Follow the file button with `host.attachment(emptyKey, attachedKey, argument)`.
  The adapter supplies the file title to the attached template.
- For replies only, call `host.prefill(toMs, subjectMs, bodyMs)` once after the
  fields. Only committed, visible text enters a saved draft or [Send](mail.md#composer-send).

For each [picker](../../packs/hacker-elite/src/ui/panes/mail_pickers.lua),
`compose(state, "contacts" or "files", count)` returns `"picker"`.
Declare `host.picker(prefix, x, y, w, h, spacing)` and one to 256 rows with
`host.row(index, key, argument, tooltip, slideMs, recipientMs)`. Use the
one-based index from `host.value(index)` to bind a raw contact or file
title to its label. Zero creates a passive row. A file selection resolves
the captured title against the current bank and [copies its data](../evidence/mail-files.md#copied-data-attachment).

`handle(state, action, contactsOpen, filesOpen, editing)` may ignore an
action or issue one command. When `editing` is true, `action` is the SDL key
name. The bundled form handles Tab, Backspace, Escape, Return and Keypad Enter.
Use an empty argument except for `clear`, which seeds all three fields.
The base view uses one space.

| Input | Commands |
| --- | --- |
| Button | `close`, `clear`, `send`, `contacts`, `files`, `hide-contacts`, `hide-files` |
| Editing key | `next`, `erase`, `empty`, `newline` |
| `selected-contact` or `selected-file` | `address` or `attach` respectively, or `dismiss` for either |

While an IME preview is active, the selected
[`mail-composer-preedit` view](../../packs/hacker-elite/src/ui/panes/mail_composer_preedit.lua)
handles the key first. Its `handle(key)` returns `hold` to consume the key
and retain the preview, `cancel` to clear the preview and consume the key, or
`cancel-and-deliver` to clear the preview and pass the key to the composer.
The bundled view cancels on Escape, cancels and delivers Tab, and holds other
keys. The editor checks the route and owns the preview and input lifetime.

The [committed-text policy](../../packs/hacker-elite/src/ui/panes/mail_composer_commit.lua)
exports `accept(field, text) -> boolean` for SDL text input. The field is
`"to"`, `"subject"` or `"body"`. The bundled policy reserves backtick.
Returning false displays the input-rejected dialog and keeps committed text
intact. The native editor enforces control-byte, UTF-8 and field-length
limits. It appends accepted text and retires the pending IME preview.

The [replacement](../../tests/fixtures/view-packs/alternate-composer/src/ui/panes/mail_composer.lua)
changes focus order, reveal durations, the close cue and the available actions.
Its file picker shows only the final snapshot entry.

**F5** stages the form and any open pickers using the new layout. When both
pickers are open, the
[picker stack view](../../packs/hacker-elite/src/ui/panes/mail_composer_picker_stack.lua)
exports `handle(previous)` to select which picker appears on top. Both the
argument and result are `"contacts"` or `"files"`. The bundled view preserves
the previous order. An invalid result rejects the reload.

Reload keeps committed text, attachment, mission claims and the original
clock for a pending text reveal. The focused field is restored by role. The
editor scroll starts at the top and successful replacement ends any uncommitted IME
composition. The preedit view must export `handle`. Preparation checks the
committed-text policy with an empty string for each field and starts a fresh
policy instance for live input. If the form, picker or either input policy
fails to prepare, the old controls and input routing remain available.

### Mission details

`pane.mission` selects [hacker-elite:mission-details](../../packs/hacker-elite/src/ui/panes/mission.lua).
It uses the [document interface](#notification-documents). Read `employer`,
`description` and `details` through `host.field_text`. Read `payment` through
`host.number(0, "payment")`. The composition's `count` is the number of
links. Legacy views receive four extra arguments in order: `employer`,
`payment`, `description`, `details`.

- The adapter uses the current contact as recipient and the current mission
  ID and description for the claim. The default Lua reply quotes the captured
  description. Legacy views can declare
  `host.claim_template(subjectKey, bodyKey, argument)` during layout.
  The shared Lua formatter uses the captured description as the body argument.
- `host.alternate_caption(key)` prepares a second label for the preceding
  button. Issue `alternate` once to publish it without replacing the controls.
  The fourth argument of `handle(state, action, current, alternateShown)`
  reports whether this happened. Reopening starts with the original caption.
- During F5 composition, `host.alternate_active()` reports whether the
  previous caption was active. Call `host.restore_alternate(keep)` once to
  keep an active confirmation or reset it. The bundled view keeps it.
  Older views that omit the call keep the same behavior. Restoring requires
  a prepared alternate caption and cannot create a new confirmation.

Other commands are `close`, `reply` and `abandon`. The default uses the
alternate label for [two-release confirmation](mission-contact.md#abandon-confirmation-and-publication).
The [replacement](../../tests/fixtures/view-packs/alternate-mission/src/ui/panes/mission.lua)
offers only Close and Reply, changes the claim template and polls during
pause. See [native behavior and limits](../evidence/mission-details.md).

### Memory pane

The bundled toolbar selects [hacker-elite:memory-pane](../../packs/hacker-elite/src/ui/panes/memory.lua).
Its form registration requests the `gateway-files` snapshot. The shared
desktop form binds the live file bank, delivers row and scroll actions to the
selected Lua view, and owns control retirement.
Return a nonempty state from `open()` and `"list"` from
`compose(state, address, initial, capacity, _, _, requested_offset)`.
On entry create a fixed [list](#list-views) of up to 64 controls. Optionally add
`host.row_hover(action)`, a scrollbar, fields and a [close sound](#status-pane).
Set `host.range(capacity, offset)` on each composition. Clamp the previous
or requested offset to the available window, including after a capacity change.

| Operation | Contract |
| --- | --- |
| `host.group(slot)` | Read a zero-based slot from the [gateway bank](files.md#gateway-file-bank-contract). Empty slots and the two adjacent positions −1 and capacity return zero. A positive group identifies a file within this snapshot. |
| `host.file_type(group)`, `host.file_title(group)` | Read the type and saved title of a live group. For the version use `host.decimal_arg("version", slot + 1, "version")` with the one-based visible item index. |
| `host.strip_style(id, inset, lr, lg, lb, rr, rg, rb, hr, hg, hb, alpha)` | After list creation define up to eight horizontal gradients. Supply left, right and hovered right RGB as floats in 0–1, alpha as a byte and inset in pixels. Leave at least two pixels for the bar. |
| `host.strip(style, group, first, last)` | Supply one row per control in order, including blanks with an empty style. Positive groups share an outline. The booleans enable top and bottom edges independently. |
| `host.strip_text(ref, x, width, height, baseline, opacity)` | Add up to eight white captions to the current row. Position and baseline are relative to the row origin. Opacity is a byte. |

`handle(state, action, _, value, offset)` receives a one-based row for pointer
actions, a zero-based requested offset for scrollbar input or zero for static
controls. The last argument is the current zero-based viewport offset. Return
the same state with an empty command argument for `highlight`, `scroll` or
`close`. Omit the command to ignore input.
`host.command("target", slot)` accepts a zero-based slot as decimal text.
The bundled view selects the released row with `offset + value - 1`.
An earlier view can pass an empty argument to retain the released-row mapping.
The [adapter](../../src/app/local_form_pane.cpp) checks that the chosen slot
has a displayed row and resolves its file identity and anchor. A changed
bank refreshes the view and discards the stale release.
The [file target](../../src/game/session_file_target.cpp) and
the rendered rows publish together. Before opening or reloading Memory, the
[viewport view](../../packs/hacker-elite/src/ui/panes/memory_viewport.lua)
receives `restore(previous_offset, previous_group, capacity)`. It calls
`host.viewport(offset, group)` once and returns nil. It can inspect the
captured file bank with the same `host.group(slot)` query as the layout.
The offset must be within the file bank's supported range. The layout clamps
it to the current viewport. Use zero to clear the highlight, retain the
previous group, or choose a group in the captured bank. The bundled rule
retains the group and bounds the previous offset by capacity. A rejected
viewport keeps the current controls and any active file target. See the
[replacement](../../tests/fixtures/view-packs/alternate-memory/src/ui/panes/memory.lua).

### Finance pane

The bundled toolbar selects the registered
[hacker-elite:finance-pane](../../packs/hacker-elite/src/ui/panes/finance.lua)
with its `player-accounts` snapshot. The
[desktop pane policy](#desktop-pane-routing) can select another registered
Finance form with that snapshot. The shared desktop form owns the controls,
reload and retirement. It delivers account and close actions to the selected
Lua view.
The form receives `compose(state, address, initial, count, _, _, now, previous_count)`.
The [account order view](../../packs/hacker-elite/src/ui/panes/finance_account_order.lua)
receives `order(count)` when the account list is first composed or changes.
Read `host.bank(index)` and `host.account_number(index)` in captured Player
order. Emit each one-based index exactly once using `host.row(index)` and
return `nil`. The bundled rule preserves saved Player order. Reload
validates the replacement order before publishing its controls.

The initial call can declare the
[close sound](#status-pane), frame and loading rows. On later calls
`host.number(0, "total")` reads the selected Player balance. For each
one-based row, `host.bank(i)` supplies the address and `host.number(i, field)`
accepts `number`, `balance` or, up to `previous_count`, `previous` for the last
published balance of that account. A row without a sample within that range
returns −1.

Call `host.refresh_after(ms)` once per composition to arm a refresh after
0–2147483647 milliseconds. Omit the call to stop polling. The default form
arms its first poll with zero and later polls for the sixth whole second
after refresh or the tick rollover, whichever comes first.

During an armed update, the selected
[Finance poll policy](../../packs/hacker-elite/src/ui/panes/finance_poll.lua)
receives `ready(speed, elapsed_ms, delay_ms)`. Elapsed time is unsigned 32-bit
UI time since the refresh was armed. The bundled policy returns true at
positive speed once the delay elapses. A false result leaves the timer armed.
A true result requests one checked row refresh. Successful composition
publishes the rows and arms the next timer. A replacement poll policy can
choose different admission timing.

The [Finance animation view](../../packs/hacker-elite/src/ui/panes/finance_animation.lua)
exports `enabled(speed) -> boolean`. The bundled view advances captions and
animations at positive speed. Pane preparation evaluates it once for each
supported speed (0 through 4) and retains the choices for frame updates.
Balance polling uses its own policy.

A [selection or world change](financial-world.md#current-account-selection-candidates)
previews the candidate through the same composition without advancing the
clock or publishing captions, callbacks or previous balances. During
[development reload](#development-reload), F5 prepares a new frame and reads
current account values if the old pane had already completed a poll. The
new form chooses its next refresh from the reload time. The replacement poll
policy is checked against that staged timer and the animation choices are
validated before publication. A rejected reload preserves the previous
controls, policies, caption progress and timer.

`handle(state, action, current, row)` receives the current-account flag and
one-based clicked row, or zero for a static control. Return the original
state with `host.command(name, "")` for `close`, `select` or `dial`. The last
two require a row. The adapter captures its account reference and Desktop
checks the current account again before dialing. Return an empty string
without a command to ignore an action. [Timing and ownership](../evidence/finance.md)

#### Retained account rows

During initial composition use `host.keyed_list(x, y, width, pitch, height, capacity, action)`
and `host.row_tip(key)` with a single `host.row_style(background, from, to, alpha, border)`.
Background is a theme color. The selected gradient endpoints and pointer
border use packed RGB. Alpha is a byte. Capacity is 1–256. Rows may extend
below the window. The current account highlight updates independently of polling.

On every composition emit one `host.grid_row(id)` per account. Unchanged IDs
in the same account order retain their controls. Use up to 16
`host.grid_text(ref, x, width, spaces, word)` calls per row. Supply a catalog
key or formatted reference, relative x, legacy wrap width and 0–64 spaces
before the value in the control caption. Word 0 draws the whole value.
Words 1–16 select individual words of reference English text. Only the
first contributes the full caption. Use whole messages for translations.
The form allows 7168 host calls and 250000 instructions per composition.

### Gateway layout

The desktop route opens the registered
[hacker-elite:gateway-layout](../../packs/hacker-elite/src/ui/panes/gateway_layout.lua)
with its `gateway-layout` snapshot. It reads the installed equipment facts
used by [Hardware](#hardware-pane) and shares its
[modem calculation](../../packs/hacker-elite/src/ui/panes/gateway.lua).
The layout snapshot also supplies diagram geometry during composition.

| Operation | Result |
| --- | --- |
| `host.number(0, field)` | Also accepts diagram `width`, `height`, `cpu_slots`, `memory_slots` and `security_slots`. |
| `host.slot(kind, index, axis)` | Read a diagram-relative `x` or `y` at a one-based index for `cpu`, `memory` or `security`. Use index 1 for `modem` or `power`. Invalid requests fail preparation. |
| `host.scaled(size, reference, extent)` | Multiply size by the single-precision ratio of extent to reference and truncate. Inputs must be in 1–32767. |
| `host.sprite(id, image, x, y, w, h, opacity, interactive)` | Clip an intrinsic image to the given rectangle. Use a graphics path, an empty string for a transparent area or `@diagram` once to request artwork from the selected Lua policy. Enable pointer feedback with `true` and add a tooltip with `host.tooltip`. Release has no action. |

The [artwork view](../../packs/hacker-elite/src/ui/panes/gateway_layout_artwork.lua)
`hacker-elite:gateway-layout-artwork` exports `select(image_index, saved_stem)`.
It receives the captured definition's zero-based image index and its saved
artwork stem, which is empty for numbered artwork. The bundled view uses
the saved stem when present and `gateway<image_index>` otherwise. The
[artwork module](../../packs/hacker-elite/src/ui/gateway_artwork.lua) shares
numbered and authored naming with the [Gateway Catalogue](services.md#gateway-catalogue-presentation).
Return a single stem without an extension. The host validates it and loads
`graphics/gateway/<stem>.tif` from mounted resources. Selection and decoding
run only when the layout requests `@diagram`. A failed selection or load
rejects the candidate overlay.

Sprites can extend beyond the canvas. Position each axis from −4096 to 36863,
with dimensions from 1 to 4096 and opacity from 0 to 100. To cover dense
definitions the overlay allows 1200 sprites, one separately decoded diagram,
7168 host calls and 250000 instructions during composition. Other images
share the usual canvas budget.

The overlay uses the [Status close protocol](#status-pane). Closing restores
the compact map and keeps any newer local pane. [Development reload](#development-reload)
uses the captured gateway definition and installed equipment. Reopen the overlay
to inspect equipment installed since it opened.
[Native placement and handoff](../evidence/gateway-layout.md)

### Hardware pane

The bundled toolbar selects the registered
[Hardware form](../../packs/hacker-elite/src/ui/panes/hardware.lua)
`hacker-elite:hardware-pane` with its read-only `gateway-hardware` snapshot.
During composition, `host.number(0, field)` reads the installed `modem`, gateway
definition’s `bandwidth`, `memory`, `cpu_count`, `devices_count` or `upgrades_count`.
`host.cpu(index)` reads an installed speed. `host.equipment(kind, index)`
reads a saved label from `"devices"` or `"upgrades"` in stored order. Indices
start at one. An invalid field, kind or index rejects the candidate pane.
[Development reload](#development-reload) recomposes from the entry snapshot
and restarts caption reveals. Reopen to read changed hardware. Opening the
Gateway overlay captures the hardware installed at the time of that request.

Hardware shares the [Status close protocol](#status-pane). Its handler may
also issue `host.command("layout", "")` to open the [gateway overlay](#gateway-layout).
A successful opening plays the pane’s selected close sound and retires the
pane. Repeated requests while the overlay is visible leave the pane intact
and play no cue. [Native layout and timing](../evidence/hardware-pane.md)

### Status pane

The bundled toolbar selects the registered
[Status form](../../packs/hacker-elite/src/ui/panes/status.lua)
`hacker-elite:status-pane`. Its declaration requests the read-only
`agent-status` snapshot. During composition, `host.number(0, "uplink")`
and `host.number(0, "neuromancer")` read the saved indices. `host.completed(id)`
tests an unsigned 32-bit objective ID against the entry snapshot.
The default view uses [shared labels](../../packs/hacker-elite/src/ui/agent_labels.lua)
and shows [completed missions](sessions.md#completed-missions-in-status) in ID order.

Declare at most one `host.close_sound(sample, percent)` for title and toolbar
close. Omit it for silence. In `handle(state, action)`, use
`host.command("close", "")` and return the current state to close. Switching
panes or previewing a new rating emits no close cue. Reopening reads fresh
values. During [development reload](#development-reload), F5 recomposes
the open pane from its entry snapshot and keeps the accepted Lua selection
for subsequent openings. [Timing and native layout](../evidence/status-pane.md)

### HUD CPU

The `hud.cpu` route selects [hacker-elite:hud-cpu](../../packs/hacker-elite/src/ui/widgets/hud_cpu.lua)
with the `form` observation. Desktop calls `open()` once. Return `"form"` from
`compose(state, index, title)` for the heading (−1 and an empty title) and
each zero-based row (canonical task name). On a list change only the rows
from the first changed task onward are rebuilt. Retained controls keep
their identities and current widths.

| Composition operation | Effect |
| --- | --- |
| `host.mask(id, x, y, w, h)` | Register an invisible passive region. |
| `host.label(id, key, x, y, w, h)`, `host.scale(id, key, x, y, w, h)` | Show a passive single-line caption on a transparent or blue background. |
| `host.meter(id, key, x, y, w, h, ms, action)` | Bind the row's priority to a bar with full width `w`. Resize from the current width over 1–60,000 ms. An empty key displays the task name. |
| `host.arrow(id, glyph, x, y, w, h, action)` | Register a clickable `<` or `>` control. |

Declare one to sixteen controls per group. Each task requires exactly one
meter. Only task rows can bind actions. Keep `svb_priority_mask 0` and
`svb_increase 2` for tutorial highlights. A failed composition preserves
the previous controls. Width changes do not invoke Lua.

The [gradient view](../../packs/hacker-elite/src/ui/widgets/hud_cpu_gradients.lua)
runs `compose()` when the HUD is built or reloaded. It declares one
`host.gradient(slot, width, height, r1, g1, b1, r2, g2, b2)` for each of
`scale`, `arrow-normal`, `arrow-highlighted` and `arrow-pressed`, then returns
`nil`. Texture dimensions are integers from 1 to 256. Channels are
floating-point values from 0.0 to 1.0. The renderer caches the four gradients
and scales them to the composed control bounds. Invalid gradients reject the
whole HUD replacement.

On release, `handle(state, action, false)` may issue one
`host.command("show", "")` or `host.command("priority", direction)` with
`increase` or `decrease`. Return the original state with a command, or omit
the command to ignore the action. The desktop pack's
[request policy](../../packs/hacker-elite/src/app/desktop/cpu_request.lua)
receives `handle(command, argument, available)` from the accepted HUD
selection. It returns `show`, `increase`, `decrease` or an empty string.
Availability requires a live task, an active registry and no modal dialog.
The host accepts actions only for the offered task and supplies its original
handle to the [registry](tasks.md#session-owned-transient-tasks). The
[replacement](../../tests/fixtures/view-packs/compact-cpu/src/ui/widgets/hud_cpu.lua)
uses a wider meter that increases priority and an arrow that shows the task.

**Ctrl+Shift+F5** reloads the CPU HUD independently. The candidate builds the
heading and every row from the live task snapshot. During reload, row
composition also receives `shown` and `priority` as the fourth and fifth
arguments. `shown` is the previous meter's displayed fraction for that
task, or its allocation if there was no previous meter. The view can call
`host.restore_meter(fraction)` once with a number from 0.0 to 1.0. The bar
starts at that fraction under the new width and animates toward the actual
allocation. The bundled view and older views that omit the call start at
the actual allocation. Task handles, selection, priority and open windows
stay live. A rejected row leaves the prior HUD usable.

### HUD header

The `hud.header` route selects [hacker-elite:hud-header](../../packs/hacker-elite/src/ui/widgets/hud_header.lua)
when Desktop opens. Use the `form` observation. `open()` returns the state
for `compose(state)`, which builds the controls once and returns `"form"`.
Keep [the default control IDs](../evidence/hud-header.md#native-and-source-evidence)
for tutorial highlights.

| Composition operation | Effect |
| --- | --- |
| `host.date_caption(key, named_month)` | Bind the preceding button to a date message with integer `year`, `day`, `hour` and `minute`. Pass true for integer `second` and localized string `month_name`, or false for integer `month`. |
| `host.date_months(january, ..., december)` | Resolve twelve month label keys during composition for the named-month date caption. Declare at most one set. When omitted, the compatibility binding uses the base calendar labels. |
| `host.location_caption(key)` | Bind the preceding button to a message with one string argument, `address`. |
| `host.bind_caption(field)` | Compatibility binding for the long date message or the unformatted address. |
| `host.pressed_when(speed)` | Use the preceding image's pressed texture at speed 0 through 4, independently of pointer state. |
| `host.refresh_fields(speed, date, location)` | Select which captions receive frame updates at speed 0 through 4. Pass one boolean for each field. Declare at most one policy per speed. |
| `host.dialog(titleKey, bodyKey, action)` | Declare one pause dialog. Its title and Close button dispatch the same action. |
| `host.action_error(titleKey, bodyKey)` | Select and validate the messages displayed when a header command fails. Older views use the shared action error messages. |

Bind each field at most once using a catalog key the view can read. The host
centers and clips each caption and populates it when the view opens or reloads.
A missing key or argument mismatch rejects the candidate. The month labels
are cached with the view. Later frame updates follow the policy captured during
composition. An undeclared speed uses the legacy policy. Speed zero holds both
captions and other speeds refresh both. A committed navigation can still publish
the location immediately.

`handle(state, action, responding)` receives the action routed by the entry.
Return the same state with one `host.command(name, argument)` or return an
empty string to ignore the input. `speed` takes a string from `"1"` through
`"4"`, and `logoff` takes an empty argument. Pass `"dialog"` to `pause`
to prepare the declared modal before stopping the clock, or pass `"silent"`
to stop without a modal. Older views can pass an empty argument for the
dialog. Only a speed command can dismiss it when `responding` is true.

Before publishing a restored desktop, the engine calls the selected entry's
`handle("hud.header", "restore", speed, 0, 0, false)`, where `speed` is the
saved speed as a string. Return `"dialog"` to open the selected header's
declared dialog or an empty string to leave it closed. The default entry
requests it at speed zero. Opening the dialog preserves the saved speed.
The [replacement fixture](../../tests/fixtures/view-packs/compact-header/src/ui/widgets/hud_header.lua)
moves the location field, refreshes it on paused frames, and resumes at speed
four with date-only frame updates.

### HUD notifications

The `hud.notifications` route selects [hacker-elite:hud-notifications](../../packs/hacker-elite/src/ui/widgets/hud_notifications.lua)
with the `form` observation. When Desktop opens, `open()` supplies the state
for `compose(state, width, height)`. Declare one strip each for `message` and
`mission` in display order and return `"form"`.

| Operation per strip | Contract |
| --- | --- |
| `host.image(prefix, normal, hover, pressed, x, y, w, h, opacity, kind, tipKey)` | Set the arrival rectangle, textures, list kind and generic tooltip. The host appends a zero-based list index to the prefix. Use distinct prefixes with neither containing the other at the start. Keep `hud_message ` and `hud_mission ` with trailing spaces for tutorial highlights. |
| `host.flow_from(firstX, stepX, arrivalMs, reflowMs, hover, offsetList)` | Each slot advances by the signed step from the first X. Pass `"message"` or `"mission"` to advance it by that list's size first, or an empty string for an independent strip. Arrival takes 1–60000 ms. Zero reflow keeps existing slots fixed, otherwise idle slots move to changed targets in 1–60000 ms. |
| `host.sound(sample, percent)` | Optionally request one WAV under `sounds/` at 0–100 percent gain per newly registered slot. Rebinding a retained slot stays silent. |

The bundled view counts the message list as the mission strip's offset.
Older views can call `host.flow(firstX, stepX, arrivalMs, reflowMs, hover)`
to count the preceding strip automatically.

Call `host.action_error(titleKey, bodyKey)` once during strip composition to
choose the dialog for notification failures. Both keys must resolve through
the selected view before the layout can be published. Older views that omit
this call keep the generic action error dialog.

Use `"script"` as the hover value to compose hover text with
`compose(state, width, height, kind)`. For a message, `host.value(field)`
reads the localized `subject` or `sender`. For a mission it reads
`description`. The view can return a field directly or bind up to 16 unique
named strings with `host.string_arg(name, value)` and render an authorized
catalog key with `host.format(key)`. Formatting consumes the arguments. The
host validates glyphs and tooltip bounds and retains the result with the
published notification ID. It prepares changed text before publishing rows
or arrival cues. Pointer movement reads the accepted text.

Existing views can use an empty hover value to keep the generic tooltip,
`"description"` for a mission description, or a qualified catalog key.
The [shared Lua formatter](../../packs/hacker-elite/src/ui/widgets/hud_notification_tooltip.lua)
supplies `subject` and `sender` for a mail hover key. Catalog lookup uses the
strip's selected view, including for keys declared by a replacement pack.

The [appearance view](../../packs/hacker-elite/src/ui/widgets/hud_notification_appearance.lua)
receives `select(kind, pointer, selected)`. The pointer and result use
`normal`, `highlighted` or `pressed`. The result names one of the strip's
three declared textures. The bundled rule uses the pointer texture for an
unselected icon. For the open document it uses the pressed texture, with
the normal texture shown while held. The host evaluates all combinations
during preparation and reload. Invalid results reject the replacement.

On release, `handle(state, action, selected)` receives the list kind through
the entry route. Return the same state with one `host.command("open", route)`
or `host.command("close", route)`, or omit the command to suppress the click.
The route is an action of up to 257 bytes for [desktop pane routing](#desktop-pane-routing).
The bundled HUD sends the list kind to open a reader and `close` to close
it. Existing providers can pass an empty route to get those defaults. The
host checks the captured row against the published list and live session
before routing. Only an open request can open its captured notification.
The [replacement](../../tests/fixtures/view-packs/compact-notices/src/ui/widgets/hud_notifications.lua)
puts missions first, silences mail and changes selected clicks.
**Alt+F5** applies the new strip layout to the current rows immediately.
It retains their identities, selection and pending cues. Existing rows play
no new arrival cues and the open document stays usable.

### Desktop pointer release policy

Desktop calls the selected
[`hacker-elite:desktop-input`](../../packs/hacker-elite/src/app/desktop/input.lua)
with `handle("secondary-release", speed)` for a right-button release on the
desktop's SDL window. The bundled policy returns `"deselect-task"` at positive
game speed and an empty string to retain the selection. The early input
order determines when this operation runs. The policy needs only the `handle`
export. Each release starts a fresh script instance, can change selection, and
then passes the event to the next handler.
A rejected policy leaves the selection in place and reports a view error.

The separate [desktop pointer capture view](../../packs/hacker-elite/src/app/desktop/pointer_capture.lua)
exports `route(event, owner)`. Desktop calls it for same-window `motion` and
`primary-release` while a live task window holds capture. The owner is the
window's registered capability ID, `tutorial` for the bundled Tutorial.
`capture` tracks the pointer and delivers the event to that owner without
running a hit callback. `desktop` cancels the capture and
continues ordinary input routing. An invalid route cancels the gesture,
consumes the event and reports a view error. C++ checks the window and
[validates the capture lifetime](../evidence/task-window-movement.md).
Both policies use normal view selection. The bundled **Shift+Alt+F5** shortcut
reloads both pointer policies with Desktop input routing while the primary
pointer button is up. Desktop checks the candidate exports `handle` and `route`
before publication. A failed reload keeps the last accepted policies.

### Desktop early input order

The [early input view](../../packs/hacker-elite/src/app/desktop/early_input.lua)
exports `order()`. It returns a whitespace-separated list containing each
handler ID in that module once. Desktop tries the handlers in that order
until one accepts the event. For older lists, the bundled Lua policy supplies omitted
priority handlers and observers in their default positions before the
ordinary handlers, preserving explicit placements.

The [input order policy](../../packs/hacker-elite/src/app/desktop/input_order_policy.lua)
receives `complete(phase, ...)` with the individual operation IDs for an
incomplete order and `order(phase)` for startup recovery. Phases are
`preparation`, `early`, `fallback` and `followup`. C++ validates the
result against the phase's available operations.
The bundled views and recovery policy share their defaults. If both startup
orders fail validation, Desktop preparation fails and Frontend handles the error.

[Layer reload](#desktop-layer-order) selects the preparation, early, fallback
and follow-up orders, the early input services, and the routing policies for
task windows and forms. Desktop checks the orders and required exports and
probes any cached form decisions. It publishes the candidate after the
shortcut event finishes and clears those cached decisions. A rejected
candidate preserves the active routes. Modal and held-pointer checks guard
the shortcut.

The default priority handlers are `development-shortcut`, `remote-simulation`,
`secondary-release` and `captured-pointer`, in that order. A pack can let a
live simulation claim the reload key before the shortcut runs. Desktop tracks
the held primary button and discards releases from retired controls
before consulting the input order. A closed simulation or retired capture
declines subsequent events.

The bundled order next runs the `revelation-tracker`, `notification-pane`,
`software-launcher` and `memory-pane` observers. Each observes input for
its live view and leaves the event available to the next handler.

The [input preparation view](../../packs/hacker-elite/src/app/desktop/input_preparation.lua)
exports `order()`, a whitespace-separated list of every operation in that
module. Desktop validates that every ID occurs once and caches the resolved
order at startup or layer reload. The first observer or ordinary handler
that needs preparation runs the order once for the event. Each operation
resolves its current views and gives them the event timestamp. The task-window
phases `decypher-panels`, `voice-analysers` and `file-tools` deliver preparation
to windows registered for that phase, in registration order. File-tool windows
refresh their task interaction state before input delivery. A missing or
invalid startup order uses the Lua recovery policy. A rejected reload keeps
the accepted order and the live views.

File tools, IP Lookup and the remote page get the first opportunity to
consume ordinary input. Events that no early handler accepts continue to
form and control delivery. An invalid startup order reports an error and
uses the recovery order.

The [early input services view](../../packs/hacker-elite/src/app/desktop/early_input_services.lua)
supplies `order(route)` for accepted input. Return a whitespace-separated list
using `consume-actions`, `report-errors` and `task-views` at most once each.
An empty list runs no services. Routes are `notification-pane`, `memory-pane`,
`composer-edit`, `composer-enter`, `public-form`, `computer-menu`,
`public-service`, `file-tool`, `ip-lookup`, `remote-page`,
`remote-page-refresh` and `password`. The host distinguishes remote input
that requests a task refresh. An accepted event runs its services before
returning, with no fallback delivery. Capture, shortcut handling and a form
route that ignores a key finish without these services.

Desktop validates every service order at startup and on layer reload, then
retains the checked callbacks for delivery. An invalid reload keeps the
active orders. Startup uses the [Lua recovery view](../../packs/hacker-elite/src/app/desktop/early_input_services_recovery.lua)
if this view is absent or invalid. Both views share the bundled route table.
If recovery fails too, the host drains pending actions, reports errors and
refreshes task views in that order for every accepted early event.

The retained [remote-page input view](../../packs/hacker-elite/src/app/desktop/remote_page_input.lua)
exports `route(adapter, event)` for the `remote-page` handler. Adapters are
`bank-menu`, `company-contacts`, `editable-page` and `page`. Events are
`key-down` or `other`. Return `deliver` or `deliver-refresh` to use the live
adapter, or an empty string to continue input routing without delivering to
it. If the adapter handles the event, the choice selects the matching early
input services above. The bundled view sends only key presses to bank menus
and company contacts and requests a task refresh for editable remote pages.
The adapters still validate window identity, authorization and focus. An
invalid result disables the policy and reports a view error. Layer reload
can replace the policy while the current page stays open.

The retained [task window input view](../../packs/hacker-elite/src/ui/tasks/window_input.lua)
supplies `order(slot, kind, modal, ...)` for `file-tool` and `ip-lookup`. The
trailing arguments are the capabilities of live windows registered for the
slot, in registration order.
The input kind is `key`, `composition`, `text`, `motion`, `press`, `release`,
`wheel` or `other`. Return whitespace-separated, one-based positions to
try in order until a window handles the event. Omit a position to skip it.
The bundled policy tries candidates in registration order. These positions
are local to the current call. C++ checks task lifetime, editor focus and
control eligibility during delivery. An open modal blocks editor input and
keeps its controls available. Windows receive input through their registered
slot. The document slot observes drag events without consuming them. Pointer
capture and window focus changes use native delivery. An invalid or duplicate position
disables the policy, reports the error, and leaves ordinary form and control
delivery available. A successful layer reload can restore the policy.

The retained
[local form input view](../../packs/hacker-elite/src/app/desktop/local_form_input.lua)
supplies `route(form, enter, modal, cleanup, operation, snapshot)` the first
time the early input order reaches a local form slot for an event. The
form kind, registered operation and snapshot match the
[presentation update facts](#desktop-presentation-update). Existing routes
can keep the original four parameters. `enter` covers Return and keypad
Enter on key down. `cleanup` identifies pointer release and window focus
loss. Return `notification-pane`, `memory-pane`, `composer-edit` or
`composer-enter` to deliver once at that slot, or an empty string to skip
local delivery.

The default routes Memory by its `gateway-files` snapshot and readers by
their `notification` kind. When a modal is open, it only delivers cleanup
events to those panes. Forms using `mail-draft` get ordinary input before
gateway forms and Enter after them. Its host still checks SDL focus, modal state and
the current edit session before applying a command. An invalid route retires
the local policy and uses the [Lua recovery view](../../packs/hacker-elite/src/app/desktop/local_form_input_recovery.lua).
Recovery uses the same slot rules and leaves modal and focus handling to the
native form. If recovery also fails, input continues to the remaining
handlers. Layer reload checks both candidate routes against the last observed
input for the current form before replacing the active policies.

The [early remote form view](../../packs/hacker-elite/src/app/desktop/early_remote_form.lua)
supplies `route(kind, enter, running, operation)` for keyboard events outside
a modal. At the `public-form`, `computer-menu` and `public-service` slots,
Desktop passes the active form's operation ID, such as `gateway.restore`, or
an empty string when the form has no registered operation. The kind is
`gateway-form`, `public-menu`, `computer`, `routed-service`,
`service-welcome`, `service-topic` or `service-page`. Existing routes can
keep the original three parameters. The simulation keeps its separate input
owner.

Return `form` to deliver to the current owner or `controls` to continue down
the input order. A paused Enter can return `ignore` to consume the key.
The default sends keys to gateway, public menu and routed service forms,
and sends Enter to the remote computer and service welcome or topic forms.
The latter two consume paused Enter without acknowledging the page. Window
and focus checks stay with the live form. Desktop reuses the last decision
while the facts match. On invalid output, it retires the early route and
continues through the remaining input handlers.

### Desktop form input

The [fallback input view](../../packs/hacker-elite/src/app/desktop/fallback_input.lua)
supplies `order()` when Desktop opens. It orders delivery after the early
handlers decline. The result lists `form` and `controls`
once each. The default is `form controls`. A handler that declines leaves the
event available to the next. An invalid startup order reports an error and
asks the input order policy for recovery.

The [form input view](../../packs/hacker-elite/src/app/desktop/form_input.lua)
receives `route(owner, enter, running, modal, operation)` for an available
form. The operation identifies the active form, such as `gateway.links` or
`stock-market.quotes`. Owners are `links`, `computer`, `quotes`,
`bank-account`, `registration` and `public-editor`. `enter` covers Return
and keypad Enter on key down. Desktop reuses the result while all five inputs
match. Existing routes can keep the original four parameters.

Return `form` to deliver to the current form or `controls` to use the shared
controls. A public editor behind a modal can only use `controls`. While
paused, its Enter event can use `controls` or `ignore`. The default uses
`form` whenever available and `ignore` for the paused public editor's Enter.
The bank account form can decline, and an absent form always declines.
Window and focus checks remain with the input owners. The live Links
scrollbar observes motion and release even when shared controls claim the
event. Desktop publishes pending actions once after fallback delivery.
An invalid form route retires that policy and invokes the separately selected
[recovery view](../../packs/hacker-elite/src/app/desktop/form_input_recovery.lua)
with the same facts. Both bundled views use the same routing rule.
If recovery fails, the shared controls still receive input. Reload validates
both candidate views against the last routed form before replacing either.

### Desktop input follow-up

The [follow-up view](../../packs/hacker-elite/src/app/desktop/input_followup.lua)
supplies `order()` at startup and during layer reload. Desktop runs the
validated order once for an event that reaches fallback input. The default
runs `tutorial-pointer` and `composer-focus`, then `consume-actions`,
`revelation-release`, `report-errors` and `task-views`. Each operation
uses the current owners and their native window, modal and lifetime checks.
Delivery stops if a service retires Desktop. An early handler that accepts
the event skips this phase.

Custom orders list each operation once. An existing order containing only
`tutorial-pointer` and `composer-focus` keeps its observer order when the
bundled Lua policy appends the four services. An invalid reload keeps the accepted
input routes and service order.

### Frontend screen identity

Frontend shares one visible screen owner for input, updates, drawing and
frame policies. The [foreground view](../../packs/hacker-elite/src/app/frontend/foreground.lua)
exports `order()`, a whitespace-separated permutation of `menu`, `terminal`,
`desktop`, `boot`, `connection`, `login`, `loading` and `public`. The host
validates the order at startup and during Login reload, then takes the first
live owner on each use.
The bundled order puts Options (`menu`) ahead of its retained Login screen.
A prepared destination participates after publication. Startup uses the native
recovery order if the view is invalid.

The screen category uses the [frontend update vocabulary](#frontend-update-order).
Forms and loading sequences carry their entry operation. Login carries
`login`. Desktop carries an empty operation because its shell has no
registered top-level route.

### Frontend input routing

The retained [`hacker-elite:frontend-input`](../../packs/hacker-elite/src/app/frontend/input.lua)
view receives `handle(event, screen, operation, key, repeated, interactive)` with the
[active screen identity](#frontend-screen-identity). The event is
`close-request` for platform quit or this window's close request,
`function-key` for an F1 through F24 key-down on this window, or `event`
for other input. The shared [SDL event pump](../../src/engine/event_pump.h)
identifies close requests for other windows so the frontend can discard them
before calling Lua. Only function-key events carry a key name and repeat state.
For other events, the key is empty and repeat is false. The final flag marks
keyboard, pointer, text or focus input. Earlier scripts may omit that argument.

The default returns `"close"` on a platform request or the first F12 press.
It ignores held F12 and requests frames for other interactive input. A view
may return `"close"` for a platform request or any non-repeated function-key
press. Return the current screen to deliver input and request a frame.
Return `"deliver-quietly"` to deliver without requesting a frame, or
`"ignore"` to skip delivery and the frame request. The default delivers
non-interactive events quietly. The frontend supplies the original SDL event
to the owning screen. The Lua routing view receives no typed text.

An invalid route retires the view. Native recovery handles platform close
and delivers other events to the current screen. All accepted close requests
use the [session exit operation](#session-exit).

### Frontend press feedback

The selected [press feedback view](../../packs/hacker-elite/src/app/frontend/press_feedback.lua)
exports `configure()`. Call `host.cue(sample, gain_percent)` once to select
a WAV relative to `sounds/` and an integer gain from 0 to 100. Return `nil`.
Omit the cue for intentional silence. The default selects `mouseclick.wav`
at 25 percent gain.

The frontend configures and preloads the cue at construction. Rejected
configuration and unavailable samples leave startup feedback silent.
Login reload can change the gain, select another WAV, or switch to silence.
An unchanged path reuses its existing preload. Rejected configuration or a
failed replacement preload preserves the previously selected cue.
The shared audio mixer combines the selected gain with the effects master.
The native button manager requests the cue after accepting a control press,
including repeated presses.
It checks the control's registration identity before setting its pressed state.
See [click evidence and checks](../evidence/click-sound.md).

### Session exit

When an agent session is published, the selected
[`hacker-elite:session-exit`](../../packs/hacker-elite/src/app/session_exit.lua)
view receives `handle(has_desktop)`. The default returns
`"capture-draft-and-save"` on Desktop and `"save"` during boot. A replacement
may return `"save"` on Desktop to save the draft currently in the session
without first capturing the open editor. The view receives only a Boolean.
The host rejects a draft-capture request without Desktop and rejects any
other result before starting the exit write.

The frontend collects any pending autosave before saving the live session.
It accepts close after successful publication. A rejected plan or failed write
leaves the current screen active and queues the existing exit diagnostic.
With no published session, close needs no plan and performs no session write.
See the [checked exit behavior](../evidence/session-exit.md#standalone-contract).

### Desktop logoff

On Desktop logoff, [`hacker-elite:frontend-logoff-destination`](../../packs/hacker-elite/src/app/frontend/logoff_destination.lua)
receives `handle()` from the frontend view selection. The bundled view returns
`"login"`. Earlier packs without the view also return to Login. A replacement
may return an operation registered as a standalone form by the frontend.
The frontend collects any pending autosave and prepares the destination before
capturing the draft and writing the logoff save. It publishes the destination
after the save succeeds. A rejected destination or failed write keeps Desktop
and its active session available for retry.

### Session save feedback

The selected [save feedback view](../../packs/hacker-elite/src/app/session_save_feedback.lua)
receives `handle(exit_failed, autosave)` when a notice is pending, Desktop or
boot is present, and the foreground screen has no active modal. The second argument is
`"failed"` for a recoverable autosave failure, `"stopped"` when scheduling
has stopped, or `""` when no autosave notice is pending. The bundled view
chooses the exit notice first when both are pending.

Call `host.notice(source, title_key, body_key)` once and return `nil`.
The source must be an available `"exit"` or `"autosave"` notice. The keys
resolve through the selected view and its declared catalog dependencies.
The frontend displays the selected failure's original diagnostic reference
and removes only the notice it successfully publishes. A failing view is
reported once and retires save feedback for that frontend. Save and retry
remain available.

### Quicksave feedback

The [quicksave feedback view](../../packs/hacker-elite/src/app/quicksave_feedback.lua)
receives `handle(action, slot)` if a slot operation fails. The action is
`inspect`, `save`, `delete`, `load`, or `recover` for terminal recovery. Slot
numbers are one-based. Desktop uses the active widget's accepted selection.
Terminal recovery uses the accepted report or ending selection.

Call `host.notice("quicksave", title_key, body_key)` once and return `nil`.
Both catalog keys resolve through the selected view. The frontend attaches
the original error reference and keeps the current screen available for
retry. A rejected feedback view produces the general action-failed dialog
with the same reference. Selections without the feedback view use the
legacy quicksave notice.

### Frontend update order

The retained [`hacker-elite:frontend-update`](../../packs/hacker-elite/src/app/frontend/update.lua)
view supplies `update(screen, operation)` with the
[active screen identity](#frontend-screen-identity). Screen categories are
`terminal`, `desktop`, `boot`, `menu`, `login`, `connection`, `public`
and `loading`. The default returns
`"startup opening-clock session-clock screen music autosave preferences caret"`.
A replacement must include `startup`, `screen`, `music`, `autosave` and
`preferences` exactly once. It can include either clock phase once to service
the opening or live session clock. The older `clock` phase expands to both,
opening first. A plan using that alias cannot also name either clock phase.
Include `caret` once to service the active editor at that point in the
frame. Earlier plans that omit it receive it as their final phase.

Frontend validates the complete order before any phase runs. It reuses the
plan while the frame starts with the same screen category and operation.
If a phase publishes another screen, the remaining phases keep their order
for that frame. Screen, clock and caret phases use the owners active when
reached. An accepted close ends the remaining phases.
A missing owner makes that clock phase idle. Native code protects the live
clock during a pending Desktop worker and handles screen publication,
audio output, and checked autosave and preference writes. An invalid view
or sequence reports an error once and uses the native recovery order.

The [screen phase policy](../../packs/hacker-elite/src/app/frontend/screen_update.lua)
receives `update(screen, operation, has_transition)` using the identity
active when that phase begins. Return `advance` if the controller only
updates, or `advance transition` or `transition advance` if it also handles
pending transitions. The default updates first. Going transition-first can
defer a transition requested by that update to the next frame.

Frontend checks the whole plan before using it and retains it for the current
screen identity. Each step applies only to the screen instance captured at
the start of the phase. A transition can replace it and end the phase without
updating the retired owner. A rejected plan skips that screen phase, shows
an error, and retires the policy. The next frame uses the native recovery
order. Login reload checks the replacement Login plan before publishing it.

### Menu music

The [frontend music request policy](../../packs/hacker-elite/src/app/frontend/music_request.lua)
receives `request(previous, current, previous_operation, operation)` when the
music phase first observes a different published category or operation.
The arguments identify the [previous and current screens](#frontend-screen-identity).
The first observation uses `startup` and an empty operation for the previous
screen.

Return a boolean to request the playlist. The default policy applies its
category transitions. Packs can distinguish two forms in the same category by
operation. Failed preparations leave the previous screen active and produce
no new observation. Login reload requires the new policy to export
`request`. The accepted policy takes effect at the next observed screen
change, with the previous screen identity, playlist cursor and audio stream
still in place. Each request is checked when that transition occurs. If the
policy fails at runtime, the frontend retires it and continues servicing audio
already requested.

The [`hacker-elite:menu-music` view](../../packs/hacker-elite/src/app/menu_music.lua)
chooses the next track when enabled music has been requested and no stream is
active. `handle(state)` receives a private cursor string, empty at startup
or after disabling music. Request one
`host.start(resource, gain, repeat)` and return the next cursor string.
The resource is a canonical key in the mounted dataset, gain is a number
from 0 to 1, and repeat is a boolean for looping the current track.

[MenuMusic](../../src/audio/menu_music.cpp) reads and decodes the selected
resource only after the Lua call succeeds. It accepts the new cursor after
playback starts. A failed policy or resource leaves music stopped and
effects active. Repeated requests leave a playing stream alone. The
frontend retains its selected policy until restart. The
[menu music probe](../../tools/menu_music_probe.cpp) accepts the dataset,
ICU data file and enabled pack directories in its usage order.

### Frontend wake policy

The retained [frontend wake view](../../packs/hacker-elite/src/app/frontend/wake.lua)
receives
`wake(now, animation, opening_clock, music, saving, autosave, world_held, audio_delay, screen, operation, remote_delay, caret_delay)`.
The inputs include the SDL millisecond tick, activity flags, a native audio
service deadline and the [published screen identity](#frontend-screen-identity).
`music` indicates an enabled playlist request.
`audio_delay` is zero when no audio service is due. An enabled request,
a pending music decision, a live stream or a queued audio failure supplies
a positive delay. `remote_delay` is the active remote page's delay in
milliseconds, evaluated at the current wake tick, or zero when it has no
timed work. `caret_delay` is the remaining time to the active editor's blink
edge in milliseconds, or zero when no eligible editor needs a wake. Earlier
wake policies can omit the final argument. Return a positive timeout in
milliseconds, or nil when the frontend can wait for input. Animation, an
opening clock or autosave requires a wake unless another active source covers it.

The default takes the earliest of the audio, remote page and caret delays,
the 16 ms active-work cadence and the next whole-second autosave boundary.
The host clamps the requested wait to any earlier audio, remote page, caret
or background-job deadline. It caps native audio waits at 16 ms.

The [caret interval view](../../packs/hacker-elite/src/app/frontend/caret.lua)
exports `interval(visible) -> integer`. The frontend validates both durations
at startup and before publishing a Login reload. Each is between 1 and 60000
milliseconds. The bundled intervals are one second each.

The [caret phase view](../../packs/hacker-elite/src/app/frontend/caret_phase.lua)
exports `sample(elapsed_ms, visible_ms, hidden_ms) -> integer`.
Return a positive delay to show the caret or a negative delay to hide it.
The magnitude is the time until the next sample, between 1 and 60000
milliseconds. Base the result on the supplied arguments. The frontend
validates and reuses the zero-elapsed sample when an editor becomes
eligible. It samples at the requested edge and passes the current
elapsed time, even if a frame arrives late. The bundled phase starts visible
and repeats using the two configured intervals. Earlier interval replacements
continue to supply those durations.

SDL text-input ownership determines eligibility. Loss of focus, composition,
masking or a modal suspends blinking. The frontend requests redraws when
visibility changes. Text shaping, hit testing and the IME caret stay with
the widget. The blink deadline competes with other pane and service
deadlines. A bad initial sample rejects a Login reload. A later failure
retires the phase view and restores native caret timing.

The [world-result](../../packs/hacker-elite/src/app/frontend/worker_wake.lua)
and [pending-save](../../packs/hacker-elite/src/app/frontend/save_wake.lua)
views each export `wake() -> integer`. The frontend calls a view only when
its background job is pending, including while simulation is paused. Each
returns a positive polling delay in milliseconds. The bundled delay is 16 ms
for both. A malformed result or provider failure retires the affected selector
and uses the native recovery interval for that source. Other deadlines remain
eligible during recovery.

The [redraw policy](#frontend-redraw-policy) decides whether a timeout needs a
frame. The native host retains worker cancellation, result publication, and
save completion and generation checks.
SDL owns the wait and handles input in order.

### Tooltip layout

The selected [tooltip view](../../packs/hacker-elite/src/ui/widgets/tooltip.lua)
composes once when a screen prepares its tooltip owner. Its
`compose(screen, width, height)` receives the logical canvas and one of
`login`, `desktop`, `form` or `loading`. Return `"form"` after one declaration:

```text
host.bar(x, y, width, height, horizontal_padding, vertical_padding,
         legacy_baseline, legacy_line_spacing, milliseconds_per_grapheme)
```

The rectangle must fit the canvas and padding must leave a drawable area.
The legacy baseline is relative to the top of the bar. Reveal pace is 1–30,000
milliseconds per grapheme. The declared rectangle is the minimum size. Shaped
text can expand upward from its bottom edge. The host measures the full target
before revealing its prefix and retains clipping, text metrics and control
lifetime across requests. A bad declaration rejects the prepared screen.

### Message-box layout

The selected [message-box view](../../packs/hacker-elite/src/ui/widgets/message_box.lua)
exports `compose(kind, width, height, action_count)`. The dialog owner prepares
layouts for `notice` and `error` with one action, `confirmation` with two, and
`choice` with one through four. The view receives logical canvas dimensions and
the action count. Titles, labels, body text, diagnostic references and callbacks
stay with the dialog owner. Return `"form"` after declaring the layout:

```text
host.region(role, x, y, width, height)
host.action(index, x, y, width, height)
host.reveal(milliseconds_per_grapheme)
```

Declare one reveal interval between 1 and 30,000 milliseconds, inclusive.
The default is 50 milliseconds. The host multiplies the interval by the
grapheme count and rejects durations outside the caption clock range.
Animation can be disabled to display the entire caption immediately.

Declare one `panel`, `title`, `body` and `text`, and a `reference` for the
error layout. Declare exactly one rectangle for each one-based action index.
All rectangles must fit the canvas. The panel contains the controls and the
body contains the text rectangle. Titles, bodies and actions must have
separate hit regions, including their right and bottom input edges.
Confirmation indices route to Yes and No in that order. Choice indices follow
the caller's order.

The host validates every layout before publishing the owner. An invalid
replacement rejects preparation. The owner retains the checked geometry and
interval for opening dialogs, shaping and drawing text, and dispatching responses
without running Lua on the modal input path. Recreate the dialog owner to apply edits.

### Desktop frame activity

The [Desktop activity view](../../packs/hacker-elite/src/app/desktop/frame_activity.lua)
exports `sources()`. It calls `host.select_redraw_sources(ids)` once and
returns nil. `ids` is a whitespace-separated list of presentation activity
sources. The list may include `session-clock` for a running simulation and
`world-worker` for pending background work, alongside widget IDs such as
`tooltip`, `messages` and `remote-page`. The bundled view selects all sources.
A list can be empty. Desktop resolves it once during preparation, rejects
unknown or repeated IDs, and samples its native probes in the chosen order.
[Layer reload](#desktop-layer-order) applies source edits with the frame policies.

Older `sources()` providers return a string of widget IDs. Desktop adds
`session-clock` and `world-worker` to those lists. Running simulation remains
a timed wake input when omitted from redraw. Pending workers keep their
[Lua wake deadline](#frontend-wake-policy) through cancellation and completion,
including after a pause.
Remote pane deadlines and event-driven invalidation reach the frontend
independently. If Desktop's frame update fails, the recovery dialog supplies
its own animation.

### Frontend redraw policy

On an SDL timeout, the retained
[`hacker-elite:frontend-redraw`](../../packs/hacker-elite/src/app/frontend/redraw.lua)
view receives
`redraw(screen, animation, live, connected, remote_on_demand, inspection, task_windows, operation, save_pending, save_completed)`
and returns a boolean. The category and operation identify the
[active screen](#frontend-screen-identity). The five flags after animation
describe Desktop and are false for other screens. `remote_on_demand` identifies
an active pane that supplies its own wake delay and requests a frame when its
presentation changes. A pane with pending presentation deadlines counts as
on-demand until it has delivered or cancelled them. The default redraws Login during animation. It redraws
Desktop during animation, when its session is no longer live, when connected
without an on-demand pane, or when an inspection pane or task window is open.
Other screens redraw on every timeout the wake policy schedules.

The host samples timeout facts before updating so the frame that ends an
animation still reaches the renderer. `save_pending` reports an outstanding
autosave. After update, the host calls the policy once with `save_completed`
when it collects the worker's result. The bundled policy requests a frame for
either save fact. A replacement can skip intermediate frames while the
host continues to collect and publish saves.

On an SDL input wake, the retained
[`hacker-elite:frontend-input-redraw`](../../packs/hacker-elite/src/app/frontend/input_redraw.lua)
view receives the same `redraw` arguments before input dispatch, with
`save_completed` false. The bundled rule requests a frame during animation.
Login reload validates both redraw views before publication. If the input
view fails, the host restores animation-driven redraw for input wakes.

The first frame, window exposure, drawable size changes, renderer resets and
[input handlers](#frontend-input-routing) can still request redraw directly.
Desktop reads wake delays and drains pending redraw requests through the
[current pane's presentation interface](../../src/ui/pane_presentation.h).
Replacing the pane or ending the session drops that source. If the redraw view
fails, the host retires it, reports the failure once and restores the bundled
timeout and save redraw rules.

### Desktop cue collection

The [desktop sound order](../../packs/hacker-elite/src/app/desktop/sound_order.lua)
exports `order(gateway_layout)` and returns a whitespace-separated source list.
Include `desktop`, `tasks`, `remote-page`, `notifications`, `launcher`,
`expanded-map` and `dialler` once each. When `gateway_layout` is true, the
view can omit `expanded-map` to defer its queued cues. The bundled order
uses the list above and defers the map while the gateway layout is open.

The host resolves both orders at startup and on layer reload. Each selected
source drains in its own queue order. Commands from a retired Desktop are
never played. Invalid startup orders use the bundled order. A rejected layer
reload keeps the last accepted orders and pending cues.

### Desktop layer order

The [Desktop layers view](../../packs/hacker-elite/src/app/desktop/layers.lua)
exports `order()`. Return nil to select layers using
`visible(gateway_layout, expanded_map, remote_kind, lan_navigation, local_pane, launcher, dialler, task_windows)`.
The arguments describe active native owners and layout state. `remote_kind`
is `"none"`, `"page"` or `"simulation"`. All other arguments are booleans.
Return a whitespace-separated list of unique registered layer IDs, in
back-to-front order. Omit a layer to hide it. Desktop calls the view on the
first draw and when the inputs change, then reuses the validated list.
The default [Shift+Alt+F5](#development-reload) shortcut reloads draw
order, [overlay control stacking](#desktop-overlay-control-stacking),
shortcut policy, [request routing](#desktop-request-order),
[input routing](#desktop-early-input-order) and [frame policies](#desktop-frame-order)
together.
Desktop checks the candidate draw policy against the current layer facts
and validates all stacking phases. A successful reload reorders existing
controls immediately. A rejected candidate preserves the accepted policies,
control identities and session.

Existing views can return a string from `order()` containing every registered
layer exactly once. Desktop retains that order with the legacy visibility rules.
The default Lua view hides Compact Map under the gateway layout and selects
the remote layer for the current kind. The host checks draw target lifetime
and type, clears the renderer and restores clip and blend state. The lists
affect drawing. Pointer capture, control visibility and task-window stacking
have separate owners. If the active view fails or returns an invalid list,
Desktop reports the error and uses its recovery order and visibility rules
until a successful reload or the end of the session.

### Desktop frame order

At entry and layer reload, the
[Desktop frame selector](../../packs/hacker-elite/src/app/desktop/frame_policies.lua)
exports `select() -> nil` and calls `host.bind(frame, presentation, services)`
once with qualified view IDs from its pack or a direct dependency. The default
binds [frame](../../packs/hacker-elite/src/app/desktop/frame.lua),
[presentation](../../packs/hacker-elite/src/app/desktop/update.lua) and
[services](../../packs/hacker-elite/src/app/desktop/services.lua). Existing
replacements of these views still work. Desktop retains one instance per role
and calls the frame view's `update()` once per active frame. The default services
`presentation_timers` and the checked `update_world` before calling
`update_presentation` and `service_desktop`. Each operation uses the
same monotonic frame tick, may run once, and returns whether Desktop is
still live. The previous `lan_radio_timers` name aliases
`presentation_timers` and shares its once-per-frame limit. The view returns
`"updated"` or `"retired"`. A live frame must request world work once,
including a poll when a worker holds the clock.

`presentation_timers` delivers elapsed deadlines to the active remote
pane. A pane owns its [deadline queue](../../src/engine/presentation_deadlines.h).
The engine delivers overdue entries once in registration order using the
wrapping monotonic clock. A deadline exactly equal to the current tick stays
queued. The pane supplies a wake delay to the frontend and requests a redraw
after delivery. Pending deadlines leave independent animation, input and game
clock wakes available. Lua selects delays and handles the callback.
Replacing the pane retires its queue.

The native world owner still prepares, accepts and rejects candidates,
publishes terminal results and holds the session clock during a pending
job. The SDL loop remains available for rendering and input. A failed
frame view discards pending work, releases the worker hold, stops
session-clock advancement and reports a generic view error. During that
condition, native dialog updates keep the error and exit path usable.

[Layer reload](#desktop-layer-order) prepares frame sequencing, activity,
presentation, remote presentation priority and services together. Desktop
probes one live frame on disposable Lua instances with inert operations. It
checks the result, duplicate frame and service operations, and the required
world operation. Presentation probes read the current layout and form facts.
The next frame uses fresh instances. An accepted or rejected reload preserves
the pending world job and its clock hold.

Desktop collects committed sounds from its own queues and tasks, then drains
[the current remote pane](../../src/ui/pane_presentation.h). Notifications,
software, the expanded map and the dialler follow in that order. A pane hands
off each command once. Retiring the pane discards commands it still owns.
A parked pane cannot publish while inactive.

### World-update presentation

For a nonterminal world proposal with a refresh, cue, or forced disconnect,
the [presentation policy](../../packs/hacker-elite/src/app/world_update_presentation.lua)
receives
`handle(refresh, cues, memory, disconnect, memory_open, files_changed)`.
Call `host.prepare_refresh()` and `host.prepare_cues()` once for each respective
offer. The policy can choose their order.

Return `disconnect` for a forced disconnect. That route prepares its own
affected panes. For other updates, `remote` publishes without a Memory
preflight. During a dispatch with Memory open, `memory-and-remote` also
prepares Memory against the candidate. The bundled policy selects it when
gateway files changed. The third argument still supplies the combined
bundled condition to older views. A deferred Memory pane picks up the
committed files when it next updates, receives a file-target action, or
reopens.

The host validates the selected route and publishes only after the requested
preflights succeed. Rejection keeps the live world and panes and discards
staged audio.

### Desktop world refresh

Before Desktop commits a candidate, the selected
[world refresh view](../../packs/hacker-elite/src/app/desktop/world_refresh.lua)
receives this call.

```lua
handle(notifications, finance, status, current_account, financial_state, uplink, neuromancer,
       pane, account_changed, financial_changed, uplink_changed, neuromancer_changed)
```

The first seven arguments retain the earlier contract. The first three
identify available preflights. The following four are changes scoped to the
active Finance or Status pane. The added `pane` identifies `"finance"`,
`"status"`, or neither (empty string). The last four flags describe changed
world facts independent of the active pane.

The bundled policy uses the pane and individual change flags to select its
preview. Call `prepare_notifications()` once when offered. Use
`prepare_finance()` or `prepare_status()` to preview changes to the open
pane. Return `"prepared"` after handling every available preflight.

A replacement can leave Finance pending and return `"finance-poll"`, or
leave Status pending and return `"status-reopen"`. Finance then reads the
committed world on its next running poll. Status keeps its entry snapshot
until reopened in either case.

A failed, duplicate or omitted required preflight rejects the candidate
and discards temporary presentation work. The host owns the world commit
and installs the prepared notification rows with it.

### Remote world refresh

The selected [remote refresh view](../../packs/hacker-elite/src/app/remote_world_refresh.lua)
receives `handle(personal_mail, remote_view)`. The booleans
identify the offered refresh for the open page. Personal mail is offered for
a delivery batch, and other supported pages are offered during world dispatch.
Return `personal-mail` or `remote-view` for the offered refresh. File Server,
computer logs and bank statements use `remote-view`. Desktop commits directly
when no refresh is offered.

The view is queried before the live world commits. An incompatible result
discards the candidate and keeps the previous controls. C++ checks the
session and page, prepares the selected refresh and commits the world with
the view changes. A required replacement takes precedence over refreshing
the previous page.

The [remote replacement policy](../../packs/hacker-elite/src/app/remote_world_replacement.lua)
receives `handle(site, closed, revoked, had_principal)` when dispatch closes
the current site or the update revokes authentication. Custom views using
`handle(transition, site)` need to adopt these arguments. The site key is empty
when the connection has no recognized computer page. The bundled view gives
`service.notice` priority when a site closes. For revoked authentication it
selects `company.userid` or `files.userid` for a previously signed-in player.
It selects `challenges` for a mainframe, which uses the
[challenge selector](software.md#high-security-challenge-view).
A view can choose `mainframe.challenges` directly or return an empty string
when the update needs no replacement.

The host validates that the operation is available for the proposed world
and that the update cannot retain invalid controls. It prepares the selected
page before accepting the world candidate. Failure preserves the live world,
access and previous controls.

### World-update audio

The selected [world-update audio view](../../packs/hacker-elite/src/app/world_update_audio.lua)
receives `handle(completed_missions, lan_alarm)` for a nonterminal world
candidate with either outcome. It stages cues with
`host.play(wav, gain_percent)` and returns an empty string. Pass a WAV path
relative to `sounds/` and an integer gain from 0 through 100. The bundled
view stages one success cue per completed mission, followed by the siren if the
LAN alarm fired. Both use quarter gain. HUD arrival cues follow the published
world cues.

C++ validates WAV paths and gains, enforces the staged and pending queue
limits, and reserves capacity before committing. A rejected script or world
candidate discards its staged cues. Sample decoding and playback remain
native and best effort.

### Desktop presentation update

A Desktop retains the selected
[`hacker-elite:desktop-update`](../../packs/hacker-elite/src/app/desktop/update.lua)
view. After the default frame has serviced world work, Desktop calls
`update(running, expanded, layout, remote_first)` and expects `"updated"`.
All operations use the current frame's monotonic tick. The arguments
describe the current game speed, open map or layout, and whether the remote
page is updated ahead of the retained LAN view.

The selected
[remote presentation view](../../packs/hacker-elite/src/app/desktop/remote_presentation.lua)
provides the fourth argument by returning a boolean from
`remote_first(kind)`. The kind identifies the active remote page. File Server
reports `file-server` through the shared remote host. Other values include
`remote-view` and `public-service`. Empty means no page. Desktop reuses the
priority while the kind stays the same. On failure Desktop retires the
priority policy and passes `false` to the update view.

The view updates the HUD, the open map and the launcher before scheduling the
active local form. `hud()` runs the checked plan from the selected
[HUD update view](../../packs/hacker-elite/src/app/desktop/hud_update.lua).
Its `order(running)` can include `toolbar`, `header` and at most one
notification operation. `notification-motion` advances existing icon
animations. `notifications` also refreshes the inbox and assignment snapshot
when its facts change. The bundled view refreshes the snapshot while the game
runs and advances motion alone while paused. Desktop validates both plans
before startup or a layer reload and retains the accepted callbacks for
each frame.

`active_local_form()` returns `finance`, `inspection`,
`connection-analysis`, `notification`, `composer`, `memory`, `registered`
or an empty string. `local_form_operation()` returns the active form's
registered operation ID. `local_form_snapshot()` returns its snapshot ID, such
as `mail-draft`. Both return an empty string when no form is active. The
snapshot ID is also empty for forms composed without a snapshot.
`update_local_form()` refreshes the active form, including its timers and
registered controls. Native code guards the form's lifetime.

The [local form refresh policy](../../packs/hacker-elite/src/app/desktop/local_form_refresh.lua)
receives `phase(kind, operation, snapshot)` when a form opens or reloads.
It returns `before-layout`, `after-layout`, `after-layout-running`,
`after-remote`, or an empty string to defer automatic updates. The default
desktop update view reads the accepted placement through
`local_form_update_phase()`. A pack can replace the refresh policy for
one form without replacing the desktop frame. An invalid phase rejects the
candidate form before it replaces the open pane.

The default refreshes Finance and inspection before `gateway_layout`, and
Connection Analysis, notification readers, Compose and Memory after it.
Then it updates `links`, `public_form`, `remote`, `lan`, and `bank_account`,
with LAN and remote ordered by `remote_first`. Registered forms run last.
Finance, Memory, Links and bank account refreshes wait while the game is
paused. Other presentation timers keep using the frame clock.

Reading any local form fact or calling `update_local_form()`
gives the replacement responsibility for scheduling registered forms in that
pass. Desktop refreshes registered forms after a replacement that uses none of
these operations. The `finance`, `inspection` (including the gateway layout and
Connection Analysis), `notification_pane`, `composer` and `memory` operations
remain available.

After presentation, Desktop calls `update()` on a separate retained
[`hacker-elite:desktop-services`](../../packs/hacker-elite/src/app/desktop/services.lua)
view. This lets a presentation-only replacement keep the standard service
order. The default consumes actions, handles Revelation releases and errors,
advances dialler and gateway forms, and prepares task views. It runs
[deferred campaign work](tasks.md#campaign-task-routing) and the checked task
tick, then refreshes task views, dialogs
and tooltips. It uses the same frame tick for presentation timers and the
existing task clock for CPU work. Services may run once each per frame. They
return false on retirement and perform no work on a retired Desktop. The
view returns `"updated"` for a live frame or `"retired"` after retirement.

Each service uses its existing publication rules. A later failure keeps
earlier accepted effects. Both views contribute only to presentation selection.
A runtime failure retires the affected instance and reports one generic view error.

### Desktop task view services

The [task view services policy](../../packs/hacker-elite/src/app/desktop/task_view_services.lua)
supplies `order()` when Desktop opens and during **Shift+Alt+F5** layer reload.
Return each phase in the module once.
The selected sequence is used after input and by both task view passes around
the frame's task tick. An invalid startup order is reported once and uses the
recovery sequence. A reload with an invalid order retains the accepted order
and live task windows.

Routine task windows report their own service phase. Desktop supplies the
current frame time and modal state and removes inactive windows after that
phase. A window's service phase is independent of its stacking position.

The default services gateway devices and other task windows before the CPU
panel. This lets the CPU rows reflect any tasks retired during the same pass.
The stacking phase runs afterward. C++ stops the pass when Desktop retires
and keeps modal controls above the task windows.

#### File-tool service assignment

The [file-tool services view](../../packs/hacker-elite/src/ui/tasks/file_tool_services.lua)
supplies `compose(capability)` when a file-tool window opens or reloads.
Call `host.services(input, frame)` once and return `"services"`. Use
`file-tool` or `ip-lookup` for editable task input and a routine window
phase from the active Desktop order for frame updates. The bundled view
chooses `file-tool` and `file-tools`.

Call `host.prepare_input(phase)` at most once to select a task-window phase
from the [input preparation order](#desktop-early-input-order). Providers
that omit this call use `file-tools`.

Desktop delivers input in the chosen slot's order and applies the modal guard
during frame updates. If a reload proposes an unavailable slot or phase, the
window keeps its current services and draft.

#### Progress panel service assignment

The [progress panel services view](../../packs/hacker-elite/src/ui/tasks/progress_panel_services.lua)
supplies `select(kind) -> nil` when a Decypher, LAN tool, or disabler panel opens
or reloads. Call `host.services(frame, preparation)` once. Use a routine window
phase from the active Desktop order and a task-window input preparation phase,
or an empty string to omit early preparation. Decypher uses `decypher` and
`decypher-panels`. LAN and disabler panels use `progress-tools` without early
preparation. The selected phases publish with the layout after validation.

#### CPU panel service

The [CPU service view](../../packs/hacker-elite/src/app/desktop/cpu_service.lua)
supplies `order(request, attachment_pending)`. The request is `none`, `show`,
`increase` or `decrease` after admission by the [HUD CPU](#hud-cpu).
The second argument reports a pending attachment. Return a whitespace-separated
list of unique steps. Desktop validates and caches a plan for every input
pair at opening and during CPU HUD reload. At opening, an invalid plan reports
a diagnostic and refreshes rows. During reload, an invalid plan rejects the
candidate before replacing the controls or their service plan.

| Step | Effect |
| --- | --- |
| `show`, `increase`, `decrease` | Reopen the task window or change the task's priority. A plan may use at most one of these steps, and only when a click supplies a live task. |
| `request` | Compatibility spelling that applies the operation named by the admitted click. |
| `sync` | Refresh CPU rows from the live task snapshot. |
| `attach` | Offer the pending attachment to the [lifecycle policy](#desktop-task-view-attachment) and present the selected tasks if admitted. |
| `sync-after-presentation` | Refresh rows if this pass delivered a reopen or admitted an attachment. |

The bundled view changes priority before syncing rows, then attaches windows
before handling a reopen. It refreshes rows again after presentation.
Omitting `attach` leaves the request pending. An omitted CPU click is consumed
without taking effect. Task handles and mutations remain checked by the host.

### Desktop error notice order

The selected
[`hacker-elite:desktop-error-notices`](../../packs/hacker-elite/src/app/desktop/error_notices.lua)
view supplies `order()` when Desktop opens. Return each of the following
operations once, separated by whitespace. The bundled list is
`save clock task-diagnostic file console view mail task`.
An invalid list is reported once and uses that recovery order.

When there are pending notices and no modal, the retained
[selection view](../../packs/hacker-elite/src/app/desktop/error_notice_selection.lua)
receives `select(first, ...)`. Each pending kind is a separate string
argument in the prepared order. Return one of those kinds or an empty
string to defer this pass. The bundled selector returns the first kind.
An invalid result or script failure retires the selector and uses the first
pending kind in the prepared order, including on that pass.

Desktop publishes one notice per pass and consumes it after publication.
Save failures retain the first pending reference. Clock failures are reported
once per Desktop.

The selected [notice text view](../../packs/hacker-elite/src/app/desktop/error_notice_text.lua)
receives `handle(kind, reference)`. The kind uses the order vocabulary or
`dialler` for a dialler failure. The reference is the public diagnostic
string or empty. Its `open` and `compose` exports return empty strings.
Call `host.notice(title_key, body_key)` once with authorized catalog keys and
return `"notice"`. The default selects distinct save and
clock guidance and generic text for the other kinds. Desktop keeps the
reference on the modal. A rejected replacement uses the generic catalog text.

[Desktop layer reload](#desktop-layer-order) replaces the notice order,
selector and text source together. The candidate order and selector must
validate before publication. Text recipes are checked when their notice
opens. Pending notices and diagnostic references survive accepted and
rejected reloads.

### Desktop action failures

When Desktop cannot prepare an action, the
[action failure view](../../packs/hacker-elite/src/app/desktop/action_failure.lua)
receives `handle(kind, bank_available, service_available)`. Kinds are
`desktop`, `bank`, `password`, `public-service`, and `navigation`.
Call `host.notice(destination, title_key, body_key)` once with authorized
catalog keys and return `nil`. The `desktop` destination is always
available. The `bank` and `public-service` destinations require their
corresponding live owner. The bundled policy sends bank and public-service
failures to their active page when available and the rest to Desktop.

C++ retains the current page and connection after a recoverable action
failure. On a fatal navigation failure, C++ stops navigation, retires the
dialler and offers only the Desktop destination. Invalid selection or
rendering falls back to the generic Desktop error dialog.

### Desktop navigation notices

The [navigation notice view](../../packs/hacker-elite/src/app/desktop/navigation_notice.lua)
receives `handle(outcome, context, operation)` when a navigation request
is denied or its destination is unavailable. Outcomes are
`destination-unavailable`, `bank-page-unavailable`, `remote-denied`, and
`remote-unavailable`. The context is a remote site ID for remote requests
or `bank`, `public-service`, `finance`, `map`, or `saved-link` for
other requests. The operation is the attempted remote operation ID or empty.

Call `host.notice(title_key, body_key)` once with authorized catalog keys
and return `"notice"`. The `open` and `compose` exports return empty
strings. The host retains the current page, connection, and notice owner.
A rejected selection or rendering failure uses the generic action error.

### Task failure notices

Desktop queues the first pending task diagnostic after the task registry
retires the failing payload. When the notice order selects the task
diagnostic, the selected
[`task-failure-notice`](../../packs/hacker-elite/src/ui/tasks/failure_notice.lua)
view receives `handle(code, reference)`. It receives the engine diagnostic
code and public reference as strings. Its `open` and `compose` exports return
empty strings. Call `host.notice(title_key, body_key)`
once with authorized catalog keys and return `"notice"`. The bundled view
chooses Log Deleter guidance for `log-deleter.` codes and action-failure
guidance otherwise. Desktop owns the modal and its diagnostic reference.
A rejected task view reports a presentation error and lets the Desktop
notice text view select the message with the same reference.

### Desktop task view attachment

The retained
[attachment policy](../../packs/hacker-elite/src/app/desktop/task_view_attachment.lua)
receives `attach(kind, handoff, operation)` after the remote page and its
controls are published. The kind matches the page kinds used for remote
presentation. A remote view supplies its operation ID or `menu`, and the
other kinds supply an empty operation. Handoffs are `navigation`,
`connection`, `authentication`, `account-opening`, `reload`, `world`,
`lan-resume`, `disconnect`, and `failed-connection` for a published dial
failure screen.

Return `attach` to request attachment on the next CPU service pass, `clear`
to cancel a pending attachment, or `keep` to preserve it. The default leaves
new computer and challenge connections quiet, then attaches on sign-in
handoffs and on entry to menus, records, and selected forms. Existing
windows keep their controls. A rejected page never invokes the policy.
A failed page policy is reported once and leaves pending work intact.

The retained
[lifecycle policy](../../packs/hacker-elite/src/app/desktop/task_attachment_lifecycle.lua)
supplies `desktop-task-attachment-lifecycle`. Its `admit(phase, count)`
returns a boolean. The `entry` and `reveal` phases offer a request and pass a
count of zero. During `service`, Desktop
offers only pending work and supplies the live task count. Returning false
during service leaves the request pending. The bundled policy admits all
three phases. If the lifecycle view fails, Desktop reports the error and
admits the work through its recovery path.

For each admitted pass, the
[attachment selection](../../packs/hacker-elite/src/app/desktop/task_attachment_selection.lua)
receives `select(count) -> nil` over the captured live-task list.
`host.task_kind(index)` returns the selected window role or an empty
string. `host.task_visible(index)` reports whether a presenter is attached.
Call `host.attach_task(index)` for each desired task in presentation order.
Indices are one-based in the same order as the CPU snapshot. The base view
selects all tasks with a window role in that order, including open windows
whose route may request a raise.

Desktop validates the whole list before invoking any presenter. Duplicate
indices, tasks without a window role, and invalid indices reject the pass.
Each admitted pass is consumed once. A later page request can retry, and CPU
reopen remains independent. Window reload uses the accepted layout owner
and does not run another attachment pass.

The bundled **Shift+Alt+F5** shortcut reloads all three attachment policies
with Desktop layers. Desktop checks their exports before publication. A
successful reload keeps pending attachment work for the next service pass.
Existing windows keep their controls and registered roles. A rejected reload
keeps the previous policies and pending work.

### Desktop task startup

After Desktop prepares a new task's window and CPU row, it asks GameSession
to apply the selected [startup policy](tasks.md#task-startup). If presentation
or startup fails, Desktop discards candidate controls and launch cues.
GameSession retires the candidate and restores the previous live selection
in the same task registry. Desktop then refreshes the CPU rows. CPU reopen
and page attachment keep the task's existing startup state.

### Desktop task-window routing

For a live task with a native window kind, the selected
[`task-window-role`](../../packs/hacker-elite/src/ui/tasks/window_role.lua)
view receives `resolve(native_kind)`. It returns a role of up to 64 ASCII
letters, digits, dots, underscores or hyphens. An empty role keeps the task
in the CPU list without a window. The default uses the native kind as the
role. An open window keeps its role through attachment, CPU reopen and layout
reload. The role selects presentation and grants no native operations.

The [presenter policy](../../packs/hacker-elite/src/ui/tasks/window_presenter.lua)
receives `select(title, phase, visible, kind)` with the native kind from the
[task registry](../../src/game/task_registry.cpp).
Tasks without a window kind remain available in the CPU list. The phase is
`launch`, `reopen` from the CPU panel, or `attach` after a page publication.
Return a compatible native presenter ID or an empty string to leave the
window alone. The default policy selects `file-tool` for file and log tools
and `canvas-task` for Agent Directory, the two trackers, IP Lookup or Probe,
Motion Sensor and Gateway Nuke. The canvas presenter supplies the live task's
checked data and commands. Returning a task kind continues to resolve the
corresponding shared presenter. Existing `gateway-device` bindings also use
the canvas presenter for Motion Sensor and Gateway Nuke.

The selected native adapter checks the live task before Desktop requests a
layout or touches a window. Each adapter owns the check for the task data it
can render. A rejected launch rolls back the candidate task. A rejected
reopen or attachment keeps the task in the CPU list and preserves its
existing window.

The [presenter binding](../../packs/hacker-elite/src/ui/tasks/window_presenter_binding.lua)
receives `resolve(kind, requested, phase, visible)` after a presenter has been
selected. It issues one `host.command(adapter, capability)` and returns
`nil`. The bundled binding resolves task-kind and older Gateway device
aliases to shared adapters. If a replacement binding returns an unknown
adapter name, the [compatibility view](../../packs/hacker-elite/src/ui/tasks/window_presenter_compatibility.lua)
normalizes the older canvas aliases before the native adapter checks the task.
The binding's capability stays the same.
The [file-tool registration](../../packs/hacker-elite/src/ui/tasks/file_tool_registration.lua)
supplies the tool kinds shared by presenter selection, layout lookup and
foreground routing. File tools use their task-specific routing capabilities.
Gateway devices use `gateway.device` and pass their specific native kind separately.
Replacements can choose a different capability in pack ID format. A window
keeps its accepted capability for focus,
close and stacking. Reopening or attaching with a different capability
rejects the request and keeps the live window.

The bundled **Shift+Alt+F5** shortcut reloads presenter selection, adapter
binding, and roles with Desktop layers. Desktop checks their exports before
publication. A rejected reload keeps the accepted policies. The role policy
applies when creating a window. Live windows keep their registered roles,
capabilities, and controls.

Desktop asks the [game entry](#game-entry) for `open("desktop.task-window")`
when it has a live task with a supported presenter. The route takes no data
source or parent menu. An empty entry result delegates to the selected
[`hacker-elite:task-window-routing`](../../packs/hacker-elite/src/ui/tasks/window_routing.lua)
view, so existing entry replacements can keep their other routes.

For an eligible task without a window, `host.registered_view()` asks the
selected [registration view](../../packs/hacker-elite/src/ui/tasks/window_registration.lua)
to `resolve(role)`. This lets tasks that share a native presenter resolve
different layouts. Return the qualified
layout view ID, or an empty string to leave the task without a window.
The default router uses the registration result for its show command.
A replacement can change registration independently or issue a show command
with an explicit compatible target. F5 continues to reload the opened
window's chosen view.

Every task window route receives
`handle(capability, phase, visible, following, running, role)` and returns
`capability`. The last argument is the selected window role, independent
of the window's accepted capability. Existing routers can continue to use
only the leading arguments. `visible` indicates that the task already has
a presentation. Return without a command to leave it as is.

Software invokes `launch`. The CPU panel and automatic attachment invoke
`reopen`. Only automatic attachment offers `host.attaching()`, which returns
true. Selection controls invoke `focus`, and window dismissal invokes
`close`. Window actions and a CPU reopen of a visible window use that window's
accepted selection. A successful F5 reload changes the selection for the
reloaded window while other tasks stay open. Voice Analyser title focus enables
pointer following when the accepted command selects the task. Raising or
reopening the window preserves its follow state.

For `foreground`, `following` reports a pointer-follow request and `running`
reports an unpaused session. Both flags are false in other phases.
`host.window_in_front()` is available during `foreground` and returns whether
the selected task window is frontmost. Desktop evaluates the policy when the
selected task, front window, or either flag changes. The bundled
router skips a raise when the selected task is already in front.
A [layer reload](#desktop-layer-order) validates the candidate against the
selected live task and applies it on the next task service pass. Rejected
reloads retain the accepted rule and window order. C++ uses the task stack
for drawing and control order and keeps modals above it.

| Command | Preconditions and effect |
| --- | --- |
| `host.command("show", target)` | Requires a task without a window and a qualified view target compatible with the task's presenter. |
| `host.command("raise", "")` | Accepts `focus`, `reopen` or `foreground` for an existing window. Raises it without changing the selected task. |
| `host.command("lower", "")` | Accepts `foreground` for an existing window. Moves it behind the other task windows without changing selection. |
| `host.command("select", "")` | Accepts `focus` or `reopen` for an existing window and selects its task. |
| `host.command("select-and-raise", "")` | Accepts `focus` or `reopen` for an existing window. Selects its task and raises the window. |
| `host.command("close", "")` | Accepts a `close` request for the current window and retires its task and controls. |

Replacement routers that returned `show` with an empty Gateway target must
supply a qualified view for each device kind. The capability describes the
admitted task and grants no additional gameplay actions. A rejected launch
removes the candidate task and its controls, preserves the previous selection,
and discards its staged sound. Rejected focus, close and reopen requests keep
the live task and controls.

### Software launcher

The bundled toolbar requests the registered
[hacker-elite:software-launcher](../../packs/hacker-elite/src/ui/widgets/software_launcher.lua)
with the `installed-software` snapshot.
The [desktop route](#desktop-pane-routing) toggles it independently of local panes.
Return a nonempty state from `open()`. Use `compose(state, count)` to prepare
the first menu and return `"menu"`. Each invocation sees the current
[file array](files.md#gateway-file-bank-contract), including holes. For indices
1 through `count`, `host.file_type(i)` returns −1 for an empty entry. Read
`host.category(i)`, `host.title(i)` and `host.version(i)` only for live entries.

| Operation | Contract |
| --- | --- |
| `host.menu(level)` | Replace one column and remove its descendants. Levels 1–4 require a nonempty parent except at the root. Emit up to 256 rows. Leave a submenu empty to remove it. |
| `host.row(id, label, tip, x, y, w, h, targetY, ms, hover, release, pressable, opacity)` | Use a unique control ID and qualified catalog keys. Empty tip disables the tooltip. Height is 1–64. The row slides vertically from y to targetY over 0–2147483647 ms. Empty hover keeps normal pointer feedback. Empty release does nothing. The last argument is the idle text alpha byte. |
| `host.rounded_version(i)` | Read the native one-decimal selection version for file slot `i`. |
| `host.item_with_launch(i, candidate, fallback, suffix, inset, suffixWidth)` | Bind file slot `i` to the next row's display and bind its launch to `candidate`. The candidate must be a live program with the same title and the rounded version. Pass zero for a row with no launch candidate. Leave the row label empty. The fallback key offers a label to the Lua source policy. The suffix key receives numeric `version`. |
| `host.item(i, fallback, suffix, inset, suffixWidth)` | Existing views can use this form to resolve the launch copy through the shared Lua inventory. |
| `host.size(level)`, `host.selected(level)` | Read the published row count and retained ID, or zero and an empty string for an absent column. |
| `host.retain(level, id, highlight, delay, action)` | Retain an existing row in an unchanged column. Brighten its text and optionally highlight its background. Empty ID clears focus. A nonempty action schedules one callback after the delay in UI milliseconds. Pause defers delivery. Replacing the focus or column cancels it. |
| `host.play(sample, percent)` | Stage a WAV below `sounds/` at 0–100 percent gain. Menu sounds publish with the controls. Launch sounds publish with a successful task. |
| `host.row_installed()` | Check that the current row's bound file ID, type, title and version are still present. Returns false without a program row. |
| `host.request_launch()` | Request the program bound to the released row and return `"close"`. The host attempts launch after the menu result validates. |
| `host.launch(titleKey, bodyKey)` | Existing views can request launch and supply the unavailable notice keys in advance. |

The [label source view](../../packs/hacker-elite/src/ui/widgets/software_label_source.lua)
receives `select(title, has_market_label, has_view_label)` while preparing
program rows. Return `market` for the selected catalogue name, `view` for
the offered fallback key, or `file` for the saved title. The bundled rule
tries them in that order. Returning an unavailable source rejects the
candidate menu. Labels stay separate from the canonical title, rounded
version and file ID used for launch.

`handle(state, count, action, id, x, y, width, title, version, current)` receives
the row's live bounds, canonical title and rounded selection version.
`current` checks the [retained pointer name](../evidence/launcher-input.md).
A blank left release sends `outside` with no row. Return `"menu"` to keep
the overlay or `"close"` to dismiss it. A failed call preserves the previous
controls, drops new cues and stops further actions until the next toggle.
The [replacement](../../tests/fixtures/view-packs/quick-launch/src/ui/widgets/launcher.lua)
launches a utility directly without category or version submenus. The bundled
inventory keeps the displayed copy when its version is exact. Otherwise it
binds the first exact match for the title and rounded version in file-bank
order, or leaves the row without a launch candidate. The bundled view checks
the bound file before staging launch cues and closes
silently if the file is gone. The session validates the file again before
consulting the [software launch rule](software.md#installed-software-launch-rule).

The [legacy launch view](../../packs/hacker-elite/src/ui/widgets/legacy_software_launch.lua)
receives `select(count, displayed_index, rounded_version)` and returns a
checked candidate index or zero. It shares the bundled inventory's lookup and
keeps its index for one menu composition. With no match, the legacy row retains
the displayed file identity and the rounded version for the launch check.

If a requested launch returns unavailable, the selected view receives
`launch_feedback("unavailable", title, version) -> nil`. It can call
`host.notice(titleKey, bodyKey)` once or return silently. The body receives
`program` and `version` as named arguments. A checked launch failure uses
the menu's error path. Launch cues publish only when the task starts.

During [development reload](#development-reload), the root composition can
call `host.restore_path(keep)` once. The bundled view passes true. A view
can pass false to open at the root and drop submenu focus and timers. Earlier
views that omit the call keep the open path.

When retaining the path, the candidate rebuilds it at its settled positions
through the new view's hover and timer actions. Keep category IDs stable.
Program rows match by bound file identity, canonical title and rounded
selection version. A repeated row for the same file prefers the original
control ID.
Publication retains the highlighted row and elapsed dwell time. Reconstruction
drops its cues and cannot launch a task. An edit that cannot rebuild the open
path leaves the accepted menu and provider in place.

### HUD toolbar

The `hud.toolbar` route selects [hacker-elite:hud-toolbar](../../packs/hacker-elite/src/ui/widgets/hud_toolbar.lua)
with the `form` observation. Desktop calls `open()` once, then calls
`compose(state, height, part)` for `base` and each selected section.
Return `"form"` for each composition. The base needs at least one control.
The [upgrade selector](../../packs/hacker-elite/src/ui/widgets/hud_toolbar_upgrades.lua)
runs `handle() -> "selected"` on entry, when a purchase changes the owned
upgrades, on toolbar reload, and when a replacement gateway is published
within a live Desktop. It can query `host.owns_upgrade(id)` and
request each section once with `host.show_part(part, upgrade_id)`. It reads
the accepted upgrade IDs through `host.analysis_upgrade()` and `host.lan_upgrade()`.
A selector can request up to 16 sections. Use distinct names of 1–64
lowercase ASCII letters, digits or hyphens. `base` is reserved.
The host checks ownership of the supplied upgrade. The bundled selector
requests `connection-analysis` and `lan-view` for their respective upgrades.
A replacement selector and toolbar can add a section together through the
same operations.

The [Connection Analysis requirement](../../packs/hacker-elite/src/ui/widgets/hud_analysis_upgrade.lua)
`hacker-elite:hud-analysis-upgrade` and the
[LAN View requirement](../../packs/hacker-elite/src/ui/widgets/hud_lan_upgrade.lua)
`hacker-elite:hud-lan-upgrade` each export `select() -> string`. Return a nonempty
upgrade ID of at most 127 bytes. The bundled views return
`HUD_ConnectionAnalysis` and `HUD_LANView`, respectively. Desktop uses each
accepted requirement for toolbar visibility and live requests. LAN page
preparation also checks the accepted requirement against the connection
candidate's installed upgrades. A toolbar reload publishes both requirements
with the replacement controls.

Desktop composes selected sections when needed. On purchase it prepares
new controls against the proposed ownership before publishing the purchase.
A rejected policy or layout preserves the previous controls and world.
Unchanged sections keep their controls and animation. New sections attach in
request order with their slide clocks starting on attachment.

Use `host.image`, `host.image_label` and `host.slide` for ordinary toolbar sections. On
`lan-view`, use one stationary `host.text` button with an action. Desktop
draws it above the remote page and applies the pursuit highlight while
the button is idle.
The default header and toolbar share the [HUD icon helper](../../packs/hacker-elite/src/ui/widgets/hud_icon.lua).
Call `host.toggle_when(pane)` after an image to show its pressed texture
while selected and its normal texture while physically pressed.

`handle(state, action, analysis_installed, selected, lan_view_installed)`
receives the routed action, the attached upgrade flags and the last
acknowledged pane. Use `host.command("toggle-lan", "")` to request LAN
View without changing the local pane. Desktop checks upgrade ownership
and the current LAN before toggling.
For pane navigation, issue `host.command("navigate", destination)`.
Return the same state with either command, or omit the command to ignore
input. Use `none` to close the local pane.

In an ordinary section, `host.toggle_when(form_id)`
binds an image to a [registered form](#independently-registered-desktop-forms)
in the selected toolbar provider's pack or a declared direct dependency.
Use `host.bind_form(form_id)` to allow navigation without a selected image,
as with the independent Software launcher. Use the qualified view ID as
the destination of `navigate`. A destination requires at least one of its
binding sections to be attached. Publishing a replacement gateway clears
pending requests and retires a selected pane if its last selectable binding
is removed. Desktop reports the qualified
ID as `selected` after successfully preparing the form.
The [replacement](../../tests/fixtures/view-packs/compact-toolbar/src/ui/widgets/hud_toolbar.lua)
uses a single shortcut to switch from Finance to Connection Analysis.

[Development reload](#development-reload) prepares the base and newly
selected sections together. It preserves the selected pane and places retained
parts at their previous control layers. Replaced controls appear at their
settled positions.
A candidate toolbar must still bind the currently selected pack form.
A pane keeps its accepted form source across toolbar reloads.

### Quicksave widget

The `quicksaves` operation selects [hacker-elite:quicksaves](../../packs/hacker-elite/src/ui/widgets/quicksaves.lua)
with the `slots` collection and `form` observation. Desktop, live endings
and the saved report share this view. Connection Lost has no recovery slots.

- `compose(state, "", true, count, false, false, recovery)` receives a fixed
  snapshot. Rows are one-based. `host.number(i, "present")` is 0 or 1.
  A present slot with `date` equal to zero has an unreadable header.
  Otherwise `date` is the game time. Read its long or short label with
  `host.cell(i, "game_date_long")` or `host.cell(i, "game_date_short")`.
  `game_date` remains an alias for the long label. `year`, `month` and `day`
  give the UTC file date.
- `handle(state, action, recovery)` can issue `host.command("select", index)`
  with a one-based decimal string. The host checks the index and requires
  a readable header for [recovery](sessions.md#quicksaves). The default
  recovery view leaves the footer empty until a header is readable.
- The default footer occupies (892, 736), 83 × 15. Terminal pages reserve
  the `recovery_quicksave ` control prefix. F5 prepares the page and widget
  together using the captured headers. The live ending policy can mount
  or remove the widget as part of that replacement. Failure preserves the
  current form and controls. See the [replacement fixture](../../tests/fixtures/view-packs/moved-slots/src/ui/widgets/quicksaves.lua).

The [quicksave date view](../../packs/hacker-elite/src/ui/widgets/quicksave_date.lua)
serves both slot captions and dialogs. Its
`compose(style, year, month, day, hour, minute, second) -> nil` receives
`short` or `long` and the numeric game date. Call
`host.date_text(key, month_key)` once. An empty month key supplies
`month` as a number. A catalog month key supplies its text as
`month_name` and includes `second`. Both forms supply `year`, `day`, `hour`
and `minute`. Keys resolve through the selected date view's dependencies.

On the desktop, [Ctrl+Shift+Alt+F5](#development-reload) replaces the widget
using the displayed slot headers and keeps its control layer. Later header
refreshes use the accepted view. Reload is available with the widget hidden by
Lua. A successful reload discards a mouse release held over a retired slot.

Return the current state from both desktop dialog events.

| Event | Allowed response |
| --- | --- |
| `handle(state, "selected", false, present, dated)` | The host rereads the slot on click. Offer a dialog, do nothing or issue `host.command("save", "")` for an empty slot. |
| `handle(state, "confirmation", false, false, dated)` | Prepare an optional dismissal-only dialog from the candidate snapshot before writing. The host displays it after a successful save. |

`host.dialog_date("long")` or `host.dialog_date("short")` formats the captured
game time when the header is dated. `host.dialog_slot()` supplies the one-based
slot. Before calling `host.dialog_with_args(titleKey, bodyKey)`, add any named
arguments with `host.dialog_text_arg(part, name, value)` and
`host.dialog_integer_arg(part, name, value)`. The part is `title` or `body`.
The bundled view passes the long date as `timestamp` and the slot as `slot`
in the confirmation body. Keys resolve through the view's catalog dependencies.
Older views can use `host.dialog(titleKey, bodyKey)` for those implicit arguments.

After declaring a dialog, call `host.choice(labelKey, action)` one to four
times in display order. An empty action dismisses it. The other actions are
`save`, `load` and `delete`. Load and Delete require a present slot. Storage
rechecks the captured header before applying a choice. See the [Lua checks](../../tests/lua/ui/widgets/quicksaves_test.lua).
Desktop and terminal slot failures use the [quicksave feedback view](#quicksave-feedback).

### Standalone forms

From a terminal screen or a standalone form, issue
`host.command("open", operation)` and return the current state. The entry
registers the operation with `open(operation)` and supplies a `form`
observation. Frontend resolves the operation with the source screen's accepted
view selection, including an accepted F5 reload. Standalone destinations
receive no profile or session data.
Frontend rejects routes that request a collection, snapshot or parent.
It prepares the destination and draws its first frame before retiring the
source. An invalid destination leaves the source controls and state in place.
The `login` destination from a terminal screen or standalone form opens a
fresh Login screen. To open `login.options`, use the Login `options` request
that prepares the settings draft.

- `open()` supplies the initial state. Use
  `compose(state, "", true, 0, false, false)` to register the controls
  and return `"form"`.
- Use `host.on_hover(id, action)` once per hover target. The control must
  belong to the current form. The entry maps the action as it would a click.
  Click binding remains independent.
- `handle(state, action)` returns an empty string to ignore input, the same
  state to keep the current display and timers, or a new state to compose
  at the input time. A failed transition keeps the previous controls and clock.
  [Development reload](#development-reload) restarts at `open()`.

### Makers

The `credits` operation selects [hacker-elite:makers](../../packs/hacker-elite/src/ui/screens/makers.lua)
through the [standalone form contract](#standalone-forms). The default view
opens Login when the player exits.

See the [replacement layout](../../tests/fixtures/view-packs/afterword/src/ui/screens/afterword.lua),
[pack-only destination scenario](../../tests/lua/scenarios/standalone_forms.lua)
and [native timing](../evidence/obituary-ui.md#makers).

### Profile loading frame

The entry maps `profile.loading` to [hacker-elite:profile-loading](../../packs/hacker-elite/src/ui/screens/profile_loading.lua).
The host calls `open()` and `compose()` once per restore attempt with no arguments.
Return `"ready"` and `""` respectively. The frame receives no input, credentials
or save data. Use the [canvas operations](#view-execution) with empty actions.
The host draws the completed layout with temporary controls and presents it
before synchronous restore. View failure skips presentation and leaves the
restore request intact.

The frame has four extra operations during composition.

- `host.image_list(key)` reads one mounted `graphics/<directory>/filenames.txt`
  using a graphics-relative key. It counts valid whitespace-separated TIFF
  keys in file order, retaining duplicates. Missing or unreadable lists, lists
  over 64 KiB and lists above 256 valid entries yield zero.
- `host.image_name(index)` returns the one-based entry from that list.
- `host.random_index(count)` chooses uniformly from 1 through `count` (1–256)
  without consuming simulation randomness.
- `host.try_image(name, filter)` attempts one optional TIFF per frame and
  returns whether it loaded. Draw it with `scaled_image` using the same
  `nearest` or `linear` filter to reuse the texture. The view chooses the
  fallback. See the [replacement](../../tests/fixtures/view-packs/lobby/src/ui/screens/splash.lua)
  and [native loading evidence](../evidence/login-loading.md#loading-frame).

### Profile feedback

Route `profile.feedback` to [hacker-elite:profile-feedback](../../packs/hacker-elite/src/ui/screens/profile_feedback.lua)
with no collection. The host requests this view only after a failure.
Both calls return a qualified catalog key from the provider or a direct
dependency. The host resolves the pair for the current locale before display.

- `open(source)` selects the title for `login` or `gateway`.
- `compose(source, reason)` selects the body. Login receives profile read
  and restore failures. Gateway receives checkpoint failures. Either can
  receive session startup and staging cleanup failures. The [Lua cases](../../tests/lua/ui/screens/profile_feedback_test.lua)
  cover the reason codes for each source.

The view receives no host operations, profile fields, paths, credentials,
diagnostic references or input events. It cannot request restore or retry.
A missing route, invalid result or unusable translation displays the fixed
action error with any diagnostic reference. The host never calls another
provider after failure. A broken login feedback view disables further reads
until Login is recreated. Gateway keeps its Return and Retry controls.

#### Session opening feedback

Before requesting profile feedback for a session-opening failure, the host
calls the [session opening policy](../../packs/hacker-elite/src/app/frontend/session_opening_feedback.lua)
with `handle(source, phase, storage, record, script, cleanup)`. Sources are
`login` and `gateway`. The phase is `session`, `storage`, `resources`, `content`,
`destination`, `desktop`, or `boot`. The next three arguments are stable
storage, saved-record and script failure codes, or empty strings when absent.
`cleanup` reports a failed staging cleanup. No error message, file path,
profile field or diagnostic reference enters the VM.

Return one of the session, destination or cleanup reasons accepted by
`profile.feedback`. The bundled policy gives cleanup and unsupported saved
state priority over general storage errors and chooses a separate reason
for script limits. An absent or rejected policy uses `session_failed`.
This selection leaves the original diagnostic reference and retry candidate
with the calling screen.

### Uplink public server About

The [About form](../../packs/hacker-elite/src/ui/screens/public_server_about.lua)
serves both the first connection after New User and the live Uplink public
server. The entry maps Return and keypad Enter to `return`. The form receives
an empty address and a final `onboarding` boolean after the standard form
arguments. Only onboarding shows the control for returning to login.

`handle(page, action, running, onboarding)` can request
`host.command("open", "public-server.menu")` immediately. The default view
accepts `ok` even when paused and requires `running` for `return`. Only
onboarding can request `open` with `login`. The host checks the active
connection before publishing a live destination.

F5 keeps the original reveal start time. Onboarding compares the new
gameplay fingerprint with the startup selection and retains accepted About
edits until returning to login. Desktop keeps its own selection. Neither
path repeats the opening or dial. See [native timing and handoff](../evidence/public-server-about.md).

For the live connection, new public-server forms compose from the accepted
desktop-layer snapshot (Shift+Alt+F5). A targeted F5 reload for the destination
takes precedence. Each open form retains its composition source until it
closes or is reloaded directly.

### Uplink public server menu

The [menu](../../packs/hacker-elite/src/ui/screens/public_server_menu.lua)
shares the [About form](#uplink-public-server-about) arguments and onboarding
exit. Its two rows bind both the icon and label to one action. The form can
request `open` with `public-server.about` or `public-server.membership`.
Both actions work during movement and pause. The default menu ignores
Return, keypad Enter and Escape.

The [menu widget](../../packs/hacker-elite/src/ui/widgets/menu.lua) selects
the three icon states and starts the two rows together. With button animation
disabled, the first update places both rows at their destinations. Reentry
reuses accepted art and starts fresh movement. F5 loads the selected images
again and keeps the original movement start time.
See [timing and image lifetime](../evidence/public-server-menu.md).

### Uplink public server Membership

[Membership](../../packs/hacker-elite/src/ui/screens/public_server_membership.lua)
shows the description immediately. Cancel opens a fresh menu. Continue uses
`host.command("register", operation)` to open a registered form with the
registration editors. Only Membership can request this role. The bundled
view selects `public-server.registration`, which older views can still request
with `open`.
Both pointer actions work while paused. While running, Return or keypad Enter
requests `host.command("activate", "publicserver_continue")`. A key event can
activate one control registered by the current form. Its release callback
runs without a synthetic press and the resulting action goes through the
entry and form once. Escape does nothing.
See [native keyboard behavior](../evidence/public-server-membership.md).

All public server forms share the [public server widget](../../packs/hacker-elite/src/ui/widgets/public_server.lua).
To add another page, register its view in the manifest, map a new
`public-server.*` operation in the entry and request it with `open`.
Use a nonempty suffix and at most 128 characters total, with lowercase
ASCII letters, digits, dots and hyphens. A page cannot request a collection,
snapshot or parent. Each operation retains its own F5 selection. A failed
destination leaves the current page usable after dismissing the error.

### Agent registration

The [registration screen](../../packs/hacker-elite/src/ui/screens/agent_registration.lua)
uses the public server arguments and [editable form](#editable-forms) operations.
Declare `name`, `password` and `confirmation` exactly once. The last two require
masking. Done and the configured Return control send the same action. The
desktop editor ignores Return while paused. Pointer submission still works.

- During onboarding, `host.command("submit", "")` requests a checked draft.
  Bind feedback for `registered`, `username`, `characters`, `reserved`, `password`,
  `mismatch`, `invalid-name`, `duplicate` and `io`. See the
  [validation order and draft lifetime](../evidence/registration.md).
- On the [live server](authentication.md#returning-agent-registration) the
  default form requests `host.command("feedback", "registered")` immediately.
  Even a replacement cannot submit a draft from this connection.

The selected `hacker-elite:onboarding.draft-admission` behavior runs for
an eligible onboarding submit. Its stateless
`reject(placeholder, has_password, passwords_match) -> string` export takes
three booleans after the host applies the draft's grapheme and byte limits.
It can call `name_contains_any(bytes: string) -> boolean` and
`name_is(candidate: string) -> boolean` to test the bounded name. Both
comparisons are bytewise. Return a form feedback ID to reject the draft or an
empty string to proceed to the checked password and profile-directory
preflight. No entered field value is passed to the rule or view. The host
rejects a rule that accepts empty or mismatched passwords.

Successful F5 keeps the name and focus by role, clears both password fields
and drops queued actions. A rejected candidate leaves the original editors
and their contents in place.

### Public-server onboarding transitions

The selected [`hacker-elite:public-onboarding`](../../packs/hacker-elite/src/app/public_onboarding.lua)
view receives `handle(event, pending, modal, checkpoint)`. The flags describe
a pending registration draft, a visible modal and a published gateway
checkpoint. The host keeps credentials, form targets and gateway data in
the captured request.

| Event | Checked operation |
| --- | --- |
| `page` | `open-page` opens the form requested by the current screen. |
| `login`, `cancel-explanation` | `login` returns to Login. |
| `register` | `stage-registration` keeps the checked draft for the map. |
| `draft-ready` | `select-gateway:<operation>` prepares the registered map once the modal clears. |
| `gateway-choice` | `publish-gateway` writes the selected checkpoint before choosing its next screen. |
| `retry-explanation` | `explain` retries the route from the accepted checkpoint. |
| `connect` | `connect` prepares the connection sequence from the checkpoint. |

`stay` leaves the current owner in place. The default waits for modal
dismissal and ignores more gateway choices after the checkpoint is published.
A rejected operation reports an error while preserving the current screen
and any accepted checkpoint. The next submission can retry. C++ validates
the operation against the request and owns screen replacement and disk writes.

The [destination view](../../packs/hacker-elite/src/app/onboarding_destination.lua)
`hacker-elite:onboarding-destination` receives
`handle(entry, checkpoint, connection_event)`. The third argument is supplied
only after the connection checkpoint is committed, with `entry` set to
`resume`, `checkpoint` set to `connected`, and `connection_event` set to
`complete` or `retry`. Existing two-argument handlers can keep their routes.
The entries are `published`, `retry` and `resume`. For a selected checkpoint,
return `explanation:<operation>` for a registered explanation form or
`connection:<operation>` for a registered connection sequence. Older rules can
return `explanation` or `connection` to select `gateway.selected` or
`gateway.connect`. For a resumed connected checkpoint, return `session`.
With a connection event, `stay` holds the completed
scene and offers Retry. The default opens the explanation for selected
checkpoints and enters the session for connected ones. A replacement may start the
connection directly after a successful gateway write or when a selected
checkpoint resumes. Destination failure preserves the accepted checkpoint
and current screen. Retry uses the same checkpoint without rewriting it.

### Nearest gateway

After accepting a draft, the bundled transition policy requests `gateway.select`
for the [map](../../packs/hacker-elite/src/ui/screens/gateway_selection.lua).
Older rules can return `select-gateway` for the same form.
The final `compose` arguments are `onboarding` (true) and `defcon`. Read
`host.coordinate(index, axis)` for slots 0–7 and axes `"x"` and `"y"`. These
[world points](sessions.md#session-creation) are fixed for the life of the form. The view
selects the artwork, projects each point and binds city actions independently
of the translated labels. The map receives no registration fields.

Use `host.command("choose", "3")` for slot 3. The argument must be a single
decimal digit from 0 through 7. The host supplies the map variant and writes
the [checkpoint](../evidence/gateway-publication.md) before applying the point
to the opening world. Write failure leaves the choice open. Once published,
the choice stays locked even if the explanation fails. The onboarding exit
requests `open` with `login`. F5 preserves the help reveal clock and discards
pending clicks on success. See the [native positions](../evidence/gateway-map.md).

### Gateway explanation

After publishing or restoring a selected gateway, the bundled checkpoint rule
selects `gateway.selected`, which the entry resolves to the
[explanation](../../packs/hacker-elite/src/ui/screens/gateway_explanation.lua).
The form receives `onboarding` (true) and no profile data. It uses the
[public server widget](../../packs/hacker-elite/src/ui/widgets/public_server.lua)
for the login exit and for activating Done from either Enter key.

Only the explanation form can request `host.command("connect", operation)` for a
registered connection sequence. The bundled Done action selects `gateway.connect`.
Existing versions of the form can also request `host.command("open", "gateway.connect")`.
It cannot select another location. Connection preparation must succeed before
the explanation closes. F5 replaces the view and discards pending input without
advancing the checkpoint. See [failure and retry behavior](../evidence/gateway-explanation.md#source-and-standalone-mapping).

### Connection sequences

The entry resolves `onboarding.connect` for [New User](../../packs/hacker-elite/src/ui/screens/initial_loading.lua),
`gateway.connect` for [Done](../../packs/hacker-elite/src/ui/screens/gateway_connection.lua)
and `gateway.startup` for [boot](../../packs/hacker-elite/src/ui/screens/gateway_boot.lua)
when the session has not completed boot. The separate `gateway.boot` route
selects the Started dialog on the desktop. The views share the
[connection widget](../../packs/hacker-elite/src/ui/widgets/connection.lua)
for scheduling, with diagram and dialling helpers for the first two. Replacements
use the same bindings. Relaunch with the edited source pack to pick up changes.
F5 does not replace a sequence in flight.

- `open()` returns a nonempty initial state of at most 256 bytes.
  `compose(state, now, mac)` builds the opening frame. Each due timer invokes
  `handle(state, now, mac)` once. `now` is the unsigned 32-bit millisecond tick.
  `mac` identifies the resource set, independently of the host OS.
- Call `host.wait(ms)` once and return the next nonempty state (same limit).
  Delays range from 0 through 2147483646. Dispatch is strictly after the
  deadline, before sampling movement. A delayed frame starts the next wait
  at the actual dispatch time. Return an empty string without a timer to
  hold the scene. Call `host.finish()` and return an empty string to request
  a [sequence exit](#sequence-exits). The view cannot write a checkpoint
  or session.
- `host.preload_image(path)` and `host.image(id, path, x, y, w, h)` select a
  relative TIFF under `graphics/`. The host clips natural-size images and
  limits a sequence to 16 images and 16 MiB decoded. Use `host.link(id, x, y, w, 4)`
  and `host.diagonal(id, x, y, size)` for the connection lines. A scene holds
  up to 64 elements. Use lowercase letters, digits, underscores and hyphens
  for IDs of 1–64 bytes.
- Read `host.bound(id, field)` with `x`, `y`, `w` or `h`. Use
  `host.move(id, x, y, ms)`, `host.remove(id)` and `host.send_back(id)`.
  Move and reveal durations range from 1 through 2147483647 ms.
- The [dialler widget](../../packs/hacker-elite/src/ui/widgets/dialler.lua)
  builds a [button group](#button-groups) and schedules one digit per step.
  `host.cache(name)` and `host.play(name, percent)` take relative WAV names
  under `sounds/`. Gain ranges from 0 through 100.
- `host.label(id, key, x, y, w, h)` adds a passive panel label. Use a scoped
  catalog key or an empty string or single space for a blank. Replace the
  caption with `host.set_label(id, key)`. Use
  `host.format_label(id, key, argument, integer, tooltip)` for one named
  integer. A true final argument updates the tooltip instead of the caption.
- `host.measured(key)` reports whether the scoped catalog message needs
  measured text. The [connection widget](../../packs/hacker-elite/src/ui/widgets/connection.lua)
  chooses a wider rectangle for translated or fallback text.
- `host.caption(id, key, x, y, w, h, ms)` reveals a scoped message on an
  existing panel label, one grapheme at a time. The panel accepts one
  reveal per step. Starting another replaces the active reveal. Setting
  the same label directly or clearing the panel cancels it. The host
  validates the whole message and rectangle before publishing the step.
  See the [replacement layout](../../tests/fixtures/view-packs/headline/src/ui/screens/headline.lua).
- `host.progress(id, tooltipKey, x, y, w, h, ms)` grows one bar from zero
  to its target width over 1–2147483647 ms. `host.width(id)` reads its
  integer width before the current frame advances. Panel rectangles must
  fit the canvas. Up to 64 labels and the bar use distinct script identifiers
  outside the Return, Retry and `msgbox_` controls.
- `host.show_panel(false)` hides the panel. Boot prepares the download
  controls this way before the first save. The bar starts on first display
  with `host.show_panel(true)`. `host.clear_panel()` resets the panel.

The [host](../../src/ui/loading_sequence.cpp) stages scene, panel, caption, keypad,
timer, sounds and completion together. A rejected call discards pending
effects and stops movement. The [loading controls](#loading-controls) stay
available. C++ owns text shaping and clipping, button drawing, textures and storage.
See [initial loading](../evidence/initial-loading.md),
[gateway movement](../evidence/gateway-connection.md) and
[boot](../evidence/gateway-boot.md) for native ordering.

### Sequence exits

The [game entry](../../packs/hacker-elite/src/app/main.lua) receives
`handle(operation, "sequence", exit, 0, 0, false)` once for each navigation
request. Return `login` or a registered
[`public-server.*` page](#uplink-public-server-membership). The initial
`onboarding.connect` sequence can also open a registered
[standalone form](#standalone-forms) outside the public-server namespace.
Frontend draws that form's first frame before retiring the sequence.
Public pages use the same access checks as navigation between those pages.
Only Membership can open registration.

| Source operation | Exit | Default destination |
| --- | --- | --- |
| `onboarding.connect` | `complete` | `public-server.about` |
| `onboarding.connect`, `gateway.connect`, `gateway.startup` | `return` | `login` |

An entry replacement must handle the exits it uses. An empty, invalid or
unavailable destination reports an error and leaves the source installed.
The [frontend](../../src/app/frontend.cpp) prepares the destination before it
retires the sequence, drops undrained cues and clears any live registration
or session. The next queued input goes to the new screen. See the
[replacement routes](../../tests/fixtures/view-packs/membership/src/app/main.lua).

A standalone loading destination can continue onboarding with
`host.command("open", operation)` targeting a registered public-server page.
Frontend resolves the page with the standalone form's accepted view selection,
prepares its first frame, and uses the same opening-world preparation as the
bundled loading exit. The Membership requirement still applies to registration.
A rejected page keeps the standalone controls and allows retry.

The retained [gateway connection flow](../../packs/hacker-elite/src/app/gateway_connection_flow.lua)
receives `handle(event, checkpoint)` before acting on `return`, `complete`,
or `retry`. The checkpoint is `selected`, `connected`, or `missing`.
Return takes precedence over completion and sends the accepted `return`
operation to the game entry. `publish` requires a selected checkpoint and
commits the connection before consulting the
[onboarding destination](#public-server-onboarding-transitions). `enter-session`
requires a connected checkpoint and a Retry. It consults the same destination
without rewriting the checkpoint or replaying the arrival.
`stay` leaves ownership in place. A held or rejected completion or Retry
keeps the scene and exposes the Retry control with failure feedback.
Replacements receive checkpoint stages and signals without profile fields.

For a failed write, `failure(mismatch, cleanup)` selects
`gateway_mismatch`, `cleanup_failed`, or `gateway_failed`. Rejected
feedback uses the generic gateway failure reason. A successful session
handoff or Return retires the flow.

The retained [boot flow](../../packs/hacker-elite/src/app/gateway_boot_flow.lua)
receives `handle(event)` for `return`, `complete`, and `retry`. It can accept
`return` through the game entry, request `publish-desktop` on completion or
Retry, or return `stay`. The host prepares the desktop and saves the completed
session before publishing it. A failed save, held completion or held Retry
keeps the last boot frame and offers the Retry prompt without replaying boot.
`retry_prompt()` supplies the scoped catalog key for the question. An invalid
prompt uses the generic retry question. The flow retires with the boot view.

### Button groups

Connection views and the [desktop dialler](#desktop-dialler) can prepare one
[retained group](../../src/ui/button_group.cpp) per screen. Use IDs of the form
`widget.part` with two script identifiers. The scene reserves `loading.*`.
Bounds must fit the canvas. Declare up to 32 controls in draw and hit-test order
before showing the group.

- `host.group_panel(id, x, y, w, h)` draws a passive bordered background.
- `host.group_image(id, caption, normal, active, x, y, w, h)` selects two
  relative TIFF paths under `graphics/`. Highlight and press use the active
  image. The group has its own limit of 32 images and 16 MiB decoded.
- `host.group_field(id, x, y, w, h)` adds a centered readout. Use
  `host.group_show()`, then `host.group_text(id, text)` on a field and
  `host.group_highlight(id)` on an image. Captions and readouts accept up to
  63 printable ASCII bytes for protocol data. Use catalog labels for prose.
- `host.group_hide()` removes the controls and clears readouts. The layout
  and decoded images remain available. Retiring the screen removes only
  registrations that still belong to it.

These operations replace the dedicated keypad calls. Existing custom views
using those calls need to declare their own controls. The gateway declares
its keys before handoff. Initial loading waits until the first visible step.

### Remote page map handoff

When the expanded map is open, [remote-page-map-handoff](../../packs/hacker-elite/src/app/desktop/remote_page_map_handoff.lua)
receives `handle(source_kind, destination, transition)` for remote page
entries without a specialized handoff. The source is the current remote page
kind and the destination is its selected operation or a semantic entry such
as `remote-password`. Only scheduled replacements pass a third argument,
`world`. The bundled policy keeps the map for scheduled replacements and
collapses it for navigation. A replacement can
choose `keep` or `collapse` before the session or controls publish. Existing
menu-child, Links and gateway policies retain their explicit handoffs.

Desktop prepares controls and any retained map connection update before
publishing the navigation. An invalid policy result or failed page preparation
keeps the previous map, page and session. The normal collapse transfers the
current animation to the compact map and retires the expanded controls.

### Desktop dialler

The [dialler form selector](../../packs/hacker-elite/src/app/desktop/dialler_form.lua)
receives `select(source, expanded)` with the validated launch source and
current map state. It returns an operation from the pack entry. The default
uses `desktop.dial`, which maps to the [bundled keypad](../../packs/hacker-elite/src/ui/screens/desktop_dialler.lua).
The route cannot request a data source or parent. Desktop resolves it before
replacing the keypad, changing the map or publishing the dial.
The retained form returns `true` from `open()`. Desktop keeps that Lua
instance for the dial. `compose(address)` creates a visible button group,
schedules the first wait from tick zero and returns `false`.
`handle()` runs once per due update while the game is running. Return
`false` with a wait to continue, or `true` without a wait to complete.
The form keeps its cursor and address privately. It accepts the same wait,
sound and group operations as [connection sequences](#connection-sequences).
A wait becomes due strictly after its boundary. Pause leaves the accepted
boundary in place, and each update admits at most one step.
Desktop publishes controls and queued sounds together and consumes
completion once while the controls still belong to the dialler.

For earlier forms, a string returned by `open()` selects the original
protocol. `compose(state, address)` and `handle(state, address)` run in
fresh instances. Return a nonempty state of at most 256 bytes with each
wait or an empty string without a wait from `handle` to complete.
See the [single-key replacement](../../tests/fixtures/view-packs/relay/src/ui/screens/dial.lua).

The [dial-site policy](../../packs/hacker-elite/src/app/desktop/dial_site.lua)
receives `handle(gateway, phone, public_server, remote, service)` for a known
host with an eligible adapter. Each argument is an offered site key or an empty
string. The bundled policy selects gateway, phone, remote computer, public
service, then public server. Return an offered key or an empty string to decline.
Desktop checks this choice before launching map and saved-link dials and again
at arrival. A key outside the offered set raises a recoverable error. An invalid
choice at launch preserves the accepted map, connection, and any pending dial.
Account dials use the captured account reference.

The [public-service classifier](../../packs/hacker-elite/src/app/desktop/public_service_kind.lua)
receives `handle(bank, role, legacy_internic, legacy_bank, ...)`. Each argument
is an offered adapter key or an empty string. The role is `other` for a host
with an initialized role that has no public adapter. The remaining offers
describe the host's compatible layouts and site types. Legacy aliases are
offered only before initialized roles are known. The bundled view gives the
financial bank and initialized role priority, then checks the legacy aliases
and layout offers. Return an offered key or an empty string to decline.
Desktop checks the selection for dial and page preparation. An open page
retains its classified adapter and rechecks its captured routing facts and
connection authority before use.

The [dial request policy](../../packs/hacker-elite/src/app/desktop/dialler_request.lua)
`hacker-elite:desktop-dialler-request` receives `handle(source, available)` for
a map or saved-link dial. Source is `map` or `saved-link`. Return `dial` for an
available destination, `unavailable` to request the standard navigation notice,
or an empty string to decline the request. Desktop checks the captured source
and destination before allowing the dial. The bundled policy dials available
destinations and reports unavailable ones. A declined or invalid request keeps
the current route, map and pending keypad.

The selected
[`hacker-elite:desktop-dialler-launch`](../../packs/hacker-elite/src/app/desktop/dialler_launch.lua)
view receives `handle(source, expanded)` after Desktop validates the dial
source. Source is `map`, `saved-link` or `account`. Return `keep` to retain
the current map or `collapse` when the map is expanded. The bundled view
collapses for map and saved-link dials and retains the expanded map for
account dials. An invalid choice reports an error before replacing the
previous map, remote page or pending keypad. Desktop prepares and
publishes the dial and its controls.

At launch, the [dialler handoff selector](../../packs/hacker-elite/src/app/desktop/dialler_handoff.lua)
receives `select(source, expanded)`. It calls `host.bind(completion, arrival)`
once with qualified view IDs from its pack or a direct dependency, then returns
nil. Desktop checks both references before replacing the current dial or map
controls. Each dial keeps its launch selection through completion. The bundled
selector uses the two views below, including their direct replacements.

The selected
[`hacker-elite:desktop-dialler-completion`](../../packs/hacker-elite/src/app/desktop/dialler_completion.lua)
view receives `handle(status, running, modal)` when the keypad has a ready
completion or a failure. Status is `ready` or `failed`. Return `complete`
to route a ready completion at positive speed, `wait` to keep it pending,
or `report-error` for a failed keypad. The bundled view completes at
positive speed even while a modal is open.

Desktop validates control ownership and consumes a completion once,
routing it before retiring the keypad. An invalid completion choice
retires the keypad and reports the generic error through the shared dialog.
An existing modal keeps priority.

The selected
[`hacker-elite:desktop-dialler-arrival`](../../packs/hacker-elite/src/app/desktop/dialler_arrival.lua)
view receives `handle(source, available)` after completion. Desktop resolves
availability from the live map route, the retained saved-link address, or
the retained account and current authority. Return `connect` for an
available map or saved-link arrival, or `account` for an available account
arrival. Alternatively, declare one
`host.notice(title_key, body_key)` with keys in scope and return `notice`.
A notice leaves the prior page and route in place. The bundled view uses it
for unavailable destinations.

Desktop rejects incompatible outcomes before preparing a connection.
The usual admission and landing checks still govern the selected action.
Returning a notice or rejecting the action consumes the completed dial.

### Loading controls

Route `loading.controls` to [hacker-elite:loading-controls](../../packs/hacker-elite/src/ui/screens/loading_controls.lua).
The host prepares controls separately from the timed scene. A broken scene
can still receive Return. If control preparation fails, the previous screen
stays active.

- `open(operation)` lays out Return for the selected sequence operation.
  For a Gateway connection sequence, the host also calls
  `compose("completion")` and `compose("startup")` to prepare each Retry.
- Each call must issue one `host.button(label, tooltip, x, y, w, h)` and return
  a script identifier for its action. Use scoped catalog keys and keep the
  rectangle inside the canvas. The host shows only the applicable Retry.
- `handle(stage, kind, key, x, y, repeated)` receives `action` with the button's
  identifier or `key` with an SDL key name. Coordinates are zero. Return
  `"return"` to request a [sequence exit](#sequence-exits), `"retry"` to retry
  a failure or `""` to ignore input.
  The host rejects retry during `running`. Stage `completion` retries the
  checkpoint write. Stage `startup` retries session opening without replaying
  acknowledgement or writing the checkpoint again.

The [replacement view](../../tests/fixtures/view-packs/relay/src/ui/screens/controls.lua)
moves the controls and uses Space to retry. See the [Lua cases](../../tests/lua/ui/screens/loading_controls_test.lua)
and [publication checks](../evidence/gateway-completion.md#selected-policy-ui-and-compatibility).

### Session destination

The selected [session destination](../../packs/hacker-elite/src/app/session_destination.lua)
receives `handle(boot_complete, resuming, retrying)` after a nonterminal
session is prepared. The flags describe saved boot state, entry from Login,
and a repeated attempt from the same checkpoint. For an unfinished session,
return `boot:<operation>` to select a registered loading sequence. The bundled
rule selects `boot:gateway.startup`. Older rules can return `boot` for the
same operation. Return `desktop` for a completed session or `stay` to retain
Login or the connection screen and allow retry.

The host checks destination eligibility, prepares the first frame and
publishes the session only after the existing checkpoint and save checks.
A held or rejected route preserves the prepared candidate for retry.
Saved terminal sessions use the [report route](#saved-report).

### Gateway dialogs


The [entry reason policy](../../packs/hacker-elite/src/app/desktop/entry_reason.lua)
receives `handle(restored, exchanged, recovered)` with three booleans from the
prepared session. Without host operations it selects a reason of at most 128
bytes. The default selects `booted` for boot completion, then prefers
`gateway-exchanged`, `gateway-recovered` and `restored` in that order.
The [Desktop entry policy](../../packs/hacker-elite/src/app/desktop/entry.lua)
receives `handle(reason)` and returns a registered form operation with no data
source or parent. The default picks `gateway.boot` (Started),
`gateway.restore` (Login), or `gateway.upgrade` (exchange and recovery).
A recovery provider may also call `host.reconnect(address)` once. The host
authorizes that call from the prepared recovery facts and checks the public
server destination in the live world after publication.
The policy receives no profile or credential data.

Started opens `gateway.setup`. Login and Setup lead to saved Links.
See the [native layout and sequence](../evidence/desktop.md#native-identity-and-scope)
and the [upgrade notice](services.md#gateway-upgrade-notice).

The [dialog widget](../../packs/hacker-elite/src/ui/widgets/gateway_dialog.lua)
creates a [form](#sheets-and-forms) with the local address, no rows and
no editors. `handle(page, action, running, connected)` receives button actions
even while paused. The default dialogs ignore keys. Each action can request
one command.

| Command | Host behavior |
| --- | --- |
| `host.command("dialog", operation)` | While disconnected, request a standalone form. |
| `host.command("open", operation)` | Request a saved Links, public-server or standalone form destination. |
| `host.command("tutorial", operation)` | While disconnected, request a destination that can start the Tutorial. |

The [Gateway destination selector](../../packs/hacker-elite/src/app/desktop/gateway_destination_policy.lua)
uses `select(request, source, requested, connected)` to return the qualified
view ID of the policy that handles the request. It can select a view from
its own pack or a direct dependency. Desktop checks the registration and
keeps the connection and destination checks for the original request kind.
The bundled selector maps the three request kinds to the independently
replaceable policies below.

The [Gateway dialog policy](../../packs/hacker-elite/src/app/desktop/gateway_dialog_destination.lua)
receives `handle(source, requested, connected)` and returns the current form
operation after issuing `host.command("form", operation)`. The default forwards
a nonempty requested operation of at most 128 bytes. The host resolves a
registered form with no data source or parent. It stages the form and map
controls together so a rejected destination keeps both current surfaces.

The [Gateway open policy](../../packs/hacker-elite/src/app/desktop/gateway_open_destination.lua)
receives `handle(source, requested, connected)`. The first argument is the
current form operation. Return it after issuing one of these commands.

| Policy command | Checked destination |
| --- | --- |
| `host.command("saved-links", "")` | Saved Links with the current session's saved addresses and current route. |
| `host.command("public-server", operation)` | A registered public-server page on a current public-server connection. |
| `host.command("form", operation)` | A registered standalone form while disconnected, with the same checks as `dialog`. |

The default routes `gateway.links` to saved Links and `public-server.menu`
to the public server. An empty result rejects the open request.

The [Gateway Tutorial policy](../../packs/hacker-elite/src/app/desktop/gateway_tutorial_destination.lua)
has the same arguments and destination commands. It can also issue
`host.command("saved-links", "tutorial")` to prepare Links and start the
Tutorial together. The default does this for `gateway.links`. The host
checks the disconnected session and stages the new page and map controls
before task startup. If either preparation fails, the old page, map, and
task list remain available.

When Links opens with the expanded map active, the
[Lua selector](../../packs/hacker-elite/src/app/desktop/gateway_links_map_policy.lua)
receives `select(source, launch_tutorial)`. The second argument is true when
the destination was approved to start the Tutorial. Return a qualified view
ID registered in the selector provider's pack or one of its direct dependencies.

The bundled selector chooses `hacker-elite:gateway-notice-map-handoff` for
ordinary Links or `hacker-elite:gateway-tutorial-map-handoff` when starting the
Tutorial. Both IDs use the same [default policy](../../packs/hacker-elite/src/app/desktop/gateway_links_map_handoff.lua).
The chosen view receives `handle(source)`. It returns `collapse` for the
compact map or `keep` to publish Links beneath the expanded map. The default
collapses. Invalid choices fail before any page, map, or task preparation.

An accepted desktop-layer reload (Shift+Alt+F5) supplies the Gateway
destination and Links handoff policies when a form next issues a command.
New standalone dialogs and saved Links use that snapshot for composition
unless the destination has a targeted reload. A published page retains
its composition source across subsequent desktop-layer reloads.

The first frame must succeed before boot or restore is published. A rejected
Gateway destination keeps the previous controls and reports an error. Dismiss
the error to retry from the retained form. F5 restarts only the current form.
The [test pack](../../tests/fixtures/view-packs/prompt/manifest.json)
adds a dialog between Setup and Links without changing C++.

#### Pack actions from Gateway forms

A disconnected Gateway form can issue
`host.command("pack.action", local_action_name)` from its input handler.
The host resolves the [gameplay action](sessions.md#pack-actions) in the
selected view provider's pack. The argument contains only the local name.
The view can keep its current page while the action prepares and publishes
its event. A rejected action leaves the saved queue and live world intact.

#### Independently registered desktop forms

Declare `desktop-forms-v1` alongside `views-v1` and set
`"desktop_form": true` on a named view. A disconnected Gateway form can
issue `host.command("pack.form.open", local_view_name)` to open a declared
form from its selected provider's pack. It uses the shared form composition
interface. Its `handle(state, action, running, connected)` receives either
the control's action or the key name from a non-repeated key press.

`host.command("pack.form.back", "")` recomposes the Gateway form that opened
the pack form. Opening another pack form from the child keeps that same
return destination. The host preflights each destination before retiring
the visible controls. Forms can use the same [pack action](#pack-actions-from-gateway-forms)
and development reload paths as Gateway forms. Registering a form is a
presentation edit and does not contribute to gameplay identity.

A [desktop pane route](#desktop-pane-routing) can select a registered form by
its qualified view ID. A form without a snapshot composes with an empty
address. Its `handle(state, action)` receives actions from its controls.
Return a new state of up to 256 bytes to recompose in place. To close the pane,
issue `host.command("close", "")` and return the current state. A rejected
command or failed composition keeps the previous controls. F5 reloads the
same registration from `open()` and keeps the underlying desktop. The
candidate must still declare the same snapshot.

A registered local form can declare `desktop_snapshot` to select a supported
read-only projection. The registration belongs to the original view target.
A replacement for that target receives the same bindings. The local
projections are [`agent-status`](#status-pane) for ratings and completed
objectives, [`gateway-hardware`](#hardware-pane) for installed
equipment, [`gateway-files`](#memory-pane) for Memory's file-bank list,
[`player-accounts`](#finance-pane) for Finance's account rows,
[`mail-draft`](#mail-composer) for the draft and reply fields, and
[`connection-systems`](#connection-analysis-pane) for the Analysis diagram.
The independent [Software launcher](#software-launcher) declares
`installed-software` and [Gateway layout](#gateway-layout) declares
`gateway-layout`. The [compact map](#compact-map) and
[expanded map](#expanded-map) declare `compact-map` and `expanded-map` for their
route and location presentation. Each adapter validates its expected snapshot
before publishing the form.

A local form without a snapshot can issue `host.command("pack.action", local_action_name)`
and return its current state. Desktop takes the request from the active
pane and resolves the [action](sessions.md#pack-actions) in the selected
view provider's pack. Modal dialogs defer a pending action and replacing the
pane drops it. An accepted action publishes its queue through the live
session transaction. A failed action leaves the pane and queue intact.

### Private view modules

Declare shared presentation code in the provider pack. For example, several
screens use the [remote title resolver](../../packs/hacker-elite/src/ui/remote.lua).
Here is the menu's part of the manifest.

```json
{
  "view_modules": {
    "remote": {"script": "src/ui/remote.lua"}
  },
  "views": {
    "remote-menu": {"script": "src/ui/screens/remote_menu.lua", "imports": ["remote"]}
  }
}
```

Read the direct imports at file scope with `local remote = (...).remote`.
Call `remote.title(site, name)` during composition, when host calls are
available. A file without imports receives zero arguments. Each helper
returns one table. Keep per-screen state in the view's explicit state.

- A pack with `views-v1` can declare up to 64 private modules. Each module
  or view can import up to 16 distinct local module IDs. Selection checks
  all declarations for missing modules, cycles and source path conflicts.
  The same source and pack byte limits apply.
- Each call initializes the view's dependencies once in depth-first import
  order, dependencies first. The files share one VM, globals, heap and
  initialization instruction budget. The loader supplies only direct imports
  to each file. It exposes no filesystem search or global `require`.
  Only compiled code survives between calls.
- A replacement view resolves imports within its own pack. Helpers have
  no independent replacement target or gameplay entry point. As with
  views, their declarations and source stay outside the gameplay digest.

### Development reload

[Launch with `--dev-pack`](../TESTING.md#edit-a-source-pack-without-rebuilding)
to enable F5 in [Login](#login-screen), [Login Options](#login-options), [timed endings](#timed-endings),
[Saved report](#saved-report), [Makers](#makers), [Uplink About](#uplink-public-server-about) and its [menu](#uplink-public-server-menu),
[Membership](#uplink-public-server-membership), [agent registration](#agent-registration),
[nearest gateway](#nearest-gateway), [gateway explanation](#gateway-explanation),
[remote welcomes](authentication.md#remote-welcome-screens),
[public welcomes](authentication.md#public-welcome-view),
[LAN View previews](authentication.md#lan-view-labels-and-previews),
[LAN status messages](authentication.md#external-lan-router),
[radio transmitter](authentication.md#lan-radio),
[service topic indexes](authentication.md#service-topic-indexes),
[readers](authentication.md#read-only-service-topics),
[Mail Settings](authentication.md#plot-personal-computer),
[signal exercise](authentication.md#protovision-game-server),
[public menus](authentication.md#public-service-menus),
[customer bank menus](authentication.md#customer-bank-pages),
[account overviews](banking.md#account-overview),
[account registration](authentication.md#account-registration-view),
[stock quotes](authentication.md#stock-market-quotes),
[File Server](security.md#authorized-remote-file-server),
[bank and company records](records.md#record-browser-view),
[saved and remote Links](authentication.md#links-browser),
[gateway dialogs](#gateway-dialogs), [gateway upgrades](services.md#gateway-upgrade-notice),
[rejected dials](authentication.md#connection-admission),
[disconnection notices](security.md#disconnection-notice),
[computer Logs and statements](logs.md#remote-computer-logs), [Console](security.md#console-view),
[transfers and loans](financial-world.md#customer-transfer-controls),
[UserID](authentication.md#remote-userid-form), [password forms](authentication.md#remote-password-form),
[remote computer menus](authentication.md#remote-computer-menus),
[Security](security.md#remote-security-view), [challenge lists](software.md#high-security-challenge-view),
[cyphers](software.md#cypher-view), [voice challenges](authentication.md#voice-child-and-playback-publication),
[company contacts](authentication.md#company-contact-discovery),
[phone calls](authentication.md#voice-phone-calls), Help, News, the software and hardware markets,
the Gateway Catalogue, the Mission Board, Contact,
Agent Rankings and the campaign version report.
The shortcut runs on the SDL thread between input events.
[The Desktop trigger view](../../packs/hacker-elite/src/app/desktop/reload_trigger.lua)
returns an SDL key name from `key()`, with `F5` as the bundled key. Desktop
reads it at startup and when preparing a layer reload. An invalid key
rejects a live reload. At startup Desktop uses `F5` to allow recovery.
The running [reload policy](../../packs/hacker-elite/src/app/desktop/reload.lua) receives
`handle(shift, control, alt, ...)` with the available target IDs. It returns one
offered ID or an empty string to leave the view alone. IDs cover `layers`, `quicksaves`,
`cpu`, `header`, `toolbar`, `notices`, `compact-map`, the pointed `task`,
`launcher`, `gateway`, `inspection`, `pane`, `expanded-map`, the retained
`lan-overlay`, and the active remote `page` in the bundled pack.

[HUD reload visibility](../../packs/hacker-elite/src/app/desktop/hud_reload_visibility.lua)
receives `eligible(owner, expanded_map, gateway_layout) -> boolean` for each
HUD owner with a live native replacement. The bundled policy omits the header
while the map is expanded and omits the compact map while the expanded map or
gateway layout is active. If a replacement policy makes the detached compact
map eligible, its new controls remain detached until the map returns.

[HUD reload registration](../../packs/hacker-elite/src/app/desktop/hud_reload_registration.lua)
receives `register(...)` with the live owners among `quicksaves`, `hud.cpu`,
`hud.header`, `hud.toolbar`, `hud.notifications` and `compact-map`. Call
`host.register(owner, id)` at most once for each offered owner and return
`nil`. Use a unique ID in pack ID format. The default contextual IDs are
reserved for the contextual registry. Shortcut selection
omits unregistered owners. Changing an ID also requires a shortcut policy
that can select it.

[Contextual reload registration](../../packs/hacker-elite/src/app/desktop/context_reload_registration.lua)
receives `resolve(owner, operation, snapshot)` once per live contextual owner.
Owners are `layers`, `task`, `launcher`, `gateway`, `pane`, `expanded-map`,
`lan-overlay` and `page`. The operation identifies the live route or pointed
task layout. For `layers`, it is `hacker-elite:desktop-reload`.
The pane owner supplies its snapshot kind. Other owners pass an empty
snapshot. Return a unique ID in pack ID format or `""` to omit the owner.
The bundled registry maps the Status and Hardware pane snapshots to
`inspection` and otherwise uses the owner as the ID. For an existing
replacement registry, return `layers` for the new owner to retain the
default layer shortcut.

[Contextual page reload visibility](../../packs/hacker-elite/src/app/desktop/context_page_reload_visibility.lua)
receives `eligible(owner, operation, expanded_map) -> boolean` for each live
remote or LAN page before contextual registration. The bundled policy omits
both page candidates while the map is expanded. A replacement policy can offer
them in that layout.

The default shortcut policy chooses the LAN page first when both are offered.
Reloading either page preserves its control layer relative to other desktop
controls and keeps the expanded map open. The candidate layout supplies the
hit order within the page layer. During a held press, only the chosen target
that owns the pressed control can reload.
The active shortcut policy selects the
`layers` reload. Desktop evaluates candidate HUD and page eligibility and validates
the candidate registrations against the eligible live owners, then probes the candidate shortcut policy with all eight
modifier combinations and its resulting targets. The policies publish
with the layers. The next shortcut uses the accepted policies and that
event's live owners.

Desktop resolves the enabled pack roots again for the selected view and
requires the running session's gameplay fingerprint.
Views normally restart at `open`. [Console](security.md#console-view)
recomposes the active directory without replaying entry. Desktop prepares the initial composition, text, images and
controls before retiring old callbacks. It discards a release from a retired
button and leaves unrelated gestures and modal dialogs alone.

At Login, the host reserves F5 for development reload. It prepares the
layout, catalogs, [foreground order](#frontend-screen-identity),
[input](#frontend-input-routing),
[update](#frontend-update-order), [wake](#frontend-wake-policy),
[redraw](#frontend-redraw-policy), [music requests](#menu-music), and
[press feedback](#frontend-press-feedback) together. Disposable VMs check the
Login input routes, update order, and wake and redraw results with and without
animation. A close response ends that input VM's probe. The frontend
publishes fresh VMs with the prepared screen and computes a fresh update
plan on the next frame. A rejected candidate leaves the current screen and
policies active.

Reload keeps draft field values and restores focus. A highlighted roster
entry follows its profile name when the list changes. The help reveal
restarts and the host discards held releases from retired controls. Finish
text composition, roster caption animation or a modal dialog before reloading.

With [Status](#status-pane), [Hardware](#hardware-pane),
[Connection Analysis](#connection-analysis-pane),
[Finance](#finance-pane), [Memory](#memory-pane), a
[notification document](#notification-documents), [Send Mail](#mail-composer)
or a [registered local form](#independently-registered-desktop-forms) open,
**F5** reloads that pane and preserves the underlying page or expanded map.
Status restarts its caption reveals. With the pointer over a
[file-tool window](file-tools.md#file-tool-window-bindings),
[Agent Directory](tasks.md#agent-directory-view),
[Voice Analyser](file-tools.md#voice-analyser-view),
[Revelation Tracker](tasks.md#revelation-tracker-view),
[Trace Tracker](security.md#trace-tracker-view), the
[Tutorial](tutorial.md#tutorial-window-view), a Gateway device window,
[Security Bypass](software.md#security-bypass-tasks), IP Lookup or Probe,
a [password task window](tasks.md#password-panel-view),
[Decypher](software.md#decypher-task-and-current-page-publication), or a
[LAN or disabler progress panel](security.md#progress-tool-view), **F5** reloads
that window. The task host resolves the hovered control against the live
window's registered control groups, including an attached editor. It accepts
the replacement action source only after layout publication succeeds.
Progress panels retain task work, the visible progress width,
and any LAN node placement. The candidate supplies the current phase caption
and actions. Gateway device reloads preserve the last Motion Sensor reading
and the active Gateway Nuke confirmation state, including the title reveal's
original start time. IP Lookup and Probe retain the focused field, its text
and any pending result reveal. Finish the active text composition before
reloading either window. Password task windows recompose the displayed
progress and controls around the running task. A reload does not replay
progress sound cues.
Elsewhere **F5** gives the [software launcher](#software-launcher)
first priority, then the [Gateway layout](#gateway-layout), the open pane and
the [expanded map](#expanded-map).

Press **Shift+F5** on the desktop to replace the HUD header independently.
It uses the current date, location and selected speed. A successful reload
discards a held release from the retired header. Reload is available after
a modal closes and leaves an unrelated held gesture alone.
By default, **Shift+Alt+F5** reloads the [Desktop layer and frame policies](#desktop-layer-order)
when no pointer press is held.
Press **Alt+F5** to reload the [HUD notification strips](#hud-notifications)
or **Ctrl+F5** to reload the visible [compact map](#compact-map).
Press **Ctrl+Shift+F5** to reload the [CPU HUD](#hud-cpu) or **Ctrl+Alt+F5**
to reload the [HUD toolbar](#hud-toolbar). Press **Ctrl+Shift+Alt+F5** to reload
the [desktop quicksave widget](#quicksave-widget).

Desktop retains the accepted selection per screen until the next successful
reload or the end of that Desktop. Reloading a task window applies the new
selection to that window. Other open instances retain their own selection.
New instances of the same layout start with the last accepted selection.
Other screens, mounted retail resources,
simulation, workers and saves keep their original inputs. A load or initial
composition error leaves the previous screen and selection in place. Desktop
reports it using the startup catalog and terminal. Later actions still use
normal view error handling. F5 does not preflight every possible action.

<a id="implemented-m5b1-behavior-candidates"></a>

### View execution

`ContentSet::invokeView` compiles the selected source once per provider and
runs each call in a fresh bounded VM. All three functions must exist and
return a string. Pass local state explicitly. The VM cannot retain callbacks,
world objects or rejected changes between calls. Errors identify the target,
provider, path and operation. A failed replacement has no fallback.
`ContentSet::activateView` can retain a bounded VM for repeated calls owned by
one view instance, such as [Voice Phone timing](authentication.md#voice-phone-calls).

- `open()` chooses the initial state.
- `handle(state, action, running)` returns the next state. Return an empty
  string to ignore input, or the current state to consume it without redrawing.
  Only this phase can stage `host.command(name, argument)`. The controller
  accepts one request and publishes it only after a successful return. A view
  such as [Console](security.md#console-view) can receive a checked staging
  outcome during the call. A command keeps the current state. The simulation
  checks the request independently.
- `compose(state, address)` describes the current remote page and returns a
  role for the embedding controller. All controls, layout and resources must
  prepare together. The previous page stays active on failure.
  [Help](services.md#internal-services-help) defines the available actions,
  roles, permission query and commands. [List views](#list-views) also
  receive a model and a numeric event value. [Console](security.md#console-view)
  returns a prompt and dispatches queued actions through its own handle contract.
  [Links](authentication.md#links-browser) composes a repeated row template
  and controls once per opening or reload.

Use the following `host` operations during composition. Keys are qualified
catalog IDs owned by the view provider or its direct dependencies. Coordinates
and durations are integers. Control IDs must be unique. Empty action and tip
strings omit the binding or tooltip.

| Operation | Result |
| --- | --- |
| `use_measured()` | Use measured text layout for subsequent controls, including English with the original fonts available. |
| `measured(key)` | Check whether the key needs measured layout without changing the rest of the page. |
| `localized(key)` | Select measured layout if the locale, forced layout or any queried key requires it. Query the page's keys before drawing. |
| `width(key, w, h)`, `height(key, w, h)` | Measure a small single line or a wrapped body with margins in the given region. |
| `region_caption(key, style)` | Bind a new region to a live caption. The catalog key supplies text provenance and locale. The view's controller supplies the caption text during publication. Use `clipped-text` for a leading line, `clipped-button` for a centered line, or `clipped-body` and `inset-wrapped` for wrapped output that clips to the region. `inset-wrapped` uses a ten-pixel inset and legacy wrapping for base English ASCII. |
| `text(id, key, style, x, y, w, h, action, tip)` | Draw a title, `overlay-title` (white overlay heading), `mini-title` (small section heading), subtitle, `text` (small text without an inset), `location` (small white label), `option`, `dimmed-option`, `option-button` or `dimmed-option-button` (menu text on a button), body, button, `panel-label` (centered text on a plain panel), `center` (centered text without a button background), `clipped-title`, `clipped-button`, `centered-clipped-button` (one line centered in both axes and clipped to the button), `text-button` (clipped text on a button), `local-text`, `local-row` (local text on a button), `clipped-text`, `clipped-body` (wrapped text clipped to its bounds), `clipped-row` (the same text on a button), `link` or `wrapped-link`. Lists, sheets and forms also accept a text reference as the key. Use `inset-large` and `inset-medium` for single-line white captions with a ten-pixel inset and a border on hover or press. Both link styles clear the background and show a text border on hover or press. The wrapped variant uses clipped body text. |
| `caption_tip(key, argument)` | Format a tooltip for the preceding label. Its full text supplies the named string argument. |
| `paint_box(style, rgb)` | Paint a `fill` or one-pixel `outline` over the last control's hit area before its text. Use `active-fill` or `active-outline` to paint only while highlighted or pressed. Use an RGB integer from 0 to 0xffffff. |
| `hit_box(x, y, w, h)` | Set the last static text control’s pointer bounds once, preserving its drawing bounds. Cannot be combined with a slide. |
| `path(color, radius)`, `point(x, y)` | Start a line in a theme color, then append 2–256 floating-point coordinates. Radius 0 hides markers. Radii 1–8 add square markers. Points and markers must fit the canvas. Up to 32 paths draw between backgrounds and controls. |
| `segment(x1, y1, x2, y2, rgb)` | Draw a straight line between integer points on the canvas in a packed RGB color. Shares the 32-path budget and drawing order with `path`. |
| `underlay(x, y, w, h, r, g, b)` | Paint a solid background rectangle behind the controls without adding a hit target. Channels are 0 to 255. Up to 256 rectangles per canvas. |
| `preload_image(name)` | Prepare a full-opacity TIFF from `graphics/` without drawing it. Uses the same image cache and limits as `image`. |
| `gradient(id, x, y, w, h, a, b, border, action, tip)` | Fill two triangles with color A at top left and bottom right, B at the other corners. Draw a one-pixel inset border. Colors are integers from 0 to 0xffffff in RGB order. Minimum size is 2×2. |
| `sample_plot(height, color_range, r, g, b, dr, dg, db)` | Paint supplied task samples over the preceding gradient before its frame. Height scales the samples into the window. Each color channel uses its floating-point base plus slope times the sample divided by color range. |
| `plot_baseline(inset)` | Place the preceding sample plot's zero line a whole number of pixels above the bottom edge. The default inset is one pixel. |
| `visible_when_enabled()` | Draw the preceding control only while the task supplies its enabled signal. The task checks whether it can receive input. |
| `text_ink(rgb)` | Use a packed RGB color for the preceding label. |
| `indicator(id, x, y, w, h, action, tip, offKey, offImage, onKey, onImage)` | A form with a binary result requires one stationary indicator. Each state has a catalog caption and an optional TIFF name. Use an empty name for centered text. Both states are prepared before publication. The host switches the caption and artwork together. |
| `surface(id, x, y, w, h, action, tip)` | Forms with a native drawing callback require exactly one static surface. Use a positive rectangle inside the canvas. It receives normal pointer events and clips the callback at its place in draw order. Slides are invalid. Drawing needs no per-frame Lua call. |
| `region(id, x, y, w, h, action, tip)` | Register a control without drawing. |
| `image(id, normal, hover, pressed, x, y, w, h, opacity, action, tip)` | Draw a clipped TIFF relative to mounted `graphics/`. Opacity is a percentage, or `-1` to retain the source alpha. |
| `scaled_image(id, name, filter, x, y, w, h, action, tip)` | Scale a TIFF to its control bounds with `nearest` or `linear` sampling. Each filter uses a separate image cache entry. |
| `hover_border()` | Draw the theme text border on hover or press over the preceding label. Keep the artwork behind the text visible. |
| `fit_image()` | Scale the preceding image and all its states to the control bounds. |
| `tooltip(key)` | Set the preceding control's tooltip from a catalog key or a formatted text reference. |
| `blend_image()` | Draw the preceding image using its alpha channel. |
| `corner_background(a, b, alpha)` | Decorate the preceding region with the shared button-background raster. B fills the top-left and bottom-right corners. Colors use packed RGB, and alpha is 0–255. |
| `image_label(key)` | Assign the last image a catalog caption without painting text over it. |
| `icon(id, normal, hover, pressed, x, y, w, h, action, tip)` | Fit those TIFFs inside a two-pixel inset with a state-dependent background and frame. |
| `fill(id, color, x, y, w, h, action, tip)` | Fill the rectangle with a named theme color. |
| `shape(id, kind, x, y, w, h, action, tip)` | Draw a themed `button`, a hollow `button-frame` with a two-pixel rim, a bordered `panel`, an unbordered `flat-panel`, an outline-only white `frame`, a `menu-frame` in MenuText, a `text-frame` in the theme’s TextBorder color, a `highlight` using the highlighted button background, or an `up` or `down` arrow button. |
| `caption_reveal(name, control_id, key, milliseconds_per_grapheme)` | Prepare a named, nonempty catalog caption for an existing text control. The view's handler can start the reveal at the current clock without replacing the control. |
| `reveal_rate(ms)` | Start the last `local-text` label empty. Multiply its grapheme count by 1 to 60,000 ms to obtain the duration, below 2³¹ ms. Reveal with the native floating-point rate. |
| `reveal_steps(ms)` | Start the last `clipped-title` empty and reveal one whole grapheme per interval. Use 1 to 60,000 ms per step and a total below 2³¹ ms. |
| `reveal_button(delay, duration)` | In a list, sheet or form layout, reveal the last stationary, nonempty `button` caption over 1–60,000 ms after a delay of 0–60,000 ms from view start. The first visible grapheme enables drawing and pointer input together. No separate hit box or other animation is allowed. |
| `slide(x, y, ms)`, `reveal(ms)`, `reveal_from(ms, key)` | Move the last control from the given origin or reveal the last body, `local-text`, `local-row`, `clipped-row` or `clipped-body` label by grapheme. The keyed variant supplies an initial caption for a body only. Durations are 1 to 60,000 ms. |

By default a view can make up to 768 host calls during `compose` and 256
during each `open` or `handle`. [Console](security.md#console-view) permits
larger batches for sparse banks. [Gateway layout](#gateway-layout),
[Finance](#finance-pane) and [notification documents](#notification-documents) allow larger batches. The [canvas](../../src/app/view_canvas.cpp) supports
256 controls on the current 1024 × 768 surface and 24 image variants
totaling at most 16 MiB of decoded pixels per page. It prepares both the complete and initial
frames. Native updates interpolate and clip without calling Lua per frame.
A new page retires previous controls and animations. State and UI operations
are transient and absent from saved world records.

### Task panels

A task panel uses the [shared canvas task host](../../src/app/canvas_task_window.cpp)
and displays a running task's status. `open()` returns its view state.
`compose(state, instance)` declares controls and returns `window`. The instance
identifies the task and can suffix control IDs. `handle(state, action, audio_enabled)` maps a released control
to the checked commands available for that task. Desktop supplies the
current audio state for each action. The live task owns the signals and timing.

| Operation | Result |
| --- | --- |
| `signal_gradient(r1, g1, b1, r2, g2, b2, alpha)` | Fill the preceding region with two triangles, using the first color at its top left and bottom right. Channels and alpha use floating-point values from 0.0 to 1.0. Set a color channel to -1.0 to use the task's current level. |
| `signal_style(steady_below_ms, steady_level, pulse_scale)` | Set the steady level below the positive interval threshold and scale the pulse at longer intervals. Both levels range from 0.0 to 1.0. Declare at most one style per layout. |
| `image_switch()` | Use the preceding image's normal variant when the task signal is on and its pressed variant when off. |
| `live_caption(normal_opacity)` | Draw a clipped, centered line in the preceding region. The idle opacity is 0–255. Hover and press use full opacity. |
| `caption_phase(phase, key, argument1, argument2)` | Map a supplied status phase to a catalog key. Declare up to two named integer arguments, using an empty string for each unused slot. |
| `cue(path, gain)` | Select a WAV relative to `sounds/` and set its gain in percent. The task decides when to request it. |


### List views

The [list canvas](../../src/app/view_list.cpp) adds a scrolling collection and
document pane to a view. [News](../../packs/hacker-elite/src/ui/screens/news.lua)
is the default example. The [replacement](../../tests/fixtures/view-packs/guide/src/ui/screens/bulletins.lua)
changes the order, layout, routing and reveal.

`handle(state, action, running, value, count)` receives a one-based visible
slot for a click, a proposed zero-based offset for scrolling or zero for a
key or model refresh. Return the accepted state. Use the `refresh` action to
clamp the offset after a count change. The controller recomposes on refresh,
selection or state change. A rejected scroll leaves the previous thumb position.

`compose(state, address, initial, count, selected, changed)` returns `"list"`.
The last two flags indicate a retained selection and a new selection. On
initial composition only, lay out static controls with the canvas bindings
and create the following widgets through `host`. Use unique IDs.

- `list(prefix, x, y, width, pitch, height, capacity, action)` creates 1 to 64
  row slots with IDs formed by appending the zero-based slot to the prefix.
- `scrollbar(id, x, y, height, action, up, track, down)` creates a 15-pixel
  scrollbar for the list. The last three arguments are tooltip keys.
- `document(id, x, y, width, height, up, track, down)` includes its scrollbar
  in the supplied width.

On each composition, call `host.range(max(0, count), offset)` once. Read
visible one-based model indices with `host.cell(index, field)` or test
`host.selected(index)`. Index zero in `cell` reads the retained selection.
Models with row dates expose `host.date_cell(index, key)` for visible rows.
It formats the selected view's catalog recipe with integer `year`, `month`,
`day`, `hour` and `minute` and returns a text reference.
Missing fields return `""`. Present cells return opaque text references valid
for this composition only. `host.empty(ref)` checks for blank text.
`host.firstLine(ref)` returns the prefix before the first newline, or `""`
when absent. References retain their original catalog authority and locale.

Submit consecutive `host.row(slot, caption, colorA, colorB, border)` calls
for the visible window. Each `host.line(ref, x, y, w, h, opacity)` adds
clipped text relative to that row with opacity 0 to 255. Caption and text
arguments also accept qualified catalog keys. Use `host.display(ref, ms)`
once to replace a document and scroll to the top, with zero for immediate
display or up to 60,000 ms for reveal. Omit it to retain the open document,
scroll position and reveal. Layout errors or a failed script discard the batch.

### Sparse lists

[Logs](logs.md#remote-computer-logs) and [File Server](security.md#authorized-remote-file-server)
use fixed row controls. Declare the list, tooltip and scrollbar on entry.
An empty scrollbar tooltip suppresses that caption. Call
`host.show_scrollbar()` on each composition that needs the bar. Logs retains
the bar and drag across updates. File Server replaces the controls when its
bank or offset changes. Neither list requires a document or detail panel.

After `host.range`, emit a `host.band(slot, framed, start, end, border)` for
each slot in range. Colors are 24-bit RGB integers. Use -1 for both gradient
ends to leave the background clear. Add inset, clipped cells with
`host.line(text, x, 0, width, height, opacity)` relative to the row.
`host.column_line(text, x, width)` draws a white column without an inset.
It and the `column-header` button style allow legacy glyphs to extend past
the column and clip shaped text. `host.caption(ref)` reads the text of a
resolved label, for example to look up a display alias.

The control caption joins cells in submission order. A band without cells
and slots beyond the last row clear to the background and remain clickable.
The host checks model indices against the window before resolving slots.
It draws the candidate before publishing a related session change.

### Table views

A table uses the list's slots, range, scrollbar, visible indices and selection.
Use a fixed panel instead of a scrolling document. The
[Software Market](software.md#software-market-view) supplies text and integer
fields. For a table with independent scroll buttons, use
`host.keyed_list(x, y, width, pitch, height, capacity, action)` in place of
`host.list` and its scrollbar. Give each visible record a unique control
with `host.row_id(id)` immediately after `host.record`. The engine retires
the old controls when the visible IDs change. See the
[Hardware Market](services.md#hardware-market-view).

On initial composition call these after either list declaration.

- `host.row_tip(key)` assigns a shared tooltip.
- `host.column(field, x, width, format, argument)` declares up to eight
  clipped columns with offsets relative to the row. An empty format uses
  the model's text. Otherwise the engine formats the integer field with the
  named argument in that view-authorized catalog entry.
- `host.panel(id, x, y, width, height)` creates a bordered, wrapping text
  region. Width must exceed 20 pixels for the margins.

For a list with permanent slots, call `host.fixed_window(size)` between
`host.list` and `host.scrollbar`. This keeps vacant slots registered and
clears the whole area between frames. The window controls the scroll limit
and thumb size. It can be smaller than the number of slots.

On every composition call `host.range` and submit one
`host.record(slot, dimmed, colorA, colorB, border, framed)` per visible
row in order. Two empty colors leave the background transparent. A framed
row keeps its border when the pointer leaves. Keyed rows instead retain
the highlighted button background and use clipped text with half opacity
for dimmed cells. The engine resolves columns
against the same visible record. Read integers with `host.number(index, field)`.
Use `host.bytes(key)` to measure a caption in UTF-8 bytes. `host.display`
changes the panel, retaining its current caption until a timed reveal starts.
Allow up to 256 KiB of cells and formatted text per composition and up to 3,276,800 ms
for a panel reveal (50 ms per byte at the 64 KiB caption limit).
Omitting the display call preserves any reveal in progress. A removed or
newly restricted mission invalidates its old briefing immediately, including
any pending reveal. The renderer preflights the full caption, initial frame
and rows before accepting a pending command.

The [Mission Board](missions.md#mission-board-presentation) uses
`host.pair(slot, shade, colorA, colorB, border, first, x1, second, x2)`
in place of a record. Both references use the same 0–255 gray level.
Offsets are relative to the row. The first caption paints last and both
clip at the right edge of the row. `host.date(seconds, key)` formats a
32-bit unsigned game date with hour, minute, day, month and year arguments
and returns a text reference.

To compose a localized message, set up to 16 distinct named arguments with
`host.integer_arg(name, value)`, `host.string_arg(name, value)` or
`host.text_arg(name, ref)`. The last resolves a text reference or a catalog
key. `host.format(key)` consumes the arguments and returns a text reference
for the current composition. Unused arguments reject the batch.
`host.message_text(ref)` reads a qualified catalog key or a text reference
as a string for combining with saved text or line breaks.

When a model provides decimal fields, `host.decimal_arg(name, index, field)`
adds the numeric value as a named catalog argument and returns true. A
missing value returns false and adds nothing. An invalid index or field
rejects the composition. The [campaign report](services.md#campaign-program-version-report)
uses this to distinguish an unknown version from zero.

### Sheets and forms

A sheet combines fixed row slots with independent fields. A form has fields
and controls without fixed row slots. It can read all model indices from 1
through `count` with `host.cell`, `host.number` and `host.selected`. The model
defines whether index 0 supplies extra text or numbers. See
[Agent Rankings](services.md#agent-rankings) and the
[Gateway Catalogue](services.md#gateway-catalogue-presentation).
Declare the layout only on initial composition. Use the table operations for
sheet rows. The scrollbar is optional and unoccupied slots stay clickable.
The model can retain an offset past the last full window. The thumb clamps
independently. The first column supplies the row's control caption.

A [periodic snapshot form](../../src/app/snapshot_form.cpp) calls
`host.refresh_after(seconds)` once per composition with an integer from
1 through 86400. The selected
[account poll policy](../../packs/hacker-elite/src/ui/screens/bank_account_poll.lua)
receives `ready(speed, elapsed_seconds, interval_seconds)` and returns a
boolean. The host samples whole UI seconds and subtracts the last accepted
poll time with unsigned wrap. The bundled policy admits a poll at positive
speed once the interval elapses. Account animations pause at zero speed.

After an accepted poll request, the host checks the live account grant and
publishes the fresh snapshot only after composition succeeds. Reload
recomposes the last accepted snapshot, checks the candidate poll policy,
and keeps the pending deadline. The next successful poll adopts the
requested interval.

- `host.paginate()` marks the preceding `clipped-body` as the view's one
  paged label. It returns true when the measured lines exceed the available
  height. A reveal cannot share the label. [Mail Settings](authentication.md#plot-personal-computer)
  receives the first visible line, number of lines that fit and last valid
  starting line. Offsets start at zero. Without a paged label all three are zero.
- `host.measure_column(field, format, argument)` measures the widest entry
  across the model. Use it for up to eight columns. `host.line_height(key)`
  returns the maximum of the measured heights and that label's height.
  `host.right_align()` aligns the most recently declared column to its right edge.
- `host.localize_ref(ref)` selects measured layout for a formatted reference
  using the same rules as `host.localized(key)`. `host.append(ref, suffix)`
  joins two text references or keys, retaining the first locale.
- `host.field(id, x, y, w, h, border)` creates one of up to 16 passive fields.
  Use a theme border, `white`, an empty string to clear the background alone,
  or `none` to leave the background visible. Use `line` for a clipped line
  or `clipped-body` for wrapped text clipped over the existing background.
  Use `value` for a single line inset ten pixels from the left with no border
  or background fill. Shaped values must fit the remaining width.
- `host.button_field(id, x, y, w, h, action, tip)` creates a button with a
  replaceable caption. Declare up to 64 of these on initial composition.
  Set the label with `host.caption(id, ref, "", 0)`. Updates preserve the
  control and its action. The renderer checks the new caption before
  committing the associated session change.
- `host.measure_caption(id, ref)` prepares the complete message in a field
  and returns its grapheme count. Use it to check feedback before
  displaying the form and choose a duration for `host.caption`.

A form can enable a queue of up to 256 captions. The
[Contact view](mission-contact.md#contact-presentation) uses it for a transcript.

- During entry and answers, `host.enqueue(field, ref)` stages a caption for
  a `line` field. The renderer checks the complete text before accepting the
  batch. Queued text counts toward the 256 KiB composition budget.
- When the form is idle, the next composition calls `host.next_line()` once
  and reads prior field values with `host.previous(id)`. Both return text
  references. An unused field returns an empty string. The queue advances
  only when the new frame is accepted.

On composition, call `host.caption(id, ref, initialText, ms)` to replace a
field immediately or reveal it over time. The first reveal starts from
`initialText` or an empty string. Later reveals start from the visible text.
`host.picture(id, field)` reads a model-authorized image at source size and
clips it to the field. Each composition can decode up to 16 MiB of images.
Omitted fields retain their contents. The engine validates complete captions,
pictures and the proposed frame before accepting a command.

### Local view effects

The [signal exercise](authentication.md#protovision-game-server) enables two
operations during `handle`. A local action can request one of each and must
return the current form state without a command. Effects publish together
only after successful validation. They run on the UI clock through pause and
F5. Replacing the layout leaves existing outlines at their original coordinates
and does not replay sounds. Leaving the page retires the effects.

- `host.expand_outline(x, y, w, h, end_w, end_h, rgb, ms)` draws a centered
  rectangle above the controls. Sizes interpolate linearly over 1–60,000 ms.
  Use positive integer sizes that keep both rectangles inside the canvas
  and a packed RGB color. Up to 256 outlines can overlap.
- `host.play(file, gain)` queues a WAV relative to `sounds/` at 0–100 percent
  gain. The pending queue holds up to 64 requests.

### Caption cues

A timed form binds one caption region with `host.caption_region`. The
[shared caption host](../../src/app/caption_cues.cpp) calls `handle` with the
form's inputs. Return its current state and declare up to 16 steps with
`host.caption_cue(tag, caption, sound, delayMs)`. Tags are opaque identifiers
for the adapter. Captions are complete UTF-8 strings. Use `host.caption_text(key)`
to resolve a qualified key through the view's declared catalog dependencies
and locale fallback. An empty sound is silent. Otherwise use a WAV path under
`sounds/`. The first step is silent and displays immediately. Use 1–60,000 ms
for a pending step and zero for the final step.

A retained view exports `cue_deadline(now, delayMs)` and
`next_cue(cursor, deadline, now)`. The deadline is in monotonic milliseconds.
Return `-1` for a completed sequence. The cursor is one-based. Return the
next index or nil to wait. Each update checks at most one step. The host
shapes captions before installation and commits each cue's caption, sound
and deadline together. Invalid timing stops the sequence at the accepted cue.

An adapter can select a phase view to validate each prepared cue and assign
a semantic observation independently of the cue tag. The caption host checks
each observation against the adapter's supported values before installing the sequence.

Reload can replace captions, sounds, layout and observations while preserving
tags and intervals. The host keeps the accepted cursor, deadline and pending sound
commands. A new sequence is required to change tags or intervals. The
[shared timed form](../../src/app/timed_remote_form.h) receives read-only inputs,
a view selector and a lifetime. It checks the lifetime and current controls
before exposing cues or wake requests. The [session adapter](../../src/app/timed_form_session.cpp)
captures the connection epoch after commit. Replacing the connection retires
the old presentation even when the route matches.

### Editable forms

[ViewCanvas](../../src/app/view_canvas.cpp) exposes editor declarations when
the caller supplies an input contract. [ViewForm](../../src/app/view_form.cpp)
uses them for [stock quotes](authentication.md#stock-market-quotes),
[account registration](authentication.md#account-registration-view),
[agent registration](#agent-registration) and
[payments](financial-world.md#customer-transfer-controls).
[Console](security.md#console-view) uses the same declarations with one
visible field and a command prompt.

- Declare a stationary `host.region` for each role. Call
  `host.editor(role, id, style)` once per role in Tab order. Use `text` or
  `boxed` for visible single-line fields and `area` for multiline fields. Private fields require `password`. The host
  rejects missing roles, duplicate controls and attempts to change masking.
- Call `host.inputs(placeholderKey, submitId)` once. The placeholder initializes
  visible fields without a supplied value. An empty key leaves them blank.
  Passwords start empty. Return activates the specified form control. An empty
  submit ID selects newline entry instead.
- ViewForm exposes `host.feedback(reason, titleKey, bodyKey)` for up to 16 distinct
  errors. The active view's catalog selection supplies the dialog text.

The shared canvas checks that each editor is a stationary region on the
new view and that the submit control belongs to it. F5 restores focus and
retained field values by role. Control IDs and Tab order may change.
Timed captions keep their original start time. The replacement must
compose and draw before it takes over. The host passes only the arguments
listed by each view contract to Lua.

## Behavior candidates

Manifest `format_version` stays 1. `behaviors-v1` enables and requires
`behaviors` and `replacements` alongside the script and dependency fields.
`catalogs-v1` remains required. Unknown features and fields fail.
Translation contributions require `translations-v1`. Script-only packs
use empty catalogs and a null default locale.

A behavior-enabled manifest adds these fields to the common identity/provenance
and catalog fields:

```json
{
  "requires": ["catalogs-v1", "behaviors-v1"],
  "script_api": 1,
  "lua": "5.5",
  "dependencies": {},
  "behaviors": {
    "demo.echo": {
      "script": "scripts/echo.lua",
      "exports": {
        "start": {"function":"enter", "arguments":["string"], "result":"string"}
      },
      "state_schema": null
    }
  },
  "replacements": {}
}
```

`script_api` is exactly unsigned integer 1, independently of the pack release.
Lua language is exactly `5.5`; the engine pins its release/patch execution
contract separately. This describes the primitive invocation mechanism, not a
new game-command API. Game host operations still need their recovered use case.
There are 1..512 local behavior IDs using the existing local-ID spelling, and
1..32 public exports per behavior. Public/Lua function names are 1..64-byte ASCII
identifiers (letter/underscore, then letters/digits/underscores). Each export
requires `function`, `arguments` and `result`; at most 16 argument kinds, chosen
from `nil`, `boolean`, `integer`, `number`, `string`. Result is one of those kinds.
The declaration does not prove the source actually exports/returns that contract;
activation and invocation enforce it. Domain owners keep short signatures
and primitive conversion beside their range checks and error handling.

With `optional-exports-v1`, an export may include the boolean `optional` (default
false). A target marked optional permits replacements to omit that operation.
A declared optional operation still requires its Lua function at activation;
calling an omitted operation fails without falling back. Omitted and false
markers normalize identically; true is part of the gameplay digest.

`state_schema` is required: null for stateless declarations, otherwise a positive
32-bit schema version. Only the [simulation entry point](sessions.md#pack-simulation)
can persist a non-null schema. Other required schemas prevent session opening. Optional `limits` requires all three keys,
`heap_bytes`, `instructions` and `host_calls`, within the VM's supported ranges.
Normalization records defaults explicitly in the digest. Host APIs must still
bound C/host work; these limits do not promise a wall-clock deadline.

Source paths use existing portable root/role rules. Each distinct source is read
once and must be nonempty UTF-8 text without NUL or a binary prefix, at most 1 MiB. The
64 MiB pack and 256 MiB catalog-selection input totals include source bytes.
ContentPack retains those exact bytes and hashes. It does not compile/execute
Lua or select a live provider. No lazy filesystem reads or module search paths.

`replacements` maps up to 512 qualified targets to owned local behavior IDs.
The mapping `"org.example.original:demo.echo": "custom.echo"` requires a
direct dependency on `org.example.original` and a local `custom.echo`
declaration. Selection validates targets and compatibility. Discovery alone
cannot authorize replacement or mutate a session.

[Candidate evidence](../evidence/gameplay-pack-candidates.md) defines the canonical
per-pack record and SHA-256 encoding. Catalogs, locales, release/display metadata,
root paths and dependency release strings do not affect that local digest.
Code, behavior contracts, state schemas, resource limits and replacements do.
Pure catalog packs have no gameplay record. The resolver must add actual
providers/gameplay dependency relationships to form a session identity; the
per-pack digest is not that identity or an implemented save-compatibility check.

### Private behavior modules

Declare shared simulation code in `behavior_modules` and give consumers
explicit `imports`. The default [loan rules](banking.md#current-account-loan-borrowing)
both import the same credit-unit helper.

```json
{
  "behavior_modules": {
    "credit-units": {"script": "src/game/bank/credit_units.lua"}
  }
}
```

A behavior that declares `"imports": ["credit-units"]` reads its dependency
with `local credit = (...)["credit-units"]`. Modules may also declare
imports. Each receives only its direct dependencies and returns one table.
Discovery enforces the same 64-module, 16-import, source and graph limits as
[view modules](#private-view-modules), using a separate namespace. The selected
provider resolves imports within its own pack. A leaf module can serve both
roles when `behavior_modules` and `view_modules` declare the same module ID
and script path with no imports. The loader reads the source once and each
consumer initializes it in its own VM. Other files serve one role.

Each activation initializes the dependency graph once in a fresh VM, with
the behavior's instruction, memory and host-call limits. Helpers receive
the behavior's capabilities. Loading cannot call host functions. The
loader shares compiled code across equivalent activations, while each
instance owns its tables and closures. State that must survive a session
or worker candidate belongs in the published simulation schema.

The gameplay digest covers a behavior's ordered import list and the
declarations and source hashes of its reachable modules. Unused module
declarations are validated during discovery. Changing an unused file or a
module used only by views leaves gameplay identity intact.

<a id="implemented-m5b2-selection-and-activation"></a>

## Selection and activation

[ContentSet](../../src/content/content_set.h) loads one explicit enabled selection,
reusing CatalogSet's identity/exact-version/dependency/cycle/catalog checks.
Every owned behavior initially provides itself. A replacement must target an
existing behavior, declare every mandatory target export and no unknown exports,
and match ordered argument/result kinds for each declared export. Optional target
exports may be omitted. Its Lua names, code, limits and provider-owned state schema
may differ. Competing providers and replacement chains reject. Input order never
selects a winner. Direct dependencies and exact versions remain required.

Discovery and resolution execute no Lua. On first use, `ContentSet::activate`
compiles the selected provider's retained source into an immutable in-memory
chunk with Lua debug metadata. Activations of the same qualified provider share
that chunk, including through copies of the selection. Failed or cancelled
compilation leaves the slot empty for a later retry. Each activation loads and
evaluates the chunk in a fresh VM and checks the declared Lua functions by
protected raw lookup before returning a BehaviorInstance. Activation validates
function presence without invoking exports to infer signatures. The instance
accepts only declared public exports, enforces their declared kinds and maps them
to the selected Lua names. Default and custom providers follow the same path.

The provider's declared heap limit independently caps the compiler VM's live
Lua heap, the generated chunk's byte count, and the execution VM's live Lua heap
including chunk loading. Packs still supply Lua source, and compiled chunks
stay in memory for the lifetime of the selection cache. Direct ScriptProgram
creation continues to load source.

A failed activation returns no instance. Construct the replacement before changing
a live owner. Instances outlive source files and the selection, own independent
VM state and follow M5a's thread/cancellation rules. Caller preflight errors preserve
the context; script failures, quotas, cancellation and wrong result kinds close it.
No failure calls a default rule. Host effects still need domain transactions.
No new game host operation or base script is supplied by this mechanism.

The canonical gameplay selection record contains the runtime-contract tag,
all enabled gameplay pack IDs/local digests and direct gameplay dependency edges,
and every target-to-provider mapping. Sorted compact UTF-8 JSON without a trailing
newline is hashed with SHA-256. Pure catalog nodes/edges, translations, locales,
display metadata and release strings are excluded; release requirements still
validate. The record is unchanged by enabled-pack input order. The
[save contract](sessions.md#saves-and-compatibility) defines fingerprint handling
and compatibility on restore.

The installed pack probe adds:

```sh
hacker-elite-pack-probe --selection /path/to/base /path/to/custom
hacker-elite-pack-probe --invoke org.example.flow:sample.flow start arguments.json /path/to/base /path/to/custom
```

Append `--icu ICU_DATA_FILE` for formatted catalogs. Selection mode reports the
canonical record/hash, provider map and diagnostic pack order. Invoke mode reports
the selected provider, typed result and selection hash. `arguments.json` uses
M5a's array of `{"kind":"integer","value":41}` records; no host functions are bound
by the probe. [Evidence](../evidence/behavior-selection.md) records exact hashing,
activation/failure behavior and checks. Lua syntax/export validation happens at
activation, not discovery; a resolved candidate is not a live or tested provider.

## Downloaded code and failure handling

Load Lua source only. Expose allowlisted host operations and pack-local module
loading; omit unrestricted I/O, OS, debug and native-module access. Apply
execution and memory budgets to callbacks and any supported coroutines. Bound
host operations too: an instruction hook cannot interrupt arbitrary native
work. Protected calls catch script errors but do not impose resource limits.
Lua documents allocator control through
[`lua_newstate`](https://www.lua.org/manual/5.4/manual.html#pdf-lua_newstate)
and instruction-count hooks through
[`lua_sethook`](https://www.lua.org/manual/5.4/manual.html#pdf-lua_sethook).
These are implementation tools, not a claim that a sandbox already exists.

Report pack ID, behavior ID and script location on failure. Preserve a defined
session state, cancel affected pending work and present an explicit recovery
or stop outcome. Do not hide errors by switching providers or granting broader
access. Test limits and failure policy before advertising downloaded-code
support. Packages carry authorship/license notices and exclude retail inputs;
retain the provenance requirements in [NOTICE](../../NOTICE).
