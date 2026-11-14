# Migration plan

Only English ships with the base pack. Public sample packs and authored
pseudo-locales are retired; new work does not maintain them. Older completed
checkpoints below describe their recorded revisions.

Development verification follows the [local-only decision](ARCHITECTURE.md#development-verification).
Use native macOS checks. Windows/Linux execution, other architectures and hosted
CI are deferred unless explicitly requested; they do not block slices or plan
retirement. This supersedes older platform requirements and pending gates below.

Migrate the behavior already implemented in the ScummVM Uplink checkout into a
standalone application. Preserve verified behavior and explicitly unsupported
operations. Move game rules into Lua, UI/UX flow and mechanisms into C++, and
player-visible strings into catalogs. The ownership correction below is required
before acceptance. It adds one bounded recurring-gameplay/save/reload proof;
full Uplink simulation, tasks and mission gameplay remain later development.

Read [the source baseline](docs/migration-source.md),
[ARCHITECTURE.md](ARCHITECTURE.md) and [PROGRESS.md](PROGRESS.md) before choosing
work. The baseline includes pending email changes; committed HEAD alone is not
the complete migration input.

[docs/CONTENT_PACKS.md](docs/CONTENT_PACKS.md) defines default/custom content
ownership, explicit replacement, catalog scoping and save compatibility. These
contracts are selected now, with implementation in the stages below. The default
pack must use the same public API and provider lookup as custom packs.

## Lua ownership correction

The separate [tutorial plan](docs/TUTORIAL_PLAN.md) covers new gameplay beyond
the source migration: a first runnable desktop tour, the real test hack and the
Internal Services tour. Its initial [Ghidra recovery](docs/evidence/tutorial.md)
and [transition/string ledger](docs/evidence/tutorial-transitions.md) are complete
as T0/T1a. [T1b task/lifecycle recovery](docs/evidence/tutorial-task-lifecycle.md)
is also complete; L1d15 bank-menu ownership is complete locally. Desktop
navigation, autosave, menu-music and click ownership are complete locally. The
L2a bank terms/account and L2b Links policy/view are complete locally. Selected
tutorial rule/state (T2b) and T3a1/T3a2 numeric/CPU policy are complete locally.
T3a3a shared registry/session dispatch and T3b1 replay/daemon are complete locally.
The user-requested `--run-tutorial` slice brought Desktop clock/observations and
the visible daemon forward. T3a3b1 supplies CPU rows and priority controls.
T3a3b restores missing task views. T3b2 connects Gateway Yes and Software menu
launch. T4 mission details and reply prefill are complete locally.
T5a chapter-one automated acceptance is complete locally with the corrected v3
sender binding and independent sender/subject checks. T5b physical walkthrough/
listening stays open. T6a1/T6a2 recovery and authentication/permissions now support
T6a3's C++ Internal Services UserID/menu route. T6b adds test-machine welcome,
UserID and its selected native account/menu. T7a1/T7a2/T7a3 now supply native-backed
gateway/remote banks, saved consumers and one-time older-world upgrades. T7b1
recovers the full software market, purchase order and bank-log side effect.
T7b2 implements the selected rule and atomic persisted purchase. T7b3 adds the
real C++ sales route, selected catalogue labels and live inventory/balance views.
T8a1 recovers Password Breaker and supplies direct binary32 stores. T8a2 adds
the selected cracking rule and shared credential query, checked against rational
work/RNG vectors and custom providers. T8a3a adds remembered-code storage;
T8a3b connects installed tasks, scoped targets and checked discovery publication.
T8a4 supplies the C++ tool and UserID route. T8b1 recovers connection tracing,
security actions and the tracker observer. T8b2a adds selected security candidates;
T8b2b adds session authority and saved caught counters. T8b2c connects live
connection/login/target/world dispatch and prepared C++ disconnect publication.
T8b3 supplies the tracker observer and T8b4 verifies installed tracing/caught
effects. T9a1 adds file/free rows; T9a2a splits file-target permission into Lua.
T9a2b supplies authorized file-server presentation and checked targeting.
T9b1 supplies the selected File Copier candidate rule and its native lifetime/
numeric mapping. T9b2a adds native completed-target ownership to the shared C++
registry. T9b2b connects the runnable task and C++ window; T9c1 adds checked bank
storage and Memory targeting. T10 mail effects and T11's committed-file tutorial
observation follow. T10a now verifies the existing owned attachment path with
the actual copied file. T10b1's [native mail recovery](docs/evidence/mission-mail.md)
now establishes deferred dispatch, claim matching and the actual score/log/mail
effects. T10b2a adds selected file-mission acceptance and owned claim values.
T10b2b now supplies selected routing/result candidates with deferred text and
native scan order. T10b3a stores the owned mail fields and shared cursor in body 7.
T10b3b1 now initializes missing facts through selected rules and provides atomic
prepared-world dispatch. T10b3b2 adds C++ notification/view/audio preflight and
Desktop adoption. T10b4a retains actual Mission Reply claims through editing and
save/reload. T10b4b adds selected raw sender facts and C++ Reply routing,
independently of translated From text. T10b4c1 supplies checked admission and
publication. T10b4c2 connects actual composer Send, rollback/retry and installed
default/custom/localized save/reload checks under that same gate. T10b4 is
complete locally. T11a maps chapter-two predicates to the current owners; T11b
supplies semantic snapshots under base/runtime v116. T11c adds chapter-two Lua
progression/menu/reveal/hints under v5/base/runtime v117. T11d now verifies the
complete default/pseudo/custom-market hack through actual controls and the
selected clock, including T9c's committed-file observation and independent
deferred mission result. T9c/T11 are complete locally. Next is T12a's Internal
Services tour pages, split by page family, then chapter-three progression/T13.
T12a1a's [mission-board recovery](docs/evidence/mission-board.md) establishes a
company offer bank, separate from assigned missions. T12a1b now supplies selected
offer data/visibility and body-8 storage, including unknown versus known-empty
banks and reserved claim identities. T12a1c now supplies the authenticated C++
page/session binding and completes the board locally. T12a2a's Help recovery
identifies five menus, 24 documents and six mail-to-self controls. T12a2b now
implements the C++ tree, catalogs, input/timing, measured localization and checked
replacement. T12a2c now delivers checked server-authored receipts with raw sender
data, localizable references and retained drafts. The Help parent is complete
locally. T12a3a now recovers the gateway catalogue and identifies discarded
cost/description metadata. T12a3b1 now retains those resource fields and exposes
raw bytes through the probe. T12a3b2 now supplies selected catalogue/quote/text
contracts through base 0.120.0/runtime v119. T12a3c supplies the authenticated
C++ catalogue and completes the Internal Services page families locally.
T12b supplies chapter-three observations and selected Lua progression. All
three chapters pass local automated checks. T13a joins them on one live task.
T13b verifies custom mission rewards through the unchanged views and save/restart;
T13c1 now compares closed/open Software at the CPU lesson and audits the remaining
gates. T13c stays open. L3a recovers recurring loan interest and L3b1 supplies the
selected candidate rule. L3b2 now persists its deadline and prepares missing new/
legacy schedules through Lua without inspection writes. L3b3a supplies canonical
computer-name data independently of translated labels. L3b3b now publishes loan,
notice and deadline together after C++ preflight. L3c now compares recurring
default/custom worlds across session and process restarts and existing bank/mail UI.
L4a inventory and L4b4a..f installed Linux localization/default/custom journeys
are complete locally. Remaining local Cocoa/input/IME, listening and missing-row
checks are ordered in [the queue](docs/WORK_QUEUE.md).
Native startup offer generation remains separate,
and the full tutorial/migration acceptance gates stay open.
[The market evidence](docs/evidence/software-market.md) records native multi-account
effects that the current one-account model cannot yet cover.
Final-frame task-row checks now pass with software rendering and both retail
resource layouts on macOS/Metal using installed content. The reported missing
Tutorial row is not reproduced; its cause and physical-window acceptance remain
open. See [the investigation](docs/evidence/hud-cpu.md#missing-tutorial-row-investigation-2026-11-11).
Chapter-one lesson hints retain their v2 semantics under the v3 sender binding.
L3 recurring default/custom gameplay and restart/UI acceptance are complete locally.
L4's remaining acceptance is still required.
The tutorial reuses required ownership/state work instead of adding a second
dispatcher or tutorial-only game model. It does not complete M14 or replace the
queued gameplay/tutorial work. The user has now activated tutorial execution and
queued the remaining migration work in [the execution queue](docs/WORK_QUEUE.md).

The [L0 inventory](docs/script-boundary.md) adopts the queued user decision and
supersedes earlier instructions to script UI flow. Complete this correction
before resuming M14 acceptance. M1–M14 sections retain the original migration
sequence and historical checks; they do not authorize new UX Lua APIs.

| Slice | Result and acceptance |
| --- | --- |
| L0, complete | Classify the original 43 behaviors/hosts, define C++ destinations, identify mixed-rule splits and state the recurring-gameplay acceptance. No runtime/API change. |
| L1a, complete locally | LoginHelp/CatalogLogin/CaptionReveal own help in C++; native cadence, catalog selection, cancellation and preparation failures are checked. The behavior/host and example Lua are retired under base 0.59.0/runtime v59; prior sessions reject unchanged. |
| L1b1, complete locally | C++ LoginExit owns immediate icon/label close and weak callback lifetime. Retire its UX host, reminder example and script-error path under base 0.60.0/runtime v60. Keep session save-before-exit unchanged. |
| L1b2, complete locally | C++ LoginActions owns Name-only Proceed, New User and explicit unavailable Options; retire three navigation providers/hosts under base 0.61.0/runtime v61. Loading/onboarding/game initialization keep their owners. |
| L1b3, complete locally | C++ roster selection retains live-caption lookup, guarded fields, masking, refresh and feedback. Retire its behavior/host/example under base 0.62.0/runtime v62. |
| L1b4, complete locally | C++ retirement retains bounded prompt membership, confirmation, current-Name reread, checked storage and roster refresh. Retire its behavior/hosts/example under base 0.63.0/runtime v63. |
| L1b5, complete locally | C++ load feedback/restore intent keeps checked reads, compatibility, modal ownership, destination preparation/retry and cancellation. Retire feedback/restore hosts under base 0.64.0/runtime v64. |
| L1b6, complete locally | C++ startup choice/transition flags preserve native/source routing, checked preferences, published owners and settings-only retry. Retire the provider/capability under base 0.65.0/runtime v65. |
| L1c1, complete locally | C++ About owns fixed catalog IDs, layout, 2000-ms reveal and menu intent for onboarding/Desktop. Retire its provider/hosts under base 0.66.0/runtime v66; preserve shared control/dialog ownership. |
| L1c2, complete locally | C++ menu owns fixed catalogs, 500/1000-ms movement and About/Membership intents. Retire its provider/hosts under base 0.67.0/runtime v67; preserve shared images, rollback and embedded ownership. |
| L1c3, complete locally | C++ membership owns immediate catalogs and Cancel/Continue, retained keyboard activation and registration intent. Retire its provider/hosts under base 0.68.0/runtime v68; preserve cached menu return, rollback and embedded ownership. |
| L1c4, complete locally | C++ registration owns fixed catalogs/form, native-order bounded validation and one owned draft per visit. Retire its provider/hosts under base 0.69.0/runtime v69; preserve configured input, preflight, cancellation and checked gateway handoff. |
| L1c5, complete locally | C++ gateway selection owns fixed catalogs/markers, 2000-ms reveal and canonical requests. Retire its UI API under base 0.70.0/runtime v70; retain selected world coordinates and checked profile publication. |
| L1c6, complete locally | C++ explanation owns fixed immediate catalogs/server art and retained Done/Return. Retire its UI API under base 0.71.0/runtime v71; preserve saved-choice ownership and checked connection preparation/retry. |
| L1c7, complete locally | C++ gateway connection owns fixed scene/digit/caption/cue phases and completion intent. Retire its three feature flags under base 0.72.0/runtime v72; preserve cancellation, translation and checked publication/retry. |
| L1c8, complete locally | C++ Initial loading owns scene/dialler/caption/cue phases and About intent. Retire its five feature flags and the remaining LoadingSequence VM under base 0.73.0/runtime v73; preserve translation, cancellation and checked publication. |
| L1c9, complete locally | C++ GatewayBoot owns the download/package/check/cue sequence and completion intent. Retire its VM/two flags under base 0.74.0/runtime v74; preserve first-frame preparation, late rollback, cancellation and checked Desktop publication. |
| L1d1, complete locally | C++ HudHeader owns speed/pause/resume and logoff intent. Retire its VM/flag under base 0.75.0/runtime v75; preserve native display/clock boundaries, catalogs, shared modal ownership and checked logoff consumers. |
| L1d2, complete locally | C++ HudToolbar owns fixed movement and pane/software intents. Retire its VM/flag under base 0.76.0/runtime v76; preserve catalogs, selection acknowledgement, modal/pending guards, drawing and cancellation. |
| L1d3, complete locally | C++ HudNotifications owns fixed arrival/reflow, selected-icon toggle and quarter-gain arrival cues. Retire its VM/two flags under base 0.77.0/runtime v77; retain catalogs, identity/publication guards, preflight, drawing and cancellation. |
| L1d4, complete locally | C++ CompactMap owns fixed stipple pacing and expand/disconnect intents. Retire its VM/flag under base 0.78.0/runtime v78; retain catalogs, drawing, route/publication guards, shared mode timing and cancellation. |
| L1d5, complete locally | C++ ExpandedMap owns presentation, timing, zoom, route editing/snapshots and typed connection intents. Retire its VM and three flags under base 0.79.0/runtime v79; retain catalogs, validation/publication, drawing and cancellation. |
| L1d6, complete locally | C++ DesktopDialler owns fixed geometry, digit scan/pacing/cues and one-shot completion. Retire its VM/flag under base 0.80.0/runtime v80; retain preparation/publication, pause, cancellation and checked connection handoff. No onboarding acknowledgement is added. |
| L1d7, complete locally | C++ GatewayLayout owns title/tooltips, read-only slot occupancy and Close intent. Retire its VM/flag under base 0.81.0/runtime v81; retain preparation/publication, drawing, map/sibling handoff and cancellation. |
| L1d8, complete locally | C++ HardwarePane owns totals/caps, ordered inventory captions, reveal and Close/View Gateway intents. Retire its VM/flag under base 0.82.0/runtime v82; retain catalogs, preparation/publication, ownership and separate Desktop handoff. |
| L1d9, complete locally | C++ MemoryPane owns slot grouping, captions, hover and Close. Retire its VM/flag under base 0.83.0/runtime v83; retain catalogs, scroll/refresh rollback, paused input, retained view state and separate Desktop handoff. |
| L1d10, complete locally | C++ StatusPane owns stored label/grade presentation, legal adapter, reveal and Close. Retire its VM/flag under base 0.84.0/runtime v84; retain catalogs, snapshots, preparation/publication, lifetime and separate Desktop handoff. |
| L1d11, complete locally | C++ SoftwareLauncher owns category/version menus, grouping, hover/motion/cues and fixed selection/dismissal. Retire its VM/launcher hosts under base 0.85.0/runtime v85; retain catalogs, staged publication, canonical selection and lifetime. Keep the three-title metadata adapter temporary. |
| L1d12, complete locally | C++ MailReader owns fixed framing/reveal, polling and Close/Delete/Reply. Retire the reader VM/hosts under base 0.86.0/runtime v86; retain producer text, scroll/local publication, identity checks and composer handoff. Byte-sorted codes remain a qualified source adapter. |
| L1d13, complete locally | C++ MailComposer owns fixed framing/actions, reply deadlines and contact/file menus. Retire its VM/29 hosts under base 0.87.0/runtime v87; retain editing, IME, staged publication and visible-draft capture. Native Data attachments and sending stay separate. |
| L1d14, complete locally | C++ FinancePane owns fixed framing, polling, sentinel/delta formatting and Close/Account intents. Retire its VM/feature/five hosts under base 0.88.0/runtime v88; retain staged publication, catalogs and Desktop dial/navigation. Economic rules remain separate. |
| L1d15, complete locally | BankMenu owns fixed rows/actions, native movement and catalog preparation in C++. Retire its VM/feature/four hosts under base 0.89.0/runtime v89; preserve unavailable destinations, publication and scoped lifetime. Loan terms remain separate. |
| L1d16, complete locally | Desktop owns one C++ dispatcher for gateway/panes/maps/public/bank/mail/composer and dial completion. Retire its VM, two exports, 28 hosts and thirteen shared UI flags under base 0.90.0/runtime v90; preserve identity, publication and failure isolation. Actual Tutorial launch remains T3b. |
| L1d17, complete locally | SessionAutosave owns fixed strict whole-second timing without ContentSet/VM dependencies. Retire its provider/export/feature under base 0.91.0/runtime v91; preserve publication, pause, wrap, cancellation, checked save/retry and storage identity. |
| L1d18, complete locally | MenuMusic owns fixed request/enabled/index/order/gain/repeat in C++; remove its VM/command-policy class, three exports/two hosts/feature under base 0.92.0/runtime v92. Preserve decoder/refill, effects, lifetime and failure isolation; update the resource-only probe. |
| L1d19, complete locally | ClickSound owns fixed native sample/quarter gain without ContentSet/VM. Retire its provider/export/host/feature under base 0.93.0/runtime v93; preserve press routing, preload/failures, shared voice/gain mechanisms and frontend lifetime. |
| L1c | Move public pages, loading/gateway connection and boot choreography into their C++ owners, one independently reviewable controller at a time. Preserve checked session publication and native timing/audio/cancellation. |
| L1d | Retire Desktop navigation/controls/panes/mail and UI audio Lua providers in bounded slices. C++ dispatches player intent, presents game state and captures drafts. UI-only changes must not become new game-rule APIs. |
| L2a, complete locally | Session-owned bank.loan-terms exposes host-free annual_rate(integer) -> integer; C++ account view owns catalogs/polling/actions. Retire mixed UI API atomically under base 0.94.0/runtime v94; check native/default/custom terms, translation, rollback and session/view lifetime. No interest charge is implemented. |
| L2b, complete locally | Session-owned world.link-policy supplies host-free can_remove(string) -> boolean; GameSession prepares/commits validated removals. C++ owns matching/filtering/scrolling/display/connect flow. Retire the mixed UI API under base 0.95.0/runtime v95; native/default/custom and candidate/save/view checks pass locally. |
| L3a, complete locally | [Loan-interest recovery](docs/evidence/loan-interest.md) proves type-9 dispatch, prior-deadline monthly recurrence, strict world/due gates, two-pass catch-up, account order, binary80/truncation, loan-only mutation, immediate notice and persisted event date/type. Interactive first-paid-date timing remains unverified; standalone new/legacy seeding must be explicit. No charges are enabled. |
| L3b | Implement only that rule's required game dispatch, validated operations and persisted scheduling/provider state. Define schemas, compatibility and error/publication behavior. Required provider state must survive restore rather than be discarded or kept in Lua locals. |
| L3b1, complete locally | Selected bank.loan-interest prepares charges, owned notice recipes and the successor through bank-loan-interest-v1. Reuses selected bank.loan-terms and extended arithmetic. Default/native thresholds, custom cap/rates, localization and rejection/lifetime checks pass under base 0.122.0/runtime v121. No live dispatch. |
| L3b2, complete locally | Body 9 requires a nonzero uint32 pending deadline; bodies 1..8 retain unknown on inspection. Host-free selected initialize(now) seeds only missing new/legacy state, at the first native monthly 24th at or after now by default, without retroactive charges. Known/overdue/custom deadlines persist. Round-trip, malformed current state, boundary/range, custom/failure and read-only opening checks pass under base 0.123.0/runtime v122. |
| L3b3a, complete locally | Host-free selected computer_name(key) returns validated raw names independently of catalog labels. session-initialize-v5 adds the fifth export under base 0.124.0/runtime v123; v4 retires. The existing message_sender ownership boundary remains unchanged. Default/custom, localization, capacity, authority, error/budget/cancellation checks cover the query; no live interest dispatch. |
| L3b3b, complete locally | Retain selected interest and the account view's same terms instance in the world owner. After computer/recipient updates, admit strict due events with at most two passes. Publish loan, raw/localizable notice and deadline together through existing C++ preflight. Default/custom, due/order/compounding, stale/error/cancellation/capacity and UI rollback checks cover live charges. No Lua API, runtime or wire change. |
| L3c, complete locally | Default/capped Lua run through the same public API. Full records match across four due dates with matched saves and fresh session/VM restores before/after each charge; separate processes match uninterrupted events five/six. Catalog-only changes preserve state/digest. Existing Desktop bank/account/mail shows retained and live changes through another restore. Current state/compatibility/error/rollback checks pass. See [recurring acceptance](docs/evidence/recurring-interest.md). |
| L4 | Re-audit remaining Lua/hosts/identity, examples and string ownership; run affected local macOS contracts and installed default/custom/localization checks. Retire migration documents after the required local acceptance and durable handoff. Other-platform execution is deferred. |
| L4a, complete locally | [Current runtime inventory](docs/runtime-inventory.md) records all 18 providers/38 exports, registered hosts, state lifetimes, examples and catalog/fallback counts at 8fb1244. Reconcile current mappings with historical L0/M14 claims; verify installed selection and copied-input provenance. Documentation only. |
| L4b, in progress | Run current installed localized onboarding/Desktop and default/custom catalog checks for M14b5, including expansion/fallback and saved facts. Fix exposed defects in bounded slices. Local physical input/listening/missing-row checks remain separate; Windows/Linux/hosted execution is not required. |
| L4b1, complete locally | [Installed localization preparation](docs/evidence/installed-localization.md) checks explicit readable fallback coverage and current English/en-xa login-frame rendering with both retail layouts on Cocoa/Metal. The failed single-font launch is diagnosed; two-font launches succeed. No walkthrough/fit/restore/physical/audio acceptance is inferred. |
| L4b2, automated checks complete locally | [Current platform checks](docs/evidence/current-platforms.md) record 177/177 Dev contracts on Linux/GCC and Intel macOS/AppleClang after launcher/fixture repairs, plus an independently verified Linux install. Raw saved pixels disprove the suspected idle registration-text defect. Continue the installed journey; no renderer patch is needed for that report. |
| L4b4a, complete locally | [Installed en-xa onboarding/chapter one](docs/evidence/installed-localized-journey.md) runs through the Linux application event loop with both retail asset layouts. Fresh logins retain canonical facts; actual --run-tutorial launches recreate the view/CPU row. Generated input and dummy audio do not close physical/listening gates. |
| L4b4b, complete locally | Tutorial's CPU caption resolves tutorial.ui.task.title through the existing C++ catalog path. Default English and canonical Tutorial identity stay fixed. Default/custom captions, invalid-caption rollback and real pseudo-locale replay pass on Linux/GCC and Intel macOS; installed Linux default/custom captions retain saved facts and gameplay identity. |
| L4b4c, complete locally | [Installed localized Desktop](docs/evidence/installed-localized-desktop.md) checks panes, bank/map navigation, mail/composer, custom catalogs and saved facts with both retail layouts on Linux. Exact UTF-8 drafts and attachments survive logoff, process restart and catalog removal. English fallback and generated-input limits are recorded. |
| L4b4d, complete locally | [Installed chapter two](docs/evidence/installed-second-tutorial.md) completes the default training mission with both retail layouts on Linux, including purchases, caught/direct and relay attempts, actual copy/Send, saved result, fresh login and --run-tutorial. Input corrections and complete body-9 comparisons are recorded separately from native/physical/platform acceptance. |
| L4b4e, complete locally | [Installed chapter three](docs/evidence/installed-third-tutorial.md) visits actual Internal Services, the empty board, Help and gateway catalogue with both layouts on Linux. A child Help category does not satisfy the exact-root objective. Tour and fresh-login body-9 comparisons retain all facts except advancing clock/generation/update deadline. |
| L4b4f, complete locally | [Installed custom gameplay](docs/evidence/installed-custom-gameplay.md) checks selected training-mail payment/rank/text through actual copy/Send, unchanged C++ views and fresh login. Complete body-9 comparisons retain twenty of twenty-three fields; only clock/generation/update deadline change. The current acceptance ledger and execution queue reconcile remaining gates. |
| L4b5a, in progress | Exact installed Cocoa observation now works; the walkthrough still needs usable input. [Readiness evidence](docs/evidence/cocoa-input-readiness.md) records unexpected SDL pointer positions and successful F12 shutdown without changing controls. Local default/custom focus, movement, cleanup and restore remain unchecked. Physical/IME, listening and the original missing-row report remain separate. |

L2 slices must precede removal of their mixed pane consumers and can interleave
with L1. Each implementation slice removes its obsolete UX API and updates
manifest/features, runtime identity, save-compatibility claims, fixtures, examples
and install/docs together. Verify supported earlier standalone records against the
[current save contract](docs/CONTENT_PACKS.md#saves-and-compatibility).
Preserve UI catalog IDs and translation resolution when retiring a behavior.

L1c8 and L1c9 complete loading/boot ownership. L1d1 completes the Desktop header;
L1d2 through L1d6 complete toolbar/notifications/both maps and the Desktop dialler.
L1d7 through L1d11 complete gateway layout, Hardware, Memory, Status and the Software
launcher; L1d12 completes the mail reader and L1d13 completes the composer.
L1d15 completes the bank menu and L1d16 completes Desktop navigation. L1d17
completes autosave; L1d18 completes menu music and L1d19 completes click feedback.
L2a bank terms/account and L2b Links policy/view are complete locally. All eighteen
current providers are game rules/data; see the [runtime inventory](docs/runtime-inventory.md).
T2b headless chapter-1 progression is
complete locally. T3a1 numeric support and T3a2 Lua CPU policy are also complete;
T3a3a shared tasks/session dispatch and T3a3b CPU rows and task views are
complete locally. T3b2 Gateway Yes and Software menu launch are complete locally.
T4 mission details supply the Mission observation and Close hint. T5a automated
acceptance is complete; T5b physical/listening acceptance remains open. T6 entry
and T7a file-bank state are complete locally. L3 recurring interest and its
session/process restart/UI acceptance are complete locally. L4a's current
inventory and the installed Linux localized/default/custom journeys are complete.
L4b/M14b5 remains open for the [remaining acceptance](docs/tutorial-acceptance.md#remaining-acceptance).
The next local check is L4b5a's Cocoa walkthrough. v58 checks remain historical;
local physical/IME and audible checks remain open. Windows/Linux and hosted
execution are deferred under the current development policy.

## How to execute

Stages below establish dependency order. Each can contain several independently
committable vertical slices. Before editing, name one trigger or visible result
and its checks. A stage is complete only when its listed contracts are covered;
one successful sub-slice does not complete the stage.

Use the [slice workflow](.agents/skills/migration-slice/SKILL.md). Consult Ghidra
for behavior changes and follow the source manifest when importing code. For
each affected behavior, record its native anchor, old/new owner, strings, script
entry if applicable, deliberate differences and verification limits. Keep useful
source tests; replace their ScummVM fixtures instead of importing that framework.

For game logic, map each native contract to its default-pack behavior ID, script
entry, qualified narrative IDs, validated game operations and persistent state.
Map UI-only work to C++ controllers and catalog IDs. Split mixed responsibilities;
keep game policy/text in the pack and UI/mechanisms/validation in C++. Update
the content-pack guide alongside implemented schema/API contracts and examples.

Auto-commit each verified slice with its docs and progress update, then stop
unless more work was requested. Adjust future stages when evidence changes the
dependencies, and state the reason. Do not import the entire engine and leave a
long sequence of broken intermediate builds.

## Stages

| Stage | Result and source input | Acceptance boundary |
| --- | --- | --- |
| M0 | Documentation bootstrap and source baseline | Copied native architecture, adapted guidance, standalone decisions, reusable skills, plan, progress and kickoff prompt are tracked. |
| M1 | Standalone application shell | C++20/CMake build opens an SDL window and exits cleanly; install and dependency setup work independently of ScummVM. Configure Linux/Windows/macOS CI and distinguish configured jobs from executed results. |
| M2 | Read original resources | Replace `Resources` streams/archive services. Prove REDSHIRT decoding, ordered manifests, loose-file precedence, duplicate-member behavior, path rules and useful missing/corrupt-data errors. Provide an asset probe before wiring UI. |
| M3 | Draw the login background and text | Port the needed TIFF/image/theme/font contracts. Verify decoded pixels, clipping, alpha, baseline, metrics and scaling at 1024x768 using synthetic tests plus optional retail references. Keep backend differences explicit. |
| M4 | Load pack-owned catalogs | Define the manifest identity/catalog subset and catalog tooling; extract login/help strings with native provenance and qualified IDs. Validate translation contributions/conflicts, fallback, arguments, plurals and a pseudo-locale; prove editing/reveal never splits Unicode sequences. Record glyph/layout limits. |
| M5 | Run and replace one recovered flow | Freeze the first manifest/host API version and embed Lua. Implement behavior resolution, explicit replacement, context isolation, bounded execution and gameplay fingerprints. Run default login help, replace it with a custom Lua/string pack, and check ordering, dependencies/conflicts, cancellation and failures through the real UI. |
| M6 | Interactive login | Port button dispatch, editing/focus, caption/tooltip animation and login actions. Separate control IDs from captions. Preserve release-position routing, hit-test edges, draw/dispatch order and removal during callbacks. |
| M7 | Login roster and profile operations | Port `Profiles` listing, selection, retirement and supported resume/error paths with disposable storage. Keep original saves opaque and reject unsupported formats without rewriting them. |
| M8 | New User onboarding | Move first-time loading, public-server pages, registration, location selection and gateway connection flow into scripts in separate slices. Preserve native timings, validation, retry and cancellation. Restore supported onboarding profiles after process restart. |
| M9 | Session state, persistence and boot | Port `GameSession`, `session_save.cpp` and gateway boot. Preserve initialization and seed/clock behavior. Support engine-created saves or an explicit converter/version transition; validate before live-state replacement. Persist gameplay pack/provider identities and state schemas; check missing/changed content, migration, catalog-only changes, write failure/retry and restart without double initialization. |
| M10 | Effects and music | Replace ScummVM WAV/mixer/tracker services. Verify UN05 decode, rewind/replacement, voice ownership, playlist selection, mute and volume. Add audible checks separately from PCM/lifetime checks. |
| M11 | Desktop navigation and connections | Port HUD, game clock/speed/pause, compact/expanded maps, link ordering/filtering and route editing/dialling. Move flow policy/text through established script/catalog interfaces. Check screen replacement and save-before-logoff failure. |
| M12 | Desktop inspection panes | Migrate hardware/layout/memory, status, finance/bank and software browsing as separate slices. Preserve source read-only behavior and explicit unsupported task/purchase boundaries. Check transient view state and persistence boundaries. |
| M13 | Pending mail work | Inspect the source's tracked and untracked mail changes before adopting them. Migrate notifications, reader, retained composer and pickers in separate slices. Re-establish tests/runtime evidence; do not inherit the unfinished verification claim. Native code display order needs separate tree/insertion/persistence recovery; the current byte sort remains a source adapter. Keep sending/transfer unsupported until separately recovered. |
| M14 | Migration acceptance and retirement | Audit behavior/pack mappings, policy extraction and string coverage. Run relevant local macOS base/custom checks, validate installed content/notices and document remaining parity/localization limits. Other-platform execution is deferred. Remove temporary migration documents after durable records and required local acceptance are complete. |

M1 precedes all runtime work. M2 and M3 provide resource/rendering prerequisites;
M4 and M5 establish text/script contracts before migrating the remaining flows.
M6 uses M5's tested message-box path rather than creating a second implementation.
M5 proves a small replacement flow. Mission authoring APIs grow with implemented
mechanics; full mission gameplay remains outside migration scope.
M7 precedes persistent onboarding, which precedes desktop session/boot work.
M10 can start once resources and the application lifecycle exist; do not mark a
flow's audio validation complete until its effects/music integration passes.
M11 needs session/boot; M12 and M13 need desktop navigation. Split each stage
along these actual dependencies, rather than scaffolding every future owner.

## First slice, M1 application shell

Create the smallest running standalone application and its build contract:

1. Select the minimum compiler/CMake/preset versions and pin a stable SDL3
   dependency through one reproducible acquisition path. Record why and include
   its license notices. Confirm the current SDL build instructions.
2. Add the application entry point, SDL lifetime, a window, event handling and
   clean shutdown. It should run without any retail assets or game scripts.
3. Add out-of-tree configure/build/install presets and the initial three-OS CI
   jobs. Exercise an installed executable from a different working directory.
4. Document setup and exact checks; update architecture decisions and progress.
   Use a smoke run for this lifecycle. Add a test only if a real contract needs
   one. Do not create a placeholder CTest suite to make CI look complete.
5. Inspect the staged diff, commit this slice locally and stop.

Do not port archives, menus or other engine subsystems in M1. Revisit the window
slice if SDL3 creates a demonstrated platform problem; record the evidence for
any alternate choice. Cross-OS CI execution can remain explicitly pending when
only local execution is available, but M14 cannot claim that coverage from YAML.

## M2 slices

- **M2a: one archive and an asset probe.** Pin ZIP support, verify REDSHIRT,
  name normalization and physical duplicate selection, return owned bytes and
  report corrupt/missing data. Exercise independent synthetic fixtures and
  optional retail byte/CRC checks without UI or pack loading.
- **M2b: a dataset mount set.** Preserve archive order, loose-file priority,
  variant-specific manifests, failure/reset behavior and caller-owned results.
  Prove precedence with synthetic conflicts and isolated filesystem fixtures.
  Keep host filesystem paths separate from archive identifiers. Recheck the
  native lookup path and source drift before implementing this slice.

M2a and M2b are complete locally; platform execution limits are in PROGRESS.md.
The byte-vector API is sufficient for the probe. Add streaming only when a
real caller needs it; preserve ownership and seek/error behavior then.
Cross-platform execution is deferred under the current local-only development policy.

## M3 slices

- **M3a: TIFF decoding and an image probe.** Select the decoder at the verified
  native boundary, check synthetic pixels/errors and retail corpus CRCs before
  presentation. Record supported formats and intentional extensions.
- **M3b: image presentation.** Add SDL texture ownership and image preview through
  the real window. Establish unblended/blended draws, clipping, alpha updates
  and scaling from native/source evidence; keep decode tests independent.
  M3b1 covers copied textures, RGB draw modes, clipping and window preview.
  M3b2 covers alpha overwrites and CPU scaling. Both are required for M3b.
- **M3c: font loading and metrics.** Pin FreeType, preserve native English metric
  rules and prove bounds, baseline and kerning with a font probe.
- **M3d: theme and login preview.** Port theme colours and combine the login
  background/text at 1024x768. Keep game text ownership explicit until M4 catalogs
  land; do not add a second permanent English-string path. M3d1 covers glyph
  drawing/baseline/clipping; M3d2 adds theme and login composition with font-set
  startup ownership. Both are required before M3 is complete.

M3a through M3d2 are complete locally. Rendering, theme and font checks cover
the static preview; their platform and original-rasterizer limits remain in
PROGRESS.md. No interactive flow or Lua provider has migrated yet.

## M4 slices

- **M4a: one catalog pack and a probe.** Implement identity/provenance, plain
  UTF-8 catalogs, qualified lookup, owner-default fallback and portable paths.
  Validate the whole snapshot before publication. Complete locally; translation
  contributions and formatting are still unsupported.
- **M4b: translation contributions and selection.** Implement declared namespace
  dependencies, explicit catalog replacements and competing-provider errors.
  Check default/custom ownership and locale fallback independently of retail
  resource priority. Complete locally for plain catalog selection; keep script
  behavior resolution for M5.
- **M4c: formatting and Unicode text.** Select a formatter for typed named
  arguments/plurals; validate translated argument contracts. Add Unicode-safe
  editing/reveal/layout primitives with explicit font,
  shaping and language limits. Split this work where those contracts are
  independently testable. M4c1 supplies the standalone ICU formatter/probe.
  M4c2 integrates it with catalogs and checks translated signatures/fallback,
  complete locally.
  M4c3 supplies Unicode editing/reveal/layout.
  M4c3a implements the grapheme text buffer/editing/reveal contract. M4c3b must
  add measured layout, line breaking, shaping/direction and glyph-coverage policy;
  Real preview checks remain required before M4 is complete.
  M4c3b1 adds explicit uniform-run shaping/measurement and glyph coverage errors.
  M4c3b2 resolves paragraph direction/scripts and preserves shaping context.
  M4c3b3 adds measured wrapping, line-specific bidi and reshaping. M4c3b4 adds
  explicit fallback-font selection, complete locally. M4c3b5 adds positioned
  Unicode drawing using the selected faces and shaped offsets, complete locally.
  M4c3c's authored second catalog and dedicated checks are retired. Native
  base-catalog/preview integration follows in M4d.
- **M4d: base login strings and catalog preview.** Recheck native use sites,
  extract the login/help inventory into qualified base-pack IDs and replace
  M3's temporary developer text input. Check default English separately from
  expanded/non-ASCII layout. Account for English raster labels in retail art.
  M4d1 establishes the native login/help inventory, semantic IDs and base catalog
  with provenance and probe checks, complete locally. M4d2 connects that catalog to the real preview
  and validates English/expanded text separately. This keeps native extraction
  reviewable before changing presentation. It must compose explicit help line
  breaks and account for raster English in the authorization/Proceed images.

M4 is complete locally through M4d2 for the catalog/Unicode contracts and static
preview. Other platform execution, whole-language support, interactive input and
native caption timing remain outside that result. M5 next implements the
scripted help/provider boundary; the static preview contains no help rule.

## M5 slices

- **M5a: bounded Lua runtime.** Select/pin Lua and validate explicit runtime
  ownership, isolated contexts, allowed libraries, typed host boundaries and
  execution/memory limits with a small harness. Complete locally, including
  source-only modules, typed primitive calls, cancellation and failure teardown.
  No game rule or second help path.
- **M5b: behavior providers.** Extend the pack contract with versioned behavior
  declarations, dependencies/replacements, conflicts and gameplay fingerprints.
  Default/custom providers use the same dispatch and failure path. M5b1 first
  adds validated declarations, retained source bytes and a per-pack digest.
  M5b2 must resolve providers/dependencies/conflicts, validate activation and
  build the resolved gameplay fingerprint before M5b is complete. M5b1/M5b2 are
  complete locally; native default/custom UI acceptance remains M5c.
- **M5c: recovered help through the UI.** Recover the default help/message-box
  trigger, timing, result and cancellation contracts, implement the base Lua
  provider and replace it with custom Lua/strings through the real UI. This is
  M5's acceptance boundary; runtime/loader checks alone do not complete it.
  M5c1 first establishes shared caption timing and Unicode boundaries from native
  evidence. M5c2 wires the base/custom help rule into the real UI. M5c3 supplies
  message boxes and their response/teardown path, required before M6. Native help
  itself is a caption created during screen setup, not a message-box trigger.
  M5c1/M5c2/M5c3 are complete locally for this bounded acceptance; M6 next
  integrates general controls and SDL input. Other platform execution remains
  unverified.

## M6 slices

- **M6a: pointer controls.** Register the native login controls and shared
  message-box blockers/responses, preserve hit/draw/release order and callback
  lifetime, and connect SDL logical coordinates to visible hover/press feedback.
  Keep static preview and base/custom scripted help working.
- **M6b: editing and focus.** Integrate SDL text/IME input with the existing
  grapheme editor, native focus/Tab/Escape/Return ordering, Code masking and field
  captions/caret. Record deliberate Unicode extensions to native byte behavior.
  M6b1 first supplies committed input, grapheme edits, masks and field rendering.
  M6b2 then supplies composition presentation, caret/IME positioning and localized
  rejection feedback. M6b1/M6b2 are complete locally for queued SDL input and
  rendering; OS IME and other platform execution remain unverified.
- **M6c: tooltips and actions.** Connect tooltip timing and selected-provider
  login actions through a documented Lua/host contract. Keep profile/retirement
  policy in M7 and New User flow in M8; report unsupported operations explicitly.
  M6c1 supplies the shared hover tooltip, timing and localized bar presentation.
  M6c2 then supplies selected-provider actions and their host/result contracts.
  M6c2a first binds the complete Exit route, with staged host effects and a custom
  Lua/string replacement. M6c2b then supplies the remaining navigation/request
  contracts; destination/profile/onboarding work remains in M7/M8. This split
  follows the recovered native dependencies rather than reporting unimplemented
  destinations as successful actions. M6c1/M6c2a/M6c2b are complete locally for
  input and action-request contracts. Missing destinations report unavailable;
  profile/retirement and onboarding acceptance remains M7/M8. Options import
  remains outside the source's implemented destination scope.

M6 is complete locally for shared input, animation and selected action requests.
Other platform execution and actual destination/profile/onboarding flows remain
pending. M7 next supplies roster/storage and supported load/retirement consumers.

## M7 slices

- **M7a1: read-only discovery.** Establish explicit active-directory ownership,
  native filename matching/order, owned results and useful scan errors. An
  installed probe preserves filesystem bytes without opening profile contents.
  This is complete locally. It precedes UI because legacy filename bytes and
  selected-policy ownership need distinct boundaries from filesystem discovery.
- **M7a2: roster and selection.** Register/remove ordered rows from a directory
  snapshot. Connect selected default/custom Lua selection to Name/PASSWORD caption
  changes, preserving timing, prefix observation, focus and cancellation. Define
  explicit handling of legacy names at the UTF-8 boundary. Keep storage identity
  separate from duplicate/empty displayed names and localized tooltips.
  M7a2a first supplies owned field-caption animation, preserving edits and Proceed
  snapshots during reveal. M7a2b then binds roster rows and selected Lua policy.
  This split follows the recovered queued-input/update ordering; immediate field
  assignment would lose native prefix behavior. Both are complete locally.
  Live login uses explicit `--profiles`; invalid UTF-8 or unsupported glyphs
  produce fixed feedback rather than guessed transcoding or partial rows.
- **M7b: retirement.** Recover confirmation/current-Name reread and raw-copy/remove
  ordering. Use disposable storage, validate file identities and test failures;
  preserve opaque original bytes and explicit default/custom policy dispatch.
  M7b1 supplies checked storage first: explicit active/retired directories,
  required-copy deletion gates and source-derived session-slot protection.
  M7b2 then binds selected Lua confirmation/response and roster refresh, with
  existing catalogs. This split keeps file integrity independent of UI policy.
  Both are complete locally. Default Yes rereads Name; custom providers can
  suppress/change the action. Storage remains explicitly configured.
- **M7c: supported load/errors.** Validate supported profile records into owned
  state and report unsupported/corrupt data without rewriting it. Preserve Code
  independence and connect restoration to the M8/M9 destination dependencies.
  M7c1 supplies the read-only source-owned onboarding codec and installed probe,
  including compression and completion validation. It is complete locally.
  M7c2 and M7c3a/b connect login to checked restore, covering gateway explanation,
  unfinished boot and the Desktop. C++ owns load feedback, destination preparation
  and explicit retry. Earlier standalone profiles reopen with the current content
  when their saved state and references are supported. Legacy records require an
  explicit import.
  This split keeps record decoding separate from UI policy and save compatibility.

M7 is complete locally for roster, retirement and supported checkpoint/session
restoration through M7c3b. Unsupported/native records remain opaque and reject
without rewriting. Other-platform execution is deferred. M11a3c/M9c2c supply
real Desktop entry and completion save/retry. Native world-save import and required
provider-state transport remain separate unsupported operations.

## M8 slices

- **M8a1: one live login owner.** Move the existing controls, input, selected VMs,
  dialogs and renderer caches into one concrete screen lifetime. Retain shared
  content/assets/storage outside it. Verify destruction/recreation on the same
  window, cancellation of pending work and failed-construction isolation before
  adding another active screen. Complete locally; no navigation policy changes.
- **M8a2: New User entry and initial loading.** Replace the temporary New User
  destination with the recovered blank status view, strict 2000-ms delay and
  1500-ms caption. Keep timing/rules in selected Lua and text in catalogs. Add
  the source-owned return-to-login route with scoped teardown and fresh login.
  Declare the continuation boundary explicitly until subsequent phases land.
  Complete locally; the scene holds its first status until Return or window close.
- **M8a3: connection diagrams and movement.** Extend the selected initial-loading
  flow through local computer/key, arriving server/lock and their timed movement.
  Keep coordinates/order in recovered content and interpolation/clipping in C++.
  Complete locally; dialler/acknowledgement and the public-server handoff follow.
- **M8a4: dialling and acknowledgement.** Recover and implement the phone widget,
  number progression, completion/removal order, central link and acknowledgement
  caption/timer. Complete locally; public-server handoff awaits its destination.
- **M8b1: public-server About us page.** Add the first source-owned public-server
  destination and consume the acknowledgement request after the active-screen
  update. Keep source navigation separate from native Script32 world creation.
  Complete locally. About OK/Return reports the pending menu destination explicitly.
- **M8b2: public-server menu.** Replace that temporary destination with the two
  native moving options, selected About/registration navigation and safe page
  replacement. Load its three menu images at this consumer. Membership remains
  the next bounded page before the registration form. Complete locally.
- **M8b3: membership.** Add native membership text, Cancel-to-menu and selected
  Continue/Enter requests, with safe replacement. The registration form follows
  as M8b4. Complete locally.
- **M8b4a: configured registration input.** Extend the existing Unicode/IME
  editor to three explicit field roles and a Done/Enter target. Preserve login
  behavior and add native registration password colors/coverage. Complete locally.
- **M8b4b: registration form and submission.** Use that editor for native Name/
  password/confirmation fields, explanatory text and selected Done/Enter validation/
  navigation. Keep source-owned profile staging and later save/session work explicit.
  Complete locally; accepted draft ownership stops before gateway selection.
- **M8b5a: gateway map.** Add the selected map, both native coordinate tables,
  city labels/tooltips, help reveal and marker requests. Complete locally.
- **M8b5b: checked gateway choice.** Define the onboarding record/content identity
  transition and publish the chosen registration/location before committing a
  choice. Preserve write-error retry and source ownership. No legacy-compatible
  file alone proves identity-aware restoration. Complete locally: HEONBD01 stores
  the frozen resolved identity; checked publication gates one-time choice. Legacy
  reads remain explicit and do not authorize restore.
- **M8b6: gateway explanation.** Consume the published choice with the source's
  prepare-before-replace destination. Recover generated page 5 wording/geometry,
  Done/Enter routing and retained server art; keep policy/text selected. Complete
  locally, including failed-destination Yes/No retry without another profile write.
- **M8b7a: gateway disconnect and movement.** Recover Script34/35 and implement
  disconnect, departure/arrival and status through selected Lua with existing
  image/animation services. Complete locally; Done prepares the scene before
  replacing explanation. Native late-update/position branches and current-lock
  offsets are preserved. Dialling is explicitly pending; the checkpoint stays selected.
- **M8b7b: gateway dialling and acknowledgement.** Extend the selected connection
  rule through the existing phone widget, native address/pacing, central-link
  restoration and acknowledgement. Keep the following completion intent pending
  until its storage consumer is implemented. Complete locally, including prepared
  keypad art, exact prefixes/clocks, selected custom replacement and cancellation.
- **M8b7c: checked connection completion.** Publish the supported completion
  record before committing live completion; preserve failure/retry and content
  identity. Recover the startup destination before replacing this scene. Split
  persistence and startup further if they have independently reviewable boundaries.
  Completion/retry is complete locally. The source controller requires a valid
  restored or newly initialized/persisted GameSession before selecting boot, so
  the remaining startup handoff depends on M9 rather than a placeholder screen.
  Effects/music remain M10 dependencies rather than invented audio success.

M8 loading, public-server pages, registration, checked gateway/session handoff
and first-time startup/preferences are implemented locally through M8c2. M7c3
supplies supported checkpoint and booted restoration. The
[requirement audit](docs/evidence/onboarding-session-audit.md) accepts M8 locally
for these contracts; audio and other-platform execution retain separate gates.

## M9 session prerequisites for startup

The completed implementation follows the source controller's GameSession::open
dependency: restore validated supported state or create/persist a complete session
before live publication. The prerequisite slices below delivered that ordering
for M8 startup and M7c3 restoration.

- **M9a: owned initialization.** Recover source/native starting state, seed/RNG and
  clock inputs. Build a complete candidate session from a compatible connected
  checkpoint and selected resources/content. Extract recovered defaults/rules/text
  through the established pack API. Establish deterministic checks and reject bad
  inputs without replacing live state. Split along recovered dependencies if needed.
  **M9a1 calendar prerequisite is complete locally:** checked 360-day serial values,
  selected date/month catalogs and an installed probe. GameSession::create's warmup
  uses this calendar. **M9a2 owned RNG and selected starting date are complete locally:**
  explicit portable state, checked date/random hosts and transactional rule choice.
  **M9a3 is complete locally:** checked complete candidates, standard-library seed
  acquisition, one shared selected gateway mapping, mask/host generation, hardware/
  account rules, typed initial text/delivery and preserved caller inputs on failure.
  No live owner, persistence or advancing clock is installed. Proceed to M9b's
  compatible session transport; do not regenerate or redeliver content on restore.
- **M9b: compatible state persistence.** M9b1 is complete locally for standalone
  HESESS01 state/profile transport, versioning and compatible read-only restore.
  **M9b2 is complete locally:** generation-checked two-slot selection/publication,
  recognized-damage recovery and preserved state on partial-write failure/retry.
  Required Lua provider state remains explicitly unsupported. Validate saved identity/schema
  before restore; check missing/changed packs, catalog-only edits, failure/retry
  and restart without double initialization. Keep unsupported legacy session
  formats explicit. Distinguish corruption recovery from compatibility failures;
  changed gameplay must not be treated as missing state or replaced with defaults.
- **M9c: gateway boot and handoff.** **M9c1 is complete locally:** prepared ownership
  and read-before-create/save-before-publication, with retained retry candidates.
  **M9c2a is complete locally for the selected boot screen:** native download/check
  timing, localizable text and a completion intent, with custom-provider checks.
  **M9c2b is complete locally for frontend session publication and real boot:** retain prepared
  candidates and the connection screen across explicit retry, save before owner
  transfer, and start boot time after publication. The completed check sequence
  originally stopped at the unavailable desktop boundary.
  **M9c2c is complete locally with M11a3c:** prepare the real Desktop and first
  frame, persist bootComplete, then hand off. Failure retains rows, completed
  candidate and prepared destination for explicit retry without replaying checks.
  Native Script42 and the source controller enter Started, Setup and Links here.

- **M9d: owned session clock.** Complete locally for the selected no-next-event
  rule, strict stepped timing, pause/resume, unsigned tick wrap, saturation,
  restore/reset lifetime and failure without default fallback. The clock instance
  prepares before publication and updates before screens once bootComplete.
  Native next-event clamping/world updates require a scheduler and remain absent.

M7c3a now routes compatible selected/connected checkpoints to implemented destinations.
M7c3b now restores completed sessions through native Login -> Links without boot
or initialization. M11a3c/M9c2c compose Desktop and checked completion handoff.
M9e1/e2 migrate existing source save triggers. The
[requirement audit](docs/evidence/onboarding-session-audit.md) accepts M8/M9 locally
for the supported source model and engine-created save alternative. Required Lua
state and native/legacy conversion remain unsupported. Later M11 navigation and
inspection remain separate.

Later desktop/mail state remains separate work.
Do not mark M8/M9 complete from checkpoint storage or a boot animation alone.

## Remaining M9 save triggers

Now that real Desktop and booted restoration exist, migrate the source's existing
save consumers without inventing full simulation:

- **M9e1 autosave:** complete locally for selected strict whole-second timing,
  checked in-session writes, paused/boot scheduling, deferred retry and visible
  storage/provider errors. Live revisions and pending completion survive local
  generation advances. Default timing is independent of game speed.
- **M9e2 checked shutdown:** complete locally. Native/source F12 saves and quits;
  there is no save-only shortcut. F12, OS/window close and selected login Exit use
  one checked close consumer. Failure retains live owners and requires another
  explicit request. No new Lua API or gameplay identity.

These remain separate from M10 audio and M11 destination consumers. Inspect current
source/native evidence before choosing exact timing or input contracts.

## M11 entry prerequisites

- **M11a1 HUD header:** complete locally for prepared date/location, native speed
  icons, selected pause/resume and logoff intents, shared ownership and real SDL
  drawing. This is a component, not a completed desktop destination.
- **M11a2a HUD toolbar:** complete locally for six prepared image controls,
  staggered motion, selected-image swap and selected Lua navigation intents. Actual
  pane/software-menu consumers remain separate.
- **M11a2b HUD notification rows:** complete locally for ordered mail/mission
  controls, native arrival/reflow and hover, selected Lua intents and persisted-ID
  freshness checks. Readers, detail actions and sound remain separate.
- **M11a2c CPU display:** complete locally for passive native title/scale, shared
  gradient rendering and catalog-owned labels. Task execution/utilization remains
  separate; no gameplay or Lua contract is added.
- **M11a3a compact map:** complete locally for prepared ordinary/DEFCON rendering,
  selected timing/expansion/disconnect intents and publication-safe lifetime.
  Expanded mode and actual disconnection remain separate consumers.
- **M11a3b initial Links:** complete locally below the native filter/scroll threshold,
  with selected protected deletion/display mutations and quick-connect intents.
  Filtering/scrolling, other list types and real connection consumers remain later
  navigation work.
- **M11a3c desktop composition:** complete locally with M9c2c. The prepared HUD/map
  share one input/dialog owner and the native Started/Setup/Links sequence through
  selected navigation Lua. Unimplemented destinations remain explicit. Completion
  preflights/saves before handoff with retained retry; checked logoff and visible
  clock-failure feedback preserve live state on failure.
- **M7c3b** booted restoration is complete locally through selected Login -> Links,
  preserving supported state with read-only publication and explicit retry.
  Full map/navigation, remote/local interactions and M12 inspection remain separate.

## M14 acceptance slices

- **M14a, complete locally:** inventory current source/behavior/pack/string
  ownership and acceptance evidence in docs/migration-result.md. Record gaps
  without retiring the migration documents or treating counts as parity.
- **M10d6, complete locally:** selected notification cues close the source gap,
  with staged publication, save retry and shared playback checks. Continue
  reconciling in-scope source consumers during M14b.
- **M14b:** record local macOS installed base/custom execution, dependency/notices
  and localization/retail checks with explicit backend/data scope. Other-platform
  jobs are deferred; preserve their configuration and do not claim unrun coverage.
  Preserve user data and distinguish supported source behavior from
  native/full-game differences.
- **M14b1, complete locally:** x86_64 Ubuntu/GCC 12 Debug build, 139 contracts,
  installed dummy/X11 software checks, source-free runtime and macOS save exchange.
  [Execution scope](docs/evidence/linux-build.md) keeps hosted CI, Windows/MSVC,
  physical audio/input and retail/native comparison open.
- **M14b2, complete locally:** installed retail login/help/Exit with Linux/macOS
  datasets in English/en-xa on X11/software and Cocoa/Metal, plus the native Linux
  English frame/Exit comparison. [Scope](docs/evidence/retail-login.md) records the
  source color-packing difference and preserves the remaining runtime gates.
- **M14b3, complete locally:** installed default-content retail onboarding,
  boot-complete Desktop Links and fresh-process restore pass for Linux/DEFCON
  and macOS/ordinary resources on Linux/X11. [Scope](docs/evidence/retail-onboarding.md)
  preserves the Cocoa full-flow, localization, native and audible/platform gates.
- **M14b4, complete locally:** installed reference-English Desktop navigation,
  inspection, supported connections, mail/draft/pickers, logoff and deletion pass
  with both resource layouts on Linux/X11. [Scope](docs/evidence/retail-desktop.md)
  keeps unsupported gameplay and other acceptance gates explicit.
- **M14b6, complete locally:** [current install audit](docs/evidence/installed-content-audit.md)
  checks Linux/Intel macOS file sets, a fresh macOS install, source/build notice
  bytes, default/fifteen example selections, dependency listings and retail/save
  exclusion. Local M14b5/Cocoa/physical/listening checks remain open. Other-platform
  execution is deferred, and the audit does not authorize publication.
- **M14c:** after the ownership correction, recurring-gameplay acceptance and
  required local runtime checks pass, update the durable record,
  architectures and README, remove PLAN/PROGRESS, and adapt their instruction/skill
  references in one final retirement slice. Do not remove provenance/baselines.

## Migration acceptance

- The standalone installed application reproduces the source's supported login,
  onboarding, boot, desktop, navigation, inspection and adopted mail behaviors.
  A behavior inventory maps source contracts to standalone owners and checks.
- Every migrated game-policy function is script-owned or has a documented reason
  to remain in C++. There is one active implementation per policy. Platform,
  decoding, rendering and state-integrity mechanisms remain in C++.
- Default rules dispatch through the same pack API as custom rules. A custom
  pack changes gameplay outcomes and narrative text through the existing C++ UI;
  recurring consequences survive save/reload under the ownership correction.
  Help/navigation remain C++ UX. Checks cover conflicts,
  dependencies, bounded script failures and owner cancellation. Save checks cover
  supported record formats, schemas and saved references across content changes.
  Keep default-pack native comparisons separate from custom-pack extension checks.
- A string inventory accounts for migrated display text, recovered provenance,
  placeholders and exceptions. A pseudo-locale exercises expansion/non-ASCII
  input, wrapping and reveal. A locale change does not change game identities or
  rule outcomes. State the tested languages and deferred RTL/shaping coverage.
- Synthetic tests run without assets. Optional retail comparisons record input
  identity, render/audio settings and their limits. Inspect callback teardown,
  cancellation, corrupt-input rejection and save failure/restart behavior.
- Relevant local macOS build/install/runtime checks pass. Keep Linux/Windows
  build support and CI configuration, but defer their execution until explicitly
  requested. Missing other-platform or hosted results do not block acceptance.
  An installed build needs neither source checkout,
  Ghidra, ScummVM nor the author's absolute paths.
- Original user data remains untouched. Packaging carries scripts, catalogs,
  dependencies and notices, and excludes proprietary retail inputs. Verify
  content provenance/distribution decisions before publication.

At acceptance, put the final behavior/source map and validation limits in
`docs/migration-result.md`, update both architecture files and the README, and
remove `PLAN.md` and `PROGRESS.md` in the final slice. Update instructions/skills
so ongoing work no longer requires the removed files. Preserve the original
source manifest and provenance for traceability. Continue evolving
`docs/CONTENT_PACKS.md` as the authoring/API reference. Future gameplay work
continues from the architecture docs; migration completion is not full Uplink parity.

## Next bounded onboarding slice

**M8c1 preference transport is complete locally:** a bounded checked application
record, asset-free installed probe, preserved write failure/retry and no implicit
path/defaulting. Live startup is unchanged.

**M8c2 is complete locally:** selected startup/transition Lua, SDL application
path or explicit preferences, direct login override and settings-only retry after
publication. Missing-option roster bootstrap stays distinct from saved-flag choice.
Native version conversion and Options remain unsupported.

M8/M9 local acceptance is now recorded in the linked requirement audit, including
legacy/provider-state limits and the separate-file preference/session boundary.
Local audio checks remain open; other-platform execution is deferred.

## M10 next slice

**M10a UN05 decoding is complete locally:** pinned MikMod, owned input/PCM probe,
valid/corrupt/oversized input, exact rewind/replacement, exclusive backend and
teardown checks without a device. Two hash-checked upstream source fixes are
recorded in [decoder evidence](docs/evidence/un05-decoder.md). Optional six-track
Linux prefix decoding does not establish audible/native sample parity.

**M10b WAV/effects mechanism is complete locally:** authored PCM fixtures,
bounded SDL decode/conversion, immutable cache and shared 15-voice lifetime,
selective replacement, exhaustion and stale-handle checks. All 48 optional Linux
retail WAVs match independent PCM bytes. The app still has no audio playback.

**M10c SDL device/mixing ownership is complete locally:** owned logical device,
bound effect/music streams, bounded control-thread refill, drained completion,
independent gain inputs and checked failure/teardown. Real SDL dummy postmix checks
are separate from physical/audible acceptance; the normal frontend remains silent.

**M10d1 selected menu music policy/execution is complete locally:** default Lua
owns main track order/index, request/enabled gating and native gain/repeat. A staged
command API executes base/custom providers through Resources/AudioOutput; errors
cancel without default fallback/retry. Owned repetition preserves the SDL stream.
Base 0.32.0/runtime v32 changes gameplay identity; older records reject read-only.

**M10d2 frontend menu music is integrated locally:** one frontend owner services
selected startup/entry/Load requests before first draw and across screen changes.
Real-time wakes pump independently of session speed; accepted close cancels after
saving, and music failures end the run without fallback.

**M10d3 shared-control clicks are integrated locally:** selected Lua configures
resource/native quarter gain once; valid press feedback uses the shared voice
pool and independent sample/master gains. Unavailable samples disable once;
invalid providers reject without fallback. Base 0.33.0/runtime v33 changes identity.

**M10d4a initial connection sounds are integrated locally:** selected Lua preloads
twelve samples and stages arrival, accepted-digit, ringout and pickup requests.
Frontend executes accepted commands through the shared cache/pool before handoff;
failure/cancel discards queued requests. Base 0.34.0/runtime v34 changes identity.

**M10d4b gateway/boot cues are implemented:** selected departure/arrival and accepted
digits, silent acknowledgement and fourteen boot checks use the shared output.
Prepared commands wait for session publication; save retries do not replay them.
Base 0.35.0/runtime v35 changes gameplay identity. Local checks are recorded in PROGRESS.

**M10d5 saved audio settings are implemented:** checked v2 preferences preserve
first-time state and add source 192/256 master volumes, global mute and music
enable. Frontend reads before playback, preserves cursors under mute/zero volume
and saves before applying live changes. Track/master gains remain independent;
base/runtime v35 and session identity stay fixed. Options UI remains unsupported.

**M10d6 notification cues are implemented locally:** selected arrive requests
publish with new controls, wait for successful Desktop start and use shared
playback. Refresh/reflow remain silent; fresh restored controls request cues.
Base/runtime v58 version hosts/exports and the sound capability. Local physical/
audible checks remain separate; other-platform execution is deferred.

**M11b1 expanded map is split into prepared components and live integration:**

- **M11b1a viewport, complete locally:** selected ordinary/DEFCON large image,
  recovered camera geometry/projection/zoom/pan and clipped rendering. This
  component does not change Desktop or introduce a content behavior.
- **M11b1b1 label layout, complete locally:** the source's separate placement
  owner uses native candidates/overlap/annealing and independent UI randomness.
  Temporary route labels preserve known placement. This is a mechanism without a renderer.
- **M11b1b2 locations and controls, complete locally:** composed labels, markers,
  hover, shared controls, selected presentation/intent policy and catalog text.
  The prepared owner emits checked requests without mutating routes/storage.
- **M11b1c mode handoff, complete locally:** Desktop consumes selected expansion/
  return, retains camera/phase and both suspended VMs, replaces registrations
  after preparation and publishes close cues through shared playback. Remote
  pages survive the overlay; remote replacement collapses it. Failed navigation
  retains the old view and cancels once without fallback or automatic retry.
- **M11b2a saved-route snapshot, complete locally:** selected Save copies all hops
  while connected or disconnected, with transactional selected success text and
  no immediate disk write. The existing persisted field and wire formats remain.
- **M11b2b route edits/reset/load, complete locally:** selected disconnected edits,
  reset and snapshot restore prepare state/layout/controls before publication.
  Localhost/order, retained controls and session identity survive; addlink cues
  publish afterward through shared playback.
- **M11b3a disconnection, complete locally:** selected connected-map requests
  prepare route/header/notice publication, preserve expanded mode and acknowledge
  to Links. Tests seed valid connected state; native world side effects are deferred.
- **M11b3b1 prepared gameplay dialler, complete locally:** a selected transient VM
  owns digit timing/progression/cues and emits completion before the caller removes
  the shared keypad. Public tests check native/default and custom contracts.
- **M11b3b2 live map connection, complete locally:** selected Map Connect consumes
  the prepared keypad and current-route completion, shared gateway/public pages,
  scoped dialogs and frontend digit playback. Pending replacement, pause, failed
  logoff and teardown keep explicit owners; unsupported destinations never connect.
- **M11b3c quick-link connection, complete locally:** retain the released row's
  address through reset/dial/completion, reject unsupported destinations before
  mutation, reset again on completion and preserve singleton/page/error lifetime.
- **M11b3d1 financial local pane, complete locally:** bring this M12 prerequisite
  forward because the native account dial starts from its row. Implement live
  selection, current-account presentation/polling, independent remote lifetime
  and close behavior before adding the bank callback. Account activation remains
  explicitly unavailable in this slice; M12 as a whole remains open.
- **M11b3d2 bank entry/menu and account dial, complete locally:** selected finance
  requests retain the current agent/bank/number through the shared dialler and
  publish the five-choice bank menu after validated completion. The one-account
  grant is transient; expanded/local/remote lifetimes and failure rollback are
  checked. All five destination pages remain explicit boundaries in this slice.
- **M11b3d3 account overview, complete locally:** selected owner/number/balance/
  loan/APR presentation, immediate first/strict later polls and OK/Escape return
  through the granted bank-page host. Default/custom publication, cancellation,
  failure rollback and local/remote lifetime are checked. Generic bank links and
  other pages remain separate.
- **M11b4a shared scrollbar, complete locally:** scoped controls, native ratios/
  page/centered drag, callback retirement and SDL drawing are checked with authored
  images. This is the prerequisite mechanism; live Links still rejects the
  filter/scroll threshold. Pack and save contracts remain unchanged.
- **M11b4b1 editable control replacement, complete locally:** reversible control
  preparation now includes Tab membership/order. Failed editor construction keeps
  the old editor usable; successful publication permits independent input and
  stale-owner retirement. No live Links or pack/save contract changes.
- **M11b4b2 live Links filtering and scrolling, complete locally:** long gateway
  lists use selected literal/ASCII matching, shared editable input and the scoped
  scrollbar. Saved row identity, separate row/thumb state, two-filter deletion
  refresh, retained controls and remote retirement are checked. Base/runtime v47
  changes gameplay identity without new saved fields.
- **M12a1a gateway definition catalog, complete locally:** hardware inspection
  depends on retail definition bandwidth. The bounded catalog/probe now preserves
  padded legacy names, image order and slot coordinates through Resources, with
  failed reloads retaining the previous catalog. No Desktop or pack API changes.
- **M12a1b hardware inspection, complete locally:** selected hardware summaries
  now use Desktop-owned definition metadata, native aggregation/caps, ordered
  labels and caption timing. Reversible local-pane replacement, custom providers,
  failure/cancellation and unchanged persistent state are checked. Base/runtime
  v48 version the new hosts; layout remains explicitly unavailable.
- **M12a2 gateway layout overlay, complete locally:** selected occupancy/tooltips
  and close intent now use host-owned intrinsic images, definition geometry and
  reversible map/local handoff. Hidden map providers suspend; close restores
  compact controls and preserves newer siblings. Base/runtime v49 version the hosts.
- **M12a3 memory inspection, complete locally:** selected grouping, captions and
  hover/close intents use a bounded snapshot, shared scrollbar and native row
  geometry. Offset/group survive local replacement; refresh failures retain the
  accepted page/thumb. Base/runtime v50 version the hosts/number formats.
- **M12b status inspection, complete locally:** selected rating labels, grade,
  initial legal text and reveal rates use entry snapshots and shared text/caption
  mechanisms. Local replacement, sibling lifetime and failures are checked.
  Base/runtime v51 version the hosts. Convictions/awards/progression stay deferred.
- **M12c1 launcher input contract, complete locally:** native current-control
  name is separate from visible highlight; dispatch and observers share the
  inclusive hit query. Default/custom hover, passive/blank motion, removal and
  replacement are checked. Base/runtime v51 stay fixed.
- **M12c2 software browsing, complete locally:** selected category/program/version
  menus preserve slot grouping, duplicate copies, hover timing and explicit
  unavailable-task results. Empty-menu selection/cues and translated identities
  are checked. Base/runtime v52 version the hosts and rule.
- **M13a mail reader, complete locally:** selected notification handoff prepares
  a captured reader with scrolling body, localized headers/sections, strict
  identity polling and checked deletion. Custom replacement, failure rollback,
  Unicode, record round-trip and local/map lifetimes are checked. Base/runtime v53.
- **M13b1 retained composer, complete locally:** editable fields, Clear and retained attachment
  metadata, with committed text captured before pane replacement and saves.
  Reply prefill is split out because it has a separate reader trigger.
- **M13b2 reply prefill, complete locally:** selected reader/navigation/composer handoff, catalog
  framing, independent reveals and visible-prefix retention. Base/runtime v55.
- **M13c1 address picker, complete locally:** captured contact ordering and
  duplicates, empty/toggle behavior, scoped row movement and To-only selection.
  Selected/custom policy and label/value separation are checked. Base/runtime v56.
- **M13c2 file/attachment picker, complete locally:** selected slot-order source
  rows, empty/toggle behavior, current-title selection and retained metadata use
  shared picker ownership. Base/runtime v57 version hosts/export. Native file-array
  indices and copied attachments differ from the source model and remain explicit
  acceptance gaps. Sending/transfer remain unsupported.
- **M14a migration inventory and acceptance audit, complete locally:** the
  [durable record](docs/migration-result.md) maps source families, all 43 selected
  rules and all 486 English catalog IDs. Full v57 Release checks pass locally;
  native/audible, platform and publication gates remain explicit. The audit found
  a missing source-supported notification arrival cue.
- **M10d6 notification arrival effects, complete locally:** recovered missing-
  control branches, selected Lua cue requests and shared playback cover initial/
  restored Desktop entry, staged refresh and boot-save retry. Refresh/reflow and
  canceled/retired owners do not replay queued requests. Base/runtime v58.
- **M14b1 Linux execution, complete locally:** GCC 12 build/install, the full
  synthetic suite, X11 software help frames, source-free installed runs and
  bidirectional macOS saves are checked. Hosted jobs remain unexecuted.
- **Next: remaining M14b acceptance:** reconcile the inventory, record remaining
  local retail/localization/audible results and complete the durable handoff.
  Windows/Linux and hosted-CI execution are deferred, not retirement gates.
- **M14b3 complete locally:** installed default-content retail onboarding,
  boot, Desktop Links and fresh-process restoration pass for both resource
  variants on Linux/X11. No production/content contract changes.
- **M14b4 complete locally:** reference-English installed Desktop navigation,
  inspection, connections, mail/pickers/draft, fresh restoration, logoff/login
  and deletion pass with both resource layouts on Linux/X11.
- **M14b5 / L4b, in progress:** installed Linux en-xa onboarding, Desktop, both
  default tutorial layouts, custom catalogs and a custom mail reward now pass
  with explicit fallback and retained saved facts. L4b5a's Cocoa walkthrough is
  next. Keep local physical/IME, listening and the supplied
  missing-row report open in [the acceptance ledger](docs/tutorial-acceptance.md).

Local native/audible acceptance remains separate from synthetic checks.
Other-platform execution is deferred under the current development policy.
