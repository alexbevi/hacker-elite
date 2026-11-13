# Run the native tutorial

Use the [local-only development policy](../ARCHITECTURE.md#development-verification).
Native macOS checks are sufficient during development. Windows/Linux, other
architectures and hosted-CI execution are deferred unless explicitly requested;
they do not block tutorial checkpoints or plan retirement. Earlier platform-gate
statements below are superseded by this decision.

## Goal and current boundary

Implement all three retail tutorial chapters from Ghidra evidence. Deliver the
first chapter as an earlier playable checkpoint, then the real test hack and
Internal Services tour. Completing a narrated tour must not stand in for working
hacking, file transfer or mission submission.

This is new gameplay beyond the source migration. The standalone replay flag
now runs a visible chapter-1 daemon; the original checkout remains unchanged.
[The initial recovery](evidence/tutorial.md) verifies the retail Linux binary
and maps entry, chapter branches, observations and task cadence. Transition/string and task-lifecycle recovery is complete; the
underlying tool/security/mission mechanics still need their own recovery.
The original migration and its pending [ownership correction](../PLAN.md#lua-ownership-correction)
remain open. The user has activated execution of this plan and the outstanding
migration work. Follow [the execution queue](WORK_QUEUE.md); L1d15 bank-menu
ownership, Desktop routing, autosave, menu music and click feedback are complete
locally through L1d19. L2a/L2b bank/link rule-view splits are complete locally.
T2b chapter-1 rule/state and T3a1 portable task arithmetic are complete locally.
T3a2 selected Lua CPU policy is also complete locally; shared ownership/dispatch
is complete in T3a3a. T3b1 brings the replay flag, Desktop clock/observations and
visible daemon forward at the user's request. T3a3b1 supplies CPU rows and priority
controls. T3a3b restores missing task views. T3b2 connects Gateway Yes and
Software menu launch. T4 supplies mission details, reply prefill and the
Mission Close observation/hint. T5a automated acceptance includes the corrected
sender binding and independent sender/subject checks. T5b retains physical
walkthrough/listening. T6a1 entry recovery and T6a2 session-owned authentication/
permissions now support T6a3's C++ UserID/menu route. T6b adds the test-machine
welcome, UserID and native account/menu. T7a gateway/remote bank state and one-time upgrades are complete locally;
T7b1 software-market recovery, T7b2's selected purchase rule/backend and T7b3's
C++ sales route are complete locally. T8a1 recovers Password Breaker and adds its
binary32 numeric prerequisite. T8a2's selected work rule/account query is complete
locally. T8a3a supplies remembered-code storage and body-5 compatibility.
T8a3b supplies installed task ownership and checked discovery/RNG publication.
T8a4 supplies the C++ tool, UserID targeting and prepared field reveal. Tracing
recovery is complete in T8b1; T8b2a implements selected security candidates.
T8b2b adds session authority and saved caught counters. T8b2c connects live
connection/login/target/world dispatch and prepared C++ disconnect publication.
T8b3 adds the purchased C++ tracker observer. T8b4 verifies installed direct
targeting and the prescribed three-relay route, caught effects and observer
independence. T9a1 supplies the recovered memory-order file/free-row projection;
T9a2a adds the selected firewall query. T9a2b connects the authorized file-server
page and checked targeting. T9b1 adds the selected File Copier candidate rule and native lifetime/numeric
recovery. T9b2a supplies native last-target ownership in C++; T9b2b connects
installed task launch, remote source binding and the C++ window. Destination
placement now works through T9c1's native Memory targets and checked bank writes.
T11d now verifies the tutorial's committed-file observation and closes T9c
locally. T10a verifies the owned Data attachment path. T10b1 recovers deferred mail processing,
native claim matching, zero-payment logging and score/promotion effects;
selected rules are complete in T10b2. T10b3a stores mail fields and the shared
world cursor in body 7. T10b3b1 prepares missing facts and combined world results;
T10b3b2 connects Desktop with notification/view/cue preflight. T10b4a preserves
actual composed mission claims through edits and save/reload. T10b4b supplies
selected raw sender facts and C++ Reply routing. T10b4c1 supplies checked mail
admission/publication. T10b4c2 connects actual composer Send with checked
notification/UI publication and installed default/custom/localized restart
checks. T10b4 is complete locally. T11a maps chapter-two predicates to the current
owners. T11b supplies bounded read-only snapshots under tutorial-progression-v4
and base/runtime v116. T11c adds chapter-two progression/daemon wiring under
v5/base/runtime v117. T11d completes the actual default/pseudo/custom-market hack,
including deferred mission effects and fresh Tutorial after restore. T9c/T11 are
complete locally. The T12a1 mission board and T12a2b C++ Help tree are complete
locally. T12a2c's checked receipts complete Help locally. The gateway catalogue
also supplies the real page needed by chapter three. T12a3a's recovery and T12a3b1's retained
resource metadata are complete locally. T12a3b2 now adds selected catalogue/quote/
text rules and default/custom contracts. T12a3c supplies the authenticated C++
page and completes T12a locally. T12b now supplies chapter-three observations
and Lua progression, with actual hack-to-tour default/pseudo/custom-market
acceptance locally. T13a joins all three chapters on one live task; its local
checks are recorded in PROGRESS.md. T13b now verifies selected custom mission
rewards through existing views and save/restart. T13c1 checks the CPU lesson with
Software closed and [audits remaining acceptance](tutorial-acceptance.md).
T13c stays open. L3 now has independent recurring default/custom interest
acceptance across session/process restarts and existing bank/mail UI.
The reported missing CPU row is not reproduced by final-frame checks of the
restored replay flag, Gateway Yes, direct and custom launches. Both retail
resource layouts show the row on macOS/Metal with installed content. Its cause
in the supplied screenshot remains unknown. Chapter-one hint rendering retains
its semantics under v3; these readbacks do not close physical/listening acceptance.
L4a's [current inventory](runtime-inventory.md) and L4b4a..f's installed Linux
default/localized/custom journeys are complete locally. L4b5a's Cocoa walkthrough
is next in [the queue](WORK_QUEUE.md); local physical/IME, listening and missing-row
checks remain open under L4/M14 and T13c/T5b.
Neither plan closes until its own acceptance criteria are verified.

## Put the behavior in Lua

| Responsibility | Lua content/rules | C++ mechanism/presentation |
| --- | --- | --- |
| Tutorial | Chapter/step graph, initial lesson, Next eligibility, objective predicates, conditional skips, wrong-site/route retries, chapter completion and chosen instructional catalog IDs. | Daemon window, chapter picker, Next/Skip/Close input, dragging, focus, text reveal and semantic hint rendering. |
| Observations | Decide which reported state satisfies the current objective. | Supply validated semantic observations such as an open pane, connected host, task phase or attached file. No widget pointers, caption comparisons or translated identities. |
| Tasks and CPU | Recovered work allocation/priority policy, rates, progress conditions and task outcomes. Tutorial Tick remains one transition per eligible call. | Stable task handles/registry, bounded deterministic dispatch, CPU-column controls and target selection; validated candidate publication. Exact native rounding primitives can be C++ where Lua arithmetic cannot preserve them. |
| Authentication and trace | Password-breaker progression, security responses, trace accumulation, route effects, test-machine exceptions and resulting outcomes. | Credential/connection/target integrity, typed task inputs, validated authentication/disconnect operations and tool views. |
| Software and files | Catalogue/version/price data, purchase eligibility/economic effects, copy progression and completion policy. | Atomic funds/inventory publication, owned file bytes/identity, memory capacity/placement, transfer buffers and file-list/drag interaction. |
| Missions and mail | Test-mission matching, acceptance/completion/failure, reward/rating/mail consequences and custom mission rules. | Checked message/file delivery and ownership, mission/file IDs, transactional state operations and existing composer/detail views. |
| Persistence | Explicit serializable rule state, declared schema and any supported state migration. | Session-owned storage, bounded typed state values, validation, compatibility and atomic save/load. Never serialize the VM or trust Lua locals as durable state. |

Lua chooses game-authored lessons and narrative. A lesson may request attention
for a semantic objective such as inspecting hardware. C++ maps that cue to its
current controls, style and lifetime. This does not add general Lua navigation,
button-registration, flashing-rectangle, rendering or audio hosts. The rule
observes what the player actually did; it does not open every requested screen,
grant purchased tools or complete a hack on the player's behalf.

Reuse owned session mechanisms instead of a second tutorial-only account,
filesystem, mission store or scheduler. Keep C++ validation separate from Lua
policy: a custom rule can change a price or objective, but cannot publish dangling
references, stale task results, overlapping memory allocations or partial saves.

## Content and state contract to implement

T2b implements selected `org.hackerelite.base:tutorial.progression` at
`scripts/tutorial.lua` for chapter 1. The [public contract](CONTENT_PACKS.md#tutorial-progression-chapter-1)
defines its primitive inputs, opaque transient token, semantic outcomes and
catalog lookup. Stable lesson IDs map to native numbers in the evidence ledger.
The remaining points apply as later task/mechanic slices extend this foundation.

- Activate through ContentSet::activate. Base and explicit custom replacements
  receive the same public observations, operations and limits. Use provider-
  scoped catalog lookup and retain the frozen resolved session identity.
- Define start, player-intent and observation/update contracts from T1 evidence.
  Fix their primitive signatures, allowed outcomes and feature requirements in
  CONTENT_PACKS.md before enabling them. Do not expose an unbounded generic
  object/RPC API to work around the current primitive-only bindings.
- Stage rule state, RNG changes and requested game effects together. Validate the
  complete candidate and commit only after successful invocation/cancellation
  checks. Failure preserves prior committed state, reports the selected provider
  and disables the failed instance without calling a default provider.
- T1b establishes transient native tasks: save leaves them running, reload drops
  them, and relaunching Tutorial begins at 1.1. Interface recreation also restarts
  it. Use null state_schema for these transient instances; do not serialize a
  tutorial bookmark or pending tool buffer as if it were native behavior.
- Implement bounded provider-scoped state before relying on durable mission/world
  rules. Persist provider/schema identity, state, schedule and ordering needed for
  their deterministic continuation. Bound keys, values, counts and bytes and
  reconstruct fresh VMs from validated records. Already committed purchases,
  files, messages and mission outcomes survive separately from transient tasks.
  Enhanced task resume would require an explicit extension, not a default change.
- Use separate clock domains where native requires them. Recover the task
  wall-clock cadence, pause/speed gates, CPU arithmetic, RNG and ordering; do not
  reuse calendar advancement by assumption. Persist/rebase relative timing as
  required rather than saving process-local SDL timestamps.
- Bump the runtime contract, base requirements/gameplay identity and session
  schema when their implemented contracts change. Reject incompatible saves
  unchanged unless the slice supplies a tested converter. Translation-only packs
  must remain gameplay-compatible. T2b versions runtime/base identity, without
  changing saved fields or formats.
- Give dynamic narrative values named catalog arguments where appropriate. Keep
  selected prices/versions/file names separate from translated text and preserve
  the recovered base wording. Translations never determine objective identity.

T7a2/T7a3 provide owned gateway/remote FileBanks and copied draft attachments.
The launcher reads stored software category and file order. T7b3 resolves the
full selected software catalogue's authorized labels without replacing canonical
installed titles with translated text. Starting-title aliases cover titles absent
from the selected catalogue. File-copy buffers and mission transfer remain T9/T10.

## Implementation slices

Each slice includes its focused native recovery, implementation, relevant docs
and useful contracts, then one reviewed local Conventional Commit. Split a row
if it exposes independently reviewable behavior; do not put all of part 2 into
one commit. Dependencies below are functional, not permission to skip evidence.

| Slice | Depends on | Observable result and acceptance |
| --- | --- | --- |
| T0, complete | None | This plan and initial Ghidra evidence are recorded. No tutorial runtime is enabled. |
| T1a: lesson ledger, complete | T0 | [The ledger](evidence/tutorial-transitions.md) inventories all 29/75/29 chapter branches, inherited Next flags, skips/retries, observations, strings/durations, hints and menu/close cleanup. Record unknowns and confirm ambiguous predicates against disassembly. No strings or mechanics are inferred from a walkthrough. |
| T1b: task lifecycle, complete | T1a | [Recovered](evidence/tutorial-task-lifecycle.md): native launch/admission, initialization, priorities, CPU/time arithmetic, pause/speed, mutation during dispatch, target/movement, hide/show/recreate, save/load and teardown. Specify clock and restore contracts before creating their engine equivalents. |
| T2a: C++ Desktop routing, complete locally | T1a | L1d16 supplies the single C++ dispatcher, fixed gateway setup, launcher routing and retired UX contract under base 0.90.0/runtime v90. Catalog/control/resource failures preserve preparation boundaries. Actual Tutorial launch remains T3b; bank/economic rules stay separate. |
| T2b: selected tutorial rule/state, complete locally | T1a, T1b | A game-owned selected Lua rule advances all chapter-1 branches against semantic observations and actual session mail/mission references. Headless contracts check bounded transient state, provider identity, failure atomicity and context invalidation on restore/restart at 1.1. Task-registry drop-on-load remains T3a; durable world state stays separate. No public UI host is added. |
| T3a1: portable arithmetic, complete locally | T1b | Finite binary80 helper, pinned dependency and exact-rational/x87 checks preserve intermediate rounding, double stores and truncation. No Lua or live task API changes. |
| T3a2: Lua CPU policy, complete locally | T3a1 | Selected Lua owns cycle eligibility/budget, add/remove/priority redistribution, compensation and work counts. Narrow numeric bindings preserve the assembly's evaluation/store order. Check default native vectors separately from custom policy and atomic failures. |
| T3a3a: registry/session dispatch, complete locally | T2b, T3a2 | Session-owned handles, ordered live-list dispatch, installed title/version and direct Script43 admission, actual selected Tutorial tasks, clock transport and native save/load teardown. Headless default/custom checks; no visible launch. |
| T3b1: replay flag and daemon, complete locally | T2a, T2b, T3a3a | Brought forward for `--run-tutorial`: after login/boot start one fresh selected task, show its C++ daemon, feed real Desktop observations/shared monotonic clock, support Next/Skip/chapter-one/Close/movement and explicit unavailable later chapters. No saved cursor or duplicate scheduler. |
| T3a3b1: CPU rows and priority controls, complete locally | T3a3a, T3b1 | Display real task names and allocated CPU share in registry order. Wire priority arrows and the first-row tutorial hint to live controls. |
| T3a3b: task view recreation, complete locally | T3a3b1 | Clicking a row attaches its missing view. Rebuilding Desktop reattaches live task views. Requests use stable handles and the selected rule resets the lesson. Tool-specific target operations remain with the tool slices. |
| T3a3: registry and dispatch, complete for Tutorial | T3a3b | Shared task ownership, Desktop scheduling, CPU controls and view lifetime. Later tools add their own target operations. |
| T3a: task ownership, complete locally for Tutorial | T3a3 | Shared registry, installed title/version admission, CPU rows, selected Lua allocation and portable numeric arithmetic support Tutorial. Later tools add their target operations. |
| T3b2: ordinary launch routing and owned hints, complete locally | T2a, T3a, T3b1, T4 | Gateway Yes and installed Software launch use the selected task. No opens Links directly. Existing views support chapter-one hints. T4 supplies Mission Close, including its native panel occlusion. Later chapters have explicit feedback. |
| T4: mission details, complete locally | T2a | C++ MissionPane presents the real test contract and attached links. Current-identity Reply prefills the existing composer. Close supplies the Lua observation and releases the hint. Abandonment outcomes remain unsupported. |
| T5a: chapter-1 automated acceptance, complete locally | T3b2, T4 | Default restored/Gateway and installed default/custom routes pass with both resource layouts on Intel macOS/Cocoa/Metal. Seven fixture branches use real controls. Native setters prove the first-mail sender gate; v3/runtime v99 and independent sender/subject/custom-input checks correct the earlier binding. [Evidence](evidence/tutorial-chapter-one.md) records the correction and map halo occlusion. |
| T5b: physical chapter-1 walkthrough, pending | T5a | Run default/custom installed tours with physical input and listen to playback. Two game-window attachment attempts timed out. Final-frame software/Metal checks show the Tutorial name/bar, including both retail layouts; the supplied missing-row failure is not reproduced. Keep listening and platform results separate. Scripted replay alone does not close this gate. |
| T6a: Internal Services entry, complete locally | T1b, T5a | T6a1 [entry recovery](evidence/internal-services-entry.md) records native credentials/security and menu thresholds. T6a2 adds selected Lua authentication and checked grant lifetime. T6a3 connects through the map/saved link, presents UserID and publishes the real grant/menu together after permission/presentation preflight. Default/custom, localization and failure checks cover this account subset. Logs, general/admin record banks, tracing and destination pages remain separate work. |
| T6b: test-machine entry, complete locally | T1b, T5a | Real saved-link/bounced-map connection, native welcome → UserID → menu route, selected fixed-account authentication and permissions. [Evidence](evidence/test-machine-entry.md) maps default/custom rules, failure atomicity and deferred trace/log effects. Local checks and remaining platform limits are recorded in PROGRESS.md. |
| T7a: file identities, complete locally | T7a3 | Complete the owned gateway/remote bank model, stable instance identity, checked placement, native consumer order and explicit old-save conversion. Recovery alone does not satisfy this gate. |
| T7a1: file-bank recovery, complete | T1b, T3a | [Native contract](evidence/file-banks.md): Data metadata/copy/save, separate sparse file indices and memory map, deletion/Formatted history, placement errors, initial records and consumer differences. Define migration ownership before changing the schema. |
| T7a2: gateway bank and saved consumers, complete locally | T7a1 | Replace the active software inventory with owned file values, sparse indices/map and stable IDs. Version/convert old records without inspection writes. Move Memory, launcher/task admission and composer to that authority; use native file-order selection and owned draft copies, with the standalone persistence extension explicit. Preserve existing profiles and test stale IDs, holes, placement/copy failures, duplicates and conversion. |
| T7a3: remote banks and initialization, complete locally | T7a2 | Selected content declares full default test-machine records through the public initialization/upgrade contract. Persist real banks and deleted/empty state. Upgrade absent old-format data without overwriting existing banks, rerunning world delivery or refilling files. Check default/custom content and failure atomicity before exposing a remote file server. |
| T7b: software purchase, complete locally | T7b3 | Full selected catalogue and checked purchase through the real C++ market. Recovery or a backend alone does not complete this gate. |
| T7b1: market recovery, complete | T6a, T7a | [Native contract](evidence/software-market.md) and [complete table](evidence/software-catalogue.json): 27 products/73 versions, failure order, HUD prerequisites, duplicate purchases, debit/log persistence and view geometry/timing. Define ownership and single-account limits before changing state. |
| T7b2: selected purchase rule and backend, complete locally | T7b1 | Lua owns the complete catalogue, prices/prerequisites and outcomes. GameSession stages item/HUD, debit and saved purchase log atomically under current authorization and unchanged content/account/bank. Version/convert records; cover full metadata, duplicates, HUD failure order, custom rules, stale/failed commits and save/restart. Queue multi-account overdrafts/fines and mutable log tools explicitly. |
| T7b3: C++ software market, complete locally | T7b2 | Authenticated Software upgrades opens the real market. C++ owns rows, selection/version/scroll controls, reveal, feedback/audio and return route. Preflight before purchase publication; verify default/custom installed content, localization and live Memory/Finance/launcher state. Purchased tools remain unrunnable until their task slices. |
| T8a: password breaker, complete locally | T8a4 | Launch and target the real tool, advance Lua-owned cracking work with native CPU/numeric semantics, then reveal and remember the actual code. Proceed separately authenticates. C++ owns targeting and presentation. Recovery/numeric support alone does not complete this gate. |
| T8a1: recovery and binary32 storage, complete locally | T3a, T6b, T7b | [Native contract](evidence/password-breaker.md): account/field targeting, security modifiers, per-character work/RNG, retarget cursor, visibility and code discovery. Add direct binary80-to-binary32 stores with rational/x87 checks; no Lua API or runnable tool yet. |
| T8a2: selected cracking rule and credential query, complete locally | T8a1 | Query the selected account authority without granting access or duplicating its definitions. Define the selected tasks.password-breaker API, exact numeric/RNG order, transient outcomes, budgets, cancellation and staged publication. Add only required numeric bindings, version the VM/API and check default/custom rules and malformed/provider failures. |
| T8a3: task ownership and discovered codes, complete locally | T8a3b | Admit actual installed title/version through the shared registry. Retain stable session/connection/target identities; commit validated progress/RNG and code discovery without an authentication grant. Resolve the supported account/code-storage scope. Check retargeting, visibility, stale completion, cancellation, errors and save/restart of durable codes/RNG while dropping active work. |
| T8a3a: remembered-code storage, complete locally | T8a2 | Native quote parsing, duplicate/key replacement and per-host order. Support multiple remembered accounts per host, version and preserve saves, and reuse the parser for existing UserID prefill. No task/grant or RNG publication yet. |
| T8a3b: task ownership and checked discovery, complete locally | T8a3a | Admit installed Password Breaker through the shared registry, scope targets to current session/connection/field lifetime, publish validated rule progress/RNG and discovered codes atomically, and check retargeting, hiding, stale completion, failure and save/restart. |
| T8a4: C++ tool and target integration, complete locally | T8a3 | Native waiting/body/title/close view, body selection, UserID image/name/code targeting, CPU rows/recreation and field completion. Preflight presentation before durable publication. Use catalogs and semantic character-lock cues, with no Lua UI host. Exercise real purchase/launch/target/default/custom routes and explicit unsupported operations. |
| T8b: tracing and tracker | T8a | Lua security/trace rules produce the native direct-attempt disconnect and bounced-connection behavior. Trace_Tracker v2 observes that same trace state. C++ reports/executes validated connection outcomes. Recover the test-machine penalty exception; do not hardcode a timed disconnect in the tutorial. |
| T8b1: trace/security recovery, complete | T8a4 | [Native contract](evidence/connection-tracing.md): start triggers, strict calendar dispatch, one-hop advancement, account-delay arithmetic/RNG, monitor phases, caught action bits, save omissions and the separate tracker estimate/UI. Define rule/mechanism ownership before adding a timer. No runtime tracing yet. |
| T8b2: shared trace rule and session state, complete locally | T8b1 | Implement selected world.security through ContentSet::activate, including default data, scoped trace/monitor state, native numeric/RNG ordering and prepared consequences. Route Password Breaker targeting and accepted admin login through that owner. Validate remembered accounts through the existing authority. Resolve save/restore and durable recent-hack state explicitly. Check default/custom direct and bounced routes without a tracker, strict deadlines/time jumps, failures, stale owners and concurrent cracking RNG. Split further only where a separate observable contract warrants it. |
| T8b2a: selected security candidates, complete locally | T8b1 | Headless default/custom world.security describes host metadata and evaluates copied trace/monitor state and RNG. Check native arithmetic/order, strict deadlines, single-hop updates, scan phases, bounded state and provider failures. Define the public API without claiming live dispatch or persistence. |
| T8b2b: session authority and durable state, complete locally | T8b2a | Own the selected rule, captured connection/host/account facts and trace/monitor state in the session. Validate relay credentials through the existing authority. Define record conversion and saved caught-counter effects, preserving existing restore policy explicitly. Check state/lifetime, legacy records, failed-save and owner replacement. |
| T8b2c: live trace publication, complete locally | T8b2b | Connect actual targeting/admin-login and calendar dispatch to the shared owner, with trace/cracking RNG order. Lua emits caught effects; C++ prepares and commits the supported disconnect presentation and state atomically. Check direct/bounced routes, unsupported consequences, failures, pause and reconnect without a tracker. |
| T8b3: C++ Trace Tracker, complete locally | T8b2 | Purchased versions 1..4 launch through the shared registry and observe accepted default/custom security. C++ owns native statuses, prediction, quarter-gain beeps, mute, passive display, entrance and CPU-row recreation; catalogs own captions. Hide/zero CPU/Close leave tracing independent. Observer timing, real purchase/login, preparation failures and transient save/reload checks pass locally. Physical/listening/native raster acceptance stays separate. |
| T8b4: installed trace acceptance, complete locally | T8b2, T8b3 | Purchased Password Breaker targeting starts the direct failure before authentication. The bounced attempt uses InterNIC, Public Access and Internal Services, with strict boundaries and all waiting hops. Installed default/custom checks cover visible/hidden/closed/zero-CPU observers, supported caught counters, unchanged target credential and durable effects after save/reload. Game dates/input are controlled; physical/listening and non-test consequences remain separate. This does not complete chapter 2. |
| T9a: remote file server, complete locally for the supported bank | T6b, T7a, T8b | Authorized navigation lists real test-machine files with native identities. Unauthorized access remains rejected. C++ owns the view and selection. T9a1 supplies the projection; T9a2a/b supply selected firewall permission, the page and checked targeting. Copying/access logs remain separate. |
| T9a1: native rows, complete locally | T7a, T8b | Recover the screen's memory-order file/free intervals, metadata, scrollbar, close and mixed target/log/firewall contracts. A pure C++ projection preserves stable file IDs through sparse/reversed order, duplicate titles and slot reuse, without retail assets. No file-server screen is enabled yet. |
| T9a2: authorized page and selection, complete locally | T9a1 | Present the actual test bank through selected permission checks, native headings/rows/scrolling and catalog text. Preserve native target-by-memory semantics with stable identity/lifetime validation. Recover/split firewall eligibility before enabling targets; copying and mutable log effects remain separate explicit gaps. |
| T9a2a: selected file-target permission, complete locally | T9a1 | Recover firewall-before-row/target ordering. Extend selected world.security with a read-only permission query; default Lua checks active type-2 systems and custom providers can override it. Phase/error/cancellation/native predicate checks pass. No page or task dispatch is enabled. |
| T9a2b: authorized page and target dispatch, complete locally | T9a2a | Show the actual authorized bank, native catalog headings/rows/scrollbar and Close. Bind host/session/FileId/memory/task identities and recheck before dispatch. Denial or failed preparation preserves selection. Copying and mutable access logs remain explicit gaps. |
| T9b: File Copier work, complete locally through remote-download readiness | T3a, T9a | Lua drives selected work through the recovered source/downloading/ready phases; C++ owns the bank/slot reference, view and valid handles. Priority controls affect the shared task policy. Native late Data cloning, gateway-memory targeting and actual placement remain T9c. |
| T9b1: native File Copier rule, complete locally | T9a | Recover source/phase/work/store order and numeric stores. Selected Lua owns candidate work, phases and semantic outcomes, with default/custom and failure checks. No task/view or file publication is enabled. |
| T9b2: runnable File Copier and C++ window, complete locally | T9b1 | Shared target ownership, installed task launch, remote source binding, selected work and C++ presentation pass focused checks. Destination publication remains T9c/T10. |
| T9b2a: completed-target ownership, complete locally | T9b1 | Shared C++ registry distinguishes successful targets from manual drops, rejects stale/foreign handles and preserves the native conditional-pickup predicate. Connect existing checked file/UserID targets; no Lua selection host or saved field. |
| T9b2b: runnable File Copier and C++ window, complete locally | T9b2a | Installed software launches through the shared registry, binds a scoped remote source and advances selected Lua work through native visible/hidden/recreated phases. C++ owns captions, signed progress, movement and conditional last-target reselection. Default/custom, zero-work conversion, source/disconnect lifetime and preflight/cancellation checks pass. Destination publication remains T9c/T10. |
| T9c: store the copied file, complete locally | T7a, T9b | T9c1 implements native targeting/drop and checked Data placement. Full/overlapping/stale placements reject without losing or duplicating Data. T11d's actual chapter-two run remains blocked after download readiness and advances only after the real Memory placement commits. |
| T9c1: checked bank placement and Memory targets, complete locally | T7a, T9b2 | Ready default/custom tasks clone the current source into a valid gateway/remote slot. C++ preflights destination text and checks bank/source/task/view lifetime before publication. Native reset, paused placement, local sources, stale/full rejection and saved metadata are checked. No attachment or chapter-two progression is enabled. |
| T10a: reply with Data, complete locally | T4, T9c1 | The actual copied non-program Data goes through Mission Reply and the existing C++ picker into an owned draft. Native sparse order/first-title matching and missing-title retention reuse T7a2; saved fields/metadata survive reload and source deletion. Existing UTF-8/catalog contracts remain. Sending/evaluation remains T10b. |
| T10b: send and evaluate, complete locally through T10b1–T10b4 | T10a | A validated mail dispatch reaches the selected Lua test-mission evaluator. Matching, completion, rating/reward and resulting mail are recovered from the actual handlers and committed once. Wrong recipient/data, duplicate send, provider failure and save retry checks are recorded in the child slices. T11d adds whole-chapter acceptance. |
| T10b1: native dispatch and mission recovery, complete | T10a | [Recover](evidence/mission-mail.md) queued delivery, known/unknown recipients, body-description matching, single-file acceptance, zero-credit account log, score/promotion mail and native save omissions. No runtime/API change. |
| T10b2: selected mail and mission candidates, complete locally through T10b2a/T10b2b | T10b1 | Locale-independent claims and stable mailbox/mission behavior identities join selected Lua matching, cadence and test-file outcomes with validated candidates. Native English matching, scan order/numeric effects, custom providers and failures are checked in the child slices. No direct UI or filesystem hosts. |
| T10b2a: selected file-mission acceptance, complete locally | T10b1 | Selected missions.file-copy evaluates a captured mission claim and the actual Data. Default recipient/body/title/encryption semantics, custom metadata restrictions, literal UTF-8 snapshots and failure/cancellation checks pass. It publishes no response, reward or queue mutation. |
| T10b2b: selected mail routing and result effects, complete locally | T10b2a | Selected world.mail supplies canonical mailbox IDs, score initialization and ordered payment/rating/log/narrative candidates around the selected file result. Native scan removal order and default numeric/mail order are checked separately from custom changes. It reuses the existing shared world-update gate; no second timer or live publication is added. |
| T10b3: durable dispatch and effect publication, complete locally | T10b2 | Own queued Data/claims, raw sender, deferred narrative references, scores/payment status, targetable facts and the shared update cursor in checked session state. Reuse the existing computer-before-person world gate. Version/convert saves explicitly and publish consumption, mission removal, log/rating/payment and response mail once. Check duplicate/stale candidates, provider/preflight failures and save retry; retain the documented native persistence differences. |
| T10b3a: durable mail fields and shared cursor, complete locally | T10b2 | Body 7 preserves queued owned Data/claims, scores, raw sender, deferred references, payment status, nullable targetability and monotonic IDs. Structural legacy conversion does not run rules or write files. The existing security gate persists in SessionState and rejects stale preparations. |
| T10b3b: selected preparation and atomic dispatch, complete locally | T10b3a | Initialize missing scores/targetability through selected rules/data. Join recipient heads after computers under the shared cursor; publish consumption, mission/account/rating/log/message effects together. Check duplicate/stale candidates, provider/formatter failures, preflight and save retry. |
| T10b3b1: selected facts and prepared world backend, complete locally | T10b3a | Selected score/targetability initialization, shared computer-before-recipient candidate, checked one-time publication and default/custom duplicate/stale/save/restart contracts. Native hiding preserves links. Custom mailbox order is explicit. No Desktop adoption yet. |
| T10b3b2: C++ world-result preflight, complete locally | T10b3b1 | Desktop adopts prepareWorldUpdate after notification/control/tooltip/render, Finance/Status text, cue-capacity and caught-disconnect preparation. Default/custom publication, native view timing, late rollback and selected save/reload checks pass. Authored queues; Send remains T10b4. |
| T10b4: C++ Send and installed acceptance, complete locally | T10b3 | Capture the real composer draft, enqueue once, clear/close only after accepted publication, and process mail through the shared game clock. Default/custom, unknown recipient, wrong body/file, duplicate, failure/retry, localization/locale-change and saved restart checks pass through installed-content frontend drivers. The actual copy/Memory/Reply/attachment/Send route completes independently of tutorial narration. Physical/native/platform gates remain separate. |
| T10b4a: composed mission claims, complete locally | T10b3 | Capture the exact description and stable mission ID with Mission Reply; preserve them through editing, attachment changes, saved reopen and locale/catalog changes. Clear/new unrelated replies reset claims; Lua still checks the actual body. No Send or rule/schema/version change. |
| T10b4b: raw sender facts and reply routing, complete locally | T10b4a | Selected initializer v4 prepares missing raw identities without hosts or writes, preserving known saved values. C++ Reply uses the raw fact independently of translated From; unknown cases keep the reader/draft usable with failure feedback. Default/custom, rollback, restore and localization checks pass; admission/Send remain T10b4c. |
| T10b4c: checked admission and Send, complete locally | T10b4b | T10b4c1 owns admission and binding; T10b4c2 captures the actual click, preflights notifications/UI, publishes once and closes without restoring the old draft. Parent default/custom, failure/retry, duplicate, locale and installed restart checks pass under the shared world gate. |
| T10b4c1: checked mail admission, complete locally | T10b4b | Bind an owned draft to a current session/world candidate. Selected routing chooses immediate player delivery/bounce or a deferred recipient queue. Capture missing manual claims once; retain known text/Data. Commit once after caller preflight, preserving save generations and the shared clock/cursor. Check default/custom, capacity, stale/duplicate/cancellation, save retry and restarted dispatch. No Send button yet. |
| T10b4c2: composer Send and installed acceptance, complete locally | T10b4c1 | Capture committed visible fields, claims and Data at the click. Preflight notifications/UI and pane retirement before commit/close. Check partial reveal, IME, duplicate clicks, retained draft/control rollback, edit/retry, failed providers without fallback, actual copied Data, wrong/missing/encrypted files, saved French replies under changed catalogs/locales and installed default/custom restart. Incoming player attachments stay explicitly unsupported; recipient Data remains owned. |
| T11: finish chapter 2, complete locally | T7b, T8b, T9c1, T10b | The selected progression/observations and real direct-failure/bounced-success/copy/submission path pass default, pseudo and custom-market checks. Wrong-site/route retries, committed-file observation and deferred mission result are verified separately. Physical/listening and native/platform acceptance remain open. |
| T11a: current-owner recovery, complete | T10b4 | [Fresh chapter-two recovery](evidence/tutorial-chapter-two.md) maps the 75-step ledger to current owners, exact file/version lookup, first-copier/selected-task semantics, committed bank versus live attachment and independent mission acceptance. No runtime/API change. |
| T11b: semantic observations, complete locally | T11a | Fourteen bounded read-only hosts snapshot connection/page, software, routes, files/versions, tasks/phases/current selection and live attachment facts through the existing selected context. v4/base/runtime v116 retire v3 and advance exact replacement pins. Default/custom, error/lifetime/full-bank and actual hidden/duplicate copier, unpublished/committed Memory, owned attachment and installed resource-layout checks pass. The positive-version storage limit remains explicit. No chapter-two progression yet. |
| T11c: chapter-two rule and daemon, complete locally | T11b | The same selected Lua provider implements all 75 native entry/predicate branches, inherited Next/latch and wrong-site/route-reset retries. v5/base/runtime v117 connect select-hack, C++ reveal durations and six semantic hints, including the literal third-row arrow. Seventy-five English/en-xa entries have source provenance. Headless gates, real menu/reveal, default/custom, transient restore and sanitizer/installed checks pass. Chapter 3 remains unsupported; actual-hack acceptance stays T11d. |
| T11d: complete hack acceptance, complete locally | T11c | Real controls and selected clock drive both purchases, caught direct attempt, three-relay crack/Proceed, File Copier/Memory placement and Reply/attachment/Send. Default/pseudo/custom-market runs verify committed possession independently of deferred zero-payment/log/promotion/mail effects, plus fresh Tutorial with preserved consequences after restore. Wrong-site/reset and already-open shop/selected copier gates pass. Installed content passes both retail layouts on macOS; physical/listening/native/platform limits remain. |
| T12a: Internal Services tour pages, complete locally | T6a, T11 | C++ presents the real mission-list, Help and gateway-upgrade catalogue pages required by chapter 3, with Lua-owned mission/catalogue data and localizable text. Split these page families into independent commits. Do not add gateway purchasing or future mission generation solely because the narration mentions them. |
| T12a1: mission board, complete locally | T6a, T11 | Add the company-owned available board separately from assigned missions, then its real authenticated C++ page. Preserve empty supported state, selected visibility/data, saved identities and native entry/exit. Accept/Contact and recurring retail generation remain explicit later operations. |
| T12a1a: board recovery, complete | T11d | [Native recovery](evidence/mission-board.md) proves the company list, ordering/persistence, minimum versus accept rank, public versus assigned details, empty-row controls and startup generation outside the view. Body 7 has no offer bank; do not reuse assigned missions or infer a native empty list from absent state. No runtime change. |
| T12a1b: selected offer data and saved bank, complete locally | T12a1a | mission-board-v1/base/runtime v118 supplies selected data/visibility and body-8 available state. Default is explicitly empty; authored/custom offers, typed text, rank branches, failures, ID/cursor/claim bounds and known/missing restore pass without inspection writes. Native full-world generation remains unsupported. |
| T12a1c: C++ board page and route, complete locally | T12a1b | Authenticated C++ rows/dates/colors, scrolling, public reveal and Exit/Escape consume session-owned Lua visibility. Empty/custom/locked/localized, stale state, return, rollback and unsupported actions pass focused checks. Accept/Contact change no world state. |
| T12a2: Help tree, complete locally | T6a, T11 | Five menus/24 documents and six mail-to-self controls preserve native navigation/input, reveal, full-document delivery and parent returns. C++ UX and catalogs use selected permission/sender/mailbox data. T12a2b/c acceptance passes; no Lua UX host is added. |
| T12a2a: Help recovery, complete | T12a1c | [Graph/text/mail recovery](evidence/internal-services-help.md) identifies 29 reachable pages, exact Help/ root, inherited no-Escape behavior, 2000-ms documents and full-body server-authored receipts. Native hashes/addresses are in the ledger; no runtime change. |
| T12a2b: C++ Help tree and route, complete locally | T12a2a | Authenticated root and every category/document link, native menu cadence/drawing, reference geometry, Return/no-Escape and bounded localized reflow pass English/pseudo/translated, rollback, permission and stale-access checks. World/draft/storage are unchanged. Mail this to me explicitly reports unsupported until T12a2c. |
| T12a2c: checked Help receipts, complete locally | T12a2b | Current access, selected canonical sender/mailbox and one-shot incoming candidates preserve full/localizable documents and drafts/Data/claims. Repeats, cues, late preflight rollback/retry, bounds/stale/cancellation, saved locale/catalog changes and rendered MailReader pass. Base data 0.119.0 retains runtime v118, sixteen providers and body 8. |
| T12a3: gateway catalogue, complete locally | T6a, T11 | Recovered data, permission, selection/details and lifetime drive selected catalogue/quote rules and the C++ view. T12a3b/c pass locally. Keep actual exchange/purchase unsupported. |
| T12a3a: catalogue recovery, complete | T12a2c | [Native/data recovery](evidence/gateway-catalogue.md) establishes all ten base definitions, current selection, process scroll state, quote arithmetic, description correction and exact view/input. Ledger metadata/strings match resources/ELF; no runtime change. |
| T12a3b: retained metadata and selected rules, complete locally | T12a3a | Resource and selected-rule contracts pass through T12a3b1/b2. No UI or exchange yet. |
| T12a3b1: retained resource metadata, complete locally | T12a3a | Retain cost, upgrade capacity and raw legacy descriptions. Probe reports numeric fields and description_hex without sorting, semantic correction or quotes. Check source/image identities, byte/numeric bounds, resource precedence and atomic failure. |
| T12a3b2: selected catalogue rules, complete locally | T12a3b1 | Frozen metadata, phase-scoped gateway-catalogue-v1 queries/declarations and authorized text mappings drive Lua admission/order/quotes. Native data, truncation boundaries, selected replacements, signed bounds, snapshot/cancellation and errors without fallback pass. Base 0.120.0/runtime v119 adds the seventeenth provider; body 8 remains. |
| T12a3c: C++ catalogue page, complete locally | T12a3b | Authenticated view consumes selected data/quotes; current/invalid selections, thumbnails, ten rows/scrolling, caption timing, Return/Escape, live funds, measured localization and rollback/stale callbacks pass. Upgrade cannot deduct/schedule or fabricate an exchange. |
| T12b: finish chapter 3, complete locally | T12a | Feature v6/base 0.121.0/runtime v120 add select-future and five published page tags. Native entries/flags, type-33 versus exact Help/main-menu gates, hints/reveals and menu return pass headless/real controls/default/pseudo/custom-market, installed resource-layout and restore checks. The empty bank remains empty; no narrated game effects are granted. |
| T13: end-to-end/custom acceptance | T5, T11, T12b | Installed default content completes all three chapters. A custom tutorial changes objectives/text through the same API. A separate custom gameplay provider changes real cracking/copy/mission consequences without C++ UI edits. Check native transient-task cancellation and durable world state separately from the required L3 recurring-rule restore proof; cover localization and failure/identity through local macOS checks. |
| T13a: combined installed sequence, complete locally | T12b, T5a | The existing driver completes all three chapters on the same live task/session, including retained Software availability, actual hack consequences, rendered CPU lesson and fresh Tutorial after save/restart. Default/pseudo/custom-market checks and exact acceptance limits are in PROGRESS.md. |
| T13b: custom game consequences, complete locally | T13a | The public training-mail replacement changes the real submission to pay 25 credits, add five score points, set Novice rank and send its own response. Existing Finance/Status/MailReader show the results before/after restart; saved default facts remain. Separate custom-tutorial checks pass. This one-shot result does not satisfy L3. |
| T13c: remaining acceptance | T13a, T13b, T5b | Reconcile local physical/default/custom walkthrough, listening and failure/identity evidence. Keep the plans open where required local proof is missing; other-platform and hosted execution are deferred, not blockers. |
| T13c1: CPU-state comparison and audit, complete locally | T13b | Check the CPU lesson with Software closed and retained open, then preserve fresh/retained menu behavior through the actual hack. Software, focused sanitizer and both installed retail-layout checks pass locally. Record interactive attachment failure and all remaining gates in tutorial-acceptance.md; parent T13c remains open. |

T2a can reuse the existing ownership-correction slice rather than maintaining a
second migration. L1d15 bank-menu is complete locally; the unrelated L2 bank/link
policies remain tracked in PLAN.md. Task/trace/copy scheduling may supply the real recurring-rule
proof required by L3, but only after satisfying its uninterrupted-versus-restored
state/RNG/order checks. A scripted tutorial window alone does not satisfy L3.

## Verification and completion

- Use synthetic public fixtures for predicates, transactions and task behavior.
  Test real state transitions, rollback, stale targets, cancellation, numeric
  boundaries and save/reload, not a second copy of the Lua step table.
- Check the native default separately from mod replacement. Wrong-site retry,
  route reset, already-completed actions, removed mail/mission, task closure and
  repeated Next must not skip arbitrary lessons or mutate unrelated game state.
  Preserve native lesson predicates even when stronger backend validation exists.
- Verify that default reload drops transient tasks/buffers and relaunch restarts
  Tutorial, while committed files/purchases/mission effects survive. Separately
  compare the L3 persistent recurring rule across uninterrupted and restored runs
  over multiple due boundaries, including state/RNG/order and exactly-once effects.
  Transient-task cancellation cannot replace or satisfy that restore proof.
- Change a recurring gameplay rule in a custom pack, then save/restart and verify
  changed game consequences through the existing C++ views. Instruction timing,
  a changed clock increment or different tutorial wording is insufficient.
- Resolve captions through selected catalogs. Use pseudo-locales, expanded text
  and combining characters; keep host/file/software IDs independent of wording.
  Record original-string provenance when extracting tutorial text.
- Run installed default/custom content with separately supplied retail assets.
  Verify intro audio continuity and daemon focus/movement/cleanup interactively.
  Use local macOS checks during development. Do not run Linux/Windows tests or
  hosted jobs unless explicitly requested. Preserve their configuration and
  report actual coverage without treating deferred platforms as missing gates.

Keep native save import, arbitrary hacking tools, log deletion, campaign/world
simulation, later mission families and actual gateway purchases outside this
plan unless a traced tutorial dependency requires a separate explicit slice.
Remove no existing migration/acceptance documents when only chapter 1 works.

## Current implementation handoff

Read AGENTS.md, ARCHITECTURE.md, PLAN.md, PROGRESS.md, docs/CONTENT_PACKS.md,
docs/TUTORIAL_PLAN.md and docs/WORK_QUEUE.md. Use the Ghidra and migration-slice
skills. Chapters one and two have automated default/custom acceptance; T11d
completes the real hack and T9c's committed-file observation. Retain T5b's
physical walkthrough/listening and missing CPU-row report.

T12a1a recovers the native board. T12a1b implements selected offer data/visibility
and body-8 storage, distinguishing missing and known-empty state. T12a1c adds
the actual authenticated C++ page and live session permission. T12a2b implements
the complete C++ Help tree and catalogs. T12a2c adds checked server-authored receipts
and completes Help locally. T12a3a recovers the gateway catalogue; T12a3b1 retains
its resource metadata. T12a3b2 supplies selected rules/text and checked quotes.
T12a3c supplies the authenticated C++ page and completes the page families
locally. T12b's observations and Lua progression also pass local policy and real
hack-to-tour acceptance. T13a adds the combined sequence and T13b verifies a real
custom mission result through existing views and restart. T13c1 records the
remaining acceptance gates and closed/open Software comparison. Installed Linux
default/localized/custom journeys now pass through L4b4f. Next is L4b5a's installed
Cocoa input/walkthrough, followed by the remaining gates in
[the acceptance ledger](tutorial-acceptance.md#remaining-acceptance). L3 recurring
interest has local session/process restart/UI proof. T13c remains open. An empty mission
list must remain empty; do not invent work or add gateway purchasing
just to satisfy narration. C++ owns page navigation, input, reveal and presentation;
selected Lua owns mission/catalogue data and game permissions. Classify any new
rule/API from the recovered use case and version it in the same slice.

Preserve the shared strict world-date gate, native numeric/RNG/order contracts,
transient tasks and one tutorial transition per Tick. Do not add UI Lua hosts or
a second scheduler. T13 and L4/M14 retain their separate default/custom,
save/restart and local physical/listening checks. Continue through the queue,
commit each verified slice and retain both plans until their actual gates pass.
