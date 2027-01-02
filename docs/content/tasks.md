# Tasks and CPU policy

[Content pack contracts](../CONTENT_PACKS.md)

## Session-owned transient tasks

[TaskRegistry](../../src/game/task_registry.h) owns live tasks and dispatches
work through the selected CPU policy. The [HUD CPU widget](runtime.md#hud-cpu)
chooses display captions and routes requests for the bound task.

GameSession prepares the empty registry before publication. Failed preparation,
save, logoff or publication keeps live tasks. Successful restore/replacement,
reset/logoff and destruction cancel them all. Ordinary save leaves priorities,
work and independent Tutorial cursors running. No task/clock/handle/VM is saved;
relaunch starts a fresh rule. Selected content must outlive its Tutorial contexts.

C++ handles contain a registry identity and increasing instance number, never
Lua pointers or list indices. Duplicate names remain distinct; first-name lookup
uses current order. Add/remove/priority changes publish complete selected-policy
outcomes. Stale or foreign handles cannot affect another instance. The registry
validates explicit selection and clears references to retired tasks.
Generic C++ admission requires a nonempty canonical ASCII title of at most
63 bytes without whitespace and a finite version in (0,1000], matching the
supported session-software domain. These are engine bounds, not native caps.

Dispatch samples a monotonic uint32 clock and asks selected cycle once. The
[selected traversal](#task-cpu-traversal) then chooses each task from the live
list. The bundled traversal advances the index after every visit. Each task
gets current priority and accumulator inputs immediately before work. C++
publishes accumulated work before one callback and the remainder only if that
handle survives. A removal can shift an entry behind the current index. An
append can add a visit later in the same cycle. Entries remain alive through
their own callback after removal or reset. Each cycle visits at most 256 tasks. Update cannot reenter.

After one due dispatch, including an empty list, C++ samples time again and
consumes the shared timestamp. It preserves elapsed time through pause and uint32
wrap, saturates the input interval and rebases ambiguous backward/half-range
jumps. Lua still chooses cadence, rate and pause behavior. A task callback error
removes that task and reports once; already completed callbacks stay committed,
and survivors resume at the next due cycle. CPU-provider failure freezes the
registry without fallback. A failed post-dispatch clock sample also freezes it
so completed callbacks cannot replay.
Tutorial intents and new launches reject while that registry is inactive.

GameSession's direct Tutorial launch preserves Script43's lack of an installed
file check. Software-menu admission checks the live canonical title and finite
exact float version before dispatch; unsupported tools remain unavailable.
Tutorial ignores work units and updates once with current typed pane/map and real
session message/mission observations. UI intents cannot call Tick. There are no
new task mutation, widget or clock hosts in Lua.

[The registry contract](../../tests/task_registry.py) checks actual default/custom
dispatch, callback mutation/lifetime, time, selected failures and session
save/load teardown. [Native mapping](../evidence/task-registry.md).

## IP Probe

The default [launch rule](software.md#installed-software-launch-rule) opens an
address field for installed Probe versions 1–3. Go starts a one-second wait
measured in whole wall-clock seconds. The next admitted update with the window
visible passes the current field to the [shared Lua query](tutorial.md#ip-addressing-query-rule).
Go cancels a pending probe or returns a completed probe to idle. Close retires
the task.

A computer found at the address, including through a LAN dial-up location,
sends one report to the Player's inbox immediately with the session date. It
preserves the address field and lists occupied
security slots in order. Version 1 names the device type, version 2 adds its
level, and version 3 adds its enabled state and indicates bypass when set.
Version 3 uses the effective device flags for the connected computer. An
unknown address or a location without a computer changes the field to a failure
caption. The first visible admitted update more than five seconds after
completion restores the entry prompt. The report is saved with ordinary mail.

The selected `tools.ip-probe` rule provides `delay`, `cooldown` and `detail`
through `ip-probe-v1`. Each takes the installed version as an integer and returns
an integer. The [shared phase rule](tutorial.md#ip-addressing-phase-rule) uses
the delay and cooldown. The report provider uses the detail level.

`tools.ip-probe-report` requires `ip-probe-report-v1` and a null state schema.
Its `compose(detail, count, address, name)` export receives two integers and
two strings and returns nil. The device bindings use one-based slots in stored
order. `device_name` and `device_level` read the computer's device facts.
`device_enabled` and `device_bypassed` use the checked live snapshot when the
computer is connected and the saved facts otherwise.

The provider adds named row arguments through `string_arg` and `integer_arg`.
`format(key)` consumes those arguments and formats an authorized catalog key.
The provider stages one report through `reply` and sets its message arguments
through the shared mail bindings. C++ validates the candidate and publishes
the inbox update with the task result. Saved reports from the timing provider
continue to use their original catalog authority.

The [shared Lua window](tutorial.md#lookup-and-probe-view) supplies the Probe
controls and captions. [Native evidence](../evidence/world-link-policy.md#ip-probe-reports).

## Password Breaker rule

`hacker-elite:tasks.password-breaker` requires behaviors-v1,
password-breaker-v2 and null state_schema. Runtime v188 adds the password-only
entry; the [runtime inventory](../runtime-inventory.md) owns current selection counts.
[PasswordBreakerRule](../../src/game/password_breaker.h) activates the selected
provider through ContentSet::activate. The live C++ task owner below consumes
candidates and prepares its C++ window and original target field.

```text
target(secret: string, difficulty: integer, security: integer, locked: integer) -> nil
password(secret: string, difficulty: integer, locked: integer) -> nil
advance(secret: string, nominal: integer, threshold: integer, counter: integer,
        locked: integer, guess: string, work: integer, visible: boolean,
        target_alive: boolean) -> nil
```

C++ supplies captured account or password-challenge facts and accepted progress.
secret is NUL-free UTF-8 up to 63 bytes; target requires nonempty account secrets,
while password and advance also accept a known empty challenge. difficulty,
nominal, threshold and counter are signed-32 values; security is nonnegative signed-32; locked is 0..63. The cursor
can exceed a new shorter secret after retargeting. guess is a NUL-free byte buffer
of exactly the secret's byte length. It can contain partial UTF-8 while native
byte work runs; it is not a caption or a saved text value. The C++ view projects
complete graphemes. A complete outcome reveals the captured secret,
even when retargeting left the working guess with an unrevealed prefix.

Default target applies the native account-security multiplier before variance.
Default password copies the signed difficulty directly, without an account lookup,
name fallback or multiplier. Both retain the accepted locked cursor, reset the
counter/guess and share variance, including the -1 threshold. Default advance
returns idle without work, RNG or completion for an empty secret, preserving
Tick's outer length guard. v1 is rejected; replacements declare all three exports.
Numeric hosts and their execution semantics are unchanged.

The exports return explicit nil after exactly one outcome:

```text
publish(nominal: integer, threshold: integer, counter: integer, locked: integer,
        guess: string, status: string, locked_events: integer) -> nil
random31() -> integer
```

Status is active, idle, complete or retired. locked_events is 0..63, for C++ to
present character-lock cues after publication. No host grants access, changes
world state, targets controls, presents UI or plays audio. random31 consumes one
inclusive 0..INT32_MAX draw from a private SessionRandom copy. The accepted result
contains candidate progress and RNG state; evaluating or discarding it does not
mutate caller inputs. SessionRandom preserves the existing saved RNG sequence,
not native libc rand's sequence. The default preserves native draw order/count.

advance accepts nonnegative signed-32 work. C++ transports it in consecutive
quanta of at most 128, with fresh numeric scratch/VM budgets each time and no
other task interleaving. It stops on idle/complete/retired and aggregates lock
counts across the evaluation. The default declares 1,000,000 instructions,
32,768 host calls and an 8 MiB heap per invocation. Remaining work is never
silently dropped on an active outcome. Provider state must be in the supplied
progress/outcome values; call partitioning is not a game clock. VM locals are
transient, not serialized or rolled back. A failed quantum discards the entire
candidate and retires that context. A caller abandoning publication after a
custom provider ran must retire that context before retrying.

The rule receives the CPU context's ten extended numeric hosts plus
`ext_store_float(value: integer) -> number`, a direct nearest-even binary32 store
returned as an exact double. Scratch IDs follow the same per-invocation bounds
and cannot cross calls or quanta. These hosts are inactive during module load.
Overflow, invalid handles, malformed/duplicate/missing outcomes, provider errors,
budget exhaustion and observed cancellation retire the rule without fallback.
Diagnostics omit secret/guess values and provider exception text. Default
security modifiers cover 0..10; other levels or signed-32 numeric overflow fail
explicitly. These bounds do not define additional native account support.

The [native evidence](../evidence/password-breaker.md) records exact numeric stores,
retarget cursor retention, signed counter wrap, randomization order, final-byte
variance and next-unit completion. [PasswordScreen evidence](../evidence/password-administration.md)
records direct difficulty, zero-length work and CODE-only completion. The [custom test fixture](../../tests/fixtures/rule-packs/org.example.password-breaker/manifest.json)
uses two units per byte without RNG draws through the same API. Independent
rational vectors check the default; replacement and failure checks are separate.
Neither direct evaluation nor transient task cancellation proves L3 persistence.

### Live task publication

Each installed Password_Breaker task activates the selected provider. UserID
targeting queries active world.authentication for the named account; password-only
targeting captures the separate canonical challenge. Remembered strings supply
neither a secret nor a grant. The C++ host consumer keeps progress, captured
secret and accepted RNG per instance, while the session shares CPU dispatch and the saved RNG sequence.
Retargeting uses a fresh rule context and the accepted locked cursor.

C++ presentations prepare owned publication commands before any candidate becomes
live. The form owns a scoped target token tied to the session, connection/access
epoch, full route, registration and original controls. Reconnecting to the same
host, closing/replacing the form or replacing session ownership makes it stale.
Weak task views implement hiding; hidden work does not call the cracking rule.
An expired target retires the task when visible work resumes.
PasswordTarget carries a form kind: openUserIdPasswordTarget uses the name-taking
consumer; openPasswordScreenTarget uses the name-free consumer. Mismatched modes
reject before consuming the selected task. Raw scopes currently require known
challenge facts on the canonical standalone InterNIC role; absent facts, unrelated
hosts and bank/high-security parent screens reject. Secret/difficulty changes
invalidate the captured authority and retire stale work. This engine lifetime
rule also retires abandoned empty targets, whose native Tick never reaches its
missing-button removal. No address or fake admin record substitutes for these facts.

Admitted targeting stages the selected PasswordTarget security event with candidate
RNG/codes, after which original field and window preflight must succeed. Monitor
trace admission, task progress, RNG and remembered codes publish together; failure
or closed/stale controls publish none. Raw targeting does not run an account
credential query or UserID Login event.

All three exports accept active, idle, complete and retired outcomes.
On complete, the consumer prepares the full captured field value and remembers
the appropriate native protocol through the existing bounded storage operation:
UserID uses NAME/CODE and PasswordScreen uses CODE alone. Protocol bytes are not
escaped; the 128-byte native output buffer permits at most 127 encoded bytes.
The consumer removes the task through selected CPU policy before publishing progress, RNG, codes and
prepared views without failure. A failed/stale presentation discards candidates
and retires that rule; no default provider runs as fallback. CPU cleanup failure
cancels the affected registry rather than leaving live payloads with dead policy.

Completion does not change the name field, authenticate, click Proceed or start
a tutorial-specific trace. Only empty-name UserID targeting requests the native
admin fallback. Saves keep active work running; restore/logoff/reset drop it,
preserving durable codes/RNG under the save contract. The current selection owns
subsequent work after reload. No task/target/view state is serialized. The visible
InterNIC PasswordScreen/controller route and bank parent integration remain
separate; [raw task checks](../../tests/password_screen_task.py) exercise the
installed mechanism with owned synthetic presentations.

The [password](authentication.md#remote-password-form) and
[UserID](authentication.md#remote-userid-form) views select targeting actions
and the reveal pace. C++ validates the current field, advances whole graphemes
and plays sounds. UserID completion reveals the code at 50 ms per secret byte
by default. Name, its active composition and unrelated pending animation are
unchanged.

### Password panel view

[Password Breaker and Dictionary Hacker](../../packs/hacker-elite/src/ui/tasks/password_panel.lua)
share the selected `hacker-elite:password-panel` view. The
[desktop task router](runtime.md#desktop-task-window-routing) handles its focus
and close requests. The bundled view gives long displays room to wrap within the
viewport and plays `done.wav` at quarter gain for each character lock.

- `open()` returns view state. `compose(state, instance, word_list)` declares
  the body and title with `host.region` and the Close artwork with `host.image`
  and `host.blend_image` from the [shared canvas](runtime.md#presentation-views).
  After each control, `host.panel_role(role)` assigns it to `body`, `title` or
  `close`. The layout supplies the final bounds in `handle`. Actions are
  `focus`, `close` or empty. Tooltips and the keys passed to
  `host.labels(title, waiting, progress)` use qualified catalog IDs.
  `host.colors(top, bottom, outline)` accepts packed RGB values.
  `host.lock_cue(sample, volume)` selects a WAV from `sounds/` and its percentage
  gain. Composition returns `"window"`. Earlier layouts can use
  `host.control(role, id, action, tooltip)` and
  `host.close_images(normal, hover, pressed, opacity)`.
- `handle(state, word_list, targeted, count, slots)` returns `"window"` after
  setting `host.control(role, x, y, w, h)` for each role. `count` is the
  current grapheme count. `slots` is at least one and includes any cells
  retained for reflow. Declare one `host.label_cell(x, baseline, width)`
  for waiting and dictionary text, then `slots` calls to
  `host.glyph_cell(x, baseline, width)` in display order. The host checks
  that each placement fits the viewport before replacing the layout.
  `host.measure(role, x, y, w, h)` measures `title` or `waiting` and returns
  zero for stock English text. The adapter reuses placements while targeting
  and counts stay the same. Earlier providers can supply
  `host.rows(x, baseline, label_width, columns, step_x, step_y, cell_width)`
  instead of explicit cells. The bundled Lua grid expands that declaration.

The [release policy](../../packs/hacker-elite/src/ui/tasks/password_panel_input.lua)
receives `select(focus_released, close_released)` for a batch of live control
releases. It chooses `focus`, `close` or an empty string. The bundled policy
gives Close priority when both controls release in one update. The host validates
the three nonempty release combinations at attachment and on F5, then uses the
accepted table while servicing input. Modal input and retired controls are
filtered before lookup.

The [display policy](../../packs/hacker-elite/src/ui/tasks/password_panel_display.lua)
receives `select(phase, word_list, targeted)`. The host validates and caches
every combination for the active tool at attachment and on F5. Phases are
`attach`, `target`, `work`, `reload-waiting` and `reload-visible`. Return
`waiting` to show the waiting label, `retain` on target or work to keep the
current panel text, or `reflow` on `reload-visible` to lay out the existing
cells again. A targeted panel can render `dictionary` progress for Dictionary
Hacker or `guess` cells for Password Breaker. The bundled policy preserves
the waiting caption on target and updates the cells on work.

The policy receives no code or guess bytes. The adapter prepares the cells,
formatted percentage, textures and cues before publishing a work change.
A partial multibyte grapheme displays a working ASCII glyph or `x` until the
complete grapheme is available.

## Dictionary Hacker

Buy and install `Dictionary_Hacker`, then launch it from Software and select
the code field on a connected game login form. UserID targeting uses admin
when the name field is empty. An unknown account retires the task. A running
Monitor triggers the usual in-game trace on accepted targeting.

The visible task advances with CPU work over the mounted game's word list.
A match fills the existing form and remembers a code for the connected game
host. The task itself does not submit the form. Close, exhaustion or a lost
target retire the work. Saving preserves remembered codes through the normal
save path. Task progress remains transient.

The selected `hacker-elite:tasks.dictionary-hacker` behavior exports
`batch() -> integer`. It has no hosts or saved state. It returns the positive
number of list positions per CPU unit, four by default. The shared C++ password
task owns the mounted list snapshot, target lifetime, and checked publication.
The window reports progress as a percentage through the `dictionary-hacker.ui.*`
catalog entries.
[Native evidence](../evidence/password-breaker.md#dictionary-hacker).

## Revelation Tracker

The installed `Revelation_Tracker` executable opens a read-only task from
Software. It starts at “Listening...” and reveals results on the first
whole-second tick more than three seconds after opening. Once revealed,
the panel follows the current saved infection list as the world publishes
changes, including while the game clock is paused.

The heading reports whether the saved address list contains any entries.
The list displays each positive infection in saved order with its address and
game hour and minute. A retained clean site contributes to the heading and
has no visible row. A stopped computer can remain in the list until cleanup.
A known empty list shows “No infected systems”. An older save with unknown
history shows that the history is unavailable. A tracked host with no
recorded timestamp still shows its address.

The title selects the task and Close retires its CPU row and controls.
The fixed scrollable panel keeps all rows accessible. The task reads existing
world state and uses no additional save fields.
[Native Tracker](../evidence/ordinary-missions.md#tracker-entries-after-inquiry-closure)

### Revelation Tracker view

The [selected Lua view](../../packs/hacker-elite/src/ui/tasks/revelation_tracker.lua)
owns the layout, listening deadline, row filter and captions. The
[snapshot binding](../../src/app/desktop.cpp) supplies saved
site order, versions and dates. The
[shared canvas task host](../../src/app/canvas_task_window.cpp) owns the wake
timer, document formatting, scrolling and transactional reload. [F5 reload](runtime.md#development-reload)
retains the listening deadline and view state. After reveal it recomposes the
last presented snapshot and keeps the scroll position within the new range.
A report can explicitly reset scrolling.

- `open(now)` schedules one wake at a wrapping 32-bit presentation time
  with `host.wake_at(milliseconds)` and returns the initial view state.
- `compose(state, instance)` publishes canvas controls and one
  `host.document(id, x, y, w, h, initial, up, track, down)`. Its final four
  arguments are catalog keys for the initial text and scrollbar tooltips.
  Include `instance` in control IDs. Return `"window"`.
- `handle(state, "report", known, count)` runs at the listening deadline
  and when the site snapshot changes. Use the one-based `host.version(index)`
  and `host.dated(index)` to select rows. `host.format(key, index)` supplies
  the named `address` and, when recorded, `hour` and `minute` arguments.
  Index zero formats a heading without row arguments. Publish one
  `host.report(text, reset_scroll)` and return the next view state.
- For a pointer action, `handle(state, action)` can send `select` or `close`
  with an empty argument through `host.command` and returns the next state.
  The [desktop task router](runtime.md#desktop-task-window-routing) decides
  whether to apply the request.

## Revelation release

Software opens the installed `Revelation` executable at its file version
and selects its CPU row. Launch queues `sounds/revelation.wav` followed by
the regular Software cue. During CPU dispatch, the default
[gateway rule](services.md#gateway-device-drivers) checks the release flag
after more than ten whole seconds on the task clock. A clear flag triggers
the starter gateway replacement and disconnect, even without a self-destruct
device. Desktop retires that task after publication and restores the
disconnected gateway controls.

The base outbreak schedules [GrandTour's terminal scene](sessions.md#grandtour-victory)
and requests a release with `host.revelation_release()` after a qualifying
infection. The selected `world.plot-outbreak` provider can opt in through
`plot-outbreak-release-v1` with `plot-outbreak-v2`. Its observe callback can
request one release per invocation. A failed or rejected proposal publishes
no release. The committed outcomes are transient and are cleared when the
session is replaced or restored. Equal deadlines can publish separate
outcomes.

The selected
[`hacker-elite:tasks.revelation-dispatch`](../../packs/hacker-elite/src/game/software/revelation_dispatch.lua)
requires `revelation-dispatch-v1` and has no persistent schema.
Its `dispatch(pending, terminal) -> nil` export receives a nonempty batch of
committed requests. Call `host.start_next()` once per request while
nonterminal. Stop when it returns false. GameSession discards the remainder
after a registration failure and rejects starts outside the batch or after
the session ends. A failed dispatcher reports an error and discards
unstarted requests. Published tasks stay active.

The dispatcher contributes to the gameplay fingerprint. Packs replacing the
former `desktop-revelation-releases` view can replace this behavior instead.

The selected
[`hacker-elite:tasks.revelation-launch`](../../packs/hacker-elite/src/game/software/revelation_launch.lua)
provider requires `revelation-launch-v1` and has no persistent schema.
Its `prepare() -> nil` export declares one
`host.launch(task_title, campaign_program)` per accepted release. The
bundled rule supplies `Revelation` and `revelation`. The host reads the
named program's version from the active session, then registers the
task only after the provider returns successfully. Task registration
checks the title and version and applies the selected CPU policy.

The bundled [campaign feedback view](#campaign-task-feedback) chooses
`sounds/revelation.wav` for the automatic release. Desktop receives the
number of accepted launches and publishes one cue per launch. An error in
feedback leaves the accepted launches active. Other scheduled scenes do not
start a task.
The CPU label uses `hacker-elite:revelation-release.ui.task.title`.
The inspected Linux launch had a gated burst renderer
whose visibility button was never created on cold launch.
[Native release path](../evidence/ordinary-missions.md#grand-tour-victory)

### Revelation task clock

The selected
[`hacker-elite:tasks.revelation-clock`](../../packs/hacker-elite/src/game/software/revelation_clock.lua)
provider requires `revelation-clock-v1` and has no persistent schema. Each
automatic or manual release task has a private instance.
`initialize(launch_sample) -> nil` receives the unsigned 32-bit monotonic
millisecond sample, or `-1` if the launcher has no sample. In that case the
bundled rule takes its first admitted sample as the starting time.

`sample(now) -> integer` returns a whole-second observation, or `-1` to
keep the pending observation as it is. The bundled rule carries the launch
sample's millisecond offset into the whole-second calculation, uses a
32-bit modular difference across clock rollover, and suppresses duplicate
seconds. C++ keeps the latest observation for the
[campaign task router](#campaign-task-routing) through deferred world
publication.

## Local Faith executable

The [installed software rule](software.md#installed-software-launch-rule)
selects the Faith capability for its bundled executable or a replacement
title. Its only running control is its CPU row. On each serviced CPU tick it
plays `sounds/faith.wav` and checks a running Revelation release task. If
Revelation is absent, Faith reports that and retires. An older Faith version
keeps running. An equal or newer version retires both tasks and reports
the purge. A purge before the local Revelation reset prevents that task from
resetting the gateway.

The selected
[`hacker-elite:tasks.faith-target`](../../packs/hacker-elite/src/game/software/faith_target.lua)
behavior requires `faith-target-v1` and has no persistent schema.
`select(faith_version, candidate_count) -> integer` returns a one-based
candidate slot, or zero when the list is empty. The host snapshots live
Revelation tasks in registry order and exposes
`host.revelation_version(slot) -> number` during selection. The bundled
rule chooses the first candidate. An invalid slot fails the Faith task.

The stateless
[`hacker-elite:tasks.faith`](../../packs/hacker-elite/src/game/software/faith.lua)
behavior still uses `faith-local-v1` and
`tick(version, revelation_version) -> string`. Both arguments are
captured binary32 task versions supplied as numbers. A target version of
zero means no Revelation was available. The result is `wait`, `absent`
or `purge`. C++ checks that `absent` has no target and `purge` has a
live target. The task registry prepares both CPU reallocations
before removing a pair. GameSession services each Faith or Revelation result
after its CPU work and before the scheduler visits the next live task index. A task shifted behind
that index waits until the next cycle. The [campaign task router](#campaign-task-routing)
handles deferred work. The [campaign feedback view](#campaign-task-feedback)
chooses Faith's cue and catalog notice. Both tasks are transient.
[Native local Faith task](../evidence/ordinary-missions.md#local-faith-task)

## Campaign task routing

The selected
[`hacker-elite:tasks.campaign-routing`](../../packs/hacker-elite/src/game/software/campaign_task_routing.lua)
behavior requires `campaign-task-routing-v2` and has no persistent schema.
`select(kind, world_pending, terminal, after_tick) -> string` receives the
checked task kind (`faith` or `revelation`), the background world gate, the
terminal flag and whether the call follows a CPU tick. The
[deferred pass](#deferred-campaign-task-order) offers pending observations
before CPU dispatch. During the CPU pass, GameSession calls the router
at the task completion boundary and sends each outcome to Desktop in
dispatch order. Callers can run CPU updates without campaign publication
services, leaving any campaign observations pending.

Return an empty string to retain the observation, `apply-faith` to resolve
Faith's pending work, or `replace-gateway` to prepare Revelation's pending
gateway replacement. The bundled rule defers while world work is pending
or the session is terminal. GameSession validates the selected effect
against the live task kind and both gates before consuming its observation.
An invalid decision reports a task failure and retires the task when the
gates permit. The rule has no host operations.

GameSession returns the Faith outcome for the separate campaign feedback
view. Gateway replacement uses the checked publication callback so the
presentation can preflight before the session commits. The old task is
removed after publication if its registry and session are still active.

The selected behavior contributes to the gameplay fingerprint. Existing
`campaign-task-routing-v1` gameplay replacements can keep
`allow(kind, world_pending, terminal, after_tick) -> boolean`. A true result
selects the effect for that task kind. The public contract keeps `allow`
required and declares `select` optional so v1 replacements still load.
GameSession calls `select` for v2 providers.

### Deferred campaign task order

The selected
[`hacker-elite:tasks.campaign-deferred`](../../packs/hacker-elite/src/game/software/campaign_deferred.lua)
behavior requires `campaign-deferred-v1` and has no persistent schema.
`dispatch(count) -> nil` receives a snapshot of pending observations
as one-based slots in registry order. Before visiting a slot, the provider
can read its `faith` or `revelation` kind with `host.kind(slot)`.
Call `host.visit(slot)` once per slot to declare the complete service order.
The bundled rule visits slots in snapshot order.

GameSession validates the full order before servicing any task. It resolves
each handle again because Faith can retire both itself and its target.
Retired slots are skipped. The per-task router still decides whether each
offered observation can run while world publication is pending. The pass
stops if publication changes the session revision or retires its task registry.
Desktop receives publication requests and feedback as the pass runs.

A rejected order consumes no pending observations, reports one task error,
and disables the deferred pass for the current session revision. The normal
CPU callbacks still use the per-task router.

## Campaign task feedback

The selected [campaign feedback view](../../packs/hacker-elite/src/ui/tasks/campaign_feedback.lua)
receives `handle(event)` and returns the same event. The events are
`revelation-release` for an automatic release and `faith-waiting`,
`faith-absent`, or `faith-purged` for a serviced Faith tick. The bundled
Software menu owns the manual launch cues.

The handler may declare one `host.play(wav, gain_percent)` per event. The WAV
path is relative to `sounds/`. On Faith events it can also use
`host.notice(title_key, body_key)` once. Keys resolve in the selected view's
catalog scope. An active modal retains priority over a new notice.

Desktop validates the feedback and queues the automatic release cue only after
the task starts. Faith feedback follows the checked task outcome and retains
CPU callback order. A failed feedback script discards its declarations and
reports the error. The accepted campaign outcome still takes effect.

## Task startup

The selected
[`hacker-elite:tasks.startup`](../../packs/hacker-elite/src/game/software/task_startup.lua)
requires `task-startup-v1` and has no persistent schema.
`prepare(title, has_previous, opens_directory) -> string` receives the task
title and two booleans reporting a live previous selection and availability of
the Agent Directory effect. Return `keep-selection` to retain the registry's
[launch selection](#automatic-task-selection), `select-new` to select the
candidate, or `keep-previous` to restore the previous selection or clear it
if the previous task has retired.

Call `host.open_directory()` at most once to stage the
[Directory launch effect](#agent-directory-launch-rule). GameSession checks
the selected task and effect before publishing them. The bundled policy
keeps the registry selection and opens the Directory when available.

The startup behavior contributes to the gameplay fingerprint. Packs replacing
the former `hacker-elite:task-startup` Desktop view can now replace this
gameplay behavior. The [Desktop launch](runtime.md#desktop-task-startup)
prepares presentation and owns its cleanup. GameSession owns task rollback.

## Agent Directory

The installed `Uplink_Agent_List` executable opens Agent Directory from the
normal software menu. The task takes a snapshot of the saved agent handles and
gateway files at launch. It sorts handles bytewise and puts later actors
first among equal handles. It assigns ten parts by position in that ordered
list. A readable numbered data part reveals the real names in its group.
An encrypted part displays Encrypted. Missing data and the
Player's own identity display Unavailable.

The reader recognizes the case-sensitive `Uplink_Agent_Data` marker
anywhere in a title and reads a signed decimal integer from the start of
its second whitespace-delimited field. Values 0 through 9 identify parts,
including titles with leading zeros or a different suffix. A title without
a valid part number is ignored. A later matching file slot supplies the
displayed state when a part occurs more than once. The view pages through
the snapshot. Closing and relaunching picks up any newly copied or
decrypted files. Ordinary saves retain the files and actor facts. The task
and its page position are transient.

The default Internal Services file bank supplies the reader and encrypted
parts 0–3 and 5–9. The reader also recognizes part 4 if the gateway contains
it. File access uses the existing administrator permission.

### Agent roster order

The Directory and [Rankings](services.md#agent-rankings) use
`hacker-elite:world.agent-roster-order` with the `agent-roster-order-v1`
capability. Its stateless `run(count) -> nil` export receives the number of
actors in saved insertion order. `actor_compare(left, right)` compares their
saved names bytewise using one-based indices. `visit(index)` must emit every
actor once. The default provider reconstructs the Person tree's root-left-right
order with equal names inserted on the left. The host forms the agent cohort
from the returned order, leaving mailboxes and non-agents out of the cohort.

### Agent Directory projection

The [selected Lua provider](../../packs/hacker-elite/src/game/world/agent_directory.lua)
owns handle sorting, fragment matching and row visibility. The host supplies
the cohort in [agent roster order](#agent-roster-order) and file slots in bank
order. A legacy session without actor history supplies just the Player.

`hacker-elite:world.agent-directory` requires `agent-directory-projection-v1`
with a stateless `project(actor_count, file_count) -> nil` export. Host
indices are one-based for both inputs.

| Host call | Result |
| --- | --- |
| `handle(actor)` | The actor's canonical handle. |
| `player(actor)` | Whether the actor is the Player. |
| `file_title(slot)` | The saved title, or an empty string for a vacant slot. |
| `file_encrypted(slot)` | Whether the saved slot has a nonzero encryption level. |
| `row(actor, visibility)` | Append an actor once with `concealed`, `encrypted`, or `readable` visibility. |

The host resolves readable identities from the saved roster. The Player
must stay concealed. Duplicate or missing rows and invalid indices reject
the projection. The full snapshot is required before the task or launch
callback can be published.

### Agent Directory view

The [selected Lua view](../../packs/hacker-elite/src/ui/tasks/agent_directory.lua)
owns the page size, layout, caption choices and navigation. The
[canvas task host](../../src/app/canvas_task_window.cpp) owns control lifetime
and publishes each composed page as one replacement. A small desktop binding
validates row reads against the launch snapshot. The base view displays up to
eight rows and omits unavailable navigation buttons. [F5 reload](runtime.md#development-reload)
recomposes the current offset using the original launch snapshot.

`open()` returns the initial page state. `compose(state, count, instance)`
uses the canvas primitives and returns `"window"`. The one-based
`host.encrypted(row)` supplies the fragment state. `host.cell(row, column, key)`
supplies a text reference for `handle` or `identity`, using the catalog key
when the name is concealed. Pass that reference to `host.text`. Include
`instance` in control IDs so simultaneously installed controls have distinct
identities. `handle(state, action, count)` returns the next page state.
`host.command("close", "")` requests retirement through the
[desktop task router](runtime.md#desktop-task-window-routing).

### Agent Directory launch rule

The [software launch rule](software.md#installed-software-launch-rule) selects
the Directory capability. With initialized campaign state, the default
[task startup rule](#task-startup) requests the selected
`hacker-elite:world.agent-directory-launch` behavior after installing the view.
Older saves with unknown campaign state still open the directory.
API 1 requires `agent-directory-launch-v1` and a stateless `open(date) -> nil`
export. The date is the live world date in seconds.
`special_completed(number)` returns 0 or 1 for objective numbers 0–31,
or −1 when progress is unavailable. `schedule_scene(date, act, scene)`
inserts a future deadline with positive uint32 IDs using the shared
[campaign scene queue](sessions.md#campaign-scene-queue). A rule failure
discards its schedule changes and retires the new task. Raising an existing
view leaves the queue alone.

The default queues scene (12, 1) seven game days after each new launch
while objective 10 is incomplete. It consumes no random draws. The scene
pair identifies native notification type 12 in the standalone queue.
Multiple launches retain separate insertion IDs, including at the same
game date. The default scene rule dispatches once the deadline is strictly due.
It adds the assignment and grants the delivery server's link and credentials.
Its briefing lists that same address, login and password, the 50,000-credit
ceiling and the terms for partial delivery and abandonment. Later callbacks
skip the employer draw if the assignment is already active or complete.
The saved replay opens the Directory twice and ties both deadlines with the
nine ordinary notifications. Both orders issue one assignment, and its
briefing and grants identify the same saved File Server account.

[Delivery settlement](mail.md#directory-delivery-claims)
runs when the Player sends the employer a matching claim. The successful
award schedules the [status and news follow-up](sessions.md#campaign-agent-status).
[Native program and launch callback](../evidence/ordinary-missions.md#agent-directory-program-and-data)

## LAN tool providers

At launch the [pack selector](../../packs/hacker-elite/src/game/lan/tool_selector.lua)
requires `lan-tool-selection-v1` and receives `select(tool, version)`. The
tool is `scan`, `probe`, `spoof`, or `force`. Version is the installed
software version. The rule calls `host.bind(work, phase, admission)` for Scan
or `host.bind(work, phase, admission, target)` for a node tool, exactly once,
and returns nil.

Unqualified IDs name behaviors in the base pack. Qualified IDs can name
behaviors in the base pack or in the selected selector provider's pack. Normal
pack replacements still apply to each bound ID. The host checks the selected
role's features, argument and result types, and absence of saved state schema
before it registers the task. A selection or activation error leaves no task
registered. The selected rules stay with the task for its lifetime.

## LAN discovery tick admission

Scan, Probe, Spoof and Force share the selected
[admission rule](../../packs/hacker-elite/src/game/lan/discovery_admission.lua).
It requires `lan-discovery-admission-v1` and has no saved schema. Each visible
task supplies `choose(tool, phase, go, connected, has_target, completed, units)`.
The tool and phase are string IDs. `go` marks an explicit Scan request.
`connected` means the task's connection and capture requirements are met.
`has_target` indicates a captured node target. The last two arguments are work
already completed and CPU units available for this dispatch. Hidden or retired
tasks do not call the rule.

| Result | Checked effect |
| --- | --- |
| `hold` | Leave the task and its work as-is. |
| `start-scan` | Accept Go and capture the current location for Scan. |
| `start-target` | Move a pending node tool into its work phase without using CPU units. |
| `advance` | Advance an existing work phase. Node tools require a valid connection and capture. Scan uses its captured location, including the first tick after departure. |
| `clear-target` | Reset a finished task for reuse. |
| `retire` | Retire a task whose connection requirements are no longer met. |

C++ checks each instruction against the live task and keeps the existing
topology, access and panel publication guards. An invalid action fails the
dispatch before it accepts work.

## LAN tool target admission

The selected [target rule](../../packs/hacker-elite/src/game/lan/target_admission.lua)
requires `lan-target-admission-v1` and has no saved schema. A visible Probe,
Spoof or Force task receives
`choose(tool, phase, node_kind, node_id, visibility, has_scan, lock_target)`
when the selected task is offered a visible node. `node_id` is the sparse ID
on the connected LAN. `has_scan` reports captured scan parameters and
`lock_target` identifies a node with lock state.

| Result | Checked effect |
| --- | --- |
| `ignore` | Keep the current target and work. |
| `clear` | Clear a pending target and return the task to idle. |
| `place` | Capture the offered node, reset its work and place the panel. |
| `retain-result` | Capture and place the panel while keeping its terminal phase. |

A visible node consumes the selection even if the rule declines it or the
selected tool expects a different kind of object. Hidden nodes leave the
selection in place. C++ rejects placement during active work and enforces the
scan data required by Spoof and lock data required by Force. It rechecks the
selection, connection and node after preparing the panel.

In the default pack, reselecting a tool before its first work tick can replace
the pending target. Offering a non-lock to a pending Force clears it. A finished
Probe or Force can accept another placement with its old result visible. The
next visible tick resets the task and discards that target.

## LAN Scan

An installed `LAN_Scan` and `HUD_LANView` open the scan through the LAN software
category. Go captures the current location and starts a new work counter.
The CPU scheduler advances visible scans against that location's LAN.
At a known non-LAN endpoint, including the gateway, the first tick leaves the
bar empty and the second publishes the finished caption.
The [default admission rule](#lan-discovery-tick-admission) keeps the first
work tick on the captured LAN even if the player has disconnected or dialed elsewhere. Once the counter is
positive, a different endpoint retires the scan. A modem and its router
count as separate endpoints. A finished task stays available and Go can
start work on the newly connected LAN. Close removes the task.
If an unidentified node lacks scan parameters, Go reports that the LAN
cannot be scanned. Identified nodes need only their saved visibility.

The [Scan phase rule](../../packs/hacker-elite/src/game/lan/scan_flow.lua)
requires `lan-scan-flow-v1` and has no saved schema. It receives
`choose(starting, endpoint, ready, settling, required, completed)` on Go
and each admitted work tick. `endpoint` is `lan`, `non-lan`, or `unknown`.
`ready` means every unidentified node in the captured LAN has scan parameters.
`settling` records a prior zero-work transition. The last two arguments are
the work counters.

| Result | Checked effect |
| --- | --- |
| `start` | On Go, begin with a fresh budget at a scannable LAN or known non-LAN endpoint. |
| `unavailable` | Reset the counters and show that the endpoint cannot be scanned. |
| `discover` | Prepare work and observations against a captured LAN with complete scan data. |
| `settle-empty` | Record the first zero-work tick at a known non-LAN endpoint. |
| `finish-empty` | Finish with zero counters from the non-LAN or settling path. |
| `finish` | Finish an admitted work tick and retain the displayed work counters. |

The adapter still checks the captured endpoint and publishes the counters,
observations and prepared panel together.

The selected `hacker-elite:tasks.lan-scan` behavior requires `lan-scan-v1`,
`behaviors-v1`, API 1, Lua 5.5 and a null state schema. It exports `required() -> integer`
and `advance(required, completed, units, version) -> integer`. The first three
advance arguments are integer work counters. Version is a number from the installed
file. The result is the next counter, bounded by the required work and available units.

During `advance`, `node_count()` and `node_value(index, field)` expose the captured
nodes in sparse-ID order using zero-based invocation indices. The fields are
`visibility`, `threshold` and `difficulty`. A missing threshold or difficulty
rejects its read. `reveal(index, visibility)` stages one nondecreasing observation
per unidentified node with captured scan parameters. It accepts levels 1 and 2.
The external entry is already identified for the scan. The C++ owner validates the
captured LAN and prepares the caption before publishing the discoveries.
The graph reads committed visibility. Closing or reopening the game clears work
counters and retains node discoveries through the save format.

The default requires 300 units. It compares the saved threshold with
`floor(completed × 1024 / required)` and truncates `version - 1 - difficulty`
toward zero. Results 0 and 1 reveal visibility 1 and 2 respectively. See the
[native scan mapping](../evidence/ordinary-missions.md#lan-scan-discovery).

## LAN Probe

An installed `LAN_Probe` and `HUD_LANView` expose the probe in the LAN software
category. Pick it up using its progress strip and select a visible LAN node.
The progress strip moves underneath the target. Its first half is node
identification and its second half is link discovery. The startup tick enters
identification without advancing the bar. An already identified target moves
to the link stage on the first identification tick. The strip shows that
tick's system work until the first link work tick. Startup publishes the
caption even after a disconnect. The connection check begins on the
following tick and retires work if the Player is disconnected or the
captured node is missing. A redial completed between CPU ticks keeps work
on the captured LAN. Identification reveals the captured node. Link work
uses access to the matching slot on the connected LAN and reveals wires on
the captured LAN. On a public connection, the link stage can finish with
every captured wire untouched.
Reset in LAN View keeps the current connection and Probe work and clears the
spoof. In the link stage the next tick checks the new access state before
revealing any wire. The next visible tick after completion resets the probe
for reuse.
[Probe across a subnet reset](../evidence/ordinary-missions.md#probe-across-a-subnet-reset)

[Target selection](#lan-tool-target-admission) is shared by the LAN node tools.
File Copier receives neither a source nor a destination from a LAN node.

The [Probe phase rule](../../packs/hacker-elite/src/game/lan/probe_flow.lua)
requires `lan-probe-flow-v1` and has no saved schema. It receives
`choose(moment, stage, identified, links_ready, required, completed)` around
an admitted work tick. `moment` is `before` or `after`. `stage` is `system`
or `links`. Before link work, `links_ready` reports whether the reachable
unresolved links have captured parameters. Before system work it is true
because identification does not read link parameters. After system work,
it reflects identification and link readiness in the staged topology.

| Result | Checked effect |
| --- | --- |
| `discover` | Before work, prepare observations and updated CPU counters for the current stage. Link work requires valid captured parameters for reachable links. |
| `unavailable` | Stop work and report unavailable data. If work was already prepared, its valid observations still publish. |
| `continue` | After work, publish it and retain the current stage. |
| `links` | After system work, start link work on an identified node with sufficient link data. Display the staged system counter through the transition tick. |
| `finish` | After work, publish the result and mark the task finished. |

The adapter rejects an incompatible result before it publishes the counters,
observations, or panel changes.

The selected `hacker-elite:tasks.lan-probe` requires `lan-probe-v2`,
`behaviors-v1`, API 1, Lua 5.5 and a null state schema. It exports
`required(stage) -> integer` and
`advance(stage, required, completed, units, version, target, current) -> integer`.
Stages are `system` and `links`. The final two arguments are zero-based node
ordinals on the captured LAN. The current slot is mapped to an ordinal
when it exists there and uses `-1` otherwise. The work arguments use the same
bounds as LAN Scan. `node_value(index, "visibility")` reads node visibility.
`node_value(index, "locked")` reports 1 for an enabled LAN lock or a main
server with an [enabled guard lock](authentication.md#main-server-guard-locks).
It returns 0 otherwise.
`node_value(index, "subnet_allowed")` reports 1 for an unrestricted node or a
matching live spoof, evaluated against the captured node. The system stage
can identify a restricted node. During `links`, `target_accessible() -> boolean`
reports the connected LAN monitor's decision for the captured target slot.
It returns false when the monitor is inactive or the slot is absent.
`link_count()` and `link_value(index, field)` expose captured links in
captured order. Fields are `from` and `to` as node ordinals, `visibility`,
`threshold`, and `difficulty`. The default finishes the link stage with the
links untouched if the target is locked, outside the current subnet, or lacks
a discovered endpoint at its own end of a link. The Player's current node
passes the endpoint check. A radio hop can put the Player at a restricted
receiver. Probe link work there still needs a matching spoof. Reachable
targets require captured parameters for their unresolved incident links.
The task rechecks reachability during link work and reports unavailable
when it needs missing parameters. `lan-probe-v1` replacement providers
keep the same-LAN lifetime and their original exports and hosts. The added
v2 binding advances `scriptRuntimeContract` to `org.hackerelite.lua-5.5.1.v488`.
[Radio receiver and Probe evidence](../evidence/ordinary-missions.md#probing-from-a-subnet-restricted-radio-receiver)

`reveal` identifies only the targeted node during `system`. During `links`,
`reveal_link(index, visibility)` stages an incident link with its discovered
end or full visibility. `reveal` can then make the far end of a staged full
link visible at level 1. During link work, visibility queries include an earlier
node reveal from the same dispatch, so parallel links can expose the same
neighbor once. The host validates reachability, scope and monotonic observations.
Progress, discoveries, and presentation publish together for each dispatch
against the same captured topology and live admission.
Saves retain observations and parameters. The task and its unfinished work
are transient.

The default uses 70 system units and 100 link units. On the captured
unguarded graph, the link stage can observe the current node or an identified
node with a discovered incident endpoint. An installed version below the
link difficulty proposes observation 1 or 2 for the target end. The wire
keeps the higher observation, so two weak probes from opposite ends produce
one-sided visibility 2. For a remote target with only that wire, this
makes the second endpoint eligible for later probing. A sufficient version
fully reveals the link and exposes its hidden far end as unidentified.
[Native probe mapping](../evidence/ordinary-missions.md#lan-probe-discovery)
· [Opposite-end check](../evidence/ordinary-missions.md#probing-opposite-ends-of-one-wire)

## LAN Spoof

An installed `LAN_Spoof` and `HUD_LANView` expose the spoof tool in the LAN
software category. Use the progress strip to pick up the tool, then select a
visible node with known difficulty. The strip moves under the target in
300 ms. The first tick publishes the scanning caption before checking the
connection or consuming work. After success or failure, selecting another node
moves the strip and preserves the result. Launch a fresh Spoof task for a new
attempt. Spoof checks that the Player is connected and its captured node
still exists. A redial completed between work ticks keeps the captured
target and progress. A new dial clears the old spoofed identity and the
strip keeps its finished result.

The [Spoof work rule](../../packs/hacker-elite/src/game/lan/spoof_flow.lua)
requires `lan-spoof-flow-v1` and has no saved schema. It receives
`choose(required, completed, units, version, difficulty)` during an admitted
work tick. It sets the candidate count once with `host.set_completed(count)`
and returns `continue`, `succeeded`, or `failed`. The adapter enforces
monotonic progress within the task budget and available CPU units. It prepares
the panel and rechecks the connection and captured difficulty before publishing.

The selected `hacker-elite:tasks.lan-spoof` still provides the target budget
through `required() -> integer` and the result through
`succeeds(version: number, difficulty: integer) -> boolean`. It requires
`lan-spoof-v1`, `behaviors-v1`, API 1 and a null state schema.
The default adds available work up to the 70-unit budget and calls
`host.succeeds()` at completion. That operation uses the selected outcome
provider, which by default succeeds when the installed version is at least the
captured target's difficulty. Success sets the monitor's spoofed node ID from
that target. The connected LAN uses that ID for its own subnet
checks. Failure and closing the tool preserve the last successful ID. Reset
and disconnect clear it. A matching ID allows a new route step and the probe's
link stage at a restricted node. Replacing that ID preserves already staged
hops. After Back removes a hop, staging it again uses the current identity.
Node passwords and other access checks still apply. The identity and task
are transient.

See the [native spoof and subnet mapping](../evidence/ordinary-missions.md#lan-spoof-and-subnet-access).

## LAN Force

Install `LAN_Force` and `HUD_LANView`. Select the tool's progress strip, then
choose a visible lock in LAN View. The strip moves to the node in 300 ms.
The first tick publishes the scanning caption. Starting with the next tick,
Force checks that the Player is connected. A redial completed between work
ticks keeps the original target and progress. Closing the tool cancels
immediately. The next visible tick after completion resets the tool for reuse.

The selected `hacker-elite:tasks.lan-force` requires `lan-force-v1`,
`behaviors-v1`, API 1 and a null state schema. It exports:

```text
required() -> integer
advance(required: integer, completed: integer, units: integer, version: number) -> integer
succeeds(version: number) -> boolean
```

Work must advance by at most the supplied CPU units and cannot exceed the
positive requirement. The [Force phase rule](../../packs/hacker-elite/src/game/lan/force_flow.lua)
requires `lan-force-flow-v1` and has no saved schema. After a checked work tick,
`choose(required, completed, version, locked, dormant)` returns `continue`,
`failed`, `succeeded`, or `succeeded-alert`. Calling `host.succeeds()`
queries the same rule instance that evaluated `advance` for that tick. A success clears the captured primary lock. Only
`succeeded-alert` asks the selected pursuit rule to arm the alert, and only
a dormant monitor accepts that request.

The bundled policy advances to 100 units, succeeds for every version and
requests an alert on success when the monitor is dormant. An open lock takes
the same work and can start a fresh alert after reconnecting. An administrator
already awake keeps its state and timer.
The lock change, pursuit state and RNG publish together after presentation
preflight. The next admitted connected update publishes the alert cue. On
a public connection the alert can sound and highlight the installed LAN View
button. Pursuit advances only on an active LAN. Disconnect clears the
highlight and the next dial resets the alert.
The existing lock save fields retain the result.
The task and pursuit are transient. [Native mapping and focused checks](../evidence/ordinary-missions.md#lan-force).

## Task CPU policy

The [registry-selected provider](#task-registry-policy-selection) requires
behaviors-v1, `task-cpu-policy-v1`, a null state schema, and exactly these
exports. The default target is `hacker-elite:tasks.cpu-policy`.

```text
allocate(event: string, count: integer, index: integer, removed_priority: number) -> nil
work(budget: integer, priority: number, accumulator: number) -> nil
cycle(cpu_speed: integer, elapsed_ms: integer, game_speed: integer) -> nil
```

Return explicit `nil`; returning no values is a contract error. The game-owned
[TaskCpuPolicy](../../src/game/task_cpu_policy.h) activates the chosen target
through ContentSet::activate. It owns a VM and numeric scratch arena, independent of
views and of the selection/files after activation. The policy prepares checked
candidates. The registry publishes them in the order selected by the traversal
behavior.

### Cycle, allocation and work outcomes

Cycle receives nonnegative signed-32 CPU speed, uint32 elapsed milliseconds since
the shared dispatch timestamp, and game speed 0..4. Its only outcome host is:

```text
publish_cycle(due: boolean, budget: integer) -> nil
```

Emit exactly once, with a nonnegative signed-32 budget. A non-due outcome must
have budget zero. A due outcome can also have zero budget. The default Lua rule
requires positive game speed and elapsed >= 100, then grants cpu_speed // 10.
Positive game speeds do not multiply the budget. Lua owns these thresholds and
rates; C++ only transports clock/hardware inputs and validates the outcome.
The registry dispatches at most once per update and publishes the shared timestamp
after dispatch, including an empty list. Pause retains that timestamp. Resume can
therefore produce one due cycle, without catching up missed periods. Monotonic
clock wrapping/rebase transport and registry publication are implemented in T3a3a.

C++ accepts at most 256 entries. This is a standalone resource bound, not a
recovered native task limit. Each priority is a finite fraction in [0,1]; their
sum may exceed one, as native redistribution can over-allocate. Each accumulator
is finite in [0,2147483647]. These are integrity bounds, not a C++ clamp or
normalization rule. Invalid caller count/index/enum/numeric input rejects before
execution without poisoning a valid policy.

The C++ add/remove/change methods create a post-operation ordered snapshot.
Add appends one zero-priority/zero-work slot. Remove omits the chosen slot and
passes its former priority. Change retains the list. Existing accumulated work
is preserved across all allocation operations. C++ indices are zero-based;
Lua indices and publication rows are one-based. The allocation inputs are:

| Input | Meaning |
| --- | --- |
| event | `add`, `remove`, `increase`, `decrease`, chosen through typed C++ operations. Lua owns the adjustment amount and allocation policy. |
| count | Snapshot entry count after add/removal, otherwise current count. |
| index | Chosen one-based index for increase/decrease; zero for add/remove. |
| removed_priority | Removed task's fraction for remove; 0.0 otherwise. |

Allocation-only hosts:

```text
priority(index: integer) -> number
publish_priority(index: integer, priority: number) -> nil
```

Reads always observe the immutable input snapshot, never earlier staged output.
Publish every row exactly once. Missing, duplicate, invalid or out-of-phase
writes fail the whole call; zero survivors require zero writes and explicit nil.
Lua can compute working arrays locally. C++ validates complete output before
returning it, preserving accumulated work and ordered cardinality.

Work receives one task's current priority/accumulator and a nonnegative signed-32
work budget. Evaluate one current task per call so later registry dispatch can
observe callback priority changes before evaluating the following task. Its
work-only host is:

```text
publish_work(accumulated: number, units: integer, remainder: number) -> nil
```

Emit exactly once. Both accumulators obey the bound above; units are in
[0,2147483647]. Zero units require identical accumulated/remainder double bits,
so an undispatched second value cannot be silently ignored. For a due task, the
registry publishes accumulated before calling Tick once with units, then publishes
remainder only if the same task still exists. This API does not invoke callbacks
or determine list mutation order. A custom policy may grant a different count;
there is no C++ permission or fallback calculation hiding behind this host.

### Task registry policy selection

The [pack selector](../../packs/hacker-elite/src/game/software/registry_policy.lua)
`hacker-elite:tasks.registry-policy` exports stateless `select() -> nil`.
Providers declaring `task-registry-policy-v2` call
`host.bind(cycleFlow, traversal, selection, cpuPolicy)` once. Bare rule IDs
refer to the selector target’s pack. Qualified IDs can refer to that pack or
the selected provider’s pack. The registry resolves and validates the four
contracts before publishing a session. The default names the bundled rules,
so existing replacements of those rules still apply. Providers declaring
only `task-registry-policy-v1` pass the first three arguments and continue
to use the selected replacement of `hacker-elite:tasks.cpu-policy`.

### Automatic task selection

The [selection behavior](../../packs/hacker-elite/src/game/software/task_selection.lua)
is selected as `hacker-elite:tasks.selection`. It requires `task-cpu-policy-v1`
and `behaviors-v1`, a null state schema, and the export
`choose(event: string, title: string, version: number) -> boolean`.
Before admitting a task, the registry calls it for these events in order:

| Event | A true decision |
| --- | --- |
| `launch` | Select the new task and clear any completed target. False keeps the current selection and completed target. |
| `complete-target` | Remember this task for pickup when it completes a target. Either decision clears the selection when the target completes. |
| `retire` | Clear selection and any completed target on retirement. Either decision clears references to the retiring task. |

The bundled behavior returns true for launch and target completion. The
registry caches the latter two decisions so completion and retirement can
publish without executing Lua. A rule error freezes the registry before
admitting the candidate or changing CPU allocation. Explicit selection and
deselection clear the completed target, and pickup still requires the same
live task and no current selection. Desktop startup can explicitly override
the automatic launch decision. See the [native target transitions](../evidence/file-copier.md#last-target-ownership).

### Task CPU traversal

The [traversal behavior](../../packs/hacker-elite/src/game/software/cpu_traversal.lua)
is selected independently as `hacker-elite:tasks.cpu-traversal`. It requires
`task-cpu-policy-v1` and `behaviors-v1`, a null state schema, and the export
`next_task(previous_index: integer, count: integer) -> integer`.

Each call receives the current live count and the index selected by the
preceding call, or zero at the start of a due cycle. The previous index can
exceed the current count after a callback removes entries. Return a one-based
live index or zero to finish the cycle. `host.visited(index) -> boolean` reports
whether the task now at that index has received work evaluation in this cycle,
including an evaluation that produced zero units. Appended tasks start
unvisited. The bundled policy advances to the next index while it exists.

The registry rejects out-of-range indices or repeats of a previously visited
task. An invalid decision freezes the registry and preserves completed work.
An empty list or 256 visits ends the cycle. Lua receives no task handles or
callbacks. See the [native order](../evidence/task-registry.md#recovered-order-and-safety-adapters),
[Lua rule checks](../../tests/lua/game/software/cpu_traversal_test.lua) and
[registry checks](../../tests/task_registry.cpp).

### Task CPU cycle flow

The selected [cycle flow](../../packs/hacker-elite/src/game/software/cpu_cycle_flow.lua)
`hacker-elite:tasks.cpu-cycle-flow` requires `task-cpu-policy-v1`, has a null
state schema and exports `run(visit_limit: integer) -> nil`. It runs once per
admitted cycle with a nonempty registry. `host.dispatch_next(previous_index)`
invokes the independent traversal provider, evaluates work at the selected
live index, and returns that index. Pass zero on the first call and the last
returned index thereafter. A returned zero ends the cycle. The engine enforces
the 256-visit limit and rejects repeated or out-of-sequence requests.

The default requests each step until traversal ends or reaches the limit.
A replacement flow may stop after fewer visits. C++ retains the active task
through callbacks, then publishes the remainder to its surviving handle.
It samples the clock after the flow returns while the owner is live, including
after retirement of a failed payload. A retired owner skips the final sample.
A bad flow freezes the registry and preserves work already dispatched.

### Extended numeric operations

T3a1's [finite binary80 helper](../evidence/task-arithmetic.md) now has narrow
primitive bindings in [ScriptExtendedMath](../../src/scripts/extended_math.h).
They are supplied to the selected CPU and Password Breaker contexts, not added
to Lua globals or unrelated behaviors. Numeric IDs refer to scratch values, not tasks or pointers:

| Host | Signature and result |
| --- | --- |
| ext_number | `(value: number) -> integer`, exact finite double promotion. |
| ext_integer | `(value: integer) -> integer`, exact signed-32 promotion. |
| ext_add, ext_sub, ext_mul, ext_div | `(left: integer, right: integer) -> integer`, 64-bit-significand nearest-even operation. |
| ext_neg | `(value: integer) -> integer`, sign negation. |
| ext_compare | `(left: integer, right: integer) -> integer`, -1/0/1 numeric ordering, with signed zeros equivalent. |
| ext_store | `(value: integer) -> number`, explicit nearest-even binary64 store. |
| ext_truncate | `(value: integer) -> integer`, signed-32 truncation toward zero. |

IDs are positive signed-64 integers, local to the owner and valid only during
one exported invocation. At most 16384 values may be created per call. All
numeric values are cleared on success or failure; IDs never reset/reuse within
that owner. A stale, forged, exhausted or out-of-phase reference fails. Preserve
intermediates through these operations until an explicit store is required.
Integer and number arguments do not coerce into one another. Division by zero,
nonfinite input and unrepresentable conversion fail through the selected rule.
No numeric token or VM heap is serialized.

Default [task_cpu_policy.lua](../../packs/hacker-elite/src/game/software/task_cpu_policy.lua)
owns cycle eligibility/budget, add/remove redistribution, +/-0.2 change/clamping,
deficit-only compensation and strict work dispatch/truncation. The numeric ledger
fixes evaluation/store order, including multiplying actual_delta * other_priority before the negative
ratio. Tutorial remains one transition per eligible Tick, not one per work unit.
The chosen x87 precision profile is checked independently; the retail process's
ambient FPU mode remains unmeasured. Do not equate these vectors with native
runtime parity.

### Failure, identity and extension checks

Host writes remain staged until the declared export returns exactly nil and
all output/cancellation checks succeed. On selected module/type/host/budget/
math/publication failure, discard candidates and numeric values, retire that
instance and report its provider. There is no default fallback or automatic
retry. Observed cancellation latches even if a caller clears its token. Construct
an explicit fresh context for retry. VM locals are transient; these exports
compute candidates from supplied state, not a supported persisted provider heap.
Registry lifetime and drop-on-load are implemented in T3a3a; durable world/provider
state is still separate and required for L3.

The default declares 32768 host calls, 500000 instructions and 8 MiB Lua heap
per invocation. The independent C++ scratch/count bounds apply even when a
custom provider chooses other valid VM limits. Maximum-size default add/change/
remove calls are tested within these budgets.

The [custom-provider test fixture](../../tests/fixtures/rule-packs/org.example.cpu-policy/manifest.json)
gives a new task all CPU, leaves other allocations unchanged, uses a 5 ms cycle
with cpu_speed // 5 budget and doubles per-task work within the host's numeric
bounds. It deliberately differs from native. The
[contract](../../tests/task_cpu_policy.py) checks exact-rational default outcomes,
that actual example, translation identity, complete candidates, numeric lifetime,
errors and cancellation. [Evidence](../evidence/task-cpu-policy.md) maps the native
contract. No live task or persistent recurring-rule acceptance is claimed.
