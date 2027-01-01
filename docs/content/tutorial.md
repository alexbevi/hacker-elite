# Tutorial and links

[Content pack contracts](../CONTENT_PACKS.md)

## Tutorial progression, chapter 1

The first-mail lesson checks the sender. C++ passes the sender reference to
the selected rule. See [native sender mapping](../evidence/tutorial-chapter-one.md#sender-mapping-correction).

The [mission pane](runtime.md#mission-details) preserves the text producer for the employer, description,
details and attached host names. The `desktop.mission.*` catalogs own headers, controls, reply
formatting and confirmation. Reply captures a current mission
identity and prefills the existing composer. The selected tutorial observes
`mission` and targets the live `mission_close` control through its existing
`close-mission` hint. The opaque panel covers the halo under the recovered
draw order. [Mission failure rules](mission-contact.md) handle abandonment.
[Evidence](../evidence/mission-details.md) records the native mapping and limits.

Target `hacker-elite:tutorial.progression` requires behaviors-v1 and
`tutorial-progression-v6` and a null state schema. It exports `advance`.

```text
advance(state: integer, event: string, pane: string, map: string,
        first_mail_sender_id: string, first_mission_employer_id: string) -> integer
```

[TutorialProgression](../../src/game/tutorial_progression.h) activates the selected
provider through ContentSet::activate. It is a game-owned transient context,
borrowing a booted GameSession and its immutable ContentSet. Both must outlive
it. The tutorial uses the live session's gameplay selection. No UI owns this VM. T3a3a's
registry owns contexts. The C++ daemon is launched through the in-game controls.
T3a3b emits `recreate` when Desktop attaches a missing view to a live task.
Clicking the CPU row of a visible daemon leaves its rule state alone.
The C++ CPU view looks up the plain single-line catalog ID
`hacker-elite:tutorial.ui.task.title` for its displayed caption. A catalog
contribution can translate it independently of the canonical `Tutorial` name
used for launch, lookup and Lua observations. English keeps the native spelling.
This adds no rule API, provider state or gameplay identity change. Row drawing
retains native unclipped text; long translations can overlap adjacent controls.
See [caption evidence](../evidence/hud-cpu.md#tutorial-task-caption-localization-2026-11-13).
Gateway Setup Yes uses the direct Script43 launch.
No opens Links directly. Software menu launch requires a live installed
canonical title/version. Its C++ callback uses GameSession::runInstalledSoftware,
which activates the same selected tutorial provider. The launch cue follows
successful task/view attachment. Each admitted launch creates a distinct task.

The integer is an opaque nonnegative signed-64-bit token. C++ starts with zero,
passes each accepted result into the next invocation and never interprets it.
It is eight bounded transient bytes, not a persisted schema or serialized VM.
Default Lua privately packs its cursor, Next eligibility and latch. Custom
providers may choose another encoding. VM locals are never durable state.

| Input | Values and ownership |
| --- | --- |
| event | `start` is constructor-only. Typed caller events are `tick`, `continue`, `skip`, `select-desktop`, `select-hack`, `select-future`, `recreate`. Start/recreate select chapter 1; selection events start chapters 1/2/3 without prerequisites. |
| pane | The [Desktop pane policy](#desktop-pane-observations) reports `none`, `hardware`, `memory`, `status`, `finance`, `mail`, `mission`, `composer` or `other`. |
| map | C++ reports `hidden`, `compact` or `expanded`. Hidden does not satisfy the default close-map objective. |
| first mail sender | The first actual SessionMessage.from.key, or empty only when there is no mail. No translated text or C++ classification is passed. The subject does not select the default branch. |
| first mission employer | The first actual SessionMission.employer.key, or empty only when there is no mission. |

The hosts stage a semantic outcome and return nil.

```text
lesson(lesson_id: string, narrative_id: string, can_continue: boolean)
hint(target: string)
suspend()
```

An invocation may emit at most one outcome. Start must emit one. A later call
may emit none, retaining the current lesson and outcome revision while accepting
its new token. A lesson carries stable qualified IDs of at most 257 ASCII bytes,
with a single colon, nonempty sides and letters/digits/dot/hyphen/underscore.
Narrative lookup additionally enforces the catalog's full ID grammar and the
selected provider's namespace/direct-dependency authority. It requires plain
text without arguments. A snapshot retains owned text and catalog selection
metadata. `can_continue` is rule eligibility, not a button or input callback.
Suspension clears the current lesson. C++ decides whether/how to present it.
Call `hint` after `lesson` in the same invocation. Use up to eight distinct
semantic targets. Each emitted lesson replaces its entire hint list. Suspension
clears it and an invocation with no outcome retains the accepted lesson.

| Purpose | Targets |
| --- | --- |
| Tutorial | `tutorial-body` |
| Toolbar | `hardware`, `memory`, `status`, `finance`, `compose`, `software` |
| Header | `date`, `location`, `pause`, `normal-speed`, `fast-speed`, `fastest-speed` |
| Tasks and map | `first-task-priority`, `open-map`, `close-map` |
| Notifications and mission | `first-mail`, `first-mission`, `close-mission` |
| Chapter-two actions | `disconnect`, `welcome-continue`, `third-task-increase`, `mission-reply`, `attach-file`, `send-mail` |

C++ resolves the named purpose to a live control and owns the pulse, geometry,
input and cleanup. Missing controls are skipped for the current lesson.
`first-task-priority` resolves to the first live CPU row. Mission Close awaits its
view. Widget names, coordinates and visual parameters are outside the provider
contract.

```lua
host.lesson("org.example.tutorial:inspect-finance", "org.example.tutorial:finance.prompt", false)
host.hint("finance")
```

Restoring a save binds the active rules and discards the tutorial cursor.
See [hint evidence](../evidence/tutorial-hints.md) for unchanged presentation.

Each call stages its outcome, invokes the exact declared export, validates the
returned token and checks cancellation/session identity before a no-throw commit.
The outcome revision changes only for an emitted outcome, so an unmet Tick or
latched Next cannot restart presentation. Wrong types, negative state, duplicate
outcomes, inaccessible/formatted text, module/host/budget failures or cancellation
preserve the last accepted snapshot and retire the context. No default fallback
or retry occurs. An explicit fresh context is required. Invalid typed caller
events/observations reject before invocation without poisoning a valid context.

Default [tutorial.lua](../../packs/hacker-elite/src/game/software/tutorial_progression.lua) owns
all 29 chapter-1 branches, including one transition per eligible Tick, inherited
flags, Next latching, missing-mail/mission entry redirects and menu suspension.
Native English comparisons map to stable initialized references
`hacker-elite:session.mail.welcome.from` and
`hacker-elite:session.owner.uplink`. This adapter preserves default entry
paths independently of translation; custom initializers should retain those
semantic references or replace the tutorial rule. First-list order matters.
The 29 narrative IDs use `tutorial.desktop.*.prompt`, including the generic
mail variant, with English and authored Unicode fixture text. The default rule
supplies semantic lesson hints. The [Tutorial window](#tutorial-window-view)
maps them to visible controls. The [desktop task router](runtime.md#desktop-task-window-routing)
decides whether click pickup, held-drag pickup or Close takes effect. A declined
drag keeps capture through release. An accepted Close retires the task, controls
and its owned hints.

Saving leaves a context active. Session reset/republication or observed token
cancellation retires it permanently. Reload cannot restore a token from the
unchanged save format; an explicitly constructed replacement starts at 1.1.
Recreate and desktop selection also restart at 1.1, fixing native menu-mode
incoherence. T3a3a implements registry-driven destruction/drop-on-load and headless
scheduling. T3b1 connects actual Desktop pane/map observations and the shared
TaskClock to a visible daemon. The replay flag requests one fresh context
after login and boot, leaving persistent world state untouched. Lua decides
lesson IDs, objectives and Next eligibility. Translation contributions retain
the selected gameplay identity. See [replay evidence](../evidence/tutorial-replay.md)
for UI and acceptance limits.

### Tutorial window view

The selected [Tutorial view](../../packs/hacker-elite/src/ui/tasks/tutorial.lua)
defines its controls and hint bindings. `open()` returns state and
`compose(state, instance)` returns `"window"` after declaring the panel.

| Host operation | Contract |
| --- | --- |
| `control(role, id, x, y, w, h, key, action, tip)` | Declare `title`, `skip`, `close`, `body`, `next`, and `desktop`, `hack`, `future` with their `-description` peers. The label key and optional tooltip are qualified catalog IDs. Actions are `focus`, `next`, `skip`, `close`, `desktop`, `hack`, `future`, or empty. |
| `follow_adjustment(role, dx, dy)` | Optional offset applied when following the pointer. Held drag translates the existing control positions. |
| `panel(max_height, top, bottom, outline)` | Declare after the body control. The maximum height bounds localized wrapping. Colors use packed RGB. |
| `close_images(normal, hover, pressed, opacity)` | Select TIFF resources under the graphics root and a percentage opacity. |
| `hint(name, source, id)` | Map a lesson hint to `body` with an empty ID, `control` with a control ID, or `route` with a control ID prefix that receives the connected endpoint. Omitting the binding leaves the hint unrendered. |

`handle(state, lesson_id)` chooses one `host.reveal(milliseconds)` duration
and returns `"lesson"`. Native code wraps and advances the selected text by
whole graphemes, gates Next on the accepted lesson, and manages dragging and
control lifetimes. The bundled view uses the existing English geometry, with
localized expansion up to 200 pixels.

The selected [body anchor view](../../packs/hacker-elite/src/ui/tasks/tutorial_body_anchors.lua)
exports `select() -> nil`. Call `host.follow_body_bottom(role)` at most once
for each control that should keep its declared vertical distance from the
panel bottom as the body grows or shrinks. The title and body are fixed
reference roles. The bundled view anchors `next`. The host uses the same
anchor declarations during text reflow and pointer-follow movement.

The shared task-window host runs the Tutorial in the
[`tutorial` frame phase](runtime.md#desktop-task-view-services). The view
receives the current Desktop observations when it handles an intent. If a
live view fails during that phase, Desktop records the error and retires
the task. The bundled order refreshes CPU rows in that pass and shows the
failure notice on the next frame.

With [development reload](runtime.md#development-reload) enabled, **F5** over
the Tutorial replaces its layout, labels, actions, body anchors and hint bindings. The
current lesson, reveal in progress, and manually moved position carry over.
The task and CPU row remain live. A failed candidate leaves the current view
and its controls usable.

The [halo view](../../packs/hacker-elite/src/ui/tasks/tutorial_halo.lua)
exports `compose() -> nil`. It declares one `host.halo(width, period, peak,
alpha, inner_r, inner_g, inner_b, outer_r, outer_g, outer_b)`. Width is 1–16
pixels. Period is 2–60,000 ms and peak is strictly inside that period. Color
and alpha channels are numbers from 0 to 1. After `host.halo`, declare up to
eight `host.pulse_point(ms, intensity)` samples in increasing time order from
zero through the period. Intensities range from 0 to 1. The canvas linearly
interpolates the samples and scales the inner color. The bundled view
declares a triangle. Compositions without samples use the legacy triangle
through `peak`.

**Shift+Alt+F5** applies the style and pulse with the Desktop layer reload.
The current lesson, controls and pulse start carry over.

### Desktop pane observations

The selected [pane view](../../packs/hacker-elite/src/app/desktop/tutorial_pane.lua)
supplies `classify(operation, snapshot, document)` for the active local pane.
The operation is its registered ID, the snapshot is its current snapshot ID
or an empty string, and the document is `message`, `mission` or an empty string.
The bundled view maps snapshots and document types to tutorial roles. A
replacement can use the operation to distinguish panes that share a snapshot.

Desktop validates the returned role and caches it while the facts match. With
no open pane, the role is `none`. On invalid output, Desktop records the
failure, retires the policy and reports `none`. A draft attachment title
is reported only when the role is `composer` and the composer is open.

### Remote page observations

The selected [remote page view](../../packs/hacker-elite/src/app/desktop/tutorial_remote_page.lua)
supplies `classify(operation, observation)` for the published remote page.
The operation is the registered route, such as `test.welcome`. It can be
empty when the page has no available route. The observation is the
current page's role from the entry view, or an empty string for an
onboarding public form. The bundled classifier forwards the role and
reports `other` for those public forms. Replacements can classify routes
that share the same observation differently.

Desktop validates the result and caches it by operation and observation.
With no published page, Desktop reports `none`. On an invalid result, it
records a diagnostic, retires the classifier and reports `none`.

### Chapter-two observation reads

The selected rule reads the facts needed by
[the recovered predicates](../evidence/tutorial-chapter-two.md), without deciding
whether an objective is complete.

Every advance invocation captures an owned snapshot before entering Lua. Queries
read only that snapshot, including files/tasks in their accepted order and the
current presentation observations. They cannot navigate, launch, target, copy,
Send, modify the clock/RNG, access credentials or save. They reject during module
initialization/outside invocation. Cancelled/stale owners cannot publish a token
or outcome. A failed query preserves the previous accepted snapshot and retires
the provider with no fallback.

| Host | Result |
| --- | --- |
| is_connected() -> boolean | Committed session connection state. |
| remote_host() -> string | Connected route's final host; gateway while disconnected, even if the prospective route has more nodes. |
| remote_page() -> string | [Classified](#remote-page-observations) `none`, `welcome`, `user-id`, `main-menu`, `software-sales`, `file-server`, `other`, `mission-board`, `help-root`, `help-menu`, `help-document` or `gateway-catalogue`. The final five tags are v6 additions; captions and pending navigation are excluded. |
| software_menu_open() -> boolean | Actual launcher overlay visibility. |
| attachment_title() -> string | Live composer's owned Data title, or empty for no attachment/composer. The `composer` pane distinguishes those cases. No draft storage occurs. |
| route_count() -> integer | Accepted route length, including the gateway; 1..256. |
| route_host(index: integer) -> string | Address at that 1-based route index, at most 23 UTF-8 bytes. |
| file_count() -> integer | Occupied gateway file count, 0..256. Sparse holes are omitted. |
| file_title(index: integer) -> string | Canonical Data title at that 1-based occupied-file index, preserving sparse-array order; at most 63 UTF-8 bytes. |
| file_version(index: integer) -> number | Stored binary32 version widened exactly to binary64. No threshold or title classification is performed. |
| task_count() -> integer | Live registry count, 0..256, including hidden tasks. |
| task_title(index: integer) -> string | Canonical task name at that 1-based registry index; at most 63 ASCII bytes. |
| task_phase(index: integer) -> string | File Copier's `source`, `downloading`, `destination` or `stored`; empty for another task implementation. A title alone does not make a task a copier. |
| selected_task() -> integer | Current selected task's snapshot index; zero for no valid selection. Remembered last targets are excluded. |

Indexed reads require an integer in 1..the corresponding count. Zero, negative,
fractional, wrong-type and out-of-range inputs fail rather than returning a
sentinel file/task/host. Read selected_task zero before indexing. Missing titles
are discovered by enumeration, not by translated labels. Duplicate titles remain
visible; Lua chooses the first task or scans all file versions as native requires.
Indices belong to one invocation; recalculate them after list changes.
No live pointer, task handle, file ID or callback escapes the invocation.

The base declaration allows 4096 host calls, with the existing 8 MiB heap and
100000 instruction limit. This accommodates full bounded enumeration. Replacements
choose their own supported limits and must budget their queries accordingly.
Queries still count against those limits, and repeated reads do not advance work.

```lua
local function has_tracker()
    for i = 1, host.file_count() do
        if host.file_title(i) == "Trace_Tracker" then
            local version = host.file_version(i)
            if version < 0 or version >= 2 then return true end
        end
    end
    return false
end
```

The negative-version branch is native, but current standalone FileData/storage
requires positive finite versions up to 1000. T11b does not broaden that format
or claim negative-version file support. Existing valid metadata is transported
without rounding or filtering beyond the owning model's validation.

Declare `tutorial-progression-v6` and use the exact base dependency shown in the
[replacement fixture](../../tests/fixtures/rule-packs/org.example.tutorial/manifest.json).
Restore binds providers from the active selection and drops transient tutorial tasks.

### Chapter-two progression

`select-desktop` starts chapter one and `select-hack` starts chapter two. The
C++ chapter picker sends the intent to the selected rule.

Default Lua owns all 75 chapter-two entry/completion branches, inherited Next
and latch flags, exact host/title/version predicates and wrong-site/route-reset
retries. It uses the read-only snapshot API above. Its opaque token now includes
the chapter; no C++ code decodes that packing and no saved bookmark is added.
Each eligible Tick advances once, including entry-time cursor redirects. The
silent already-disconnected entry changes the token without restarting the
previous caption, hint or Next state. Next can latch before caption reveal ends.

Lua chooses the first matching copier for phase checks, but accepts any currently
selected File_Copier for pickup. Stored title possession and the live attachment
title are distinct gates. Composer closure satisfies the native Send narration
gate even without actual Send. The tutorial cannot complete a mission, deliver
mail, pay, grant software or change RNG; selected mail/mission/security/tool rules
remain the authorities for those effects. T11d checks the complete actual hack
independently of this progression through real controls and the selected clock.
The default and pseudo-locale runs preserve the native purchases, caught attempt,
three-relay hack, copy and deferred zero-payment/promotion result. The separate
custom run selects org.example.software-market and verifies its lower prices,
without replacing Tutorial or modifying the C++ UI. Save/restore retains the
resulting files, codes, counters, bank logs and mail but starts a fresh Tutorial.
This is chapter-two acceptance, not the separate recurring-rule L3 proof.

The six new hint purposes map in C++ to the live disconnect control, current
welcome continuation, third registry row's increase arrow, Mission Reply, File
picker and Send. The third-row hint deliberately does not search for a copier by
title. Missing/replaced controls follow the existing weak-registration lifetime.
Later narration drops Send attention once the composer is removed; it cannot
rebind that old hint to a newly opened composer.

The 75 `tutorial.hack.*.prompt` catalog entries retain exact native English and
separately authored Unicode fixture text. C++ owns their recovered reveal durations
(1000/1500/2000/3000 ms), layout, dragging, focus and pulse timing. The existing
tutorial.ui.unavailable key now describes chapter three only. The
[evidence](../evidence/tutorial-chapter-two.md#t11c-progression-and-daemon) and pack
provenance map native branches/strings to the implemented owners. No new host,
provider, persisted field or format is added; the event/hint contract versions
from v4 to v5 and all current exact base pins advance together.

The [custom-provider fixture](../../tests/fixtures/rule-packs/org.example.tutorial/manifest.json)
changes the objective to Finance and supplies its own narrative using the same
API. The [contract](../../tests/tutorial_progression.py) checks default/custom rules,
translation identity, atomic errors and transient save/reload separately.
[Evidence](../evidence/tutorial-progression.md) maps native branches and limits.

All three chapters and their supported hacking/copy/mission mechanics are now
implemented; see [current scope and open acceptance](../STATUS.md). Durable provider
state remains unsupported. The separate [recurring-interest proof](../evidence/recurring-interest.md)
establishes persistent recurring gameplay; transient tutorial checks alone do not.

<a id="l2b-link-permission-and-c-links-view"></a>

## Saved Links and removal permission

Target hacker-elite:world.link-policy requires behaviors-v1 and
world-link-policy-v1. It declares null state_schema and exactly
can_remove(address: string) -> boolean. It receives one nonempty address of at
most 23 bytes, without NUL or line breaks, and no hosts, UI, catalogs, clock,
RNG or storage. The default Lua rule denies only 458.615.48.651. Providers must
compute permission from the address; VM locals are not saved. Stateful rules
need a later explicit provider-state contract.

WorldLinkPolicy activates the selected provider through ContentSet::activate.
SessionOpening prepares one owner for new/restored sessions; checked publication
transfers it to GameSession. Reset/logoff or a new session retires it. UI teardown
never cancels it. Execution/type/budget failure or observed cancellation latches
the rule without fallback. Invalid caller strings reject before execution and do
not poison the owner. The VM owns its selected program after activation.

GameSession::prepareLinkRemoval validates booted ownership and the saved
index/address before evaluating permission. Denial returns no candidate.
Approval prepares a move-only SessionLinkRemoval with original/remaining ordered
lists and session revision, without changing live data. The borrowed session
outlives the candidate. commitLinkRemoval checks owner, revision, full original
list and active policy before swapping once. Failed commits consume
the candidate; moved-from, foreign, stale, reset, cancelled or reused candidates
cannot change links. Save-generation changes alone do not invalidate the session
revision. Commit does not re-run Lua or remove a world host. Candidates are
transient C++ values, not serialized objects or a new Lua userdata API.

The [Lua browser](authentication.md#links-browser) selects layout, filtering
mode, dialing, removal and the next display mode. The native list preserves
saved order, scrolling, editing and IME state. It prepares row captions and
tooltips before changing the world. For display changes, `GameSession::setHostDisplay` checks the revision,
host address and previous mode before updating the host. The view then updates
its row and control tooltip. Denial and failed preparation preserve live links
and accepted rows. UI failure leaves the game rule active.
Native two-pass deletion refresh and separate row/thumb
behavior remain, along with shared modal/pause/map/lifetime guards. Fixed captions
resolve through CatalogSet; producer-owned host names retain their authority.

A saved bookmark whose address has no world location keeps its address and
displays “This link has expired” in the unfiltered list. It remains removable
under the same link permission. An active name filter skips it. Dialling and
map visibility controls are unavailable for that row, and the expanded map
omits it. Saved bookmark addresses remain ordered, bounded and unique in the
existing list format. Routes and other world references still require known
locations. [Native evidence](../evidence/links.md#expired-saved-bookmarks).

[The custom test fixture](../../tests/fixtures/rule-packs/org.example.link-policy/manifest.json)
protects the test machine instead of InterNIC, deliberately differing from native.
Its deletion persists through ordinary save/reload, using the same game operation
and C++ UI.
[Evidence](../evidence/world-link-policy.md) records native/source contracts and limits.

## IP Lookup and discovered Links

[IpLookupTask](../../src/game/ip_lookup.cpp) provides checked world operations
for the Lua query rule. The [Lua task view](../../packs/hacker-elite/src/ui/tasks/ip_lookup.lua)
supplies the window for both Lookup and [Probe](tasks.md#ip-probe).
Lua-generated hosts and producer-owned name recipes supply the data.
`world.link-policy` owns removal permission.

Go toggles Input to Pending and any other phase to Input, without capturing text
or granting a link. The next visible shared CPU tick hands the current display
text to Lua. The default rule uses the text before its first LF and requests an
exact match against canonical session hosts, preserving spaces and CR. Unknown
addresses publish IP Not found. A found host publishes its producer-authorized
name, prepends a missing saved link and reveals mode 0 as mode 1. Existing link order and
coloured mode 2 remain intact. This works with any canonical virtual location,
including one that is not targetable or has no computer.

Both results retain a whole-second timestamp. A later visible tick requests Enter
IP only when resultSecond + 5 < currentSecond. Shared CPU dispatch still gates
Tick; work-unit count does not multiply lookups or result time. C++ uses the
existing wrapping monotonic UI clock in whole seconds, rather than native UTC
wall-clock adjustments. Hiding retains the task/phase and pauses evaluation;
recreating the view starts its display at Enter IP. Close removes the task and
preserves accepted links. Task state, text, focus and deadlines drop on reload;
accepted link order and display flags use the existing save fields.

The task prepares a private world and caption, then checks session/task/view
lifetime, phase, input and complete-world equality before publication. Lookup
publishes link order and display flags. Probe publishes the prepared report.
Desktop preflights a new gateway Links view when adding a link, resetting its
filter and row offset as native GiveLink does.
Failures publish no candidate, retire the task and report no entered text.
Connections v2 diagnostics contain task ID, found/added flags and link count.

### IP addressing query rule

Both programs select `hacker-elite:tools.ip-addressing-query` through
`ip-addressing-query-v1`. The provider has a null state schema and exports
`resolve(text, is_probe)`, which returns nil. The full field text is available
only during resolution.

- `host.locate(address)` performs at most one exact match per query and returns
  `missing`, `location`, or `computer`.
- For Lookup, `host.add_link()` stages an idempotent prepend on the matched
  host. `host.display()` reads its current mode. `host.set_display(mode)` stages
  a mode from 0 through 2. `host.located()` selects the matched host's name for
  the result. Each write is allowed once and requires a located result.
- For Probe, `host.report()` stages the [device report](tasks.md#ip-probe) for
  one matched computer. A query with no result requests the missing feedback.

### IP addressing phase rule

Both programs select `hacker-elite:tools.ip-addressing-flow` through
`ip-addressing-flow-v1`. Each task starts in `input` with result second 0 and
wake second -1. The provider has a null state schema.

| Export | Arguments | Result |
| --- | --- | --- |
| `go` | Current phase, result second, wake second, delay | Propose the next phase and timing |
| `poll` | Current phase, result second, wake second, cooldown | `wait`, `resolve`, or `clear` |
| `complete` | Work (`resolve` or `clear`), result second, wake second | Propose the next phase and timing |

Phases and work are strings. Timing values are integer whole seconds. Wake
second -1 means there is no pending deadline. Lookup passes -1 for the delay
and cooldown so the provider can choose immediate resolution and the default
five-second lifetime. Probe passes its [version policy](tasks.md#ip-probe) values.

`host.seconds()` samples the scoped, unwrapped clock on demand.
`host.transition(phase, result_second, wake_second)` stages exactly one
proposal in `go` and `complete`, which return nil. A visible CPU dispatch calls
`poll` before touching the field and calls `complete` after preparing the
candidate caption. The task commits the proposal with the checked result.

### Lookup and Probe view

The [task router](runtime.md#desktop-task-window-routing) selects
`hacker-elite:ip-lookup-window` for both programs. The
[shared canvas task host](../../src/app/canvas_task_window.cpp) owns the
editable field, focus and reveal across reload. The
[IP Lookup input binding](../../src/app/ip_lookup_input.cpp) connects that
field to the checked task and world publication.

- `open(is_probe)` returns the initial view state. `compose(state, instance, is_probe)`
  lays out the controls and returns `"window"`. The default Lookup uses the
  Go and Close bitmaps. Probe uses text buttons. Both use the instance in control IDs.
- `host.input(id, prompt, not_found, milliseconds_per_grapheme)` binds one static
  canvas region to every field phase. The two caption arguments are catalog keys.
  The base view uses the program's own namespace and a 50 ms reveal interval.
- `handle(state, action, is_probe, blocked)` routes pointer actions through
  `host.command` with an empty argument. The checked commands are `go`, `focus`
  and `close`. Shared OverlayText editing owns caret, focus and IME handling.
  Enter inserts a newline into the active field.

The [feedback view](../../packs/hacker-elite/src/ui/tasks/ip_lookup_feedback.lua)
exports `caption(outcome, is_probe)` and receives `reset`, `missing`, `located`,
or `reported`. It can return `prompt` or `missing` to use the corresponding
field label, `name` to display the resolved host on `located`, an empty string
to retain the field, or an authorized catalog key. The canvas resolves the
captions during preparation and accepts them with the layout on reload.

The host advances complete graphemes and retains the prepared-field reveal
bound of 127 UTF-8 bytes.
[Native mapping](../evidence/world-link-policy.md#ip-lookup-and-link-grants)
and [checks](../testing/recipes.md#ip-lookup) record the timing and publication scope.
