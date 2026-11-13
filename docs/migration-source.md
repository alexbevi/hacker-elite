# Migration source

Captured on 2026-11-01 from `/Users/alex/Workspace/scummvm-uplink`, branch
`uplink`, at `156591e135ce2a5c840f91b4398f46c16b8bbb80`.
The source checkout is a read-only migration input. It remains the place to
inspect the ScummVM implementation; building Hacker Elite must never require it.

The [current ownership decision](script-boundary.md) supersedes the original
plan to script UI flow. Source/baseline descriptions below remain provenance;
game rules map to Lua and UI/UX/mechanisms map to C++ in new work.

[source-manifest.json](source-manifest.json) records the inspected files, hashes
and Git status. Hashes describe working-tree bytes, including pending changes.
They do not preserve the source itself. Before a later import, compare the
affected files with this inventory and inspect any changes. Keep the original
inventory and add a dated revision record if the migration adopts newer work.

## What exists

The copied [Uplink architecture](../UPLINK-ARCHITECTURE.md) records native
anchors, resource identities, ownership, execution order and historical checks.
Its source links resolve against the sibling checkout. Its behavior claims and
test counts describe ScummVM work, not standalone results.

| Area | Source implementation | Migration boundary |
| --- | --- | --- |
| Resources | `resources.*`, `tiff.*`, `image.*`, `fonts.*`, `theme.*` | Replace Common streams/archives, graphics surfaces and font services; retain archive precedence and native metrics. |
| UI | `button*`, `text.*`, `scroll_bar.*`, `scroll_text.*`, `message_box.*`, `phone_dialler.*` | Preserve dispatch order, cancellation and callback lifetime. Move display text to catalogs. |
| Login and onboarding | `main_menu.*`, `menu_controller.*`, `interfaces/login.*`, registration and connection screens | Replace Engine/OSystem lifecycle, input, settings and storage. Extract verified flow into scripts incrementally. |
| Session and desktop | `game_session.*`, `session_save.cpp`, `profiles.*`, `desktop.*`, `interfaces/*` | Retain implemented state/save contracts and explicitly unavailable operations. Separate native rules from engine-created state formats. |
| Audio | `audio.*`, ScummVM WAV and UniversalTracker services | Replace mixer/stream ownership; verify UN05 through MikMod before choosing another tracker backend. |
| Tests | `test/engines/uplink` | Port tests for observable contracts; replace ScummVM fixtures without importing its test infrastructure. |

All implementation filenames above are relative to `engines/uplink` in the
source checkout. Detection/plugin files and `module.mk` identify integration
requirements, but will not become standalone runtime components.

## Pending work and limits

The source has 15 modified tracked files and five untracked files. Pending work
includes email views, scrolling text, mail notifications, date formatting and
their UI/test integration. The manifest lists every pending path. Inspect the
tracked diff and read the untracked files before migrating that work; `git show
HEAD` alone omits it. Do not commit, discard or stash those source changes.

The architecture's final mail-verification paragraph is incomplete. Treat mail
as pending validation until its implementation and tests are inspected and run.
The source has explicit gaps in task execution, mail sending/attachment transfer,
mission execution, tutorial execution, full simulation and original save import.
Migrating the existing implementation does not mean reimplementing those gaps.

No build, test suite, native execution or gameplay comparison was run for this
documentation import. Earlier checks and `/tmp` captures are historical evidence
and may no longer be available. Reproduce only the checks relevant to each slice.

## Native reference

The imported document identifies `/Users/alex/Uplink.gpr` and program
`/Linux/uplink.bin.x86`, language `x86:LE:32:default`, compiler `gcc`, image base
`0x08048000`, imported-file SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
These are reference identities copied from source notes. This import did not
connect to Ghidra or reverify the executable. Check live identity before using
its addresses. Host operating system and game-resource variant are independent.

## Provenance

### M4d1 source check, 2026-11-02

The inspected checkout is now clean at
`46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`. The pending-work description above
records the original captured state. This inspection does not replace that
baseline or adopt unrelated later work.

[The dated revision record](source-revisions/2026-11-02-login-strings.json)
compares the login/dialog files used for M4d1. `interfaces/login.cpp` is unchanged;
`message_box.cpp` adds a source-specific save-error helper and a success return
from showYesNo. Shared Close/Yes/No wording remains unchanged and was independently
verified in Ghidra. M4d1 imports only the catalog wording, not those implementation
changes or new save/reload strings. Their ownership/recovery remains for later
save/session slices. Keep the initial manifest inventory intact.

M4d2 rechecked the same HEAD/status and 149 C++ source/test hashes without
adopting further source changes. The catalog-driven preview is a standalone
presentation mechanism; its three extra labels come from the pinned retail
raster inventory rather than new ScummVM code.

### M5c3 source check, 2026-11-03

The source remains clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[The message-box revision record](source-revisions/2026-11-03-message-boxes.json)
compares message-box, drawing/wrapping and dispatch files with the original
working-tree inventory. Button gradient and text wrapping bytes are unchanged.
Message-box additions concern save-error UI and reporting ownership/success;
ButtonManager adds interaction reset/editing limits. This slice adapts only
message-box ownership/drawing/wrapping and verifies pointer semantics natively.
Save-error wording, editing and reset helpers are excluded. The standalone open
methods report success/rejection without introducing a new game rule.

### M6a source check, 2026-11-03

The source remains clean at the M5c3 revision.
[The pointer revision record](source-revisions/2026-11-03-login-pointer.json)
compares manager, login/menu and message-box inputs with the initial inventory.
Login/menu files are unchanged. Only pointer/registration/lifetime mechanisms
are adapted; later editing/reset, save-error and game-policy helpers are excluded.
Native GciMainLoop was also inspected to establish hover updates during dragging.

### M6b1 source check, 2026-11-03

The source remains clean at the M6a revision. The
[input revision record](source-revisions/2026-11-03-login-input.json) compares
editable dispatch, login, fields and wrapping against the initial inventory.
Later reset/text-limit additions remain excluded. Native editable registration,
keyboard routing and drawing were checked independently in Ghidra. Committed
UTF-8 editing/masking is an explicit extension, with composition/caret work pending.

### M6b2 source check, 2026-11-03

The source HEAD/status and consulted inputs remain unchanged. The
[composition revision record](source-revisions/2026-11-03-login-composition.json)
records cursor timing/ownership and temporary underscore drawing. Native Name/Code
drawing and signed deadline comparisons were checked again in Ghidra. IME
presentation and the two rejection strings are authored extensions, not recovered
native behavior or wording. No later source reset/text-limit code is imported.

### M6c1 source check, 2026-11-03

The source remains clean at the same revision. The
[tooltip revision record](source-revisions/2026-11-03-tooltips.json) compares lazy
registration, caching, hover dispatch and wrapping inputs with the initial
inventory. Native tooltip/update, hover/outside dispatch and drawing were checked
again in Ghidra. Later reset/text-limit changes and generic animation queues are
excluded; standalone tooltips reuse the existing caption/text mechanisms.

### M6c2a source check, 2026-11-03

The source remains clean at the same revision. The
[Exit revision record](source-revisions/2026-11-03-login-exit.json) compares login,
request and loop inputs with the initial inventory. Native Exit registration,
App::Close and neighboring destination callbacks were checked in Ghidra. Only
login Exit is adopted here; source save-aware controller behavior remains for
session/desktop work. The base Lua rule is authored from that evidence.

### M6c2b source check, 2026-11-03

The source remains clean at the same revision. The
[navigation record](source-revisions/2026-11-03-login-navigation.json) compares
login, request and controller inputs with the initial inventory. Read-only native
Create/Return/Proceed/NewGame/Options checks establish routing and destination
ordering. Only selected request publication/consumption is adopted here. Profile,
onboarding, options-screen and audio implementations remain later work.

### M7a1 source check, 2026-11-03

The source remains clean at the same revision. The
[profile-discovery record](source-revisions/2026-11-03-profile-discovery.json)
compares Profiles/login inputs with the original inventory. Native directory
matching and storage roles were reverified in Ghidra. Standalone discovery uses
an explicit directory rather than the ScummVM flat target namespace. No codecs,
profile contents, copy/remove logic or roster UI are imported in this slice.

### M7a2a source check, 2026-11-03

The source remains clean at the same revision. The
[field-caption record](source-revisions/2026-11-03-field-captions.json) compares
login, manager and animation inputs with the original inventory. Native selection,
caption registration/update, keyboard setter and Proceed ordering were reverified.
Standalone input reuses CaptionReveal and owns field validation/lifetime;
the source's generic animation queue and default selection policy remain excluded.

### M7a2b source check, 2026-11-03

The source remains clean at the same revision. The
[roster record](source-revisions/2026-11-03-login-roster.json) compares login,
manager and text-button drawing/wrapping inputs with the original inventory.
Native row registration, live-caption selection and text-button drawing were
reverified in Ghidra. Standalone code reuses existing input/text mechanisms;
default selection policy is authored in base Lua from that evidence. Profile
codecs, retirement and ScummVM's target namespace remain excluded.

### M7b1 source check, 2026-11-03

The source remains clean at the same revision. The
[retirement record](source-revisions/2026-11-03-profile-retirement.json) compares
Profiles/login and storage tests with the original inventory. Native confirmation,
live-Name reread, optional/required copy and deletion gates were reverified in
Ghidra. Standalone storage retains the source's session-copy protection but uses
standard filesystem/stream services. No codec, save-manager namespace or UI rule
is imported; selected confirmation/refresh remains M7b2.

### M7b2 source check, 2026-11-03

The source HEAD/status and consulted inputs remain unchanged. The
[flow record](source-revisions/2026-11-03-login-retirement.json) compares login,
Profiles and message-box boundaries. Native prompt/response, Yes/No dismissal,
close and file ordering were reverified through exact-path Ghidra queries. Default
policy is authored in Lua; existing standalone boxes, formatting and checked
storage are reused. No later source save-error helper, codec or backend is imported.

### M7c1 source check, 2026-11-03

The source HEAD/status and 149 captured source/test hashes remain unchanged.
The [reader record](source-revisions/2026-11-03-onboarding-reader.json) compares
Profiles, source tests and load routing with the initial inventory. Compression,
save-backend and string-comparison files outside that inventory are recorded as
reference-only inputs with no baseline hash. Their implementations are not copied.
The standalone reader adapts the source-owned payload/completion contract using
standard streams and pinned miniz. Native Proceed/Script91/LoadGame checks establish
that the original loads world state through a separate path; they do not establish
`UPLKONBD` as a native save. No writer, load UI or restoration is imported here.

### M7c2 source check, 2026-11-03

The source HEAD/status and 149 captured source/test hashes remain unchanged. The
[loading record](source-revisions/2026-11-03-login-loading.json) compares login,
Profiles and the controller/MainMenu request/error boundary with the initial
inventory. Source decoding and error-before-restore order inform the standalone
consumer; no later session promotion, backend, save-error helper or native world
loader is imported. Selected feedback and all new strings are authored from this
bounded use case. Native Proceed/Script91/LoadGame were reverified read-only;
loading presentation/timers and restoration remain explicitly deferred.

### M8a1 source check, 2026-11-03

Source HEAD/status and 149 captured source/test hashes remain unchanged. The
[screen-lifetime record](source-revisions/2026-11-03-screen-lifetime.json) compares
Interface, MainMenu and first-loading references with the original inventory.
Standalone composition reuses existing migrated adapters; it imports no source
interface hierarchy, global callback/timer registry or new game rule. Native
remove/delete/create ordering and New User's initial status/timer contract were
verified read-only. Initial-loading implementation remains M8a2 after this owner
boundary is established.

### M8a2 source check, 2026-11-03

Source HEAD/status and 149 captured source/test hashes remain unchanged. The
[initial-loading record](source-revisions/2026-11-03-initial-loading.json) reviews
New User, first-loading, Return and text-button/gradient inputs against the original
inventory. Default timing/caption are authored in Lua from reverified native
NewGame/Create/Script30/timer/text-draw control flow. The Return label/tooltip come
from the source engine extension, not native wording. Existing standalone gradient
code is moved into a shared cache with its notice retained. No interface hierarchy,
native global timer registry, first-time preferences, audio or world implementation
is imported.

### M8a3 source check, 2026-11-03

Source HEAD/status and 149 captured source/test hashes remain unchanged. The
[scene record](source-revisions/2026-11-03-loading-scene.json) compares first-loading,
button animation and button rendering with the original inventory. Lua owns the
reverified native Script31 phase order/geometry. LoadingScene adapts the source's
signed float-rate interpolation and horizontal-link coverage with its notice
retained, using existing standalone resource/image/control services. No Common
graphics, generic animation registry, phone dialler or audio code is imported.

### M8a4 source check, 2026-11-03

Source HEAD/status and 149 captured source/test hashes remain unchanged. The
[dialler record](source-revisions/2026-11-03-loading-dialler.json) compares widget
geometry/images, visible redial, highlight and completion/removal with the original
inventory. C++ adapts presentation and retained control lifetime with the source
notice preserved. Digit scanning, pacing, number and acknowledgement move into
selected Lua/catalogs from reverified native flow. No App singleton, audio service,
world loader or source-owned phone timer is imported.

### M8b1 source check, 2026-11-03

Source HEAD/status and 149 captured source/test hashes remain unchanged. The
[About record](source-revisions/2026-11-03-public-server-about.json) compares page,
remote-layout, first-loading, controller/MainMenu and engine-loop references with
the original inventory. The source-owned UI handoff and native generated text/
message presentation are adopted independently of native Script32 world creation.
About needs no images; source menu-art preload moves to its actual later consumer.
No source hierarchy, World/Computer model, Common, audio or persistence code is
imported. Policy and text use selected base/custom Lua/catalogs.

### M8b2 source check, 2026-11-03

The [menu record](source-revisions/2026-11-03-public-server-menu.json) compares six
source files with the original inventory. Source HEAD/status and 149 captured
hashes remain unchanged. Standalone adopts the native options/movement and source
image sharing, opaque RGB, negative-origin suppression and Return extension.
Images load at the actual menu consumer. No source hierarchy, Common services,
world/audio or storage model is imported. Selected Lua owns text/timing/action
policy; C++ owns fixed layout, rendering and scoped lifetime.

### M8b3 source check, 2026-11-03

The [membership record](source-revisions/2026-11-03-public-server-membership.json)
compares seven files with the original inventory. Source HEAD/status and 149
captured hashes remain unchanged. Standalone adopts native immediate text,
Cancel/Continue and retained Return-key callback behavior. Source page-to-page
image sharing becomes an onboarding-scoped CPU bundle, released on Return to
login. Initial loading still occurs at the actual menu consumer. Later source
autosave/field-limit changes are outside this slice. No source hierarchy, Common,
registration form, world, audio or storage model is imported.

### M8b4a source check, 2026-11-03

The [configured-input record](source-revisions/2026-11-03-configured-input.json)
compares registration field roles and shared button/input behavior with the
original inventory. Source HEAD/status and 149 captured hashes remain unchanged.
The existing standalone Unicode editor gains explicit field roles and a submit
control; no second editor, source hierarchy, form/submission, profile or storage
code is imported. Native byte masking becomes the existing whole-grapheme Unicode
extension. Later source text-limit/reset additions remain outside this slice.

### M8b4b source check, 2026-11-03

The source remains clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[Registration provenance](source-revisions/2026-11-03-registration.json) compares
form/validation, profile preflight and menu ownership with the initial inventory.
Only those paths are adapted. Later controller autosave/session work and field
limits remain excluded. Native Script33 was checked independently, including
disassembly of the bounded copies. The source checkout remains unchanged.

### M8b5a source check, 2026-11-03

The source remains clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[The map record](source-revisions/2026-11-03-gateway-map.json) compares presentation,
profile tables, controller replacement, drawing and source tests against the
initial inventory. Native map drawing, projection and click behavior were checked
independently. Standalone uses linear GPU sampling at the display rectangle;
source pre-scaling and profile publication are not imported. No later autosave,
session or field-limit work is adopted. The source checkout remains unchanged.

### M8b5b source check, 2026-11-03

The source HEAD/status and 149 captured hashes remain unchanged. The eight-path
[publication record](source-revisions/2026-11-03-gateway-publication.json) compares
checked profile writing, one-choice ownership and retry tests with the initial
inventory. Standalone follows that ordering but writes a new UTF-8 format with
resolved content identity, using standard filesystem staging/hard-link publication.
No ScummVM save backend, native world save, controller autosave or session promotion
is copied. Native ClickLocation was reverified separately: its physical-location
mutation/navigation does not establish the source-owned save boundary.

### M8b6 source check, 2026-11-03

Source HEAD/status and 149 captured hashes remain unchanged. The eight-path
[explanation record](source-revisions/2026-11-03-gateway-explanation.json) compares
page composition, immediate text, server art, keyboard intent and prepare-before-
replace ownership against the original inventory. New standalone hosts/selected
policy reuse existing UI/image services. The source's eager connection-bundle load,
movement/dialling/audio, completion writer and newer controller autosave/session
work are excluded. Native generated page 5, dialog dispatch and retained-server
removal order were independently reverified in the exact Linux program.

### M8b7a source check, 2026-11-03

The seven-path [connection record](source-revisions/2026-11-03-gateway-connection.json)
compares disconnect/movement, image/pen/animation ownership and failure/Return
contracts with the original inventory. Source HEAD/status and all 149 captured
hashes remain unchanged. Native Script34/35 independently establish timing,
previous-sample branches and the repeated departure's dynamic lock-link target;
standalone follows that formula instead of the source's fixed 682. Initial and
gateway loading share the existing migrated sequence/scene mechanisms. Later
controller/session/autosave work, dialling, completion storage and audio remain
excluded. No original file or Git state is changed.

### M8b7b source check, 2026-11-03

The four-path [dialling record](source-revisions/2026-11-03-gateway-dialling.json)
compares source phone/gateway and test contracts against the immutable inventory.
Source HEAD/status and all 149 captured hashes remain unchanged. Native nextscene 2,
digit filtering/clock, Script93 and Script36 were independently reverified. Existing
standalone phone presentation gains explicit prefetch/texture preparation; Lua owns
gateway progression and acknowledgement through a pending completion intent. No
source completion writer/retry/session, global dialler registry, Common or audio
implementation is imported. The original checkout remains unchanged.

### M8b7c source check, 2026-11-03

The nine-path [completion record](source-revisions/2026-11-03-gateway-completion.json)
reviews source completion/identity checks, companion publication, Retry/Enter and
scene teardown. Source HEAD/status and all 149 captured hashes remain unchanged.
Standalone reuses its existing HEONBD01 encoder and closed-file publisher; no source
save backend, native world save, session state or audio code is imported. Native
Script93/36 were reverified independently. Controller/GameSession reads establish
that real session initialization and persistence must precede boot; those M9
prerequisites remain separate from this saved-completion result.

### M9a1 source check, 2026-11-03

Source HEAD/status and 149 captured hashes remain unchanged. The
[calendar record](source-revisions/2026-11-03-game-calendar.json) compares GameDate,
its tests and session initialization references with the original inventory.
The value/conversion mechanism is adapted without Common/TimeDate; English
patterns/months move to selected catalogs. Fresh native Date functions and raw
month bytes confirm calendar and English presentation. The source's serial epoch
is an engineering convention. World generation, RNG, clock advancement, saves and
HUD/mail consumers remain excluded; no source checkout state is changed.

### M9a2 source check, 2026-11-03

Source HEAD/status and 149 captured hashes remain unchanged. The
[starting-date record](source-revisions/2026-11-03-session-start-date.json) compares
session inputs/tests and records Common random.cpp/.h as additional reference
inputs with no original baseline hashes. Only the portable transition/mapping is
adapted; OSystem, recorder, configuration and time-based seeding are excluded.
The source warmup becomes selected Lua with explicit hours-before-minutes order.
Fresh native constructor/NewGame/random reads establish bounds/order while also
showing the omitted world/mission calls and different RNG. No complete SessionState,
source backend or original save format is imported.

### M9a3 source check, 2026-11-03

Source HEAD/status and 149 captured hashes remain unchanged. The twelve-path
[creation record](source-revisions/2026-11-03-session-creation.json) compares model,
validation, mask, gateway-slot, definition-scope and test inputs with the immutable
inventory. Only supported owned state/validation/scan contracts are adapted; rules
and initial display text become selected Lua/catalogs. Source Image confirms RGBA32
mask storage. Existing standalone decoding/scaling is reused without another flip.
Definition/layout parsing, Common/Graphics/interface services, source persistence,
clock/autosave and full native World remain excluded. Fresh Ghidra reads separately
establish native starting values, delivery and the cash/loan call semantics.

### M9b1 source check, 2026-11-03

Source HEAD/status and the 149 captured hashes remain unchanged. The five-path
[session record comparison](source-revisions/2026-11-03-session-record.json) covers
session_save.cpp, the model/open lifecycle and exact agent matching. Supported
fields/integrity inform the new standalone JSON codec; source Common serialization,
UPLKSESS/native import, slot publication and live owner are excluded. The existing
HEONBD01 codec validates nested profile identity. Fresh native SaveGame/LoadGame
reads separately establish the native stream/version/disconnect boundary.

### M9b2 source check, 2026-11-03

Source HEAD/status and the 149 captured hashes remain unchanged. The five-path
[storage comparison](source-revisions/2026-11-03-session-storage.json) covers the
session publisher, model/open lifetime and agent checks. Two-slot generation and
save-before-caller-mutation contracts are adapted; Common storage/serialization
and native save import are excluded. Standalone uses closed filesystem staging
and stricter incompatibility errors. Its source retains the GPL notice. Fresh
native SaveGame/LoadGame reads establish the separate native stream boundary.

### M9c1 source check, 2026-11-03

Source HEAD/status and 149 captured hashes remain unchanged. The seven-path
[opening comparison](source-revisions/2026-11-03-session-opening.json) covers the
model/open lifetime, controller handoff and storage/profile checks. GameSession
ownership and restore/create/save order are adapted, with a separate retained
preparation for destination construction and retry. The source notice remains in
game_session.cpp. Common/OSystem, clock/autosave/logoff, GUI integration and source
save transport are excluded. Fresh native load/disconnect/reset reads separately
establish the supported home-route invariant and omitted world side effects.

### M9c2a source check, 2026-11-03

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[five-path boot comparison](source-revisions/2026-11-03-gateway-boot.json) records
scoped boot presentation, resize arithmetic/update order and the controller
boundary. Native Script36/40/41/42 and timer/animation code were independently
rechecked. Rules/text move to selected base Lua/catalogs; C++ adapts presentation
and lifetime with its source notice. Session completion save/retry, frontend
publication, desktop, Common/OSystem and audio remain separate work. No source
checkout state or original inventory is changed.

### M9c2b source check, 2026-11-03

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[three-path startup comparison](source-revisions/2026-11-03-session-startup.json)
records controller, session-open and boot-completion boundaries. The frontend reuses
existing standalone preparation/storage/screen owners; no extra ScummVM backend or
implementation is copied. Native Script36/42 and App::LoadGame were freshly checked.
Desktop completion remains a real destination dependency, not an invented success.
The original checkout and immutable inventory remain unchanged.

### M7c3a source check, 2026-11-03

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[two-path restoration comparison](source-revisions/2026-11-03-login-restore.json)
records Name-only Proceed and preparation before selected/connected state promotion.
Existing standalone validation, session and screen owners are reused; no extra
ScummVM backend is copied. Fresh native Proceed/Script91/App::LoadGame reads
separately establish name ownership, Code independence and the native world-save
boundary. Desktop, native loading animation, music and native save import remain
excluded. The original checkout and immutable inventory remain unchanged.

### M9d source check, 2026-11-03

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[four-path clock comparison](source-revisions/2026-11-03-session-clock.json) records
strict clock thresholds/steps, boot gate, saved speed/date and transient open/reset
boundary, plus source regression references. Fresh native Date/Game/World reads and
Date disassembly separately establish policy and the omitted next-event branch.
Existing standalone ownership is extended; no additional ScummVM backend is copied.
Saturation and unsigned SDL tick wrap remain standalone conventions. Desktop,
scheduler, autosave and logoff remain separate work; the source checkout is unchanged.

### M11a1 source check, 2026-11-04

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[header comparison](source-revisions/2026-11-04-hud-header.json) records HUD/Desktop
ownership and header geometry, text, assets and renderer conventions. Native HUD
functions were independently rechecked. Existing standalone controls, dialogs,
calendar/clock and image/text drawing are reused with a selected Lua action rule.
The full HUD/Desktop, Common, map, audio and persistence consumer are not copied.
The component cannot authorize startup completion by itself. The original checkout
and immutable inventory remain unchanged.

### M11a2a source check, 2026-11-04

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[three-path toolbar comparison](source-revisions/2026-11-04-hud-toolbar.json)
records fixed controls/assets, selected-image swapping and animation arithmetic.
Fresh native HUD/Ecl/Image reads and movement disassembly establish the default
contract independently. Existing standalone controls/images are reused with
selected Lua policy and catalog-owned native text. Full HUD/Desktop, local panes,
software launcher, Common, audio and save consumers are not copied. No original
checkout state or immutable inventory is changed.

### M11a2b source check, 2026-11-04

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[four-path notification comparison](source-revisions/2026-11-04-hud-notifications.json)
records HUD rows/hover/movement and Desktop request ownership. Fresh native HUD
Update/click/highlight, Ecl movement and image reads separately establish default
behavior. Existing standalone controls, images, session text and dialogs are reused;
Lua owns duration/toggle policy. No full HUD/Desktop, reader, mission detail,
Common, audio or save backend is copied. The original checkout and immutable
inventory remain unchanged.

### M11a2c source check, 2026-11-04

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[two-path CPU comparison](source-revisions/2026-11-04-hud-cpu.json) records HUD
registration and CPU text/gradient rendering. Fresh native Svb create/update/draw
reads and text-draw disassembly independently establish geometry, labels and the
absent glBegin. Existing standalone fonts and gradient rendering are reused;
labels move to catalogs without changing gameplay identity. No task scheduler,
full HUD/Desktop, Common, audio or save backend is copied. Original checkout state
and the immutable inventory remain unchanged.

### M11a3a source check, 2026-11-04

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[three-path map comparison](source-revisions/2026-11-04-compact-map.json) records
small-map geometry, projection, route/control behavior and caption centering.
Native map/disassembly reads independently establish the adopted contracts.
Existing standalone resource/image/font/button/dialog services are reused; a local
integer line walker replaces the ScummVM primitive dependency. No expanded map,
Desktop, Common, audio or save backend is imported. The original inventory remains
unchanged. Session publication revisions and the related notification lifetime fix
are standalone integrity mechanisms; see [evidence](evidence/compact-map.md).

### M11a3b source check, 2026-11-04

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[three-path Links comparison](source-revisions/2026-11-04-links.json) records
links.*, remote headings, row geometry, display controls and scoped mutations.
Fresh native Create/Draw/click/control reads independently establish the adopted
contracts. Existing standalone resource/font/gradient/control/session services
are reused. No full RemoteInterface/Desktop, scrollbar, Common, audio or save
backend is imported. Original source inventory and checkout state stay unchanged.

### M11a3c/M9c2c source check, 2026-11-04

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[seven-path desktop comparison](source-revisions/2026-11-04-desktop.json) records
HUD/remote order, native gateway prompts and completion/logoff ownership. Fresh
Script42/43, HUD, Interface, Game, generated-page and dialog reads independently
establish default behavior. The checked save-before-retire boundary follows source
error handling rather than native CloseGame's unchecked save. Existing standalone
services are reused; no Common, save backend, tutorial, audio or autosave is copied.
Booted login restoration remains separate. Original checkout state and the immutable
inventory remain unchanged.

### M7c3b source check, 2026-11-04

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[four-path booted-restore comparison](source-revisions/2026-11-04-booted-restore.json)
records Name-only Proceed, saved-state-before-creation, disconnected open and the
Gateway login acknowledgement. Fresh native Proceed/App::LoadGame/generated-page
reads independently establish ordinary load and page 3. Existing standalone
opening/Desktop/selected Lua services are reused; no Common, save backend, native
world import or audio is copied. The immutable inventory and original checkout
remain unchanged.

### M9e1 source check, 2026-11-04

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[three-path autosave comparison](source-revisions/2026-11-04-session-autosave.json)
records whole-second timing, post-attempt boundary and update/error ownership.
Fresh native Game::Update/App::SaveGame reads independently establish the default
interval and pause/failure behavior. Existing standalone session/storage/frontend
services are reused; no Common or native/source save backend is copied. Monotonic
wrap handling, queued errors and transport-generation freshness are standalone
mechanisms. Manual/exit saving remains separate. Original checkout and inventory
remain unchanged.

### M9e2 source check, 2026-11-04

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[four-path shutdown record](source-revisions/2026-11-04-session-exit.json) records
F12's SAVEQUIT mapping, shared close gating and checked in-session save semantics.
Fresh native specialkeyboard/App::Close/App::SaveGame reads establish save-and-quit;
App::Update/Script51 special end-game branches remain excluded. Existing standalone
frontend/session/storage services are reused; no Common keymapper, save backend or
native teardown code is copied. The original checkout and inventory remain unchanged.

### M8c1 source check, 2026-11-04

The clean source HEAD remains 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
The [two-path controller record](source-revisions/2026-11-04-firsttime-preferences.json)
checks scoped reads/writes, missing-option roster bootstrap and transition ordering.
Fresh native default-option/startup/NewGameClick/Script42 reads establish the
flag's role. Standalone adds authored checked JSON transport and an asset-free
probe; it copies no ConfigManager/options backend. Startup selection remains M8c2.
The original source checkout and immutable inventory remain unchanged.

### M8c2 source check, 2026-11-04

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[two-path startup record](source-revisions/2026-11-04-startup-routing.json) verifies
missing-flag roster bootstrap and post-install transition writes. Fresh native
Options/startup/NewGameClick/Script42 reads establish the reference boundaries.
Standalone uses selected host-free Lua for choice/transition policy and its checked
preference store for I/O. Failed writes retain published destinations for explicit
settings-only retry, stronger feedback than the source's void ConfigManager flush.
No native/ScummVM options backend is copied; original inventory stays unchanged.

### M8/M9 requirement audit, 2026-11-04

The clean source remains at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[three-path audit record](source-revisions/2026-11-04-onboarding-session-audit.json)
compares supported state fields, lifecycle ordering and serializer boundaries.
No source implementation or binary date converter is imported. The
[requirement matrix](evidence/onboarding-session-audit.md) distinguishes the
engine-created save alternative from unsupported conversion/provider-state APIs.
The source checkout and original inventory remain unchanged.

### M10a source check, 2026-11-04

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[five-path decoder record](source-revisions/2026-11-04-un05-decoder.json) compares
engine audio ownership, the shared MikMod wrapper and existing failure tests.
The two shared-backend paths were outside the initial engine inventory and have
fresh reference hashes only. Standalone authors its wrapper/valid synthetic
fixture and pins upstream MikMod; no ScummVM parser or mixer is copied. Native
order and standalone fixes/limits are in [decoder evidence](evidence/un05-decoder.md).
Original source state and inventory remain unchanged.

### M10b source check, 2026-11-04

The clean source remains at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[three-path effect record](source-revisions/2026-11-04-wav-effects.json) compares
engine audio.cpp/.h and sounds.h with the immutable inventory. Standalone uses
existing SDL services for decoding and authors an immutable PCM cache/voice owner;
source device, gain/mute and UI triggers are not imported yet. Native ownership
and new input/resource limits are in [effect evidence](evidence/wav-effects.md).
No ScummVM decoder, mixer or test framework is copied; original source stays unchanged.

### M10c source check, 2026-11-04

The clean source remains at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[four-path output record](source-revisions/2026-11-04-audio-output.json) compares
engine audio ownership and source sounds/music tests. Standalone authors SDL3
logical-device/bound-stream ownership rather than copying a ScummVM mixer or
callback framework. Effect retention now spans SDL queue drain. Native infinite
playback, selected requests/gain and live frontend remain later work. Fresh native
reads and SDL contracts are in [output evidence](evidence/audio-output.md).
Original source state and inventory remain unchanged.

### M10d1 source check, 2026-11-04

The clean source remains at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[three-path menu record](source-revisions/2026-11-04-menu-music.json) compares
AudioManager and menu_music.h with the original inventory. Standalone moves order,
gating and gain/repeat defaults into selected Lua and authors staged command
execution. Source pending intent/error behavior is distinguished from native
request/idle behavior in [music evidence](evidence/menu-music.md). No ScummVM
playlist manager or mixer is copied. Original source state/inventory stay unchanged.

### M10d2 source check, 2026-11-04

The clean source remains at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[four-path frontend record](source-revisions/2026-11-04-frontend-music.json) checks
startup/loop ownership and login/loading/request call sites. Standalone authors
frontend ownership and timed wakes; no ScummVM mixer, event loop or controller is
copied. [Evidence](evidence/frontend-music.md) distinguishes native/source timing
from the existing standalone clock/UI order. Source state/inventory stay unchanged.

### M10d3 source check, 2026-11-04

The clean source remains at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[four-path click record](source-revisions/2026-11-04-click-sound.json) checks
AudioManager cache/playback and ButtonManager press feedback. Standalone selects
resource/gain through Lua and authors its preload/SDL/frontend adapter. Source
preloading and gain approximation are distinguished from native retries/exact
quarter volume in [evidence](evidence/click-sound.md). No ScummVM audio manager or
mixer is copied; source state and inventory stay unchanged.

### M10d4a source check, 2026-11-04

The clean source remains at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The
[three-path loading sound record](source-revisions/2026-11-04-loading-sounds.json)
checks initial phases, accepted digits and shared preloading/playback. Standalone
moves cue policy into the existing selected initial-loading rule and authors
bounded command delivery/execution. [Evidence](evidence/loading-sounds.md) separates
native/source preload/world-creation behavior and physical acceptance. No ScummVM
mixer/controller is copied; original state/inventory remain unchanged.

### M10d4b gateway/boot sound check, 2026-11-04

The source remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
[The four-path record](source-revisions/2026-11-04-gateway-sounds.json) checks
GatewayConnectionInterface, GatewayBootInterface, PhoneDialler and AudioManager.
Their inspected bytes match the original inventory. Native departure/arrival,
accepted digits, silent acknowledgement and fourteen done cues are separately
verified in [gateway sound evidence](evidence/gateway-sounds.md). The selected
Lua additions, shared queue and installed-owner delivery are authored here;
no ScummVM mixer/controller is copied. Prepared/save retry audio lifetime is a
standalone contract, not a claim of native save behavior.

### M10d5 audio settings check, 2026-11-04

[The seven-path record](source-revisions/2026-11-04-audio-settings.json) checks
Uplink sync/AudioManager and the inherited Engine, command-line defaults and mixer
volume boundary at clean source HEAD 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
Native music enable is independently verified; the 192/256 master defaults and
global mute belong to ScummVM's source environment. Standalone authors checked
application persistence and applies those controls without importing Common,
ConfigManager or the mixer. [Evidence](evidence/audio-settings.md) separates these
origins and records the default gain change. Source state/inventory remain intact.

### M11b1a source check, 2026-11-04

Source HEAD/status and all 153 captured reference hashes remain unchanged. The
[expanded viewport record](source-revisions/2026-11-04-expanded-viewport.json)
compares world_map.cpp/.h with the initial working-tree inventory; both match.
Only camera geometry/projection/panning and cached opaque large-image drawing
are adapted here. The standalone camera/view and synthetic checks are authored
locally; source label layout, controls, route editing and Desktop mode ownership
remain later slices. Fresh native reads and deliberate CPU/GL differences are in
[the viewport evidence](evidence/expanded-viewport.md).

### M11b1b1 label layout check, 2026-11-04

[The three-path record](source-revisions/2026-11-04-map-label-layout.json) compares
world_map_layout.cpp/.h and the source map consumer at clean revision
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. All match the original working-tree
inventory. Standalone adapts the placement owner with its source notices, wider
counters, owned UI randomness and injected clock. It retains the source's
temporary-occupancy correction rather than native stale deletion counts.
[Evidence](evidence/map-label-layout.md) separates those choices from recovered
geometry/annealing. The renderer, captions and controls are not copied. Source
HEAD/status and all 153 captured reference hashes remain unchanged.

### M11b1b2 expanded map check, 2026-11-04

[The six-path record](source-revisions/2026-11-04-expanded-map.json) compares
world_map.cpp/.h, world_map_layout.cpp/.h, button.cpp and interface.cpp at clean
source revision 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. Their bytes match the
original inventory. The new renderer/control adapter retains the map notice and
reuses existing standalone owners. Selected Lua policy, staged requests and
synthetic fixtures are authored here. [Evidence](evidence/expanded-map.md) records
fresh Linux contracts, localized geometry and deferred Desktop/route consumers.
Source HEAD/status and all 153 captured hashes remain unchanged.

### M11b1c map handoff check, 2026-11-04

[The five-path record](source-revisions/2026-11-04-map-handoff.json) retains the
original inventory and identifies current reference bytes at clean source HEAD
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. world_map.cpp/.h match the original;
Desktop/HUD match the earlier adopted desktop record. Standalone authors the
registration transaction, retained mode owners, selected requests/cue transport
and synthetic fixtures. Existing migrated notices remain. [Evidence](evidence/map-handoff.md)
separates fresh native behavior, standalone failure/publication order and deferred
consumers. Source HEAD/status and all 153 captured reference hashes are preserved.

### M11b2a route snapshot, 2026-11-04

The source remains clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[The two-path record](source-revisions/2026-11-04-route-snapshot.json) confirms
world_map.* still match the initial inventory. This slice adapts saveClick's
ordered copy/feedback and preserves existing notices and the source session-state
snapshot boundary. Native reads independently establish unconditional Save and
caption order. Route edit/reset/load and connection callbacks are not imported.
All 153 reference hashes and source HEAD/status are checked before and after.

### M11b2b route edit/reset/load, 2026-11-04

The source remains clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[The two-path record](source-revisions/2026-11-04-route-edits.json) confirms the
map source still matches the initial inventory. This slice adapts single-hop
edit, saved-order Load, gateway Cancel/reset and post-edit addlink ordering.
The reversible control transaction, pack hosts and shared-audio forwarding are
standalone mechanisms. Native connection/dialling and additional Reset fields
remain unsupported. Source HEAD/status and all 153 reference hashes are preserved.

### M11b3a map disconnection, 2026-11-04

The source remains clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[The six-path record](source-revisions/2026-11-04-desktop-disconnect.json) identifies
Desktop's already adopted revision and unchanged initial map/gateway bytes.
The slice adapts connected route reset, expanded-mode preservation, gateway notice
and acknowledgement. Host transactions, immediate prepared HUD location and tests
are standalone mechanisms. Existing notices remain. [Evidence](evidence/desktop-disconnect.md)
separates native world side effects and subsequent connect/dialling. All 153 source
hashes and HEAD/status are checked before and after; the initial inventory remains.

### M11b3b1 prepared gameplay dialler, 2026-11-04

The source remains clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[The four-path record](source-revisions/2026-11-04-desktop-dialler.json) confirms
phone_dialler.* match the initial inventory and identifies Desktop's already
adopted revision for subsequent routing. The existing migrated widget/notice is
reused. The standalone owner, selected script/host surface and tests are authored
here. [Evidence](evidence/desktop-dialler.md) records fresh native timing and
lifetime reads; live Desktop connection remains pending. Source HEAD/status and
all 153 captured hashes are preserved; the initial inventory is unchanged.

### M11b3b2 live map connection, 2026-11-05

The source remains clean at `46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e`.
[Eight reference paths](source-revisions/2026-11-05-desktop-connection.json) identify
Desktop, public_server, world_map and phone_dialler bytes without replacing the
initial inventory. The existing standalone public presentations/keypad and notices
are reused. Shared service ownership, transactions, new pack hosts, command delivery
and synthetic checks are authored here. [Evidence](evidence/desktop-connection.md)
separates fresh native behavior, source-only destination/registration boundaries
and the remaining quick-link/world work. Source HEAD/status and all 153 captured
hashes are checked before and after the slice.

### M11b3c quick-link connection, 2026-11-05

The original remains clean at 46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e.
[Six reference paths](source-revisions/2026-11-05-quick-link.json) identify Desktop,
LinksInterface and PhoneDialler bytes; the initial inventory stays fixed. Selected
hosts, staged state/UI publication and authored tests are standalone code using
existing migrated presentations/notices. [Evidence](evidence/quick-link.md) separates
fresh native release/owned-target/reset findings from capability and failure-handling
choices. Source HEAD/status and all 153 captured hashes are checked unchanged.

### Original import

The architecture import adds a provenance preface and rebases 142 source links.
The working copy condenses historical verification notes while retaining native
contracts and runtime evidence. The manifest records the initial import and
current working-copy fingerprints alongside the original source hashes.
`AGENTS.md` adapts the source's Uplink-specific working conventions for an
independent project. ScummVM's contribution workflow does not govern commits in
this repository. Preserve upstream copyright/license notices on migrated code.
See [NOTICE](../NOTICE) and [COPYING](../COPYING).

### M11b3d1 financial pane, 2026-11-05

[Eight reference paths](source-revisions/2026-11-05-finance.json) identify Finance,
LocalInterface, Desktop/HUD and button rendering at clean source revision
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The original 153-file inventory remains
fixed. Geometry/column composition is adapted with its source notice; selected
Lua, typed snapshot hosts, publication and synthetic fixtures are authored here.
[Evidence](evidence/finance.md) separates native 32-bit delta from the source's
wider arithmetic and names the deferred bank connection. Source HEAD/status and
all captured reference hashes are checked before and after the slice.

### M11b3d2 account dial and bank menu, 2026-11-05

[Eight reference paths](source-revisions/2026-11-05-bank-menu.json) identify finance,
remote layout, Desktop and button contracts at clean source revision
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The original inventory remains fixed.
BankMenu adapts menu geometry and presentation with its source notice and
reuses existing standalone services. Selected hosts/Lua, retained identity/grant,
mode guards and synthetic checks are authored here. [Evidence](evidence/bank-menu.md)
separates native authentication from the one-account source-model boundary and
records pending account overview/pages. Original HEAD/status and all 153 captured
hashes are checked before and after the slice.

### M11b3d3 account overview, 2026-11-05

[Nine reference paths](source-revisions/2026-11-05-bank-account.json) identify
finance/remote/Desktop/button and finance tests at clean source revision
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. The original inventory remains fixed.
BankAccountPage adapts source layout/presentation with its notice; selected Lua,
typed snapshots, transactional publication and synthetic fixtures are authored
here. [Evidence](evidence/bank-account.md) separates fresh native owner/poll/APR/
return findings from source uptime adaptation and the one-account grant.
Original HEAD/status and all 153 captured hashes are checked before and after.

### M11b4a shared scrollbar, 2026-11-05

[Eight reference paths](source-revisions/2026-11-05-scroll-bar.json) identify
scroll_bar, button/manager, Links and scrollbar tests at clean revision
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. ScrollBar adapts the source geometry,
input and bounded setter behavior with its notice. Shared registration/image/
SDL ownership and authored checks use standalone services. [Evidence](evidence/scroll-bar.md)
records native/source differences and the pending live Links consumer. The
original inventory stays fixed; source HEAD/status and all 153 captured hashes
are checked before and after.

### M11b4b filter recovery and editable replacement, 2026-11-05

[Eight reference paths](source-revisions/2026-11-05-links-filter.json) identify
Links, Desktop, ButtonManager and ScrollBar at the same clean revision. Fresh
[Linux recovery](evidence/links-filter.md) records ASCII name matching, apply/
delete ordering, separate row offset/thumb index and source event ordering.
M11b4b1 extends the standalone registration transaction to editable fields; it
copies no additional implementation and does not yet consume the live filter.
The original inventory remains fixed. Source HEAD/status and all 153 captured
hashes are checked before and after.

### M11b4b2 live Links filtering and scrolling, 2026-11-06

[The live eight-path comparison](source-revisions/2026-11-05-links-filter-live.json)
retains the same clean source revision and working-tree bytes. Standalone Links
now consumes the shared scrollbar and configured editor, with selected filter
policy/text, saved-row identity and native apply/deletion refresh order. It reuses
standalone services and copies no additional source implementation. Shared
scrollbar notifications retain one prepared callable through retirement, permitting
row/list publication without a callback-copy allocation. [Evidence](evidence/links-filter.md)
records the exact native revision, mapping and adapters. The original inventory
and all 153 captured source hashes remain unchanged.

### M12a1a gateway definition catalog, 2026-11-06

[The source comparison](source-revisions/2026-11-06-gateway-definitions.json)
records the catalog/parser/test inputs and resource/hardware references at the
same clean source revision. All six inspected files match the original inventory.
Standalone code adapts the bounded parser and synthetic fixtures using standard
values and byte spans. ScummVM services, images and panes are excluded. Native
World/definition/bandwidth reads were checked independently in Ghidra; their
signed format is broader than the imported parser. The initial inventory stays
fixed and [evidence](evidence/gateway-definitions.md) records the adapters.

### M12a1b hardware inspection, 2026-11-06

[The nine-path comparison](source-revisions/2026-11-06-hardware-pane.json) records
hardware, local/interface, desktop, definition, session and loop inputs at the
unchanged clean source revision. Hardware and shared drawing/definition inputs
match the original inventory. Consulted local/desktop/session/loop changes concern
mail/mission, autosave and exit services; none are imported here. The standalone
pane adapts geometry and source-model fields, reuses shared text/caption/input
mechanisms and selects Lua policy/catalogs. [Native evidence](evidence/hardware-pane.md)
records the independent recovery and deliberately deferred layout/bitfield work.

### M12a2 gateway layout, 2026-11-06

[The eight-path comparison](source-revisions/2026-11-06-gateway-layout.json)
records layout, Desktop, button, Interface, definition and map inputs at the same
clean source revision. The standalone overlay adapts geometry, slot/control and
intrinsic image behavior while using existing Resources/SDL/input owners. Later
mail, mission and autosave changes in consulted Desktop code are excluded. Lua
policy/catalogs are authored here from independent Ghidra recovery. The original
notice stays in gateway_layout.cpp. [Evidence](evidence/gateway-layout.md) records
lazy image loading and retained-map ownership decisions. The original source
inventory stays fixed.

### M12a3 memory inspection, 2026-11-06

[The nine-path comparison](source-revisions/2026-11-06-memory-pane.json) records
memory/local/Desktop, session lookup, fonts and scrollbar inputs at the same clean
source revision. Memory code matches the initial inventory. Later consulted mail,
mission and autosave changes are excluded. The new owner adapts geometry, gradients,
transient view state and local lifetime, reusing existing SDL/font/input/scrollbar
mechanisms. Lua/catalogs own grouping and presentation policy. Task targeting and
native file-type/catalog reconstruction are deferred explicitly. The original
notice remains in memory_pane.cpp; [evidence](evidence/memory-pane.md) records fresh
native recovery and the source-model adapters. The original inventory stays fixed.

### M12b status inspection, 2026-11-06

[The eight-path comparison](source-revisions/2026-11-06-status-pane.json) records
status, hardware/local/Desktop, session and caption-loop inputs at the same clean
source revision. Status code matches the original inventory. Later consulted mail,
mission, autosave and exit changes are excluded. The standalone owner adapts
geometry and snapshots, reusing shared reveals, text, controls and replacement.
Lua/catalogs own label tables, grade, initial legal text and timing choices.
[Evidence](evidence/status-pane.md) records native table reads and float timing,
with convictions, awards and progression explicitly deferred. The original notice
remains in status_pane.cpp and the initial inventory remains fixed.

### M12c1 launcher input, 2026-11-06

[The input comparison](source-revisions/2026-11-06-launcher-input.json) records
the manager, custom hover callbacks and launcher reference at the same clean
source revision. The shared manager adapts retained current-name lookup and
exposes its existing inclusive hit query. Existing standalone map/link/notification
callbacks reuse hover after their validation; memory and dialler feedback remain
highlight-only. Later mail, task and save helpers are excluded. The original
manager notice remains; the initial inventory stays fixed. See
[native evidence and reset limits](evidence/launcher-input.md).

### M12c2 software launcher, 2026-11-06

[The twelve-path comparison](source-revisions/2026-11-06-software-launcher.json)
records launcher, HUD/Desktop, model, input and drawing references at the same
clean source revision. Later mail, mission, autosave and exit changes are
excluded. SoftwareLauncher retains the original source notice; Lua/catalogs own
grouping, presentation, deadlines, cues and unavailable-task policy. Existing
input, text, gradients and WAV cache mechanisms are reused. The source's bounded
starting-title metadata and explicit task boundary remain visible. See
[native evidence and adapters](evidence/software-launcher.md). The original
inventory stays fixed.

### M13a mail reader, 2026-11-06

[The eleven-path comparison](source-revisions/2026-11-06-mail-reader.json)
records current reader/text, local/HUD/Desktop, model and focused test references
at the same clean source revision. This includes files that were pending in the
initial inventory. Composer/pickers, mission detail, autosave and exit changes
are excluded. MailReader/ScrollText retain original notices. Lua/catalogs own
framing, ordering, timings and action intent; shared controls, scrolling, text,
producer authority and checked session mutation remain mechanisms. The original
inventory stays fixed. See [native evidence and adapters](evidence/mail-reader.md).

### M13b1 retained composer, 2026-11-06

[The scoped comparison](source-revisions/2026-11-06-mail-composer.json) records
composer, shared text/input, local/Desktop, model, menu save hooks and focused
tests at the same clean source revision. MailComposer retains the original
notice. It adapts geometry and draft capture, while shared standalone services
own UTF-8 editing/input lifetime and selected Lua/catalogs own presentation and
actions. Reply, pickers, missions and sending are excluded. Fresh native recovery
independently establishes single-space Clear and teardown capture; the source
occupied-slot lookup bounds attachment metadata. See
[evidence](evidence/mail-composer.md). The initial inventory remains fixed.

### M13b2 reply prefill, 2026-11-06

[The twelve-path comparison](source-revisions/2026-11-06-mail-reply.json) records
reader/composer, Desktop/local ownership, animation/scroll text and focused tests
at the same clean source revision. Existing adapted owners retain their notices.
No new source implementation is copied. Selected Lua/catalogs own reply framing
and reveal durations; existing CaptionReveal and prepared editor services own
validated publication and cancellation. The source safe-return, byte-limit and
attachment adapters are explicit in [evidence](evidence/mail-reply.md). Pickers,
dispatch and missions are excluded. The original inventory remains fixed.

### M13c1 address picker, 2026-11-06

[The ten-path comparison](source-revisions/2026-11-06-mail-address-book.json)
records composer, Desktop, control/animation, model and focused tests at the same
clean source revision. MailAddressBook retains the original notice and adapts
source geometry, movement and scoped ownership through standalone services.
Selected Lua/catalogs own ordering, empty presentation, durations and recipient
intent. Raw captured contact values remain separate from translated labels.
[Evidence](evidence/mail-address-book.md) records native recovery and source-model
limits. File selection, sending and mission execution are excluded. The original
inventory remains fixed.

### M13c2 file picker, 2026-11-06

[The eleven-path comparison](source-revisions/2026-11-06-mail-files.json) includes
the pending-at-baseline composer, Desktop/control/animation, saved model and
focused tests at the same clean source revision. MailPicker generalizes the
adapted address view to share file geometry, prepared rows and scoped ownership;
the original notice remains. Lua/catalogs own order, timing and selection intent.
Fresh DataBank recovery distinguishes file indices from memory placement. Slot
order, lowest-slot title lookup and missing-title reset remain source adapters;
no native Data copying or sending is added. See [evidence](evidence/mail-files.md).
The initial source inventory remains fixed and the source checkout unchanged.

### M14a migration inventory, 2026-11-06

[The acceptance record](migration-result.md) maps source families and all current
selected behaviors to standalone owners/checks. [The audit comparison](source-revisions/2026-11-06-migration-audit.json)
records routing/audio inputs and current mission.cpp/.h and mission test hashes.
Those three mission paths are absent from baseline HEAD and the captured pending
inventory. They are inspected as post-baseline exclusions, not adopted. No new
implementation or text is copied. The frozen inventory remains unchanged.

The audit confirms an in-scope gap: original HUD mail/mission refresh requests
newmail.wav when registering new controls, while the standalone notification
provider has no arrival cue. M10d6 will recover and implement that contract.
Source checkout HEAD/status, all 153 captured hashes and the three additionally
inspected hashes remain unchanged. Current validation and platform/native limits
are recorded separately from historical ScummVM results.

### M10d6 notification arrival sounds, 2026-11-06

[Seven source paths](source-revisions/2026-11-06-notification-sounds.json) record
HUD/audio, Desktop and existing fixtures at the same clean revision. Source HUD
requests newmail.wav only when registering mail/mission controls. The standalone
host and Lua cue rule extend the existing authored notification owner; no new
ScummVM implementation is copied. [Evidence](evidence/notification-sounds.md)
records fresh native recovery, staged publication, source pause/initial timing
and the shared executor's missing-key adapter. The original inventory and source
checkout remain unchanged. No mission detail or sending behavior is adopted.

### M14b2 retail login validation, 2026-11-06

No ScummVM code is imported or newer source behavior adopted. Native Linux
execution and [retail login evidence](evidence/retail-login.md) check the existing
standalone owners against the exact reference and both dataset layouts. The
one-level field-color difference is the existing source RGBA8 packing adapter;
the initial inventory and original checkout retain their bytes and Git state.

### T7b3 C++ software market, 2026-11-11

SoftwareMarketPage is authored from the independent native software-sales
recovery and reuses the standalone controls, scrollbar, text and session purchase
services. No new ScummVM implementation is copied. Existing Desktop/launcher
owners retain their notices. The original 153-file inventory stays fixed;
[the market record](evidence/software-market.md#t7b3-c-market) separates recovered
English behavior from the standalone localization and atomic-publication choices.

### T8a1 Password Breaker recovery and binary32 storage, 2026-11-11

The original checkout has only a password-breaker category tooltip, with no tool
implementation to import. Read-only native recovery supplies the new
[contract](evidence/password-breaker.md). The authored ExtendedFloat conversion
and rational/x87 checks extend existing standalone arithmetic; four additional
unmodified C files come from the already pinned SoftFloat 3e archive. No new
ScummVM implementation or retail assets are copied. The source inventory stays
fixed; the original HEAD/status and 153 captured hashes remain unchanged.

### T8a2 selected cracking and shared credentials, 2026-11-11

PasswordBreakerRule, its Lua default/replacement and contract checks are authored
from the independent native recovery, without importing a ScummVM tool. The
existing selected authentication adapter now shares its account lookup with the
credential query. No source implementation or retail assets are copied. The
original frozen inventory stays fixed; native mappings and standalone API choices
are separated in [the evidence](evidence/password-breaker.md#t8a2-implementation-and-checks).

### T8a3a remembered-code storage, 2026-11-11

The quote parser, storage operation and version-5 record validation are authored
from the independent native recovery. The existing standalone UserID controller
shares that parser; no new ScummVM implementation is copied. The frozen inventory
stays fixed. [Evidence](evidence/access-codes.md) separates native tree/protocol
behavior, standalone storage bounds and deferred live task publication.

### T8a3b Password Breaker task ownership, 2026-11-11

The task consumer, scoped UserID target and prepare/publish presentation boundary
are authored from the native recovery and existing standalone mechanisms. No
ScummVM tool implementation, retail resource or personal save is imported. The
original source inventory remains fixed; native mapping and deliberate lifetime
adapters are recorded in [the evidence](evidence/password-breaker.md#t8a3b-task-ownership-and-checked-discovery).


### T8a4 Password Breaker presentation, 2026-11-11

The C++ tool, UserID target adapter, prepared input publication and catalog text
are authored from the native recovery and existing standalone controls. No source
tool implementation or retail asset is copied. The fixed source inventory stays
unchanged. [The mapping](evidence/password-breaker.md#t8a4-c-tool-and-userid-route)
separates native geometry/timing from Unicode and viewport adaptations.

### T8b1 connection tracing recovery, 2026-11-11

[The trace/security evidence](evidence/connection-tracing.md) is authored from
fresh read-only Linux Ghidra control flow/disassembly and the hashed ELF input.
The source checkout has no trace/monitor/tracker implementation to import.
No source file, retail asset or personal save is copied. The source HEAD/status
and fixed captured inventory remain unchanged. Rule/session/view integration
is queued in the tutorial plan; this slice changes documentation only.

### T8b2a selected security rule, 2026-11-11

WorldSecurity, the default Lua rule and practice replacement are authored from
the [trace recovery](evidence/connection-tracing.md#t8b2a-selected-security-candidates)
and existing standalone candidate/numeric mechanisms. No source implementation,
retail resource or personal save is imported. The source inventory is unchanged.
Live session ownership, record changes and presentation are separate slices.

### T8b2b session security and counters, 2026-11-11

SessionSecurity, prepared GameSession publication and the body-6 counter fields
are authored from the [native account/caught mapping](evidence/connection-tracing.md#t8b2b-session-authority-and-durable-counters)
and existing standalone authentication/storage mechanisms. No source code,
retail data or personal save is imported. The fixed inventory is unchanged.
The record conversion preserves the prior disconnected restore policy; actual
Desktop dispatch/presentation remains separate.

### T8b2c live security dispatch, 2026-11-11

The connection/login/target hooks, disconnected sweep export and prepared Desktop
disconnect reuse standalone owners and fresh native control flow. No source
implementation or retail asset is imported. [The mapping](evidence/connection-tracing.md#t8b2c-live-dispatch-and-disconnect-presentation)
records world-before-task ordering and the standalone public API. The original
inventory and read-only comparison checkout are unchanged.

### T8b3 Trace Tracker observer, 2026-11-11

TraceTrackerState, its session-owned task, TraceTrackerWindow and caption catalogs
are authored from [fresh native evidence](evidence/trace-tracker.md). The source
checkout has no tracker implementation to import. Shared registry, security,
bitmap/text/audio and purchase owners remain standalone implementations. No
retail bytes or personal saves are tracked. The source HEAD/status, 153 recorded
path hashes and 16 retail archive hashes remain unchanged; the original manifest
is retained as historical provenance.

### T9a1 file-server rows, 2026-11-11

The authored C++ projection and synthetic checks follow
[fresh FileServerScreenInterface recovery](evidence/file-server.md) and reuse
the standalone owned FileBank. No source implementation, retail data or personal
save is imported. The original manifest and comparison checkout remain unchanged.

### T9a2a file-target permission, 2026-11-11

The WorldSecurity extension, default/custom Lua exports and checks are authored
from [fresh firewall/target evidence](evidence/file-server.md#t9a2a-selected-file-target-permission).
They reuse standalone provider activation and bounded invocation, without
importing source implementation, retail data or personal saves. Source HEAD,
status and the fixed captured inventory remain unchanged. Session dispatch and
presentation remain T9a2b.

### T9a2b authorized file-server page, 2026-11-11

FileServerPage, SessionFileTarget and their checks are authored from
[fresh native UI/target recovery](evidence/file-server.md#t9a2b-authorized-page-and-targeting)
and existing standalone text/control/session mechanisms. No source subsystem,
retail data or personal profile is imported. The original checkout and captured
inventory remain unchanged. Copy work, placement and mission effects stay in
the remaining tutorial queue.

### T9b1 File Copier rule, 2026-11-11

FileCopierRule, the default/fast-copy Lua providers and checks are authored from
[fresh native copy recovery](evidence/file-copier.md), including disassembly for
numeric stores and the SetTarget tail-call arguments. No source implementation,
retail bytes or personal saves are imported. The fixed source inventory is
unchanged. This candidate-only API does not implement a runnable task or early
copy buffer; session/view and late destination publication remain T9b2/T9c.

### T9b2a completed-target ownership, 2026-11-11

The registry target-state mechanism and file/UserID integration are authored from
[native TaskManager/FileCopier recovery](evidence/file-copier.md#t9b2a-last-target-ownership).
No original-checkout code, retail bytes or personal saves are imported. Source
inventory, Lua API, catalogs and save fields stay unchanged. The actual task/view
remains T9b2b.

### T9b2b runnable File Copier, 2026-11-11

The session task, C++ window and checked remote-file handoff are authored from
[FileCopier/animation recovery](evidence/file-copier.md#t9b2b-runnable-task-and-c-window)
around the selected rule and existing standalone task/target services. Seven
catalog strings record native use sites in file-copier.json. No source-checkout
code, retail assets or personal saves are imported. The original source
inventory remains unchanged. Lua hosts, base/runtime v111 and body 6 are unchanged;
actual destination publication and attachments remain T9c/T10.

### T9c1 bank placement and Memory targets, 2026-11-12

The source-reference extension, prepared bank publication and row-click/preflight
code are authored from [native FileCopier/Memory/DataBank recovery](evidence/file-copier.md#t9c1-bank-placement-2026-11-12).
Existing standalone banks, task registry, selected copier and C++ pane owners are
reused. No source-checkout code, retail bytes or personal saves are imported.
The original source inventory stays unchanged. No Lua surface, catalog or save
field changes; mail targets and chapter-two observation remain T10/T11.

### T10a copied-file attachment integration, 2026-11-12

Fresh native picker/selection recovery confirms the existing T7a2 C++ Data-copy
path. The integration test connects the real copied file, Mission Reply, picker,
source deletion and saved draft. No source implementation or retail bytes are
imported, and no second attachment owner is added. See
[the evidence](evidence/mail-files.md#t10a-copied-data-attachment-2026-11-12).

### T10b1 native mission mail recovery, 2026-11-12

The [dispatch/evaluation record](evidence/mission-mail.md) is authored from fresh
read-only Ghidra control flow, setter/disassembly checks and native score tables.
The source session model has no outgoing queue or mission evaluator; no code is
imported. Source HEAD/status and all 153 guarded files remain unchanged. Runtime,
catalogs, base/runtime v111 and body 6 remain unchanged. Selected policy, saved
dispatch and C++ Send stay queued as T10b2 through T10b4.

### T10b2a selected file-mission acceptance, 2026-11-12

The C++ query, Lua default and authored replacement are new standalone code from
[the native file predicate](evidence/mission-mail.md#t10b2a-selected-file-acceptance).
No source implementation or retail bytes are imported. The captured claim value
keeps raw composed text separate from mission identity; composer/save integration
remains pending. Base/runtime v112 adds file-mission-v1; existing examples/fixtures
pin the new base. Catalogs, body 6 and the guarded source inventory are unchanged.

### T10b2b mail routing and result candidates, 2026-11-12

MailRule, Lua defaults, text-reference recipes and the training replacement are
authored from [fresh native rating/mail recovery](evidence/mission-mail.md#t10b2b-routing-and-result-candidates).
No source-checkout implementation or retail assets are imported. Twenty-two
catalog keys preserve recovered wording with the sender-formatter and custom-
rejection exceptions identified in world-mail.json. The existing shared world
gate is retained. Base/runtime v113 adds world-mail-v1; old example/fixture edits
only update exact base pins. Original source inventory and body 6 stay unchanged;
queued delivery, saved facts/recipes and C++ Send remain pending.

### T10b3a durable mail fields, 2026-11-12

Body-7 mail/claim/reference fields and shared-cursor storage are authored from
[the native persistence evidence](evidence/mission-mail.md#t10b3a-durable-mail-records).
No source implementation or retail assets are imported. Structural conversion
keeps missing scores/targetability explicit. Base/runtime v113, fifteen providers
and the guarded source inventory stay unchanged. Selected preparation, dispatch
and Send remain pending.

### T10b3b1 selected facts and world publication, 2026-11-12

SessionMail and the prepared-world binding are authored from
[the fresh bounded recovery](evidence/mission-mail.md#t10b3b1-prepared-world-dispatch).
No source implementation or retail assets are imported. Native location hiding
preserves saved links; canonical upgrade tags supply HUD ownership. Custom mailbox
order is explicitly separate from native tree traversal. Base/runtime v114 and
world-mail-v2 add selected targetability data without changing body 7 or numeric
patches. Existing example/fixture edits advance exact base pins; only the mail
example's declared query/custom hiding policy changes. The original checkout
remains unchanged. Desktop preflight/adoption and Send remain pending.

### T10b4b raw sender preparation, 2026-11-12

The selected initializer query, checked missing-fact preparation and C++ Reply
routing are authored from [fresh Script33/EmailReply recovery](evidence/mission-mail.md#t10b4b-raw-sender-facts-and-reply-routing).
No source implementation, retail bytes or personal save is imported. The new
session-initialize-v4 query is a standalone data API; existing saved identities
remain facts and displayed From remains localizable. Base/runtime v115 advances
exact example/fixture pins without adding a provider, schema, host or body version.
The original checkout and guarded source inventory remain unchanged. Admission
and Send remain T10b4c.

### T10b4c1 checked mail admission, 2026-11-12

The admission candidate, session binding and shared effect application are authored
from [fresh Send/GiveMessage/Save recovery](evidence/mission-mail.md#t10b4c1-checked-mail-admission)
around existing standalone selected mail rules and owned body-7 drafts. No source
code, retail bytes or personal save is imported. The literal mail.authored catalog
recipe is authored formatting machinery. Base/runtime v115, Lua APIs, schemas and
the guarded source inventory stay unchanged. The composer/installed Send gate
remains T10b4c2.

### T10b4c2 composer Send, 2026-11-12

The owned UI request, Desktop publication/rollback and shared presentation
preflight are authored from [fresh SendClick/Message::Send reads](evidence/mission-mail.md#t10b4c2-composer-send)
around the existing standalone owners. No ScummVM code, retail bytes or personal
saves are imported. Two temporary Send-unavailable strings retire; no new string,
Lua surface, schema, body or base/runtime version is added. The original checkout
and guarded source inventory remain unchanged. T11 follows; both full plans stay
open.

### T11b tutorial observations, 2026-11-12

The semantic snapshot adapter and public read-only queries are authored around
the existing standalone session/task/view owners from
[chapter-two evidence](evidence/tutorial-chapter-two.md#t11b-semantic-snapshot-implementation).
No ScummVM source, retail bytes or personal saves are imported. Base/runtime v116
version the new tutorial-progression-v4 hosts and retire v3 requirements; fifteen
providers and body 7 remain. The original checkout stays read-only and unchanged.

### T11c chapter-two progression, 2026-11-12

The chapter-two Lua table/predicates are authored from the existing native ledger
and fresh exact-program reads, with [explicit source mapping](evidence/tutorial-chapter-two.md#t11c-progression-and-daemon).
Seventy-five narrative entries retain original Introversion text and separately
authored pseudo-localization; their native addresses/hashes are in pack provenance.
C++ menu, timing and hint adapters extend existing standalone owners. No ScummVM
implementation, retail archive/executable or personal save is imported. Runtime/
base v117 version select-hack and six hint purposes under tutorial-progression-v5.
Fifteen providers and body 7 remain; whole-hack acceptance stays T11d.

### T12a1b mission-board data, 2026-11-12

The selected initializer/visibility owner, available-bank values and codec are
authored from [native board evidence](evidence/mission-board.md#t12a1b-selected-data-and-saved-bank)
around existing standalone SessionState/SessionText/storage boundaries. No
ScummVM implementation, retail narrative, archive or personal save is copied.
Base/runtime v118 and body 8 version the new contract; session-initialize-v4
remains unchanged. The read-only source checkout and captured inputs remain
unchanged. The default explicitly empty bank is a supported-world subset, not a
claim that native startup generates no offers.

### T12a1c mission-board page, 2026-11-12

MissionBoardPage and Desktop integration adapt existing standalone market,
scrollbar, caption and prepared-replacement mechanisms from
[the native board contract](evidence/mission-board.md#t12a1c-authenticated-cpp-page).
Fresh Escape, keyboard, game-speed and short-date reads establish the remaining
input/date behavior. Native labels/tooltips and encrypted/denied text retain
Introversion provenance in mission-board.json; unsupported feedback is authored.
No ScummVM implementation, retail bytes or personal save is imported. Existing
pseudo-profile characters are used for the new strings and example. C++ formatter
metadata, live visibility ownership and UI catalogs add no Lua API/runtime/body
change. The original checkout remains read-only.

### T12a2a Help recovery, 2026-11-12

Fresh exact-program generator, menu/message view, vtable and Message/Agent reads
establish [the complete Help contract](evidence/internal-services-help.md). The
ledger preserves original Introversion text as evidence, with decoded-byte hashes
and matching ELF addresses; the executable/archive itself is not copied. Original
public_server inputs expose no Help tree or mail-to-self implementation to import.
Existing standalone menu/caption/text/notification/storage owners are reference
boundaries for later implementation. This recovery adds no production code or
runtime contract. The source checkout and guarded input inventory remain unchanged.

### T12a2b C++ Help tree, 2026-11-12

`HelpPage` adapts existing standalone remote-text, caption, control ownership and
checked Desktop replacement mechanisms to the recovered native tree. No ScummVM
Help implementation exists to import. The five-menu/24-document graph is C++ UX;
all native headings, bodies, edge labels/tooltips and mail controls are catalog
entries with [source attribution](../packs/org.hackerelite.base/provenance/internal-help.json).
Unsupported mail feedback is authored separately. The reference ledger supplies
test expectations, not runtime content loading. Selected ReadHelp remains the
only gameplay permission; there is no new Lua provider or host. Source, retail
archives and personal saves are not modified or copied into the repository.

### T12a2c Help receipts, 2026-11-12

Fresh read-only MailMeClick/Message::Send recovery confirms the complete source
body, raw computer From, subtitle Subject, immediate PLAYER delivery/current date
and absence of navigation/reveal/draft effects. The standalone implementation
reuses existing SessionText authorization, selected canonical-sender/mailbox data,
SessionMailSend candidates and Desktop notification preflight. HelpPage remains
the C++ owner of the six mail-enabled document choices. No Lua UX behavior or
ScummVM implementation is imported. Native canonical text and new source mappings
are recorded in [receipt provenance](../packs/org.hackerelite.base/provenance/help-receipts.json).
Base data advances to 0.119.0 with runtime v118, sixteen providers and body 8
unchanged; existing recipe/sender fields support persistence. Original source,
retail inputs and personal saves remain read-only.

### T12a3a gateway catalogue recovery, 2026-11-12

Fresh ChangeGatewayScreenInterface, definition loader/admission/comparator and
caption/keyboard reads establish [the catalogue contract](evidence/gateway-catalogue.md).
Price assembly resolves the misleading decompiler cast/ROUND expression; native
strings match ELF bytes. Both installed resource-reader variants match the
5087-byte definition table and the retained parser metadata. The new ledger
records only extracted metadata/text and provenance, not retail archives/images.
The standalone parser currently omits cost, upgrade capacity and descriptions.
No ScummVM implementation is imported or changed by this documentation slice.
T12a3b/c will implement the missing data/rules and C++ page separately; runtime,
provider count and body remain unchanged here.

### T12a3b1 retained gateway metadata, 2026-11-12

The existing standalone resource adapter now retains cost, upgrade capacity and
raw legacy description bytes. Fresh native loader recovery confirms field order
and the description buffer; same-line/unsigned parsing remains the documented
stricter dialect. The probe reports numeric fields and hexadecimal bytes without
applying game content or pricing decisions. No additional ScummVM code or retail
files are imported. Existing GPL notices remain. See
[the metadata mapping](evidence/gateway-catalogue.md#t12a3b1-retained-resource-metadata).
Selected rules/catalogs and the C++ page remain T12a3b2/c. Runtime v118, base
0.119.0, sixteen providers and body 8 stay unchanged; the original checkout is
read-only and unchanged.

### T12a3b2 selected gateway catalogue, 2026-11-12

GatewayCatalogue, its Lua default/replacement and checks are authored around the
existing standalone resource/content owners from fresh read-only definition
admission, comparator and price assembly recovery. Twenty name/description
catalog entries retain native resource wording and the VIRTUANET loader
correction with [text provenance](../packs/org.hackerelite.base/provenance/gateway-catalogue.json).
No ScummVM implementation, retail archives/images or personal saves are imported.
Base 0.120.0/runtime v119 version the selected gateway-catalogue-v1 contract;
existing examples/fixtures advance their exact dependency pins. Seventeen game
providers retain body 8 and existing numeric patches. The C++ page and actual
exchange remain separate work. The original checkout remains read-only.

### T12a3c C++ gateway catalogue, 2026-11-12

GatewayCataloguePage and its Desktop route are authored around existing standalone
remote-text, caption, scrollbar, ownership and prepared-replacement mechanisms.
The ScummVM public-server implementation has no gateway-exchange page to import.
Fresh exact-program drawing and scrollbar reads supplement
[the native catalogue contract](evidence/gateway-catalogue.md#t12a3c-authenticated-page).
Twelve native UI patterns retain Introversion provenance in the existing pack
record; three shared scrollbar labels and two authored unsupported-action strings
are distinguished there. Synthetic tests generate their own coordinates/images;
retail checks are optional and read-only. No ScummVM implementation, retail asset
or personal save is imported. Catalog/controller changes retain base 0.120.0,
runtime v119, seventeen providers and body 8. Original source remains read-only.

### T12b chapter-three progression, 2026-11-12

The selected tutorial's chapter-three graph, typed C++ page observations and
picker/reveal changes are authored from
[fresh native entry/completion/menu reads](evidence/tutorial-chapter-three.md).
Help root/category/document kind comes from its committed C++ frame. No ScummVM
implementation is imported; its tutorial remains a read-only reference gap.
Twenty-eight English captions retain Introversion text and matched ELF
addresses/hashes, with separately authored pseudo-localization in
[tutorial provenance](../packs/org.hackerelite.base/provenance/tutorial-chapter-three.json).
Base 0.121.0/runtime v120 version tutorial-progression-v6, select-future and five
new semantic page tags, retiring v5 requirements and temporary unavailable UI.
Enabled examples/test fixtures update exact pins; the Finance replacement handles
all three selections through the public API. Seventeen providers, numeric
patches and body 8 remain unchanged. No retail assets or personal saves are copied.

### L3a recurring loan-interest recovery, 2026-11-12

[The recovery](evidence/loan-interest.md) is authored from read-only native
notification, scheduler, account, message and save paths. No ScummVM code is
imported. The JSON ledger retains attributed native text fragments, ELF addresses,
byte hashes and arithmetic vectors; it contains no retail binary or archive.
Original source HEAD/status and 153 guarded inputs, plus sixteen retail archives,
remain unchanged. L3b will implement a selected rule and canonical scheduling
state separately; this slice changes no runtime, provider or saved format.

### L3b1 selected loan-interest candidates, 2026-11-12

BankLoanInterest and its Lua default/replacement are authored from
[the native recovery](evidence/loan-interest.md). The owner reuses existing
standalone activation, selected loan terms, extended arithmetic and SessionText
mechanisms. No ScummVM code is imported. English notice text retains Introversion
provenance; pseudo/custom text is authored separately. Base 0.122.0/runtime v121
version the new context, with eighteen providers and unchanged body 8. Examples
and synthetic fixtures update their exact dependency pins. Source, retail inputs
and personal saves remain read-only. Dispatch and save changes follow separately.

### L3b2 canonical interest schedule, 2026-11-12

The pending deadline, strict body-9 field, host-free selected initializer and
read-only opening upgrade are authored against the existing standalone owners
and [native event-date recovery](evidence/loan-interest.md). No ScummVM code is
imported. Default seeding preserves the native monthly phase but makes its
new/legacy no-back-charge policy explicit rather than claiming native interactive
startup timing. Original record bytes now bind stale restored publication, with
no codec-side Lua execution. Base 0.123.0/runtime v122 version v2 and retire v1;
eighteen providers and numeric patches remain. Examples/fixtures advance exact
pins. Original source, retail inputs and personal saves remain read-only.

### L3b3a canonical computer data, 2026-11-12

The host-free computer_name query, Lua data and synthetic checks are authored
against the existing standalone selection/initializer owners. Fresh read-only
bank generation, Computer::SetName and interest notice reads establish the raw
name independently of catalogs, including the native 63-byte supported capacity.
[Name provenance](../packs/org.hackerelite.base/provenance/computer-names.json)
records binary identity, qualified mappings and the matched ELF format bytes.
No ScummVM code, retail assets or personal saves are imported. Base 0.124.0/runtime
v123 version session-initialize-v5 and retire v4; eighteen providers, body 9 and
numeric patches remain. Current examples/fixtures advance exact pins. Shared-world
charge publication remains separate. Original source and retail inputs stay
read-only.

### L3b3b shared-world interest publication, 2026-11-12

The retained rule lifetime, event dispatch and candidate publication are authored
against existing standalone world, mail and Desktop mechanisms. Fresh read-only
native world/scheduler reads confirm ordering, strict dates and the two-pass
bound in [the evidence](evidence/loan-interest.md#l3b3b-shared-world-publication).
No ScummVM implementation, retail asset or personal save is imported. Existing
notices/provenance and GPL notices remain. Lua signatures, numeric semantics,
base 0.124.0/runtime v123, eighteen providers and body 9 stay fixed. The account
page retains its current C++ poll cadence; recurring view/restart acceptance
remains L3c. Original source and retail inputs remain read-only.

### L3c recurring-interest acceptance, 2026-11-12

The comparison driver and harness are authored around existing standalone content,
clock, world, storage and Desktop APIs. The public capped-interest example is
selected unchanged; catalog contributors and the failing replacement are synthetic
fixtures outside Git. Complete-record comparisons, fresh process resumes and
existing bank/mail UI use no ScummVM code, retail assets or personal profiles.
[Acceptance](evidence/recurring-interest.md) distinguishes the recovered default
from custom differences and records the controlled-time/one-account scope.
Production code, base/runtime, eighteen providers, body 9 and numeric patches
remain unchanged. L4 and the existing acceptance gates still prevent retirement.
