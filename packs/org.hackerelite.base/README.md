# Base content pack

`org.hackerelite.base` version `0.123.0`, runtime contract v122, contains eighteen
selected game rules/data providers and separately localizable catalogs. UI/UX
flow, presentation timing and audio belong to C++. Sections below retain the
ownership migrations and their historical contract versions.

bank.loan-interest computes a checked candidate using the selected bank.loan-terms
rate, native extended arithmetic, producer-owned notices and a monthly successor.
Host-free initialization seeds only missing deadlines, persisted in body 9.
No charges are dispatched yet; shared-world publication remains L3b3.
See [the API](../../docs/CONTENT_PACKS.md#l3b1-loan-interest-candidates) and
[the capped-charge example](../../examples/packs/org.example.loan-interest/README.md).

gateway.catalogue declares usable definitions in native cost/name order and
computes trade-in quotes through gateway-catalogue-v1. C++ supplies a frozen
resource snapshot and validates references, localized text authority and signed
credit results. Twenty catalog entries own default names/descriptions, including
the native VIRTUANET correction. The C++ screen and gateway exchange remain
separate work. See [the API](../../docs/CONTENT_PACKS.md#gateway-catalogue-contract)
and [replacement example](../../examples/packs/org.example.gateway-catalogue/README.md).

missions.board supplies missing available-offer data and the native inclusive
viewing-rank comparison through mission-board-v1. The current default explicitly
declares an empty supported bank; it does not implement native world generation.
C++ owns validation, stable IDs and body-8 persistence. Known saved banks survive
selection changes. The authenticated C++ page consumes that selected permission;
Accept/Contact remain unsupported. See
[the API](../../docs/CONTENT_PACKS.md#mission-board-data-and-visibility) and
[replacement example](../../examples/packs/org.example.mission-board/README.md).

Session initialization v4 adds a host-free message_sender query for raw identity
facts. New/restored worlds fill only missing facts on initializer-owned messages;
known senders survive selection changes. C++ Reply uses that fact independently
of the translated From caption. See [the API](../../docs/CONTENT_PACKS.md#raw-sender-facts).
Help receipts reuse this query for the source computer's canonical identity.
C++ copies complete document references and preserves the draft; selected
world.mail routing must still resolve PLAYER to the inbox. This data addition
advances the base pack to 0.119.0 while keeping runtime v118 and body 8.
The current application scope is described in the [project README](../../README.md).

Checked C++ mail admission uses selected world.mail routing/bounces and owns the
queued draft/Data. Composer Send preflights notification/UI publication before
clearing/closing; failure retains the draft for explicit retry. The mail.authored
recipe preserves literal player fields. See [the contract](../../docs/CONTENT_PACKS.md#composer-send).

software.market owns all 27 products/73 versions, prices, HUD prerequisites and
purchase outcomes. GameSession publishes a checked file/HUD grant, debit and
saved purchase log together. Version-1/2/3 records gain an empty log without
inventing history. Product/description/charge catalogs keep display text separate
from canonical software identities. The C++ shop page and runnable tools remain
later slices; headless default/custom purchase and save/restart checks cover this
backend. See [the API](../../docs/CONTENT_PACKS.md#software-market-contract),
provenance/software-market.json and examples/packs/org.example.software-market.

T7a3 introduced session-initialize-v3. Its gateway_file host
supplies canonical title, type, size, encryption/compression, binary32 version,
category and initial memory position. The engine owns one sparse file bank,
checked placement and copied draft attachments. Standalone record versions 1/2
decode without running rules. A separate initialize_files phase declares missing
remote banks once during session preparation, preserving existing banks and RNG.
Normal saves write version 4. Runnable file operations remain separate work. See
[the file contract](../../docs/CONTENT_PACKS.md#gateway-file-bank-contract) and
provenance/file-banks.json.

The world.authentication rule matches the actual initialized agent account on
Internal Services and grants native security 5. It applies case-sensitive,
byte-truncated and semicolon-sanitized matching; known-code text is only prefill
data. Its permits export owns the native menu thresholds. GameSession publishes
prepared grants and revokes them across connection/session changes. No general
record bank, login logs, trace or successful remote operation is added yet.
The C++ UserID/menu route now uses this rule with the same base/runtime identity.
Its `remote.internal.*` catalogs cover labels, headings, tooltips and feedback.
[The contract](../../docs/CONTENT_PACKS.md#remote-authentication-and-permissions)
defines the same API for the default and custom provider; see
provenance/world-authentication.json.

Base 0.101.0/runtime v101 extend this rule to the test machine's fixed native
administrator record and files/logs/console permission thresholds. The shared
C++ RemoteComputerPage supplies its welcome, UserID and main menu from
`remote.test.*` and common form catalogs. No saved field, UX host or successful
remote file/log/console operation is added. Login logs and admin tracing remain
pending. See provenance/test-machine.json.

The chapter-1 tutorial rule owns the graph, objective predicates, Next latch,
entry redirects and narrative IDs in scripts/tutorial.lua. Its game context
validates selected-provider outcomes against actual session mail/mission
references and typed pane/map observations. Saving keeps it live; replacement
or reset retires it, and a fresh context starts at 1.1. No tutorial bookmark or VM
is saved. T3a3a supplies actual session-owned Tutorial tasks and headless selected
CPU dispatch. T3b1 supplies the replay daemon and Desktop clock/observations;
T3a3b supplies CPU rows, priority controls and view recreation. T3b2 connects
Gateway Yes and Software launch to the selected task.
Provenance/tutorial-progression.json maps all 29 branches and the original English narratives to Ghidra evidence.
The authored en-xa catalog and public custom objective use the same lookup/API.
The v99 tutorial uses `tutorial-progression-v3`: its fifth argument is the first
mail sender reference. Lua selects the welcome gate independently of the subject
and translations. Semantic hints retain the v98 mechanism; C++ binds them to
current controls. Replacement packs must update their feature and base dependency.
Saved gameplay fingerprints remain diagnostic. See
`provenance/tutorial-progression.json` for the native and API mapping.

T11b's `tutorial-progression-v4` keeps the advance signature and adds bounded
read-only connection/page, file, task/phase/selection, route, launcher and live
attachment snapshots. Lua chooses identities, thresholds and objectives. The
default chapter-two rule/menu followed in T11c; v3 requirements retired. See
[the query contract](../../docs/CONTENT_PACKS.md#chapter-two-observation-reads).

T11c's tutorial-progression-v5 runs both chapters through the same provider. Lua
owns the 75 chapter-two branches and native retries; C++ owns select-hack input,
reveal and the six added hint bindings. Seventy-five new narrative catalog entries
retain original English with authored pseudo-localization. Chapter three remains
unavailable, and the whole actual hack still requires T11d acceptance. See
[the progression contract](../../docs/CONTENT_PACKS.md#chapter-two-progression).

The selected tasks.cpu-policy rule owns 100 ms cycle eligibility, CPU-speed/10
budget, allocation, player priority adjustment,
redistribution/compensation and per-task work eligibility/count. The C++ owner
stages complete bounded candidates and supplies scratch binary80 operations,
without normalizing totals or hiding default rules in the engine. See
provenance/task-cpu-policy.json. T3a3a adds registry/session ownership and checked
dispatch; T3b1 connects the Desktop clock/observations and replay daemon. T3a3b
supplies CPU controls and hide/show recreation without changing its Lua API.

Runtime v97 versions the CPU/numeric API; preceding v96 profiles/sessions reject
unchanged. Existing catalogs, saved fields/formats and seven other rule signatures
stay fixed. Translation-only contributions preserve gameplay identity. Persistent
recurring rules and restart acceptance remain open. Original native wording is
not re-licensed; see licenses/NOTICE and provenance.

C++ owns login help's trigger, qualified catalog lookup and fixed
50-ms-per-grapheme cadence. Its Lua behavior and login-help-v1 host are retired.
[Provenance](provenance/login-help.json) retains the native mapping and C++ owner.
Catalog-only help translations remain supported without changing gameplay identity.

C++ LoginExit owns immediate login close through both controls. Its behavior,
login-exit-v1 host and reminder example are retired. [Exit provenance](provenance/login-exit.json)
retains the native callback and C++ mapping. Catalogs still own its label and
tooltip; packs cannot suppress close or install a reminder. Other controllers
continue to use the shared authored action-failure strings.

C++ LoginActions owns Proceed, New User and Options requests. The three Lua
behaviors and login-navigation-v1 host are retired. Name-only Proceed preserves
validated UTF-8 snapshots, New User clears the tooltip and Options remains
unavailable. [Navigation provenance](provenance/login-navigation.json) retains
the native mappings and identifies the existing destination consumers. Catalogs
own labels and feedback; game initialization remains a selected Lua rule.

C++ LoginRoster owns live row-caption selection and the fixed masked Code filler
at the existing 50-ms-per-grapheme pace. The login.select-agent behavior,
login-roster-v1 host and example are retired. [Roster provenance](provenance/login-roster.json)
records the native mapping. Labels, tooltip and feedback remain in catalogs;
selection reads no profile contents and preserves guarded animation/refresh.

C++ LoginRetirement owns prompt membership/255-byte grapheme bound,
confirmation and close-before-current-Name retirement/refresh. Catalogs own all
displayed wording. The behavior, login-retirement-v1 host and dry-run example are
retired. [Retirement provenance](provenance/login-retirement.json) records native
anchors and Unicode/storage adapters. Missing explicit storage selections show
ui.retirement.unavailable feedback. Checked file failures add no dialog and
still refresh the roster.

C++ LoginLoading maps checked read/compatibility outcomes to catalog feedback or
an owned compatible restore candidate. Its Lua behavior and feedback/restore
hosts are retired. Catalog contributions cannot suppress or redirect restoration.
[Load provenance](provenance/login-restore.json) records the current owner;
Frontend keeps checked destination preparation, publication and retry.

C++ startup_policy owns saved-flag/roster choice and first-time transition flags.
The onboarding.startup behavior and onboarding-startup-v1 capability are retired.
[Startup provenance](provenance/onboarding-startup.json) records native/source
boundaries. Frontend retains checked settings, explicit retry and catalog feedback.

C++ PublicServerAbout owns page geometry, 2000-ms caption reveal and menu
navigation. Its behavior and public-server-about-v1 hosts are retired. The same
catalog IDs translate onboarding and Desktop About. [About provenance](provenance/public-server-about.json)
records native text/use sites and the current owner.

C++ PublicServerMenu owns its two destinations, fixed catalog IDs and 500/1000-ms
movements. Its behavior and public-server-menu-v1 hosts are retired; catalog
contributions still translate the page. [Menu provenance](provenance/public-server-menu.json)
records the current mapping and image/ownership boundaries.

C++ PublicServerMembership selects the complete catalog description and handles
Cancel/Continue. Its behavior and public-server-membership-v1 hosts are retired.
The catalog IDs remain translatable. [Membership provenance](provenance/public-server-membership.json)
records native text, keyboard activation and the current owner.

C++ RegistrationScreen owns form preparation, native-order validation and draft
acceptance. Its behavior and registration-v1 hosts are retired. Form/feedback
catalogs and localized placeholder comparison remain supported.
[Registration provenance](provenance/registration.json) records native contracts
and the Unicode/storage extensions.

C++ NearestGateway owns fixed map controls, help reveal and selection requests.
Its UI behavior and gateway-selection-v1 hosts are retired; world.gateway-locations
remains selected Lua game data. Catalogs translate title/help, cities and tooltips.
[Gateway provenance](provenance/gateway-selection.json) retains the native mapping.

C++ GatewayExplanation owns immediate text, server art and Done/Return. Its
behavior and gateway-explanation-v1 hosts are retired; catalogs still translate
the fixed page. [Explanation provenance](provenance/gateway-explanation.json)
retains native text/geometry and the checked connection boundary.

C++ LoadingSequence Gateway owns fixed connection scene/digits/captions/cues and
completion intent. Its behavior and three feature flags are retired. Initial
loading retains its separate legacy API; catalogs still translate the connection.
[Connection provenance](provenance/gateway-connection.json) retains native mapping.

The English catalog has 23 messages recovered from the Linux retail login,
retirement dialogs and shared message-box responses. Those also appear in the
GPL ScummVM Uplink source identified by the manifest. Three further labels come
from the authorization image. The authored `en-xa` catalog expands those messages
for layout checks. Both keep semantic IDs independent of
native control names, resource paths and user/profile values.

Two authored standalone messages, `ui.input.rejected.title` and `.body`, supply
input rejection feedback in both catalogs. They contain no entered values or
technical diagnostics and have no native wording claim.
[Input provenance](provenance/login-input.json) records their origin.

`login.help.body` preserves two explicit English line breaks. The two retirement
prompts take a named string argument, `agent`. ICU doubled apostrophes keep the
native quotes around that value; caller values remain literal. A translator may
reorder the argument while retaining its name/type. The Retire sidebar label and
dialog title have separate IDs, and the two Retire tooltips preserve their native
singular/plural distinction.

All entries validate before lookup, so the probe needs explicit ICU data even
when requesting a plain entry. Use `--format` with an empty argument object for
plain text. Absent locales fall back to English; font coverage is a later layout
decision and must not select a different catalog.

The pack version is independent of the native reference footer `1.55`. Empty
fields, agent names, the masked `PASSWORD` placeholder, IDs/paths and version
data are not translations. The localized preview draws catalog text
in a themed panel instead of the English authorization/Proceed bitmaps. The
reference English preview retains those images; use `--localized` when editing
base English captions. The unsupported dumb-client branch remains outside scope.

Repository evidence is in `docs/evidence/login-strings.md` and its JSON inventory.
Installation includes the inventory and dated source revision under `provenance/`,
and project license/notices under `licenses/`. The GPL license covers this source-derived
catalog adaptation and authored pseudo text; it does not re-license Uplink's
native wording. Preserve the recorded origin and the project's distribution
boundary when publishing derived content.

The `--run-tutorial` frontend now displays the selected Tutorial/CPU outcomes in
a C++ daemon after login or boot. `tutorial.ui.*` supplies control/menu text;
original wording is recorded in provenance/tutorial-daemon.json. No script API,
runtime identity or persistent state changes. CPU controls, owned highlights,
ordinary launch routing and later chapter mechanics remain pending.
