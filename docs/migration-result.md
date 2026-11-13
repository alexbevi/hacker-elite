# Migration result and acceptance record

M14a inventory, 2026-11-06, originally audited at runtime commit `40f7a03`,
updated by M10d6. The source-supported notification arrival cue is now implemented.
Required local runtime acceptance remains open. Keep PLAN/PROGRESS until those
checks and the retirement slice are complete.

The [local-only development decision](../ARCHITECTURE.md#development-verification)
supersedes older platform gates in this record. Native macOS checks are sufficient
during development. Do not run Windows/Linux tests, provision test hosts or trigger
hosted CI unless explicitly requested. Missing other-platform/architecture results
do not block development, tutorial/migration acceptance or plan retirement.

L0 adopts the [Lua/C++ ownership correction](script-boundary.md). Lua owns game
rules/data and gameplay updates; C++ owns UI/UX flow and mechanisms. The current
v123 runtime declares eighteen game rules/data providers and no mixed/UI providers.
L3c independently [proves recurring default/custom interest](evidence/recurring-interest.md)
through session/process restarts and existing bank/mail UI. L4a now records the
[current providers, hosts, state, examples and catalogs](runtime-inventory.md).
L4b4a..f now check installed Linux localized onboarding/Desktop, both default
tutorial asset layouts and selected custom mail through fresh login. The
[custom result](evidence/installed-custom-gameplay.md) retains 925 credits,
Novice rank and authored mail through the unchanged C++ UI and storage path.
The [current ledger](tutorial-acceptance.md) retains Cocoa/input/IME, listening,
and the original missing-row report. Other-platform execution is deferred. L4/M14
retain their required local checks.
L1–L4 in [the plan](../PLAN.md#lua-ownership-correction) must complete before migration acceptance/retirement. Full mission simulation
remains separate development.

The source baseline is the working-tree inventory captured at
156591e135ce2a5c840f91b4398f46c16b8bbb80, including pending mail files. The
read-only comparison checkout is clean at
46fdbe85a9bbc90b83353c87a1a1f95ba7aea50e. [The original inventory](source-manifest.json)
contains 102 engine paths, 45 test paths and six guidance/notice paths. It
remains fixed; [this audit's comparison](source-revisions/2026-11-06-migration-audit.json)
records inspected routing/audio inputs and three post-baseline mission files.
Source-code existence and earlier ScummVM results do not prove standalone parity.

The current base is 0.124.0, runtime contract org.hackerelite.lua-5.5.1.v123.
Its resolved gameplay SHA-256 is
`0e54ea5804bab651882b16fc48d32f77250f4d9a10504e1134d25bc835d56de6`.
The [manifest](../packs/org.hackerelite.base/manifest.json),
[pack guide](CONTENT_PACKS.md) and [native evidence](../UPLINK-ARCHITECTURE.md)
remain authoritative for individual contracts. The chronological paragraphs
below retain the pending-work limits of their named slices; consult the current
inventory before treating one as an active limitation. Provenance versions record
when a slice landed; they are not current replacement dependency constraints.

T2b adds the headless selected chapter-1 tutorial rule, beyond the source's
unavailable boundary. It checks default/custom outcomes and transient restore;
live scheduling/daemon launch remain T3a/T3b. It does not complete L3 or M14.

T3a2 adds selected Lua CPU cadence, budget, allocation and work policy with
bounded binary80 operations. Default/custom headless checks and installed
content pass locally; actual task ownership/dispatch remain T3a3. v96 saves
reject unchanged. This also does not satisfy the recurring-gameplay/restart gate.

T3a3a supplies actual session-owned Tutorial tasks and ordered headless dispatch
through the selected CPU policy. Save preserves live tasks; successful restore,
reset/logoff and destruction retire them. Default/custom dispatch and previous
v97 save compatibility pass locally without changing the eight scripts, bindings,
base/runtime identity or saved formats. Desktop wiring/CPU controls and visible
daemon remain T3a3b/T3b; the persistent recurring-rule gate remains open.

T6a adds the native-backed Internal Services UserID/menu route. C++ owns
presentation, field/connection lifetime and checked grant publication. Selected
Lua owns authentication and operation eligibility. Default/custom rules and
catalog-only translations use that same route. The initialized agent account
subset is supported; logs, general/admin record banks, trace and destination
pages remain separate work. This does not close L3 or platform acceptance.

T6b shares the C++ owner as RemoteComputerPage for the test-machine welcome,
UserID and three-option menu. Selected Lua owns its fixed initialized account
and operation permissions. Base 0.101.0/runtime v101 add three operation names
without saved fields or a new provider. Tracing, login logs, mutable accounts
and successful remote file/log/console operations remain pending.

T8a3a supplies native quote parsing, parsed-key replacement and multiple codes per
host, shared with UserID prefill. Body version 5 records the expanded validity;
versions 1–4 retain their validation and convert without inspection writes.
Base/runtime v106 record expanded initialization output validity without new Lua
hosts or providers. Task/target/progress/RNG/discovery publication remains T8a3b.
See [the code-bank evidence](evidence/access-codes.md).

T7a2 replaces the gateway software list with a sparse FileBank and owned draft
copies. Selected Lua declares full initial metadata/categories; C++ owns storage,
placement and the existing views. Record body version 2 preserves table holes,
slot mappings and IDs; version 1 converts without writes or reinitialization.
[Evidence](evidence/file-banks.md) separates native behavior, missing-field
conversion and the persisted-draft extension. Remote banks and file tools remain
upcoming tutorial work. Neither this state model nor one-time initialization
satisfies the recurring-gameplay/save/restart acceptance gate.

T7a3 adds persisted remote banks and selected initialize_files definitions. A
one-time candidate upgrade preserves older worlds, existing empty/deleted banks
and unrelated state without rerunning initialization/delivery or consuming RNG.
Record version 3 reads versions 1/2. Missing hosts in older custom worlds stay
absent. The file server, purchases and live tools remain future tutorial work;
L3 recurring-gameplay and original platform/physical acceptance remain open.

T7b2 adds selected software.market with the full native catalogue and purchase
rule. GameSession stages file/HUD, debit and immutable saved-log effects together
under current authorization and unchanged account/gateway state. Body version 4
reads versions 1/2/3 with empty legacy logs. Default/custom purchases and restart
are checked through T7b3's authenticated C++ market, with Memory/Finance refresh
and selected catalogue labels in Software. C++ preflights purchase feedback before
state publication; failed preparation keeps the old page and world intact.
Multi-account/current-account debits, overdraft fines and mutable/original log tools are queued. This stateless purchase does not establish recurring L3
gameplay, physical UI/audio or complete tutorial acceptance.

## Source families and standalone owners

T10b4b's [raw sender preparation](evidence/mission-mail.md#t10b4b-raw-sender-facts-and-reply-routing)
extends selected session.initialize data with a host-free query. New/older worlds
fill only missing initializer-owned facts without writes or regeneration; known
saved senders survive provider changes. C++ Reply uses the raw identity while
displayed From stays localizable. Unknown facts retain the reader/draft and show
failure feedback. This does not enable Send or close tutorial/L3 acceptance.

T10b4c2 now connects actual composer Send through the checked admission backend
and C++ notification/UI preflight. Default/custom, rejected submissions, copied
Data, failed-provider/late rollback, explicit retry and saved localized restart
are checked through installed-content frontend drivers. The original migration
gates and L3 remain open; these checks do not establish physical/native or other
platform acceptance. See [the evidence](evidence/mission-mail.md#t10b4c2-composer-send).

Source filenames below are relative to engines/uplink. Integration-only detection,
plugin, Engine/OSystem and module.mk code is replaced by the application/build,
not imported as a ScummVM compatibility layer. The table records each source
family's migration boundary. Later tutorial/L3 mechanics are indexed above and
in the current registry; baseline exclusions do not describe the full runtime.

| Source contract | Standalone owner and evidence | Boundary |
| --- | --- | --- |
| uplink.*, menu_controller.*, main_menu.*, interfaces/main_menu.* | [Application loop](../src/app/main.cpp), [Frontend](../src/app/frontend.cpp), [startup evidence](evidence/startup-routing.md) | SDL events, checked transitions, preference transport and installed paths. Source launcher integration is excluded. |
| resources.*, gateway_defs.*, tiff.*, image.* | [Resources](../src/resources/resources.cpp), [TIFF](../src/resources/tiff.cpp), [mount evidence](evidence/resource-mounts.md) | Explicit retail variants, ordered/loose precedence, owned bytes, supported image formats. |
| fonts.*, text.*, theme.* | [Fonts](../src/ui/font.cpp), [text layout](../src/ui/text_paragraph.cpp), [theme](../src/ui/theme.cpp), [text evidence](evidence/text-rendering.md) | Native-informed metrics and reference layout, shaped Unicode extension and explicit fallback fonts. Full raster/language parity is unverified. |
| button*, animation_manager.cpp, cursor.* | [Controls](../src/ui/button_manager.cpp), [caption reveal](../src/ui/caption_reveal.cpp), [pointer evidence](evidence/login-pointer.md) | Scoped registrations, release-position dispatch, input ownership and callback teardown. SDL cursor composition lives in main.cpp. |
| interfaces/interface.*, message_box.*, scroll_bar.*, scroll_text.*, phone_dialler.* | [Dialogs](../src/ui/message_box.cpp), [scroll text](../src/ui/scroll_text.cpp), [dialler view](../src/ui/phone_dialler.cpp), [scroll evidence](evidence/scroll-bar.md) | Shared rendering/input/lifetime mechanisms. Selected flows own content, pacing, digit choices and outcomes. |
| interfaces/login.*, interfaces/session_error.*, profiles.* | [Login owner](../src/app/login_screen.cpp), [profile storage](../src/profiles/profile_directory.cpp), [retirement](evidence/profile-retirement.md) | Roster, registration validation, checked storage and failure/retry. Native saves reject unchanged. Preparation errors retain explicit retry/Return; pixel-identical source error panels are not claimed. |
| first_time_loading, public_server, registration, nearest_gateway, gateway_connection, gateway_boot interfaces | Selected onboarding/session rules in the registry below; [restart audit](evidence/onboarding-session-audit.md) | Supported first-time sequence, checkpoints, boot and no-double-initialization restore. Earlier evidence documents its revision, not today's whole runtime. |
| game_date.*, game_session.*, session_save.cpp | [GameSession](../src/game/game_session.cpp), [state](../src/game/session_state.cpp), [records](../src/game/session_record.cpp), [storage](evidence/session-storage.md) | Portable engine-created records, selected initialization/clock/autosave, validated publication. No native save converter or full simulation. |
| audio.*, ScummVM mixer/WAV/UniversalTracker services | [Audio device](../src/audio/audio_output.cpp), [decoder evidence](evidence/un05-decoder.md), [playback](evidence/audio-output.md) | MikMod UN05/WAV decoding, SDL voice ownership and selected cues/music. Physical/audible acceptance remains open. |
| desktop.*, hud, gateway, remote, world_map, world_map_layout and links interfaces | [Desktop](../src/app/desktop.cpp), [map view](../src/ui/world_map_viewport.cpp), [route model](../src/ui/map_route.cpp), [connection evidence](evidence/desktop-connection.md) | Prepared remote/local/map owners, supported connections and route/filter state. Unsupported destinations stay explicit. |
| finance, hardware, gateway_layout, memory, status and software interfaces | Selected desktop inspection rules below; [launcher evidence](evidence/software-launcher.md) | Read-only source behavior. No purchases, bank mutations or software tasks. |
| Pending-at-baseline email interfaces and text helpers | [Reader](../src/ui/mail_reader.cpp), [composer](../src/ui/mail_composer.cpp), [shared picker](../src/ui/mail_picker.cpp), [file evidence](evidence/mail-files.md) | Reader/delete/reply, committed drafts, contact/file metadata selection. No sending or Data transfer. |

## Selected behavior registry

The L0 [ownership classification](script-boundary.md#ownership-history) recorded
four game rules/data providers, 37 C++ controllers/services and two mixed cases.
L1/L2 retire or split all of its UI/mixed providers. This registry lists the 18
active game providers at `8fb1244`; retired UI owners remain in the chronological
evidence below. The [current inventory](runtime-inventory.md) adds exports, host
capabilities, saved-state lifetimes and examples.

All IDs here have prefix org.hackerelite.base:. There are eighteen declared rules
and eighteen Lua files. Each listed host calls ContentSet::activate for the target;
that method resolves the selected provider. There is no direct default-script load in
these consumers. All current state_schema values are null. Lua locals hold
transient flow state, not a persistent mission VM. The mission-board initializer
has a short candidate lifetime; GameSession retains its live visibility owner
for the authenticated C++ board. The bank is canonical saved world state.

The contract column identifies existing focused checks and recovery records.
Some drivers cover several exports or rules. Their custom-provider cases prove
replacement behavior separately from default/native comparisons. A test name or
a successful synthetic run does not establish native executable parity.

| Behavior and Lua source | C++ host owner | Focused contract and recovery |
| --- | --- | --- |
| [session.start-date](../packs/org.hackerelite.base/scripts/session_start_date.lua) | [session_start_date.cpp](../src/game/session_start_date.cpp) | [session-start-date-probe](../tests/session_start_date.py), [evidence](evidence/session-start-date.md) |
| [world.gateway-locations](../packs/org.hackerelite.base/scripts/gateway_locations.lua) | [gateway_locations.cpp](../src/game/gateway_locations.cpp) | [session-creation-probe](../tests/session_creation.py), [evidence](evidence/session-creation.md) |
| [session.initialize](../packs/org.hackerelite.base/scripts/session_initialize.lua) | [session_creation.cpp](../src/game/session_creation.cpp), [missing-file preparation](../src/game/session_files.cpp) and raw identity queries | [session-creation-probe](../tests/session_creation.py), [evidence](evidence/session-creation.md) |
| [bank.loan-interest](../packs/org.hackerelite.base/scripts/bank_loan_interest.lua) | [bank_loan_interest.cpp](../src/game/bank_loan_interest.cpp), candidate/seed preparation and [shared world publication](../src/game/session_security.cpp) | [bank-loan-interest-contract](../tests/bank_loan_interest.py), [session-interest-contract](../tests/session_interest.py), [recurring-interest-contract](../tests/recurring_interest.py), [evidence](evidence/loan-interest.md) |
| [session.clock](../packs/org.hackerelite.base/scripts/session_clock.lua) | [session_clock.cpp](../src/game/session_clock.cpp) | [session-clock-contract](../tests/session_clock.py), [evidence](evidence/session-clock.md) |
| [world.link-policy](../packs/org.hackerelite.base/scripts/world_link_policy.lua) | [world_link_policy.cpp](../src/game/world_link_policy.cpp), GameSession | [links-contract](../tests/links.py), [evidence](evidence/world-link-policy.md) |
| [world.authentication](../packs/org.hackerelite.base/scripts/world_authentication.lua) | [world_authentication.cpp](../src/game/world_authentication.cpp), GameSession | [world-authentication-contract](../tests/world_authentication.py), [evidence](evidence/internal-services-entry.md#session-owned-authentication) |
| [tutorial.progression](../packs/org.hackerelite.base/scripts/tutorial.lua) | [tutorial_progression.cpp](../src/game/tutorial_progression.cpp), independent GameSession task context | [tutorial-progression-contract](../tests/tutorial_progression.py), [registry/session dispatch](../tests/task_registry.py), [evidence](evidence/task-registry.md) |
| [tasks.password-breaker](../packs/org.hackerelite.base/scripts/password_breaker.lua) | [password_breaker.cpp](../src/game/password_breaker.cpp), candidate evaluation, session-owned task and C++ [window](../src/ui/password_breaker_window.cpp) | [password-breaker-contract](../tests/password_breaker.py), [evidence](evidence/password-breaker.md) |
| [tasks.cpu-policy](../packs/org.hackerelite.base/scripts/task_cpu_policy.lua) | [task_cpu_policy.cpp](../src/game/task_cpu_policy.cpp), consumed by session-owned TaskRegistry | [task-cpu-policy-contract](../tests/task_cpu_policy.py), [registry/session dispatch](../tests/task_registry.py), [evidence](evidence/task-registry.md) |
| [bank.loan-terms](../packs/org.hackerelite.base/scripts/bank_loan_terms.lua) | [bank_loan_terms.cpp](../src/game/bank_loan_terms.cpp), GameSession | [bank-account-contract](../tests/bank_account.py), [evidence](evidence/bank-loan-terms.md) |
| [world.security](../packs/org.hackerelite.base/scripts/world_security.lua) | [world_security.cpp](../src/game/world_security.cpp), GameSession | [world-security-contract](../tests/world_security.py), [evidence](evidence/connection-tracing.md) |
| [tasks.file-copier](../packs/org.hackerelite.base/scripts/file_copier.lua) | [file_copier.cpp](../src/game/file_copier.cpp), session-owned task | [file-copier-contract](../tests/file_copier.py), [evidence](evidence/file-copier.md) |
| [missions.file-copy](../packs/org.hackerelite.base/scripts/file_mission.lua) | [file_mission.cpp](../src/game/file_mission.cpp), selected query used by checked Send and prepared-world dispatch | [file-mission-contract](../tests/file_mission.py), [desktop-world-contract](../tests/desktop_world.py), [evidence](evidence/mission-mail.md) |
| [world.mail](../packs/org.hackerelite.base/scripts/world_mail.lua) | [mail_rule.cpp](../src/game/mail_rule.cpp), [session_mail.cpp](../src/game/session_mail.cpp) and [Desktop](../src/app/desktop.cpp), checked admission/publication and UI preflight | [world-mail-contract](../tests/world_mail.py), [session-mail-contract](../tests/session_mail.py), [desktop-world-contract](../tests/desktop_world.py), [evidence](evidence/mission-mail.md#t10b4c2-composer-send) |
| [missions.board](../packs/org.hackerelite.base/scripts/mission_board.lua) | [mission_board.cpp](../src/game/mission_board.cpp), selected missing-state preparation and GameSession-owned visibility; [MissionBoardPage](../src/app/mission_board_page.cpp) | [mission-board-contract](../tests/mission_board.py), [mission-board-page-contract](../tests/mission_board_page.py), [evidence](evidence/mission-board.md#t12a1c-authenticated-cpp-page) |
| [software.market](../packs/org.hackerelite.base/scripts/software_market.lua) | [software_market.cpp](../src/game/software_market.cpp), GameSession-owned catalogue/purchase rule and [SoftwareMarketPage](../src/app/software_market_page.cpp) | [software-market-contract](../tests/software_market.py), [software-market-page-contract](../tests/software_market_page.py), [evidence](evidence/software-market.md) |
| [gateway.catalogue](../packs/org.hackerelite.base/scripts/gateway_catalogue.lua) | [gateway_catalogue.cpp](../src/game/gateway_catalogue.cpp), frozen resource snapshot, selected declarations/quotes and reference integrity; [C++ view](../src/app/gateway_catalogue_page.cpp) consumes this read-only data | [gateway-catalogue-contract](../tests/gateway_catalogue.py), [page contract](../tests/gateway_catalogue_page.py), [evidence](evidence/gateway-catalogue.md#t12a3b2-selected-catalogue-and-quotes) |

Desktop navigation additionally uses the [connection](../tests/desktop_connection.py),
[quick-link](../tests/desktop_quick_link.py), [bank](../tests/bank.py),
[map handoff](../tests/map_handoff.py) and [mail](../tests/mail_composer.py) drivers.
Notification cues additionally use [notification-sounds-contract](../tests/notification_sounds.cpp)
and [recovery](evidence/notification-sounds.md), including Frontend publication,
retry, restoration and dummy-device PCM. Legacy component harnesses explicitly
consume checked startup cues before inspecting other pane/map/dialler commands.
Composer coverage includes [editing/reply](../tests/mail_composer.cpp) and
[address selection](../tests/mail_address_book.cpp), alongside file selection.
The [provider resolver](../src/content/content_set.cpp) and
[restricted VM](../src/scripts/detail/context.c) have independent conflict,
typed-result, resource-budget and cancellation checks.

## C++ responsibilities

These are current representation, integrity or device boundaries. Future gameplay
rules must use the same selected-provider path, without another active default.

| C++ responsibility | Reason and check |
| --- | --- |
| Archive precedence, legacy decoding, bitmap/font layout, clipping, hit tests and motion interpolation | Mechanisms over explicit resources, prepared text and controls. Geometry does not decide mission outcomes. See Resources, UI and layout targets in CMakeLists.txt. |
| Thirty-day calendar, portable RNG, UI ticks and state field/range/reference validation | Representation and deterministic services. Selected start-date/initialization/clock rules choose values, draws and steps. Full native RNG/world/event scheduling is not implemented. |
| Profile filenames, checkpoint/session wire formats, identity checks, two-slot writes and publication | Storage and integrity. Scripts request validated operations and cannot rewrite a model or identity. Storage is single-writer; no cross-process locking or power-loss guarantee is claimed. |
| Supported destination kinds, borrowed-owner lifetimes, staged effects and error notices | C++ owns navigation and presentation. Selected Lua supplies gameplay permissions/outcomes; C++ rejects unsupported/stale operations and presents catalog-owned feedback. |
| SDL audio lifetime, gain validation, cache/voice ownership and fixed device configuration | C++ owns UI music/cues and presentation timing. User gain settings feed the validated mechanism; game rules add no audio host. |
| Native file placement/size/version metadata | The original source model lacked sparse indices and copied Data. T7a/T9 add [FileBank](../src/game/file_bank.h) holes, metadata, placement and owned copies; [native/source mapping](evidence/file-banks.md) retains their limits. |

## String inventory and exceptions

The [current catalog inventory](runtime-inventory.md#examples-text-and-provenance)
records 1,128 English and 949 pseudo-locale entries at this checkpoint. The
600/419-entry table below is the historical M14a snapshot. Its original literal
audit does not cover later tutorial, Help, catalogue, mail or interest additions;
those have separate linked evidence and provenance.

### M14a catalog snapshot

The base [English catalog](../packs/org.hackerelite.base/locales/en.json) contains
600 messages: 539 plain and 61 typed ICU MessageFormat 1 entries. Every message
has a semantic ID/context. There are 419 entries in
[en-xa](../packs/org.hackerelite.base/locales/en-xa.json): 388 plain and 31 formatted.
The remaining 181 IDs use English fallback, including 30 formatted entries.
Prefix counts below partition all English IDs exactly once. Values are snapshot
counts, not translated-language or visual-fit claims.

| ID prefix | English IDs | en-xa entries |
| --- | --- | --- |
| boot | 36 | 0 |
| calendar | 14 | 14 |
| desktop.bank | 32 | 32 |
| desktop.clock | 1 | 1 |
| desktop.compose | 29 | 0 |
| desktop.destination | 2 | 2 |
| desktop.finance | 13 | 13 |
| desktop.gateway | 15 | 15 |
| desktop.hardware | 14 | 0 |
| desktop.logoff | 1 | 1 |
| desktop.mail | 25 | 0 |
| desktop.memory | 10 | 0 |
| desktop.mission | 23 | 23 |
| desktop.public | 2 | 2 |
| desktop.software | 23 | 0 |
| desktop.status | 35 | 0 |
| desktop.unavailable | 2 | 2 |
| gateway | 40 | 31 |
| hud | 25 | 25 |
| links | 14 | 14 |
| login | 22 | 22 |
| map | 25 | 25 |
| onboarding | 4 | 4 |
| preferences | 2 | 2 |
| public-server | 16 | 16 |
| registration | 25 | 25 |
| remote.internal | 34 | 34 |
| remote.test | 12 | 12 |
| session | 30 | 30 |
| tutorial | 48 | 48 |
| ui | 26 | 26 |

[Pack provenance](../packs/org.hackerelite.base/provenance),
[login literal inventory](evidence/login-strings.json) and the registry's evidence
records distinguish recovered wording, source adapters and authored failure text.
The native login inventory covers its bounded subset; it does not independently
verify every later catalog literal against executable bytes. Formatting all 600
entries does not prove every displayed field selects the correct ID or fits.

Display text comes from catalogs or authorized saved CatalogText values. Raw user
input, draft text, contact/mailbox identities, host addresses, access codes,
resource paths, software/data titles and retail gateway names remain values.
Catalog framing does not rename those identities. Saved authored display text
retains its producer/ID/arguments; editable drafts do not retranslate on locale
changes. Catalog-only changes do not alter the resolved gameplay digest.

The inspected C++ display-literal assignments are single-space placeholders in
loading_scene.cpp, tooltip.cpp, gateway_layout.cpp and nearest_gateway.cpp.
Additional deliberate exceptions are the product/window name Hacker Elite and
the fixed native reference footer 1.55 in catalog_login.cpp. CLI usage, developer
previews and stderr/exception diagnostics are developer-facing English. These
exceptions are not permission to add English gameplay captions to C++. Retail
image pixels remain external resources; catalog translation does not replace artwork.

Reference English uses the documented native-informed layout. Localized paths
use ICU/HarfBuzz/FreeType and explicit fallback fonts. Authored font fixtures use
rectangular glyphs and prove mechanics, not readability. The suite covers
non-ASCII/grapheme input, bidi/shaping and pseudo expansion/wrapping/reveal in
focused fixtures. It does not prove full Arabic/Hebrew/CJK usability, OS-level
IME behavior, every translated pane's fit or a complete non-English release.

## Acceptance status and scope

| Item | Evidence and required next action |
| --- | --- |
| Lua/gameplay ownership | L1/L2 retire or split mixed/UI providers. L3 now supplies native-backed recurring interest with canonical scheduling, custom replacement and session/process restart/UI acceptance. [Recurring evidence](evidence/recurring-interest.md) records the bounded result; L4a audits the current inventory; L4b and remaining acceptance stay open. |
| Notification arrival cues, implemented locally | M10d6 recovers the missing-control branches and adds selected arrive requests, staged row/cue publication and shared playback. Boot-save failure retains prepared requests for retry; retained/rebound/reflowing controls stay silent. Fresh restored controls request cues again. [Evidence](evidence/notification-sounds.md) records cache/error adapters and checks. Physical/audible acceptance remains open. |
| Native file identities and attachments | Native file-array order differs from source slot order. Source metadata clears a missing title, while native retains a copied attachment. [M13c2 evidence](evidence/mail-files.md) records both. T7a/T9 add sparse file banks, owned Data and copy/placement; T10 adds Send and mission processing beyond the baseline. See [file banks](evidence/file-banks.md) and [mail](evidence/mission-mail.md). Full native model parity remains unverified. |
| Native mail code order | L1d12 verifies that paired BTree key/value arrays use root/left/right traversal. The source/standalone byte sort remains an adapter. Recover message tree topology/insertion and persistence semantics before claiming native code display order. [Evidence](evidence/cpp-mail-reader.md) records the helper addresses. |
| Post-baseline mission detail | Current reference files interfaces/mission.cpp/.h and test/engines/uplink/mission.h are tracked but absent from both baseline HEAD and its captured pending inventory. They have not been adopted. The newer Desktop::showMission does not expand this migration silently. Source revision records identify these separately. The tutorial plan independently adds C++ Mission detail/reply and selected file-mission rewards. General mission generation/acceptance/abandonment remains unsupported. |
| Full game and authoring APIs | Tutorial/software task execution, full world/next-event simulation, mission evaluation and mail dispatch are outside the supported source baseline. The tutorial adds selected task/security/copy/mail mechanics and rewards; L3 adds recurring interest and restart/UI proof. Packs replace exposed game rules and text. General mission generation and provider-owned persistent state remain unsupported. Directory packs are implemented; pack ZIPs, online distribution and hot reload are deferred. |
| Native visual/audio comparison | [M14b2](evidence/retail-login.md) runs native Linux 1.55 and installed retail login/help/Exit. Settled English RGB matches outside the two fields, whose green level differs by one under the existing packing adapter. Both datasets also run in English/en-xa on X11/software and Cocoa/Metal. [M14b3](evidence/retail-onboarding.md) covers installed default onboarding/Links/restore for both datasets on Linux only. Native full-flow, native macOS/Windows and physical/audible output remain open. |
| Development platform | [Current checks](evidence/current-platforms.md) record 177/177 local Dev contracts on Intel macOS at 0101351 and focused caption checks at 0559bcc. Historical Linux journeys/results remain evidence. [Cocoa observation](evidence/cocoa-input-readiness.md) works, but generated pointer delivery prevents its walkthrough. Use native macOS checks only; Windows/Linux, hosted jobs and other architectures are deferred unless explicitly requested and are not acceptance blockers. |
| Distribution and notices | [M14b6](evidence/installed-content-audit.md) verifies 224 macOS/202 Linux files, a fresh matching macOS install, notice/source bytes, fifteen example selections and loader dependencies. Only executables and ICU data are binary payloads; Git's eight synthetic fonts are not installed. Retail assets/saves are excluded. Further other-platform checks are deferred. Publication/provenance decisions and release packaging remain separate; no build is published. |
| Retirement | L3 and L4a inventory are verified locally. Complete the required local L4b/runtime checks and durable handoff, then remove PLAN/PROGRESS with their instruction/skill dependencies in a final slice. Missing other-platform or hosted results do not block retirement. |

## M14a verification at v57

At runtime commit 40f7a03, this audit ran on x86_64 macOS 26.7.1 with AppleClang
21.0.0. CMake/CTest commands use `uv run --no-project --with cmake==3.28.4`.

- `ctest --preset release --parallel 2 --output-on-failure` passes **138/138**.
  The configured tests and their actual fixture/driver inputs were inspected,
  including default and explicit custom-provider checks. This is the full local
  Release suite, not other-platform execution or native playthrough.
- Catalog probes format every English ID in en and en-xa with synthetic typed
  arguments, **972/972** calls. Provider, locale, fallback and context are checked;
  plain text is compared with the selected entry. String/integer/number samples
  exercise all 53 default formatted templates. This does not enumerate every
  plural/number value or verify each template's native provenance.
- The existing M13c2 install at `/tmp/hacker élite M13c2 install` matches all 18
  built executables and 105 source pack files. Its Cocoa/Metal --smoke-test passes
  from /tmp with dummy audio. Installed pack-probe reports the v57 digest recorded with that slice.
  otool -L shows only system library/framework paths for the application.
- M13c2 additionally recorded Debug 9/9 plus its final picker rerun, Release 11/11,
  fatal ASan/UBSan 5/5, installed base/custom contract drivers and unchanged rejection
  of actual v56 records. Those are scoped prior-slice results, not a full sanitizer
  rerun in this audit. v56 saves need their prior content/runtime; no converter exists.
- Documentation target/registry/count checks, baseline inventory/hash checks and
  source HEAD/status/consulted-file checks cover this documentation-only slice.
  No new gameplay behavior, dependency, runtime contract, saved schema or tests
  are introduced. The original checkout remains unchanged.

## M10d6 verification at v58

The new cue contract and seven source inputs are recorded in
[evidence](evidence/notification-sounds.md) and [provenance](../packs/org.hackerelite.base/provenance/notification-sounds.json).
English/pseudo catalogs and all 43 transient rule identities remain unchanged.
The new arrive export, sound host/capability and base source change the gameplay
digest above; v57 records need their prior runtime/content.

Debug and fatal ASan/UBSan pass the four notification/HUD/Desktop/gateway-sound
contracts. A full Release run passes 130 of 139 tests; nine earlier component
harnesses then receive a shared startup-cue check/consume helper and pass 9/9 on
rerun. All relevant failures are resolved. Production code is unchanged between
that full run and the harness rerun. This is combined coverage, not a claim of
139/139 from one invocation.

The M10d6 installation passes outside-checkout dummy/software and Cocoa/Metal
lifecycles, plus notification/HUD/gateway/Desktop contract drivers with installed
ICU/base. All 18 executables, 106 source pack files and three NOTICE copies match.
The actual installed v57 writer's record rejects unchanged under v58, preserving
all three profile files and nanosecond mtimes. Native audible/visual acceptance,
minimum-version/Apple-Silicon execution and actual Windows/Linux jobs stay open.
Exact commands and limits are in [PROGRESS](../PROGRESS.md).

## M14b1 Linux execution

[The execution record](evidence/linux-build.md) identifies the pinned Ubuntu image,
GCC 12.4/CMake 3.28.4 toolchain, Lua cache acquisition exception and actual commands.
The full Debug build passes; all 139 contracts pass as an unprivileged test user.
The workflow's complete installed-content Python block and disconnected
reconfiguration/no-op build also pass locally.
Installed X11/software help frames and dummy base/custom/pseudo login-exit runs
pass; a separate runtime container has no source or SDK. All 18 executables,
174 installed paths and 21 project/dependency notices match their expected inputs.
Installed Linux/macOS v58 writers produce identical seeded generation-1 records
and load each other's subsequent saves. No runtime, catalog or save-schema change.

GCC exposed a strict-C11 MikMod declaration failure and a missing Links-test
algorithm header; both are fixed. Linux setup now enables ALSA/PulseAudio drivers
instead of compiling only disk/dummy audio. Their physical playback remains
unchecked. These are local Linux results, not hosted CI, Wayland/GPU, retail/native
playthrough, IME or audible acceptance. Remaining M14 gates and PLAN/PROGRESS stay.

## M14b2 retail login execution

[The retail record](evidence/retail-login.md) identifies the exact native binary,
libraries, archives, fallback font and captured frames. The Linux native login
and Exit run succeeds with isolated data. Eight installed cases cover the two
dataset layouts in English/en-xa on Linux/X11/software and macOS/Cocoa/Metal;
state directories remain empty. All original input bytes/mtimes are preserved.
The settled English frame differs only at the documented packed-color fills.
This closes an initial-screen comparison, while full-flow and audible/platform
acceptance remain open. Runtime v58 and content identity stay fixed.

## M14b3 installed retail onboarding

[The onboarding record](evidence/retail-onboarding.md) checks default New User,
registration, London selection, connection, boot-complete Desktop, tutorial
decline and Links for both resource layouts on Linux/X11/software. Each new
application process restores without rewriting saved records. F12 exits all four
runs with status 0 and advances each restored generation once; the inspected
world fields match except for expected clock/generation/storage metadata.
The complete installed pack matches its checkout inputs. Original source and
retail bytes/mtimes remain unchanged. There is no new runtime or pack contract.

This closes the installed supported onboarding/Links/restoration path on Linux.
It does not close Cocoa full-flow, localized journeys, other Desktop consumers,
native full-flow, physical/audible, Windows/MSVC or hosted-CI acceptance. Keep
PLAN/PROGRESS until the remaining gates and retirement slice are complete.

## M14b4 installed retail Desktop

M14b4's [retail Desktop record](evidence/retail-desktop.md) accepts the named
reference-English navigation paths on Linux with both resource layouts:
inspection, map/routes, public/account connections, unavailable operations and
mail/reply/pickers/draft/deletion. Fresh restoration and logoff/login preserve the
draft and attachment. Independent records retain the remaining world state aside
from clock/storage and intentional saved-route/mail changes. No runtime or pack
contract changes. Localized/Cocoa full-flow and native/physical/audible/platform
gates remain open.

## L1a C++ login help

[The L1a record](evidence/cpp-login-help.md) moves startup help into C++
LoginHelp/CatalogLogin/CaptionReveal and preserves its catalog ID. The behavior,
Lua module and login-help-v1 host are retired; the example now contains only
translations. Reference-English timing, whole-grapheme rendering, cancellation,
failed preparation and translation-only gameplay identity have focused checks.

Base 0.59.0/runtime v59 version this API removal. Generation-4 session copies
created through the earlier installed Linux/macOS v58 UI load in their v58 runtime
and reject as gameplay-mismatch in v59 without changing bytes or mtimes. There
is no automatic conversion. Local Debug checks cover all 139 tests across the
full run and a successful four-test rerun after verified host sleep. Exact
commands, terminal results and platform scope are recorded in PROGRESS. This
does not close other UX migrations or recurring custom-gameplay acceptance.

## L1b1 C++ login Exit

[The Exit record](evidence/cpp-login-exit.md) maps both native controls to C++
LoginExit and retains cancellation/weak callback lifetime. Its Lua behavior,
hosts, reminder example and script-error branch are removed. Label/tooltip
catalog IDs remain. Frontend session save-before-exit is unchanged.

Base 0.60.0/runtime v60 version the removal and leave 41 behaviors/modules.
A retained installed v59 writer/reader creates and loads a generation-1 session;
v60 rejects it as gameplay-mismatch without changing bytes or mtimes. No
converter is supplied. PROGRESS records current checks and their platform scope;
this slice does not close remaining UX or recurring-gameplay acceptance.

## L1b2 C++ login navigation

[The navigation record](evidence/cpp-login-navigation.md) maps Proceed/Return,
New User and Options to C++ LoginActions. It preserves Name-only snapshots,
validation, pending-slot/callback lifetime and catalog feedback. Loading,
onboarding/music and selected game initialization retain their own consumers.
Three Lua behaviors/hosts and their interception fixtures are retired under
base 0.61.0/runtime v61, leaving 38 behaviors/modules. v60 saved identities reject
unchanged without conversion. PROGRESS records exact checks and platform scope;
other UX migrations and recurring-gameplay acceptance remain open.

## L1b3 C++ roster selection

[The roster record](evidence/cpp-login-roster.md) maps current-caption selection
and fixed masked PASSWORD filler to C++ LoginRoster. It preserves guarded fields,
row rendering/validation, refresh, cancellation and fixed catalog feedback. The
Lua behavior/hosts and custom roster example are retired under base 0.62.0/runtime
v62, leaving 37 behaviors/modules. v61 saved identities reject without changing
bytes/mtimes or converting state. PROGRESS records exact checks and platform
scope. Other UX migrations and recurring-gameplay acceptance remain open.

## L1b4 C++ agent retirement

[The retirement record](evidence/cpp-login-retirement.md) maps bounded prompt
membership, translated confirmation and close-before-full-current-Name retirement
to C++. The checked storage/refresh, error feedback and owned-dialog lifetime
contracts remain. Lua hosts and the dry-run example are retired under base
0.63.0/runtime v63, leaving 36 behaviors/modules. v62 identities reject without
modification or conversion. Catalog contributions translate text without
intercepting storage. PROGRESS records checks and remaining acceptance gates.

## L1b5 C++ load feedback and restore intent

[The load record](evidence/cpp-login-loading.md) maps typed read/compatibility
outcomes to catalogs or one compatible owned restore candidate. Frontend retains
checked destination publication, retry and saved-state preservation. The feedback
VM, show_message/request_restore and both capability tags are retired under base
0.64.0/runtime v64, leaving 35 behaviors/modules. v63 identities reject unchanged
without conversion. Catalog-only feedback remains gameplay-compatible. PROGRESS
records exact checks; native/platform and recurring-gameplay gates remain open.

## L1b6 C++ startup routing

[The startup record](evidence/cpp-startup-routing.md) maps saved-flag/roster choice
and first-time transitions to C++. Frontend retains post-publication checked
preferences, settings-only retry and screen/world ownership. The host-free startup
VM and capability are retired under base 0.65.0/runtime v65, leaving 34 behaviors/
modules. v64 identities reject unchanged without conversion; preferences v1 and
session/checkpoint wire formats stay fixed. Catalog IDs remain stable. PROGRESS
records checks; native/platform and recurring-gameplay acceptance remain open.

## L1c1 C++ public-server About

[The About record](evidence/cpp-public-server-about.md) maps fixed catalogs,
geometry, 2000-ms reveal and menu intent to C++ for onboarding and Desktop.
Shared controls take catalogs and claim dialogs only after successful opening;
menu/membership/bank callers only adapt that mechanism argument. Frontend/Desktop
retain checked preparation and owned-control teardown. The behavior/hosts retire
under base 0.66.0/runtime v66, leaving 33 behaviors/modules. v65 identities reject
unchanged without conversion. Catalog-only changes remain gameplay-compatible.
PROGRESS records checks and remaining acceptance gates.

## L1c2 C++ public-server menu

[The menu record](evidence/cpp-public-server-menu.md) maps fixed catalogs,
concurrent 500/1000-ms movement and About/Membership intents to C++. Onboarding
and Desktop retain shared images, view preparation, failed-destination rollback
and owned-control teardown. The behavior/hosts retire under base 0.67.0/runtime
v67, leaving 32 behaviors/modules. v66 identities reject unchanged without
conversion. Catalog-only changes remain gameplay-compatible. PROGRESS records
checks; platform/native and recurring-gameplay acceptance remain open.

## L1c3 C++ public-server membership

[The membership record](evidence/cpp-public-server-membership.md) maps fixed
catalogs, immediate presentation and Cancel/Continue intents to C++ for onboarding
and Desktop. Retained keyboard activation, shared controls/dialogs, cached menu
return and checked registration handoff keep their mechanisms. The behavior/hosts
retire under base 0.68.0/runtime v68, leaving 31 behaviors/modules. v67 identities
reject unchanged without conversion. Catalog-only changes remain compatible
with gameplay identity. PROGRESS records checks; platform/native and recurring-gameplay
acceptance remain open.

## L1c4 C++ registration

[The registration record](evidence/cpp-registration.md) maps fixed form/catalogs,
bounded native-order validation and owned draft acceptance to C++. Configured
input, read-only preflight, cancellation and Frontend's checked gateway handoff/
retry retain their mechanisms. The behavior/hosts retire under base 0.69.0/runtime
v69, leaving 30 modules. v68 identities reject unchanged without conversion;
catalog-only changes remain compatible. PROGRESS records checks; native/platform
and recurring-gameplay acceptance remain open.

## L1c5 C++ gateway selection

[The gateway record](evidence/cpp-gateway-selection.md) maps fixed catalogs,
markers, help reveal and selection intent to C++. Selected world coordinates
remain in Lua. Frontend retains preparation rollback and checked publication
before committing a choice. The obsolete UI behavior/hosts retire under base
0.70.0/runtime v70, leaving 29 modules. v69 identities reject unchanged without
conversion. Catalog-only changes remain compatible. PROGRESS records current
checks and the remaining native/platform and recurring-gameplay acceptance.

## L1c6 C++ gateway explanation

[The explanation record](evidence/cpp-gateway-explanation.md) maps fixed immediate
catalogs/server art and retained Done/Return to C++. Frontend retains the locked
map/checkpoint on preparation failure and the accepted explanation on connection
failure. The UI behavior/hosts retire under base 0.71.0/runtime v71, leaving
28 modules. v70 identities reject unchanged without conversion; catalog-only
changes remain compatible. PROGRESS records checks and remaining acceptance.

## L1c7 C++ gateway connection

[The connection record](evidence/cpp-gateway-connection.md) maps scene/digit/
caption/cue phases and completion intent to C++. Frontend retains checked
publication/retry and game initialization. The behavior/module and three feature
flags retire under base 0.72.0/runtime v72, leaving 27 modules. Initial loading
retains its separate legacy API. Prior identities reject unchanged; translations
retain current compatibility. PROGRESS records actual checks and remaining gates.

## L1c8 C++ initial loading

[The initial-loading record](evidence/cpp-initial-loading.md) maps the remaining
LoadingSequence path to C++. Its behavior/module and five feature flags retire
under base 0.73.0/runtime v73, leaving 26 modules. No LoadingSequence VM or
provider lookup remains. Translations preserve current identity; v72 sessions
reject unchanged. Frontend retains checked handoff and later world/session
owners. PROGRESS distinguishes executed checks from configured CI.

## L1c9 C++ gateway boot

[The boot record](evidence/cpp-gateway-boot.md) maps download/package/check/cue
phases to GatewayBoot, with first-frame text preflight and late-phase rollback.
Frontend retains saves and checked Desktop publication. The behavior/module and
two flags retire under base 0.74.0/runtime v74, leaving 25 modules. v73 sessions
reject unchanged; catalog-only contributions remain compatible. PROGRESS records
executed checks and open acceptance gates.

## L1d1 C++ Desktop header

[The header record](evidence/cpp-hud-header.md) maps speed/pause/resume and logoff
intent to HudHeader. Date/location/rendering and shared modal ownership remain;
clock/saves/audio keep their owners. The behavior/module/flag retire under base
0.75.0/runtime v75, leaving 24 modules. v74 sessions reject unchanged; catalog-only
contributions remain compatible. PROGRESS records actual checks and open gates.

## L1d2 C++ Desktop toolbar

[The toolbar record](evidence/cpp-hud-toolbar.md) maps fixed movement and pane/
software requests to HudToolbar. Catalogs, selected images and control ownership
remain; Desktop and pane rules retain their separate consumers. The behavior,
module and flag retire under base 0.76.0/runtime v76, leaving 23 modules. v75
sessions reject unchanged; catalog-only contributions remain compatible.
PROGRESS records actual checks and open gates.

## L1d3 C++ Desktop notifications

[The notification record](evidence/cpp-hud-notifications.md) maps fixed durations,
selected-icon toggle and quarter-gain arrival cues to HudNotifications. Catalogs,
identity/publication guards, refresh preflight and playback retain their owners.
The behavior/module/two flags retire under base 0.77.0/runtime v77, leaving 22
modules. v76 sessions reject unchanged; catalog-only changes remain compatible.
PROGRESS records actual checks and open gates.

## L1d4 C++ Desktop compact map

[The compact-map record](evidence/cpp-compact-map.md) maps fixed pacing and
expand/disconnect intents to CompactMap. Catalogs, geometry/drawing and route/
publication guards remain; Desktop retains mode and connection consumers. The
behavior/module/flag retire under base 0.78.0/runtime v78, leaving 21 modules.
v77 sessions reject unchanged; catalog-only changes remain compatible. PROGRESS
records actual checks and open gates.

## L1d5 C++ Desktop expanded map

[The expanded-map record](evidence/cpp-expanded-map.md) maps fixed presentation,
zoom, pacing, route edits/snapshots and connection intents to ExpandedMap. Existing
validation/publication, catalogs, rendering and Desktop consumers remain. Its
behavior/module and three flags retire under base 0.79.0/runtime v79, leaving 20
modules. v78 sessions reject unchanged; catalog-only changes remain compatible.
PROGRESS records actual checks and open gates.

## L1d6 C++ Desktop dialler

[The dialler record](evidence/cpp-desktop-dialler.md) maps fixed geometry, strict
pacing, digit scan/cues and completion to DesktopDialler. Shared presentation,
publication, pause/cancellation and Desktop connection consumers remain. Its
behavior/module/flag retire under base 0.80.0/runtime v80, leaving 19 modules.
v79 sessions reject unchanged; catalog-only changes remain compatible. PROGRESS
records actual checks and open gates.

## L1d7 C++ Desktop gateway layout

[The layout record](evidence/cpp-gateway-layout.md) maps fixed catalogs, read-only
slot occupancy and Close intent to GatewayLayout. Preparation, geometry/drawing,
publication/ownership and Desktop map/sibling handoff retain their boundaries.
Its behavior/module/flag retire under base 0.81.0/runtime v81, leaving 18 modules.
v80 sessions reject unchanged; catalog-only changes remain compatible. PROGRESS
records actual checks and open gates.

## Updating this record

Use the manifest and CMake test definitions as the registry inputs. Check each
listed consumer actually activates the target, then inspect the selected Lua,
provider/error paths and relevant fixture assertions. Recount catalogs from their
JSON messages and distinguish actual pseudo entries from fallback.

Run the configured suite for the revision being accepted. To inspect one message:

```sh
hacker-elite-catalog-probe --format ICU_DATA_FILE ARGUMENTS_JSON_FILE \
  LOCALE QUALIFIED_ID PACK_DIRECTORY
```

Supply values matching its declared arguments. Inspect native provenance
separately. Use pack-probe --selection with --icu to record the resolved gameplay
digest. Preserve source hashes and inspect new
reference files without adding them to the immutable baseline.

Record new platform/runtime results with compiler, architecture, backend, data
identity and exact check scope. Reconcile the open table before claiming migration
completion; a generated count, green synthetic suite or configured workflow alone
cannot close it.

## L1d8 C++ Hardware pane

HardwarePane now owns read-only totals/caps, ordered/empty captions, UI-time reveal
and fixed Close/View Gateway intents. Frozen catalogs and full-target preparation,
transactional prefixes, cancellation and control/dialog ownership remain. Desktop
keeps metadata, navigation and layout/map/sibling handoff. Its behavior/module/flag
retire under base 0.82.0/runtime v82, leaving 17 modules. v81 records reject unchanged;
no save wire/schema conversion or recurring game rule is added. [Evidence](evidence/cpp-hardware-pane.md)
and [PROGRESS](../PROGRESS.md) record checks and retained adapter/platform limits.

## L1d9 C++ Memory pane

MemoryPane now owns slot/group lookup, captions/outlines, hover and Close. Frozen
catalogs and full-page preparation retain refresh rollback, scoped ownership and
paused scrolling. Desktop retains navigation, view state and sibling/map handoff.
The behavior/module/flag and twelve hosts retire under base 0.83.0/runtime v83,
leaving 16 modules. v82 records reject unchanged; no save schema/wire conversion,
new formatter style or recurring game rule is added. [Evidence](evidence/cpp-memory-pane.md)
and [PROGRESS](../PROGRESS.md) record checks and native/source adapter limits.

## L1d10 C++ Status pane

StatusPane now owns stored label/grade presentation, legal None, UI-time reveal
and Close. Frozen catalogs, full-target/prefix preparation and scoped ownership
retain failure isolation. Desktop keeps navigation and sibling/map handoff.
The behavior/module/flag and five hosts retire under base 0.84.0/runtime v84,
leaving 15 modules. v83 records reject unchanged; no save schema/wire conversion,
new formatter style or recurring game rule is added. [Evidence](evidence/cpp-status-pane.md)
and [PROGRESS](../PROGRESS.md) record native label comparisons, checks and limits.

## L1d11 C++ Software launcher

SoftwareLauncher now owns category/version menus, grouping, hover/motion/cues and
fixed launch/dismissal presentation. Frozen catalogs, staged publication and
canonical selection retain their mechanisms. The three-title metadata adapter
stays temporary pending native catalogue/model recovery. Tasks remain unsupported.
The behavior/module and twelve launcher hosts retire under base 0.85.0/runtime v85,
leaving 14 modules. v84 records reject unchanged; no save schema/wire conversion,
new formatter style or recurring game rule is added. [Evidence](evidence/cpp-software-launcher.md)
and [PROGRESS](../PROGRESS.md) record checks and retained source/native limits.

## L1d12 C++ Mail reader

MailReader owns fixed framing/reveal, identity polling and Close/Delete/Reply.
Copied producer-stamped text, catalogs, scrolling, local-pane publication and
composer handoff keep their mechanisms. Fresh BTree helpers establish native
root/left/right traversal; byte-sorted codes remain a qualified source adapter.
The behavior/module and sixteen reader hosts retire under base 0.86.0/runtime
v86, leaving thirteen modules. The shared navigation flag remains. v85 records
reject unchanged; no converter, save schema/wire or recurring game rule is added.
[Evidence](evidence/cpp-mail-reader.md) and [PROGRESS](../PROGRESS.md) record checks,
identity/translation boundaries and remaining acceptance gates.

## L1d13 C++ Mail composer

MailComposer owns fixed framing/actions, reply deadlines and contact/file menus.
Shared editing, IME, caption reveal, staged publication and visible-draft capture
retain their mechanisms. The behavior/module, five exports and 29 composer hosts
retire under base 0.87.0/runtime v87, leaving twelve modules. Three Desktop
navigation hosts retain the shared flag. v86 records reject unchanged without
conversion or save wire/schema changes. Native sparse file indices/copied Data,
sending and mission rules stay separate. [Evidence](evidence/cpp-mail-composer.md)
and [PROGRESS](../PROGRESS.md) record checks and remaining acceptance gates.

## L1d14 C++ Finance pane

FinancePane owns framing/loading, strict UI-second polling, sentinel/wrapping
delta presentation and Close/Account intents. Frozen catalogs, prepared pages,
geometry/drawing, scoped controls/dialogs and Desktop navigation/dial retain their
owners. The behavior/module, exclusive feature, three exports and five hosts
retire under base 0.88.0/runtime v88, leaving eleven modules. v87 saves reject
unchanged without conversion or saved field/schema/wire changes. One-account,
UI-clock and rendering adapters remain; no economic rule is added.
[Evidence](evidence/cpp-finance-pane.md) and [PROGRESS](../PROGRESS.md) record
actual checks and remaining acceptance gates.

T8b2b adds a session-owned selected security rule and prepared publication.
Relay-account facts use the existing authentication authority without granting
access. Lua caught outcomes prepare counters and the supported disconnect;
commit validates owner/inputs and preserves unrelated accepted fields. Body 6
persists the counters, converting bodies 1..5 with zeros without inspection
writes. Save retains transient tracing in memory; restore still disconnects and
starts a fresh owner. Live event/presentation dispatch remains T8b2c, followed
by the C++ tracker. This does not close L3, T5b, chapters 2/3 or M14.

T8b2c connects actual connection, accepted-login and Password Breaker target
publication to the selected security owner. Desktop services it after calendar
advancement and before pane/task work, with pause and shared RNG ordering.
World-security-v3 adds host-free disconnected sweeps under base/runtime v109.
C++ preflights and publishes the native remote-termination notice with supported
caught state, collapsing an expanded map and acknowledging to Links. Body 6 is unchanged; old records remain read-only on inspection.
Trace Tracker, non-test consequences and installed/physical acceptance remain
separate. Transient tracing still does not complete L3 or either full plan.

T8b3 adds the purchased C++ Trace Tracker for versions 1..4. It observes selected
default/custom tracing through the shared task registry, with native status,
prediction, beeps, mute and window recreation. Closing/hiding or reducing CPU
allocation does not stop tracing. C++ owns the observer/presentation, with twelve
new English/pseudo catalog entries; no Lua UX provider or runtime/save change.
[Evidence](evidence/trace-tracker.md) and PROGRESS.md distinguish local synthetic,
sanitizer and installed renderer checks from physical/listening/native raster
acceptance. T8b4, the missing Tutorial CPU row, file/mission mechanics and the
original migration gates remain open.

T8b4 verifies installed direct Password Breaker targeting and the prescribed
InterNIC/Public Access/Internal Services retry, including observer independence,
supported caught counters and save/reload. [The acceptance scope](evidence/connection-tracing.md#t8b4-installed-trace-acceptance)
uses controlled game dates/input and retains mutable-account/log, non-test,
physical/listening and original migration gates. Next is T9a's file server.

T9a1 supplies the native memory-order file/free-row projection with stable
bank-local IDs. [The recovery](evidence/file-server.md) records UI/scroll/target
semantics and the mixed firewall/log boundary. The authorized page/selection
remain T9a2; this adds no playable screen, Lua API or save change.

T9a2a adds the selected read-only file-target permission to world.security-v4
under base 0.110.0/runtime v110. Default Lua preserves the active type-2 firewall
predicate; custom providers use the same API. The twelve-provider count and
body-6 records are unchanged. [Evidence](evidence/file-server.md#t9a2a-selected-file-target-permission)
records phase/error checks and native ordering. The actual authorized page and
checked bank/task dispatch remain T9a2b. T5b/L3/L4/M14 and both plans stay open.

T9a2b adds the authorized C++ FileServerPage and checked SessionFileTarget
command, using the actual remote bank and selected files.list/firewall
permissions. [Evidence](evidence/file-server.md#t9a2b-authorized-page-and-targeting)
records native headings/rows/scrolling/Close, typed lifetime adaptation and
sixteen catalog entries. Local synthetic/sanitizer and both resource-layout
installed tours pass on macOS; configured CI and physical/native raster results
remain separate. Base/runtime v110, twelve providers and body 6 are unchanged.
T9b File Copier, T9c placement and mission effects remain next; remote access
logs, the missing Tutorial CPU row, T5b/L3/L4/M14 and both full plans stay open.

T9b1 adds the selected File Copier phase/work candidate rule, with default/fast
providers through the same API. [Native recovery](evidence/file-copier.md) proves
late source cloning, visible-only progress and numeric stores. Base/runtime v111
add file-copier-v1 and a thirteenth game provider; body 6/catalogs are unchanged.
No actual task or file publication is enabled. T9b2 must connect the C++ owner/view,
including zero-work progress rendering, before T9c placement and T10 mail effects.
The remaining migration/tutorial, physical/listening and platform gates stay open.

T9b2a adds native completed-target ownership to the shared C++ task registry and
connects checked file/UserID targets. Manual drops, intervening selections and
retired handles cancel pending pickup. This is transient UI state with no Lua,
catalog, body-6 or v111 identity change. T9b2b must still add the runnable copier
task/window before placement and mission effects; neither full plan closes here.

T9b2b connects the installed File Copier to the shared registry and selected Lua
rule, with scoped remote bank/slot binding and the C++ window. The source is
reread rather than cloned at download time. Prepared target/work publication
checks stale scope, view lifetime and selected handles; failures do not fall back.
C++ owns native caption/progress/movement, close and conditional pickup. Seven
catalog keys add no Lua host, body field or gameplay identity change. Native
zero-work conversion is modeled under masked x87 exceptions; the running game's
FPU mode and raster parity remain unmeasured.

Focused Dev/sanitizer checks, installed default/custom copying and both retail
resource-layout checks pass locally on Intel macOS. Final-frame assertions check
the real copier caption and CPU row. This does not reproduce the user's missing
Tutorial row or close T5b's physical/listening gate. T9c must add gateway-memory
targeting and late Data publication, followed by T10 mission attachments/send.
Remote access logs, chapters 2/3, L3/L4/M14 and platform acceptance remain open.
PLAN.md and PROGRESS.md remain active.

T9c1 implements checked gateway/remote bank placement and native Memory row
targeting. The selected copier decides store/reset; C++ clones current source
metadata at destination targeting, preflights proposed text/assets and publishes
the candidate bank with scoped identity checks. Full/overlapping/stale commands
cannot partially insert or duplicate a pending copy. Local sources do not need
a connection; remote targets keep selected permission and firewall ordering.
Copied metadata survives body-6 save/reload, while the running copier drops.
Base/runtime v111, Lua hosts, providers and catalogs are unchanged. T9c's tutorial
observation remains required in T11; T10 mail targets/submission and the remaining
chapters, L3/L4/M14 and platform/physical/listening gates remain open.

T10a verifies the real copied Data through Mission Reply, the existing C++
picker, source deletion and saved-draft reload. T7a2 already supplies owned
metadata, native sparse ordering and first-current-title matching, so no second
attachment implementation or Lua UX host is added. Sending/evaluation remains
T10b; direct File Copier Message targets and incoming attachments remain unsupported.

T11d's [whole chapter-two walkthrough](evidence/tutorial-chapter-two.md#t11d-whole-hack-acceptance)
verifies the completed T10/T11 mechanisms together through actual controls and the
selected clock. Default/pseudo/custom-market paths cover real purchases, caught
direct attempt, three-relay crack/Proceed, File Copier/Memory storage and owned
attachment Send, followed by the independent deferred mission result. Save/restore
retains the committed record and starts a fresh Tutorial. This closes T9c/T11
locally without changing v117, fifteen providers or body 7. T12/T13, T5b's missing
row/physical/listening report, L3/L4/M14 and both full plans remain open.

T12a2b adds [the C++ Help tree](evidence/internal-services-help.md#t12a2b-c-navigation-and-catalogs)
using the existing selected ReadHelp permission. All five menus and 24 documents
now have native input/timing, catalog text and checked localized preparation.
No Lua UX host, provider, runtime or saved field is added; the current v118/body-8
selection retains sixteen providers. Local synthetic/sanitizer and installed
retail-layout checks pass. Six mail controls explicitly report unsupported until
T12a2c; the Help parent, gateway catalogue, chapter three/T13, T5b and L3/L4/M14
remain open. This does not close either full plan or establish other-platform,
hosted, physical/listening or native raster/audio acceptance.

T12a2c now completes Help locally with checked immediate document receipts,
selected raw sender/mailbox data and existing notification publication. Complete
catalog references survive saved reload, locale and translation changes while
raw routing identity stays a saved fact. Draft/Data/claims, reveal and game
effects remain unchanged. Repeats, bounds, stale/cancelled candidates, late
notification rollback/retry and rendered MailReader pass local checks. Base
0.119.0 retains runtime v118, sixteen providers and body 8. Gateway catalogue,
chapter three/T13, T5b, L3/L4/M14 and both full plans remain open.

T12a3c binds the selected gateway catalogue to the authenticated C++ view.
Default/custom data, native selection/thumbnail/reveal/input, measured localization,
retained process offset, rollback/retry and stale access pass focused synthetic,
sanitizer and installed-content checks. Both retail layouts pass on macOS/Metal;
this is not Windows/Linux OS, physical or native-raster acceptance. Seventeen UI
keys add no gameplay API/provider/schema/digest change. Upgrade remains explicitly
unsupported. T12a's page families are complete locally; T12b chapter-three
observations/progression and T13 follow. T5b's missing-row report, recurring L3,
L4/M14 and both full plans remain open.

T12b adds chapter-three Lua progression and published C++ board/Help/catalogue
observations under v6/base 0.121.0/runtime v120. Both picker labels, inherited
flags, exact native gates, reveals/hints and menu return pass local default/
pseudo/custom checks. The real hack driver continues through the empty board,
Help and catalogue without changing game consequences beyond date/update cursor;
save/restore keeps the hack result and starts fresh Tutorial. Both installed
retail layouts pass on macOS/Metal. Seventeen providers retain body 8. T13's
combined three-chapter sequence/custom game-consequence proof and physical/
platform acceptance, T5b/L3/L4/M14 and both full plans remain open.

T13b's [custom mission acceptance](evidence/tutorial-custom-gameplay.md) selects
the public training-mail pack on an existing default world. Real hack/copy/Send
earns its 25-credit payment, Novice rank and owned response; the unchanged
Finance/Status/MailReader show the results before and after restart. Known saved
initialization facts remain. No engine API, rule, catalog or body change. This
one-shot result closes neither recurring L3 nor T13c/T5b/L4/M14; both plans stay
open until their actual acceptance gates pass.
