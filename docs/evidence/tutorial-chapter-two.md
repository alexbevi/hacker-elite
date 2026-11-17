# Chapter-two implementation boundary

T11a, 2026-11-12. The tools, file banks and test-mission Send now work independently
of tutorial narration. This recovery maps the remaining chapter-two observations
to those owners before extending the selected tutorial rule. It does not enable
chapter two or claim a complete walkthrough.

## Native reference

Read-only Ghidra queries identify `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, 6,710 functions,
Analyzed true and saved revision `1792877132011:770c9b27:3`, unsaved false.
Imported SHA-256 and a fresh hash of the original ELF agree:
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Manager status/instances identify PID 9614. Doctor retains the known
basename/exact-path mismatch; exact MCP project/program calls succeed.
No annotations, types, original bytes or native runtime state are changed.

| Fresh function | Address | Contract |
| --- | --- | --- |
| Tutorial::MenuButtonClick / RunTutorial | 0x080e2de0 / 0x080e1ef0 | Remove the picker, leave menu mode, store chapter/step and dispatch that chapter at step 1. No earlier-chapter prerequisite. |
| Tutorial::RunTutorial2 | 0x080e03d0 | All 75 entry branches, inherited flags, wrong-host/reset redirects, text durations and highlight changes. |
| Tutorial::HasCompletedCurrentSection / Tick | 0x080ddd40 / 0x080e2000 | Observe the current chapter/step; one successful transition per eligible Tick, with no caption-completion gate. |
| DataBank::GetData(char*) | 0x08112f40 | First exact title in sparse file-array order; not the memory-slot overload at 0x08112640. |
| DataBank::ContainsData | 0x08112ea0 | Scan all valid files for exact title and stored version below zero or at least the requested version. |
| SvbGetTask(char*) / FileCopier::GetState | 0x0817bbe0 / 0x080c07d0 | First matching task in registry order; read its phase. A later matching copier cannot satisfy a phase check for the first one. |
| TaskManager::GetTargetProgram / GetTargetProgramName | 0x080dbbd0 / 0x080dbb70 | Current selected PID only; no selection means null, regardless of the remembered last target. |
| SendMailInterface::sGetMessage | 0x0807d6e0 | The live composer's message, including its current owned attachment. |
| Person::GetRemoteHost / Connection::Disconnect | 0x08164380 / 0x0811fff0 | Remote host is a separate person field. Disconnect resets it to the owner's local host; it is not an unconnected route's prospective final node. |

The existing [75-step ledger](tutorial-transitions.md#chapter-2) and
[entry/string record](tutorial-steps.json) remain the complete branch inventory.
Fresh decompilation agrees with their chapter-two conditions and flag writes.
ContainsData disassembly at 0x08112f00–0x08112f16 confirms the negative-version
exception and inclusive minimum comparison. ELF load-segment checks match every
chapter-two caption address, terminator and recorded text hash. These are static
checks, not execution of the original tutorial.

## Preserve the native gates

- Entry 2.4 emits no new caption or flag writes when already disconnected.
  Keep the accepted presentation while advancing its private cursor; do not
  invent a lesson or loop immediately through the next step.
- Entry 2.6 at the wrong host emits retry text and stores cursor 2.3. Its next
  accepted Next therefore leads to disconnect at 2.4, not the UserID lesson.
- Entries 2.46, 2.47 and 2.48 with connection size 1 re-enter 2.43. The preceding
  route gates intentionally admit that reset state. Do not replace membership
  tests with a requirement that every node already appear in the narrated order.
- 2.20 observes title possession. 2.36 observes Trace_Tracker at minimum 2.0,
  including the negative stored-version exception. Neither requires another
  purchase event if the qualifying file already exists.
- 2.57 and 2.58 distinguish the first File Copier's Downloading and Destination
  phases. 2.60 requires a currently selected File_Copier, not a remembered target,
  a visible window, or any running copier.
- 2.61 checks committed gateway possession of the exact title `Uplink test data`.
  A bound remote source, completed download, destination prompt or pending bank
  candidate is insufficient. It does not require that the file was copied during
  this tutorial run or inspect its encryption/version.
- 2.68 checks the live composer and attached Data's exact title. It does not
  inspect the gateway picker selection, cached SessionState draft, body claim,
  encryption or recipient. Those stronger checks belong to mission evaluation.
- 2.69 checks local pane zero. Closing the composer can satisfy it without Send;
  later optimistic completion/payment narration must never award a mission.
  T10's deferred selected mail result remains the independent authority.

## Standalone owners and missing observations

The current TutorialObservation carries only pane and map enums. The v3 binding
adds first-mail sender and first-mission employer references. It cannot yet
express chapter two. Its C++ daemon still routes the second menu choice to
explicit unsupported feedback. Keep that feedback until the chapter's rule and
observation path can be checked together.

| Native fact | Current owner | Required adapter |
| --- | --- | --- |
| Local pane, map mode | Desktop::tutorialObservation | Add a distinct composer pane instead of collapsing it into `other`. Retain existing pane/map meanings. |
| Connected state, remote host | GameSession / SessionState | Supply committed connection facts; disconnected map editing must not impersonate a remote connection. |
| UserID/main menu, software sales, file server | RemoteComputerPage, SoftwareMarketPage, FileServerPage | Report the published semantic page, independently of labels, selected menu items or pending preflight. Never expose credentials or native screen numbers. |
| Software menu visible | SoftwareLauncher::visible | Report actual overlay visibility, not whether its button was clicked. |
| Installed title/version | SessionState::gateway.files | Read owned file metadata. Lua chooses the title and threshold; preserve sparse-array lookup and the recovered minimum-version semantics. |
| Running task and first copier phase | TaskRegistry::first / GameSession::fileCopier | Use actual registry order, with an explicit missing-task result. Window hiding does not remove a task. |
| Selected task name | TaskRegistry::selected / record | Validate the current handle, not last-target eligibility or a caption. |
| Route count and membership | SessionState::route | Include the gateway as native connection size does. Read accepted route edits, not a dialler candidate or saved-route buffer. |
| Composer attachment | MailComposer::draft | Capture the live owned Data title without storing draft state as an observation side effect. An absent composer is distinct from an open composer without Data. |

GameSession's shared dispatcher must sample presentation facts at its existing
boundary. Each rule invocation must read a consistent accepted snapshot, discard
borrowed pointers before returning, and revalidate session/cancellation before
publication. Queries must be bounded, read-only and unavailable during module
initialization or outside invocation. They cannot launch tools, navigate, purchase,
copy, Send, mutate the RNG or write files. Repeated queries cannot advance any
mechanic. Preserve one shared task cadence and the existing world-update order.

The exact primitive query signatures are **not implemented or frozen here**.
T11b must choose them from these recovered facts and document their bounds,
absence/error semantics and custom-provider behavior in CONTENT_PACKS.md. Keep
hostnames, canonical tool/file names and numeric thresholds in Lua. C++ owns
reference integrity, typed observations and mechanism queries.

## Rule, catalogs and C++ presentation

Extend the existing `org.hackerelite.base:tutorial.progression` selected through
ContentSet::activate; do not add a second chapter-specific active provider.
Lua owns chapter selection state, all 75 transitions, inherited Next/latch
values, predicates, redirects and semantic lesson/hint outcomes. Keep its token
opaque, bounded and transient. Save/reload still drops Tutorial and relaunch
starts chapter 1; committed purchases, files and mission results survive.

Use the ledger's `tutorial.hack.*` narrative IDs in the base catalogs with exact
native English and separately authored pseudo-localization. Record their native
addresses/hashes in pack provenance. Do not use translated file/tool names as
identities. A changed host/feature contract requires a runtime/base revision,
updated explicit replacement examples and retired-feature rejection checks.

C++ owns the chapter menu, text reveal durations, focus/movement and halo binding.
The native chapter-two highlights name disconnect, welcome continuation, Software,
map open, Memory, first mission, Mission Reply, attachment picker and Send.
The copier-allocation hint names `svb_increase 2` literally: it targets the third
registry row, not a title-based search for any copier. Preserve that distinction
in the semantic hint adapter and check missing/replaced controls. No Lua widget,
navigation, animation or audio host is needed.

## Remaining slices and acceptance

1. **T11b observation contract:** bounded semantic reads, runtime/feature revision,
   base/custom declarations, C++ live observation wiring and rollback/lifetime
   checks. Cover disconnected route editing, hidden and duplicate tasks, first
   copier versus selected task, live attachments and unpublished bank candidates.
2. **T11c progression and daemon:** selected chapter-two Lua, native catalogs,
   entry/redirect/Next predicates, chapter-menu input, C++ reveal and semantic
   hints. Check wrong-site/reset retries, pre-existing actions and independent
   mission-outcome handling; retain chapter 3's unsupported feedback.
3. **T11d complete hack acceptance:** installed default/custom paths from actual
   mission selection through purchase, direct failure, bounced success, copied
   bank placement and submission. Verify the copied-file observation and deferred
   mission result separately. Check fresh replay after restore, retained committed
   files/results and no saved task bookmark. This closes T9c and T11 only after
   their gates pass; physical/listening and other-platform results stay separate.

The earlier migration still requires L3 recurring-rule/save/reload acceptance,
L4 inventory and the remaining M14 gates. This static recovery does not satisfy
them or resolve T5b's missing-row report. Both plans remain open.

## T11b semantic snapshot implementation

Base 0.116.0/runtime v116 implement tutorial-progression-v4. The six primitive
advance arguments and lesson/hint/suspend outcomes stay unchanged. Fourteen
[read-only hosts](../content/tutorial.md#chapter-two-observation-reads) expose an
owned invocation snapshot. Queries are unavailable at module initialization or
outside invocation. C++ validates indices, text, session identity and cancellation;
Lua retains title/host matching, version thresholds, first-task choice and gates.

TutorialProgression captures connected/remote host, accepted route, occupied
gateway files in sparse-array order, all registry tasks and current selection.
Only a real File Copier payload supplies a phase; a matching task title is
insufficient. Versions widen binary32 to binary64 without loss. Current FileData
and body-7 validation admit only positive finite versions up to 1000, so native
negative-version files remain unrepresentable. This slice preserves that explicit
storage limit instead of claiming the negative-version branch was exercised.

Desktop reports the actual published remote page, software overlay and a distinct
composer pane. An open composer supplies its owned Data title through draft();
the attachment is backed by SessionState::draft, while visible text can differ
during reveal/editing. A closed composer reports no attachment, even with a
retained draft. Neither a picker caption nor a stale attachment label is a fact.
Observation never stores draft fields, grants access or changes the world.

The default script/narratives still implement chapter one. No chapter-two event,
hint, catalog or saved field is added. v1/v2/v3 requirements retire; current
examples/fixtures pin base 0.116.0. The base Tutorial budget allows 4096 host calls
for full bounded enumeration, with its existing heap/instruction bounds.

The headless selected test provider exercises duplicate versions, route edits,
typed input/query failures, full-bank enumeration, last-target versus current
selection and stale/cancelled ownership without world/RNG/storage writes. Its
private token records observed facts; C++ does not decode the default rule token.
The existing file-server contract adds a separate custom-observer run through
actual welcome/UserID/menu/files, Software, first/hidden duplicate copiers,
unpublished/committed Memory placement and owned attachment/Send. The original
default run remains separate. Exact results and remaining limits are recorded
in [historical slice log](../STATUS.md#historical-checks); this observer is not chapter-two or L3 acceptance.

## T11c progression and daemon

Base 0.117.0/runtime v117 add tutorial-progression-v5. Fresh exact-program
RunTutorial2 0x080e03d0, MenuButtonClick 0x080e2de0 and Tick 0x080e2000 reads
retain the identity and saved revision above. EclRemoveButton 0x081790e0 checks
and removes a control's super-highlight before removal. This confirms that later
mission narration must not reattach Send attention after the composer closes.
No Ghidra annotations, original bytes or native execution are changed.

The same selected Lua module now owns chapters 1 and 2. Its private token packs
chapter, cursor, Next eligibility and latch; C++ still treats it as opaque.
The 74 narrated entries plus menu return preserve the ledger's writes and
predicates. The already-disconnected entry accepts a new token without emitting
a lesson, preserving caption/reveal/Next state. Wrong-site text stores logical
cursor 3; route-size-one entries 46/47/48 re-enter 43. Each eligible Tick performs
one transition; a redirect does not advance the destination again.

Snapshot queries supply exact file titles/versions and registry order. Lua scans
all matching versions for the tracker minimum, chooses the first copier for
phase checks, and accepts any currently selected copier for pickup. Committed
possession and live attachment title remain separate predicates. Neither a
completed download nor an unrelated attachment satisfies those gates. Closing
the composer alone can reach the native completion narrative, with no delivery,
mission removal, payment or RNG change. T10's selected rules retain that authority.
The existing positive-version file/storage limit still excludes negative-version
fixtures, despite retaining the native exception in Lua's comparison.

C++ maps both chapter-two menu labels to SelectHack/select-hack. Both chapter
choices are available without an earlier-chapter prerequisite. Skip returns to
the common menu; recreation/reload starts chapter 1. Chapter 3 keeps explicit
unavailable feedback. TutorialDaemon owns the ledger's 23 short-duration entries
across both chapters; other lessons retain 3000 ms. It also binds disconnect,
current-host welcome continuation, third-row increase, Mission Reply, attachment
picker and Send hints to live weak registrations. The third-row lookup is literal
svb_increase 2, not title-based copier selection. No UI Lua host is added.

The 75 new tutorial.hack.*.prompt catalog entries match the recorded English
bytes/hashes and ELF addresses; en-xa text is authored separately. The existing
tutorial.ui.unavailable key now names chapter 3 only. Pack provenance records the
catalog mapping. v1/v2/v3/v4 declarations retire, exact base pins advance, and the
Finance replacement accepts both selection intents through v5. Fourteen read
queries, advance/outcome signatures, fifteen providers and body 7 stay unchanged.

Headless English/en-xa runs exercise all gates through the real selected rule and
snapshot owners. Authored world/page inputs and installed task facts drive the
policy; real copier payloads with synthetic active presentations exercise the
first-versus-later phase and any-selected-copier distinctions. Negative checks
cover wrong-site retries, all three route reset entries, inherited Next while
connected, insufficient/duplicate higher tracker versions, missing committed
Data and wrong attachments. Completion narration leaves the real mission,
messages, account and RNG unchanged. Explicit save/restore drops chapter/task
state and preserves stored files. These fixtures do not perform an actual hack.

The replay driver checks both chapter-two menu labels, complete English/en-xa
welcome reveal, Skip/menu cleanup and chapter-three feedback. The existing
default/custom chapter-one and transient restore checks remain. Static timing
and catalog checks compare the ledger/ELF with the implemented mapping. Exact
build/sanitizer/installed checks and their limits are in [historical slice log](../STATUS.md#historical-checks).
T11c does not close T11d's real purchase/direct-failure/bounced-success/copy/Send
walkthrough, T5b's physical/listening/missing-row report, L3/L4/M14 or either plan.

## T11d whole-hack acceptance

The [walkthrough](../../tests/tutorial_hack.cpp) drives actual Desktop controls
with SDL pointer events. Each update advances GameSession's selected clock before
Desktop, matching Frontend order. It does not inject purchases, credentials,
routes, copied Data, mail queues or mission results. The only authored world
setup is a fresh boot-complete session from selected initialization and seed 12345.
Public tests use synthetic images/fonts; optional retail mode reads the selected
resource layout without modifying it. Profiles live in a temporary directory.

Fresh read-only HasCompletedCurrentSection 0x080ddd40 and Tick 0x080e2000 reads
retain the reference identity/revision above. SendClick 0x0807dee0, World::Update
0x081702f0 and IsMissionComplete_StealFile 0x081323e0 confirm the independent
composer-close, strictly deferred world gate and actual attachment-title/encryption
test. No native annotations, bytes or runtime state are changed.

Three paths use the same selected base Tutorial and C++ controllers: English,
en-xa and org.example.software-market. The custom pack changes the two actual
purchase prices to 700 and 200 credits; default prices remain 1500 and 600.
It does not replace Tutorial or add a UI flow. All paths:

- Open the actual mission, authenticate to Internal Services and buy Password
  Breaker v1. Reconnect to the test machine and launch/target the purchased tool.
- Observe a real caught direct attempt and exactly one pair of caught counters.
  Acknowledge the remote disconnection, return to the shop and buy/launch Tracker v2.
- Build Gateway, InterNIC, Public Access, Internal Services, Test Machine through
  map controls. The English default path also exercises a wrong-site retry and
  Cancel/reset back to route explanation.
- Crack across the prescribed three relays, wait for completed-field reveal and
  click Proceed separately. Then open the real file server and launch File Copier.
- Reach Destination without a gateway file, open Memory and leave lesson 2.61
  blocked until an actual valid slot click commits the Data. The tutorial then
  observes the stored title. No generated fake file satisfies that check.
- Disconnect manually, reopen the mission, Reply, attach the owned copied Data
  through the picker and Send. Admission leaves one queued message and the mission
  intact. Later selected world dispatch removes it, writes the zero-value third
  bank log, promotes to rank/score 2 and adds completion/promotion mail. Balance
  stays 900 by default or 2100 with custom prices. Tutorial narration is checked
  independently of those outcomes, then returns to its chapter menu.
- Explicitly save and prepare/publish a restore. The complete encoded record,
  file bytes and mtimes agree, while tasks, access and tracing are absent. A new
  Tutorial starts at chapter one with the committed purchases, file, remembered
  code, caught counters and mission result retained.

The shop is already open before its later observation gate, and the real copier
is already selected before pickup. These completed actions satisfy their gates
without another artificial click. T11c separately covers pre-existing file/version
facts, all three route-reset entries, inherited flags, duplicate tasks and composer
closure without Send. The complete UI run does not replace those policy cases.

This acceptance adds one CMake contract and an installed-content CI invocation;
it changes no production implementation, catalog, API, provider, runtime identity
or saved format. The driver draws real frames but uses synthetic input/dummy
audio. It does not prove physical input, listening, native raster parity, another
OS, hosted CI, the supplied missing CPU-row failure or recurring-gameplay L3.
Exact local checks are recorded in [historical slice log](../STATUS.md#historical-checks). Chapter 3/T12, T13 and the older
migration gates remain open; keep both full plans.
