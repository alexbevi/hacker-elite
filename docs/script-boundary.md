# Lua game rules and C++ presentation

## Accepted ownership

The user decision adopted after M14b4 makes Lua responsible for game rules and
C++ responsible for UI/UX flow and functional mechanisms. This supersedes the
earlier decision to expose UI flows as replaceable Lua behaviors. It is an
architectural correction. The [current runtime inventory](runtime-inventory.md)
records the implemented ownership and the remaining acceptance gates.

Lua owns initialization, game-world data, simulation conditions, gameplay timing
and outcomes. C++ owns the frame loop, deterministic dispatch, validated state
operations, storage/integrity, input, widgets, screen/pane navigation, focus,
presentation timing, animation and UI sound/music. A rule can choose narrative
content and emit a semantic outcome such as delivered mail. It cannot choose a
screen, animate a field or play a notification sound. C++ presents the resulting
state through localizable catalogs.

Player actions may change persistent state through C++ operations. That alone
does not make their button dispatch, draft capture or route-list manipulation a
Lua rule. Semantic permissions and game consequences belong in rules; index,
range, reference, lifetime and supported-operation checks remain in C++.

## Ownership history

The paragraphs below record successive landed slices. References to pending work,
provider counts and versions apply at those checkpoints. Use the
[current inventory](runtime-inventory.md) for active exports, hosts, state and
examples. The L0 table is the original classification, not the current registry.

L1a through L1d19 retire help, Exit, navigation, profile UI, startup, public-server
pages, registration, gateway selection, explanation, connection, initial loading,
boot and Desktop header/toolbar/notifications/both maps/dialler/gateway layout/Hardware/Memory/Status/software/mail/composer/Finance
and bank menu/navigation/autosave/music/click through base 0.95.0/runtime v95. L2a/L2b
split bank terms and link permission from their views. T2b adds the headless
chapter-1 tutorial rule under base 0.96.0/runtime v96. T3a2 adds selected CPU
cadence/allocation/work under base 0.97.0/runtime v97. The v98 tutorial publishes
semantic hints alongside its lessons. The C++ view resolves the targets and
draws the pulse. The v99 binding corrects the first-mail input to its sender
reference; Lua still owns the branch decision. T6a2 adds selected authentication
and operation permissions under base 0.100.0/runtime v100. C++ validates and
publishes connection-scoped grants. T6a3's InternalServicesPage owns the UserID
form, input, prefill, menu movement and login cue in C++. Its permission preview
prepares the menu without publishing access; the same Lua API supplies default
and custom eligibility. Destination pages and their operations remain pending.
T6b shares that C++ owner as RemoteComputerPage across both hosts. Under base
0.101.0/runtime v101 the same authentication rule owns the test machine's fixed
initialized administrator record and files/logs/console eligibility. Its welcome,
form, menu and cue remain C++. This adds no durable provider state or recurring
gameplay acceptance; logs, tracing and the destination operations are still open.
T7b2 adds selected software.market as the tenth game rule/data provider under
base 0.104.0/runtime v104. Lua owns the frozen catalogue, prices/prerequisites
and outcomes; GameSession owns checked item/HUD, debit and saved-log publication.
T7b3 adds the C++ SoftwareMarketPage and Desktop route, with preflighted feedback
before purchase publication. The launcher uses selected catalogue names while
keeping canonical task identities. No Lua UI API or gameplay identity changes.
This one-shot purchase does not satisfy L3.
T8a2 adds selected cracking and a shared authentication credential query. C++
validates copied progress/RNG candidates. T8a3b supplies installed tasks/discovery;
T8a4 adds the C++ window/target route. T8a3a adds remembered-code parsing/storage and body-5 compatibility;
Lua still decides discovery. Base/runtime v106 capture expanded initialized-code
validity, with no new Lua surface. T8b2a adds the selected world.security candidate
evaluator. T8b2b adds session authority, prepared caught outcomes and body-6
counters. T8b2c adds live connection/login/target/world dispatch and prepared C++
disconnect presentation under base/runtime v109. All twelve providers are game
rules/data. T8b3 adds the C++ Trace Tracker observer. T9a2a extends the selected
security rule with file-target permission under base/runtime v110; C++ owns
target identity, lifetime and presentation. T9a2b connects the C++ file-server
page and checked target command to that permission, without a Lua UI API.
Non-test legal effects remain pending.
T9b1 adds the thirteenth provider, the selected File Copier work/phase rule under
base/runtime v111. Source/target facts and candidate capabilities are C++ checks;
Lua owns required work, phases and outcomes. T9b2b connects the session-owned
task and C++ FileCopierWindow. C++ owns source references, scoped target
publication, caption/progress/movement, selection and view lifetime. The native
source bank/memory slot is retained until placement; an early cloned buffer
would change its lifetime contract. T9c1 adds checked bank publication and C++
Memory/File Server preflight. Lua still chooses store/reset outcomes; C++ owns
metadata cloning, identity/placement integrity, cached pages and input. Existing
body-6 records preserve copied files; transient task state is not restored.
T10 attachments and T11 tutorial observation remain pending. No Lua UX host is
added; transient task work does not satisfy L3.
T10a verifies copied Data through the existing C++ Mission Reply/picker/draft
path. This is UX and ownership, with no new game rule or VM host. T10b must add
actual dispatch and Lua mission outcomes; attaching a file is not mission success.
T10b2a adds the fourteenth rule, missions.file-copy under base/runtime v112.
Lua owns recipient/body/file acceptance; C++ validates captured mission IDs and
raw inputs and returns the selected candidate. No host can change a queue,
mission, account, score or UI. Composer capture and saved claims remain pending;
this stateless query does not satisfy L3 or complete mail dispatch.
T10b2b adds the fifteenth rule, world.mail under base/runtime v113. Lua owns
canonical routing, score initialization, scan/removal order and payment/rating/
log/narrative candidates. C++ owns snapshot integrity and candidate/reference
formatting. It delegates file acceptance through the selected leaf rule and
reuses the existing shared world gate; no new timer or UI host is added. Raw
sender and deferred employer/rank references now use the body-7 storage contract,
alongside the shared world cursor. T10b3b1 now implements selected preparation,
current-session/queue checks and publication through the prepared-world backend. World-mail-v2 adds selected targetability data;
C++ validates stored facts and binds/publishes one complete result. Desktop
notification/view/audio preflight and admission/Send remain T10b3b2/T10b4.
Base/runtime v114 retains fifteen game providers and body 7.
T10b4b extends session.initialize with host-free raw sender data under v4 and
base/runtime v115. C++ prepares only missing facts, preserves known saved values
and owns Reply prefill/unknown-sender feedback. Displayed From remains a catalog
reference; it cannot supply routing identity. Admission/Send remain T10b4c.
No UI host, provider or saved schema is added. See [the contract](CONTENT_PACKS.md#raw-sender-facts).
T10b4c1 adds C++ owned admission and one-shot draft/inbox/queue publication around
the existing selected route/bounce policy. Missing manual claims capture text
once; Lua retains actual matching/outcomes. Direct player delivery transports
literal authored text. No VM surface changes; composer/installed Send acceptance
remains T10b4c2. See [the contract](CONTENT_PACKS.md#send-admission).
T10b4c2 connects visible click capture, notification/UI preflight, rollback/retry
and composer retirement entirely in C++. Selected Lua still owns routing, bounce
narrative and deferred mission outcomes. Default/custom and localized restart
checks do not add a UI VM surface or satisfy recurring-rule L3 acceptance.
T11b adds read-only tutorial observations under tutorial-progression-v4 and
base/runtime v116. C++ snapshots accepted connection/route/file/task facts and
published page/launcher/live attachment state; Lua retains predicates, canonical
identities, thresholds and first-match choices. No navigation, UI mutation,
credentials or live handles are exposed. The default still runs chapter one;
this observation API does not complete chapter two or recurring-rule L3.
T11c extends that same provider to chapter two under v5/base/runtime v117. Lua
owns its 75 branch predicates, flag inheritance and retries; C++ owns menu intents,
reveal durations and hint binding. The tutorial has no mission/payment/mail/RNG
mutation host. Its optimistic Send narration cannot award an outcome. Policy/menu
checks remain separate from T11d's whole hack and recurring-rule L3 acceptance.
T11d now drives the complete default/pseudo/custom-market chapter-two path through
the real controls and selected clock. It checks actual copy/Send/deferred mission
effects and fresh Tutorial after restore; no ownership or rule API changes.
The custom price check does not close recurring-rule acceptance L3.
The table below remains the L0 snapshot; LoginHelp, LoginExit,
LoginActions, LoginRoster,
LoginRetirement, LoginLoading, startup_policy, PublicServerAbout, PublicServerMenu,
PublicServerMembership, RegistrationScreen, NearestGateway, GatewayExplanation and
both kinds of LoadingSequence, GatewayBoot, HudHeader, HudToolbar, HudNotifications,
CompactMap, ExpandedMap, DesktopDialler, GatewayLayout, HardwarePane, MemoryPane, StatusPane, SoftwareLauncher, MailReader, MailComposer, FinancePane, BankMenu, Desktop navigation, SessionAutosave, MenuMusic, ClickSound and BankAccountPage are C++ owners.
MissionPane is a C++ owner of detail presentation, current-mission checks and
reply prefill. Selected rules retain mission data and outcomes.
Links is also a C++ owner. GameSession owns selected BankLoanTerms and
WorldLinkPolicy independently of their views.
[Authentication](evidence/internal-services-entry.md#session-owned-authentication)
adds WorldAuthentication to those session-owned rules. No UI behavior/host is
introduced, and transient grants do not satisfy recurring saved-game acceptance.
[Link permission/view](evidence/world-link-policy.md), [Bank terms/account](evidence/bank-loan-terms.md), [Click feedback](evidence/cpp-click-sound.md), [Menu music](evidence/cpp-menu-music.md), [Autosave](evidence/cpp-autosave.md), [Desktop navigation](evidence/cpp-desktop-navigation.md), [Bank menu](evidence/cpp-bank-menu.md), [Finance](evidence/cpp-finance-pane.md), [Composer](evidence/cpp-mail-composer.md), [Mail reader](evidence/cpp-mail-reader.md), [Software](evidence/cpp-software-launcher.md), [Status](evidence/cpp-status-pane.md), [Memory](evidence/cpp-memory-pane.md), [Hardware](evidence/cpp-hardware-pane.md), [Help](evidence/cpp-login-help.md),
[Exit](evidence/cpp-login-exit.md),
[navigation](evidence/cpp-login-navigation.md), [roster](evidence/cpp-login-roster.md),
[retirement](evidence/cpp-login-retirement.md), [loading](evidence/cpp-login-loading.md),
[startup](evidence/cpp-startup-routing.md), [About](evidence/cpp-public-server-about.md),
[menu](evidence/cpp-public-server-menu.md), [membership](evidence/cpp-public-server-membership.md),
[registration](evidence/cpp-registration.md), [gateway selection](evidence/cpp-gateway-selection.md),
[gateway explanation](evidence/cpp-gateway-explanation.md),
[gateway connection](evidence/cpp-gateway-connection.md) and
[initial loading](evidence/cpp-initial-loading.md) and
[boot](evidence/cpp-gateway-boot.md) and
[header](evidence/cpp-hud-header.md) and
[toolbar](evidence/cpp-hud-toolbar.md) and
[notifications](evidence/cpp-hud-notifications.md) and
[compact map](evidence/cpp-compact-map.md) and
[expanded map](evidence/cpp-expanded-map.md) and
[Desktop dialler](evidence/cpp-desktop-dialler.md) and
[gateway layout](evidence/cpp-gateway-layout.md) record their current checks.

At L0 the base manifest declared 43 behaviors with null state schemas. Reading
those 43 Lua modules and their C++ binding owners identified four game rules/data
providers, 37 C++ controllers/services and two mixed responsibilities. The
[current registry](migration-result.md#selected-behavior-registry) links existing
focused checks and native evidence. This audit makes no new Ghidra or native
parity claim.

IDs below have the prefix `org.hackerelite.base:`. The owner links identify the
current binding implementation and the destination for its C++ controller. New
game-rule boundaries for the two mixed rows require their own implementation
slices. These classifications do not change the v58 public API yet.

| Behavior | Target | C++ owner | Disposition |
| --- | --- | --- | --- |
| `login.help` | C++ | [login_help.cpp](../src/ui/login_help.cpp) | Help text selection and grapheme reveal cadence. |
| `login.exit` | C++ | [login_exit.cpp](../src/ui/login_exit.cpp) | Close request and failure notice. |
| `login.proceed` | C++ | [login_actions.cpp](../src/ui/login_actions.cpp) | Load request; C++ retains profile/storage validation. |
| `login.new-user` | C++ | [login_actions.cpp](../src/ui/login_actions.cpp) | New User navigation. |
| `login.options` | C++ | [login_actions.cpp](../src/ui/login_actions.cpp) | Options navigation and unavailable feedback. |
| `login.select-agent` | C++ | [login_roster.cpp](../src/ui/login_roster.cpp) | Field selection, password masking and animation. |
| `login.retire-agent` | C++ | [login_retirement.cpp](../src/ui/login_retirement.cpp) | Confirmation, roster refresh and checked profile retirement. |
| `login.load-feedback` | C++ | [login_loading.cpp](../src/ui/login_loading.cpp) | Error-to-catalog mapping and restore routing. |
| `onboarding.initial-loading` | C++ | [loading_sequence.cpp](../src/ui/loading_sequence.cpp) | Scene, caption, dialler and sound sequence. |
| `onboarding.public-server-about` | C++ | [public_server_about.cpp](../src/ui/public_server_about.cpp) | About presentation and next-page routing. |
| `onboarding.public-server-menu` | C++ | [public_server_menu.cpp](../src/ui/public_server_menu.cpp) | Menu rows, motion and navigation. |
| `onboarding.public-server-membership` | C++ | [public_server_membership.cpp](../src/ui/public_server_membership.cpp) | Membership presentation and navigation. |
| `onboarding.registration` | C++ | [registration_screen.cpp](../src/app/registration_screen.cpp) | Form, confirmation and credential/profile constraints; preserve checked draft publication. |
| `onboarding.gateway-selection` | C++ | [nearest_gateway.cpp](../src/ui/nearest_gateway.cpp) | Map controls and player selection; query the separate world-coordinate rule. |
| `onboarding.gateway-explanation` | C++ | [gateway_explanation.cpp](../src/ui/gateway_explanation.cpp) | Description and connection-page routing. |
| `onboarding.gateway-connection` | C++ | [loading_sequence.cpp](../src/ui/loading_sequence.cpp) | Scene/dialler choreography; checked completion remains in Frontend. |
| `session.start-date` | Lua | [session_start_date.cpp](../src/game/session_start_date.cpp) | Keep native starting-date choice and RNG draw order in Lua. |
| `world.gateway-locations` | Lua | [gateway_locations.cpp](../src/game/gateway_locations.cpp) | Keep game-world coordinate data in the pack; C++ renders/validates selection. |
| `session.initialize` | Lua | [session_creation.cpp](../src/game/session_creation.cpp) | Keep starting stats, hardware, hosts, account, messages and mission data in Lua. |
| `session.boot` | C++ | [gateway_boot.cpp](../src/ui/gateway_boot.cpp) | Download/check presentation and completion request; Frontend owns save-before-handoff. |
| `session.clock` | Lua | [session_clock.cpp](../src/game/session_clock.cpp) | Keep game-date stepping policy; SessionClock owns elapsed-time transport/validation. Recurring world dispatch remains absent. |
| `desktop.header` | C++ | [hud_header.cpp](../src/ui/hud_header.cpp) | Pause/resume/speed intent, dialog and logoff routing. |
| `desktop.toolbar` | C++ | [hud_toolbar.cpp](../src/ui/hud_toolbar.cpp) | Pane selection and button movement durations. |
| `desktop.notifications` | C++ | [hud_notifications.cpp](../src/ui/hud_notifications.cpp) | Open/close, movement and UI arrival cues; game rules deliver semantic messages/missions. |
| `desktop.compact-map` | C++ | [compact_map.cpp](../src/ui/compact_map.cpp) | Route animation and map/disconnect controls. |
| `desktop.links` | Mixed | [links.cpp](../src/ui/links.cpp) | Links owns filtering/scrolling/display controls. Extract the protected-InterNIC removal decision into a game rule. |
| `desktop.navigation` | C++ | [desktop.cpp](../src/app/desktop.cpp) | Desktop/Frontend own pane/remote transitions and validated player-command dispatch. No world security/mission logic is implemented here. |
| `session.autosave` | C++ | [session_autosave.cpp](../src/game/session_autosave.cpp) | SessionAutosave remains an engine service; move the wall-clock save interval to C++. |
| `onboarding.startup` | C++ | [startup_policy.cpp](../src/app/startup_policy.cpp) | Preference/roster startup routing in the existing C++ startup policy. |
| `menu.music` | C++ | [menu_music.cpp](../src/audio/menu_music.cpp) | Playlist, enablement and UI playback lifecycle in MenuMusic. |
| `ui.click` | C++ | [click_sound.cpp](../src/audio/click_sound.cpp) | Shared click sample/gain configuration in ClickSound. |
| `desktop.expanded-map` | C++ | [expanded_map.cpp](../src/ui/expanded_map.cpp) | Zoom, labels, route editing/snapshots and connection controls. |
| `desktop.dialler` | C++ | [desktop_dialler.cpp](../src/ui/desktop_dialler.cpp) | Keypad cadence, digit display, UI cues and completion callback. |
| `desktop.finance` | C++ | [finance_pane.cpp](../src/ui/finance_pane.cpp) | Account display, polling, delta formatting and account intent; no balance-changing rule. |
| `desktop.bank-menu` | C++ | [bank_menu.cpp](../src/ui/bank_menu.cpp) | Menu presentation and routing; unsupported mutations stay unavailable. |
| `desktop.bank-account` | Mixed | [bank_account.cpp](../src/ui/bank_account.cpp) | BankAccount owns polling/presentation. Extract the loan-to-APR thresholds into a game rule. |
| `desktop.hardware` | C++ | [hardware_pane.cpp](../src/ui/hardware_pane.cpp) | Read-only totals/units and component lists; use validated game data. |
| `desktop.gateway-layout` | C++ | [gateway_layout.cpp](../src/ui/gateway_layout.cpp) | Diagram placement, occupied-slot display and tooltips. |
| `desktop.memory` | C++ | [memory_pane.cpp](../src/ui/memory_pane.cpp) | Slot grouping, palette, scrolling and read-only file labels. |
| `desktop.status` | C++ | [status_pane.cpp](../src/ui/status_pane.cpp) | Stored rating-to-label/grade presentation; no rating progression is implemented. |
| `desktop.software` | C++ | [software_launcher.cpp](../src/ui/software_launcher.cpp) | Category/menu browsing and source metadata adapter; task execution stays unsupported. |
| `desktop.mail` | C++ | [mail_reader.cpp](../src/ui/mail_reader.cpp) | Reader formatting, polling, reply and player Delete intent through validated state operations. |
| `desktop.compose` | C++ | [mail_composer.cpp](../src/ui/mail_composer.cpp) | Editing, prefill, pickers, draft capture and unavailable Send; no mail-delivery rule. |

## Host API disposition

This table records the L0 disposition at v58. L1/L2 have implemented its
removals/splits; the [current host inventory](runtime-inventory.md#host-capabilities)
replaces its API list, including the initializer's former software host.

Every host binding in a C++ row retires from the Lua surface with that row,
including bindings unused by the default module. Do not copy those APIs into a
new UI scripting language, JSON flow interpreter or general compatibility layer.
Shared loading/page bindings retire only after their last consumer moves.
Existing [host signatures](CONTENT_PACKS.md) describe v58 during this transition.

| L0 API responsibility | Destination |
| --- | --- |
| `session.start-date`: `random`, `date`; `world.gateway-locations`: host-free coordinate result | Keep selected game-rule/data evaluation. C++ owns RNG/calendar representation and coordinate bounds. |
| `session.initialize`: `random`, `land_count`, `land_coordinate`, `gateway_coordinate`, `occupied`, `has_host`, `stats`, `hardware`, `cpu`, `software`, `add_host`, `account`, `code`, `link`, `world_date`, `message`, `message_link`, `mission`, `mission_link` | Keep candidate-state initialization and delivery behind validated game hosts. Narrative IDs remain owned by the producing rule. Existing phase/range/identity checks stay in C++. `world_date` is offered even though the default module does not call it. |
| `session.clock.advance(speed, elapsed)` with no hosts | Retain game-date stepping policy. C++ transports elapsed time, validates the result and eventually dispatches due gameplay work in stable order. Returning a date increment alone does not implement world simulation. |
| `present`, `caption`, `field`, `body`, `label`, `row`, `progress`, `check`, `reveal_caption`, `reveal_status`, `animate*`, `move`, `place`, `wait`, `uptime`, scene/cache/dialler helpers | C++ presenters and existing animation/scene mechanisms. UI catalogs remain independently translatable. No gameplay rule receives UI time or geometry to select presentation. |
| Navigation, `request_*`, `set_local`, `set_map`, `set_layout`, `show_*`, `open_*`, `close*`, `dial_*`, `connect_*`, `disconnect` | Frontend/Desktop and their C++ pane/controllers invoke validated domain operations. Current supported-destination checks are capability boundaries, not implemented native security/gameplay permission rules. |
| UI `text`/`format`/`date`, field prefixes, profile checks/retirement, file/contact lookup, filtering, display flags, draft replacement and player mail deletion | Existing C++ catalog, input, profile, session and pane owners. Remove the presentation bindings, retain the integrity checks and semantic IDs. Rating labels and read-only CPU/memory totals are presentation over validated data, not rating progression or hardware-purchase rules. |
| `play_sound`, `cache_sound`, `music_start`, `music_stop`, `click_sound`, durations and polling intervals | C++ UI/audio owners. Game rules emit semantic state changes; notification widgets decide arrival movement/cues. Autosave timing belongs to SessionAutosave, not gameplay Lua. |
| `desktop.bank-account`: loan query and APR thresholds: <=3000 gives 20%, <=7000 gives 40%, <=10000 gives 70%, otherwise 100% | Planned game rule `bank.loan-terms`, invoked through a game-owned service. BankAccount displays its result; `present`, `field`, `update`, `request`, notices and polling move to C++. These are the recovered displayed terms; applying interest/charges needs separate evidence. |
| `desktop.links`: the InterNIC `458.615.48.651` deletion guard | Planned game rule `world.link-policy` supplies semantic removal permission. Links keeps matching, filtering, scrolling, display cycling and player intent; C++ performs validated removal. Do not bury this special game identity in a generic UI widget. |

The mixed boundaries are grounded in [bank-account evidence](evidence/bank-account.md)
and [Links evidence](evidence/links-filter.md). Their new signatures and provider
contracts are planned, not available APIs. Basic sums/clamps, memory-block diagram
conversion, rating-label lookup and software browsing metadata adapters remain
C++ read-model/presentation mechanisms. Future gameplay progression, task behavior
or catalog semantics need their own recovered rules rather than reuse of a view.

## Compatibility and migration constraints

- L0 changed no runtime and retained base 0.58.0/runtime v58 at that checkpoint.
  L1/L2 subsequently retire the UX replacement examples/APIs. No new UX Lua
  behavior or presentation host should be introduced.
- Each removal updates the manifest, required features, runtime contract,
  provider resolution, examples, install rules, CLI/docs and affected tests in
  the same slice. Preserve one active implementation. Port useful timing,
  cancellation, locale and ownership checks to the C++ controller; replace UX
  customization demos with game-rule replacements as the latter land.
- Retiring a Lua API changes the canonical gameplay selection or runtime
  contract. Existing standalone saves reopen with the active rules when the
  saved state and its references are supported. Preserve the saved metadata
  and world. Use disposable copies in checks. See
  [Saves and compatibility](CONTENT_PACKS.md#saves-and-compatibility).
- Keep UI string IDs and translation-provider resolution when a behavior retires.
  C++ looks up its owned qualified UI IDs through catalogs instead of requiring
  the removed behavior's text authority. Game-produced narrative references
  retain their producer authority. Catalog-only changes stay gameplay-compatible.
- The final game fingerprint covers game providers/data/state schemas and their
  execution contract. UI-only timing/navigation changes then need no gameplay
  provider entry. Actual game/save semantics still require explicit versions.
- Keep historical evidence scoped to its revision. Re-run affected default,
  custom, localization, storage and installed checks after implementation changes.
  Prior v58 runtime results do not accept the corrected architecture.

## Required gameplay acceptance

The user's required end-to-end condition is:

> A custom Lua pack changes a recurring gameplay rule, its consequences survive
> save/reload deterministically, and the existing C++ UI displays those
> consequences without modification.

This is not met by replacing help, navigation, audio, a clock increment alone,
or one-time initialization. Prove it with a real native-backed recurring rule:

1. Recover its trigger, schedule, inputs, mutations, numeric/RNG semantics,
   ordering and failures in Ghidra. Select a bounded supported use case from the
   evidence. L3 selects native-backed loan interest; its
   [recovery](evidence/loan-interest.md) and
   [restart/UI acceptance](evidence/recurring-interest.md) are complete locally.
   Gateway rent remains outside that proof.
2. Implement its required C++ dispatch, validated operations and persisted
   scheduling/rule state. Use session time/RNG and stable order. Define pending
   work, cursor/deadline, schema/version and load-validation semantics; a restored
   session must neither repeat a completed effect nor lose the next one.
3. If the use case requires provider-owned state, implement bounded schema-aware
   export/import before accepting it. The current record layer rejects every
   non-null required provider schema. Lua locals and a VM heap are not saved.
   Use canonical game state where it is the actual owner; do not force an empty
   schema or transient counter merely to avoid the needed persistence contract.
4. Check the default rule against native evidence. Load a custom pack through
   the same public selection/activation API, change that recurring rule and
   demonstrate a distinct persisted game consequence in the existing UI.
5. Compare uninterrupted execution with save/restart execution across multiple
   due boundaries using controlled time/seed. Match game state, RNG, schedule,
   provider state and event order. Check incompatible/missing state, failed
   publication/provider errors and catalog-only changes without default fallback.

Full mission/task simulation remains separate development. This bounded gameplay
acceptance is now required in addition to the original source migration and
platform gates. It must not be inferred from the historical 43 replacement APIs
or a successful C++ UI migration. L3 now supplies that bounded proof; it does
not close the remaining L4 or platform gates.

## Next slice

L4a's [current inventory](runtime-inventory.md) is complete locally. Continue
L4b/M14b5 installed localization acceptance. The sequence below records earlier
implementation checkpoints; later entries supersede their pending-work claims.

L2a/L2b, T2b progression and T3a1/T3a2 numeric/CPU policy are complete locally.
T3a3a registry/session dispatch, T3b1 replay, CPU controls and view recreation are
complete locally. Chapters one and two have automated acceptance. T12a1b adds
selected missions.board data/visibility around canonical body-8 world state;
its C++ page/session permission binding and Help are complete locally. T12a3b2 adds
gateway.catalogue as the seventeenth game-data/policy provider. Lua owns source
availability/order, localized content mappings and trade-in quotes; C++ owns
resource snapshots, usable/reference/output integrity and the authenticated C++
catalogue view. Its seventeen UI keys, input, reveal, scrolling and measured
localization add no Lua UX surface. Five read/declaration hosts add no UX
navigation, timer or presentation host. One-time board data and stateless price queries do not satisfy L3 recurring
gameplay, which remains required and queued. See
[the plan](../PLAN.md#lua-ownership-correction).

L3b1 now adds bank.loan-interest as the eighteenth game provider. Lua owns charge
eligibility/calculation, notice keys and the successor; C++ owns validation and
returned recipe values. The rule reuses selected bank.loan-terms rather than
copying its thresholds. No presentation host or required provider schema is added.
Candidates alone do not meet recurring acceptance: canonical schedule storage,
shared-world publication and multiple-boundary default/custom save/restart/UI
proof remain required. L3b2 now persists a canonical deadline in body 9 and uses
host-free selected initialize(now) only for missing new/legacy state. Lua owns
the seed phase; C++ owns validation, read-only decoding and staged opening.
Known overdue/custom deadlines survive without module execution. No provider
counter or saved Lua heap is added. L3b3b now publishes loan, inbox and deadline
through shared-world/C++ preflight, with retained terms/interest ownership.
See [the API](CONTENT_PACKS.md#l3b1-loan-interest-candidates).

## L3 recurring acceptance

L3c supplies [the required bounded proof](evidence/recurring-interest.md) for the
native-backed loan-interest rule and the public five-credit-cap replacement.
The same clock, dispatch, activation, storage and UI APIs serve both. Four due
boundaries compare complete encoded records with matched saves and fresh session/
VM restores before and after each effect. Separate OS processes match uninterrupted
snapshots at two further boundaries. Catalog-only contributions preserve gameplay
identity and saved facts. Existing Desktop bank/account/mail controls display the
retained loan, live next charge and localized notice through another restore.
Missing content, unsupported/malformed state, selected errors and publication
rollback are covered by the current acceptance/companion checks without fallback.

The rule's actual persistent owners are canonical loan and pending deadline; no
empty schema, private Lua counter or saved VM heap substitutes for state. This
closes L3 locally for one supported account. It does not satisfy L4's current
inventory or native runtime, physical/listening, localization and platform gates.
Keep the original migration and tutorial plans until their own acceptance passes.
