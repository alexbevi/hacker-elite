# Ordinary missions plan

Requested 2026-11-14. Delivered slices are marked below; pending API directions
remain proposals.
The first milestone is one paid ordinary single-file mission completed through
the board, target, copier and mail UI, with the result retained after a fresh
process reload. The [native recovery](evidence/ordinary-missions.md) records
addresses, observed behavior and remaining evidence work.

## Current implementation

The Internal Services mission-board page is implemented. The selected
`org.hackerelite.base:missions.board` initializer declares an empty bank, followed
in a new company world by selected `missions.generate` initial supported offers.
Scheduled attempts add supported jobs and expiry removes aged available offers
through the shared world-event queue.
Automatic Accept supports named-file offers; assigned jobs can be abandoned
through the native confirmation. Contact eligibility/negotiation has a selected
Lua rule and checked C++ runtime, presented by the C++ Contact controller. The tutorial instead
delivers an already-assigned mission, so completing it proves neither ordinary
offer generation nor acceptance.

| Existing owner | Reusable capability | Remaining boundary |
| --- | --- | --- |
| [MissionBoardPage](../src/app/mission_board_page.cpp) / [MissionContactPage](../src/app/mission_contact_page.cpp) | Authenticated listing, stable selection, details, scrolling, Accept/Contact publication, transcript, negotiation choices and Exit. | Broader mission-family presentation. |
| [SessionState](../src/game/session_state.h) | Separate offers/assignments, terms, owned text/raw target data, monotonic IDs and selected canonical company/computer facts. | Additional required objective/term fields. |
| [MissionBoardRule](../src/game/mission_board.cpp) / [MissionContactRule](../src/game/mission_contact.cpp) | Selected initialization, visibility, admission/upfront-payment and Contact policy. | Further mission families' policy. |
| [Mission generation](../src/game/mission_generation.cpp) | Selected Lua initial/live attempts, real file/offer staging and atomic publication. | Further mission families. |
| [FileMissionRule](../src/game/file_mission.cpp) | Selected named-file attachment acceptance. | ALL-files, deletion and other objective mechanisms. |
| [SessionMail](../src/game/session_mail.cpp) / [world.mail](../packs/org.hackerelite.base/scripts/world_mail.lua) | Owned claims/Data, deferred delivery, payment/log/rating/reply candidates and checked completion. | Broader people and plot hooks. Default routing recognizes player/Uplink and canonical company recipients. |
| [Prepared world update](../src/game/session_security.cpp) | Security, mail, generation, expiry and interest share checked board/host/file/queue publication. | Other native event kinds and world mechanisms. |

Session validation admits types 1/2/4, and the ALL marker remains
unsupported. Selected company generation supplies canonical ordinary facts and
type-2 target access and canonical employer delivery are implemented. Initial
unencrypted single-file theft offers are implemented in MS3; MS8a3b adds named-file
deletion through the same selected generator. Both have default/custom paid UI/
restart checks. MS8c5 adds generated academic record jobs with default/custom
paid UI, saved assignment and recurring continuation checks.

Canonical type-2 computers now have ordinary-host UI routing in
[Desktop](../src/app/desktop.cpp), with company UserID/menu capabilities in
[RemoteComputer](../src/app/remote_computer.cpp) and the shared File Server.
Lua supplies world facts and permissions; C++ selects navigation and presentation.
Type-1 public computers can be route hops, but their own destination screens
and the ordinary record/link/admin pages remain unsupported.

## Ownership and authoring contract

Lua owns mission definitions and templates, eligibility, generation choices and
cadence, negotiated terms, objective evaluation, failure consequences and reward
policy. C++ owns canonical instances and references, IDs, validated operations,
ordered event delivery, atomic publication, persistence and UI/UX. Runtime
consistency is a C++ responsibility; deciding whether an action should earn a
reward is Lua policy.

Company naming is also Lua policy. The default provider chooses the native
`data/companya.txt` and `data/companyb.txt` resources, their token selection and
prefix-consumption rules. Those paths/pools must not be fixed by C++. Custom
providers can choose other bounded resources or supply Lua-owned token lists,
composition and reuse rules. C++ only reads authorized resources, validates the
resulting raw identities/references and persists them. A custom naming failure
must not fall back to native names. Check a changed source pool and a Lua-owned
pool separately from the default retail comparison.

Proposed boundaries below are design direction, not frozen public signatures:

- Extend selected `missions.board` for automatic admission policy. Keep visibility
  and acceptance thresholds distinct; C++ does not reproduce either comparison.
- Keep completion in the existing selected `missions.file-copy` and `world.mail`
  path for the first family. Do not add a second completion callback that can
  award the same mission.
- Selected `org.hackerelite.base:missions.generate` now owns initial generation.
  Its module-owned templates describe real supported objectives;
  its candidates include required target Data changes and offers together.
  Existing board initialization declares missing bank state, not a competing
  active job generator. Defaults and replacements use ContentSet::activate.
- Definitions, numeric tables and game text belong to the selected pack's Lua
  modules/catalogs. Stable qualified definition IDs must remain independent of
  captions and native type numbers. C++ validates the supported objective payload,
  not a catalog's English wording. Add a stored definition reference/schema only
  when a delivered instance needs it; do not invent a general mission language.
- A custom pack may change terms, eligibility, cadence or supported objectives
  through the same API. Unsupported host mechanisms cannot become success merely
  because Lua requests them. No raw containers/pointers, filesystem access, UI
  navigation or direct balance mutation are exposed to mission scripts.

Use copied bounded inputs and semantic candidate outcomes. Instantiate selected
rules once per appropriate session/command lifetime. Invalid output, cancellation,
budget exhaustion or provider errors discard staged effects without calling a
default provider. Legitimate native no-job outcomes are distinct from unsupported
mechanics and provider failures. No hidden rerolls or renormalized type weights.

### Canonical runtime and saves

Preserve the same identity through offer to assignment to saved draft/queued
claim. Never reuse a retired identity or let a stale row select a replacement
offer. C++ must revalidate session/access/offer ownership at commit, then publish
offer removal, assignment, grants and any payment/log changes once. Lua chooses
the outcome; C++ ensures the whole outcome is internally consistent.

The current mission payload has links but no codes. MS1 must reject unsupported
code grants or keep such offers unavailable until a corresponding schema exists;
silently dropping native grants would not be a valid transfer. Check odd-valued
half-upfront amounts, full-upfront status and later completion together so signed
division and remaining-payment handling cannot double-pay.

Persist owned mission terms/objective references and any required deadline or
ordered job description. Reconstruct execution from those facts, not closures,
VM stacks or pointers. The canonical C++ state approach fits the first family;
MS2a stores/generates company facts; MS2b/MS2c connect them to access and delivery.
Generic persistent Lua-provider state is not a prerequisite. If a later
family requires custom per-instance facts, define a bounded namespaced schema
and migrations in that slice rather than silently discarding Lua locals.

Pure record inspection runs no Lua and writes nothing. A known-empty saved bank
stays known-empty; changing initialize must not refill it. Enable new ongoing
generation through a versioned missing scheduling fact and an explicit opening
policy, preserving existing offers, assignments, claims, RNG and known facts.
Do not replay a native warm-up against an established saved world.

The active pack selection supplies live rules; saved gameplay fingerprints stay
diagnostic under the [current save contract](CONTENT_PACKS.md#saves-and-compatibility).
Missing referenced definitions/text and unsupported required state must reject
explicitly. Each delivered API/VM/state change updates its feature declaration,
scriptRuntimeContract, selected fixture pins, codec/migration documentation and
CONTENT_PACKS.md as applicable. Do not reserve a future version number here.

## Implementation sequence

Each row is a separate review/commit checkpoint. Split it further if its
observable behavior requires independently reviewable contracts. MS0 is this
planning recovery. MS1 through MS7b and the file, academic and social families
through MS8d are implemented. Further MS8 families are next.

| Slice | Depends on | Observable result and acceptance |
| --- | --- | --- |
| MS1 automatic Accept, complete | Existing board and completion path | Selected mission-board-v2 admission and checked C++ transfer preserve identity/status, grant links and apply upfront payment once. Board/notification preflight precedes commit. Tests cover default/custom rank policy, signed odd halves, later completion, dropped/stale/repeated requests, capacity/provider failure, access loss and record reload. Default bank remains empty; codes/ALL/Contact remain unsupported. |
| MS2a1 ordinary world storage, complete | Focused company/target native recovery | Body 10 preserves ordered raw company/owner/mailbox/computer identities, credentials and security with validated references. Bodies 1..9 leave them unknown without Lua, RNG or writes. Unknown and known-empty remain distinct. This does not populate the world or enable new targets. |
| MS2a2 selected ordinary world generation, complete | MS2a1 plus numeric/name recovery | Selected world.companies creates the supported company/public/internal population, mailbox/security/credential facts and empty banks. Paths, pools, composition and reuse are Lua-owned. Default/custom paths, Lua lists, independent numeric/name-order vectors, rollback, new/missing-state opening and fresh-process preservation pass locally. Other computer families/background data/warm-up are explicitly omitted. This does not yet enable ordinary target access or employer routing. |
| MS2b1 canonical target authority, complete | MS2a | Authentication-v3 and security-v5 consume owned canonical account/computer facts. Login, password targeting/discovery, validated route accounts, traces and file permission share those facts. Default/custom, sanitization, no-fallback and stale-authority checks pass. This does not add the ordinary target UI. |
| MS2b2a connection admission, complete | MS2b1 | Selected authentication-v4 evaluates running/private-company access from canonical endpoint facts. C++ prepares connection security before admission, publishes rejection as a local route with no transient security, and preflights the native offline/private screens. Default/custom, trusted preceding hop, stale/result/error and screen-failure checks cover existing Desktop routes. Raw ownership of initialized adapter hosts remains unknown. |
| MS2b2b playable ordinary target, complete | MS2b2a | Canonical type-2 targets use C++ destination/remote-page routing, UserID, the native four-entry menu, selected permissions and the actual FileBank. The focused generated-target journey covers HUD password discovery, login, copied-file/Memory placement, return/disconnect and session reopen. Denial, trusted/private/offline routes and page-preflight failures retain checked publication. Public type-1 destination screens and record/link/admin execution remain unsupported. |
| MS2c employer delivery, complete | MS2a | world-mail-v3 reads canonical company mailbox IDs independently of assignments and captions. Default/custom, exact-case/UTF-8, stale/error/scope, payment-status, duplicate/post-removal and changed-display reload checks pass. Desktop Reply/attachment/Send reaches the existing deferred evaluator for a synthetic ordinary assignment. Per-recipient scan order is retained; cross-recipient raw-key order remains an explicit standalone adaptation. |
| MS3 initial named-file offers, complete | MS2a/b/c plus numeric/name recovery | Selected missions.generate stages real target Data, capacity/index/placement and offers/RNG in one new-session candidate. Default 20 attempts retain rank weights, supported unencrypted single-file terms/name/backdating/order without rerolling unsupported families. Five independent numeric/placement vectors, custom terms/files, late rollback, record/opening/reopen and saved-empty preservation are checked. Omitted family draws, native population/tree order, warm-up and starter A/B remain explicit subset differences. Actual paid UI/restart acceptance follows in MS4. |
| MS4 first paid ordinary mission, complete | MS1, MS3 | The actual shop/password/copier/mail path earns Beginner through the starter, then lists/accepts/hacks/copies/submits a generated paid offer. Default 2200-credit and custom generation/794-credit outcomes reach Finance/Status/employer replies. Full-record hash and domain facts survive fresh-process reload without storage writes. Other offers/source Data remain intact. Retail-asset saved-state presentation is checked on macOS; synthetic world/initial-generator limits remain explicit. [Evidence](evidence/ordinary-missions.md#ms4-paid-mission-ui-and-restart). |
| MS5a scheduled generation, complete | MS4 plus scheduler/clock recovery | Selected Lua owns live attempts and cadence. C++ persists the shared generation/interest queue, native head mutation/order and bounded two-pass dispatch. Board, target Data, RNG and earlier mail/interest publish together after view preflight, retaining bank addresses. Seventeen numeric/placement vectors, rollback/cancellation, queue/legacy-record checks and default/custom recurring board/save/fresh-process continuation pass on macOS. [Evidence](evidence/ordinary-missions.md#ms5a-scheduled-generation). |
| MS5b offer ageing, complete | MS5a | Selected Lua owns age/removal decisions and cadence; the default retains the strict 30-day boundary, weekly recurrence and native first-entry exception. C++ removes captured available IDs only, preserving target Data, assigned jobs and monotonic IDs. Body 12 saves the typed event. Default/custom uninterrupted versus fresh-process comparisons over two boundaries, combined mail/generation/interest rollback, live selected-row expiry and stale Accept checks pass locally. [Evidence](evidence/ordinary-missions.md#ms5b-offer-ageing). |
| MS6a failure outcome/publication, complete | MS4 | Selected world-mail-v4 prepares one captured assignment failure; Lua owns penalty/rating/mail policy and C++ validates/publishes once. Thirteen native rank/order vectors, canonical/translated employer sender, custom payment/penalty, bounds, rollback/stale/cancellation, middle-ID removal and saved retired-claim checks pass locally. Data, offers and next IDs survive. MS6b connects the pane. [Evidence](evidence/ordinary-missions.md#ms6a-assigned-mission-failure). |
| MS6b abandonment controller, complete | MS6a | C++ confirmation/captured identity requests the selected failure. Notification/control/sound preflight precedes commit, then the pane closes with close/arrival cues and no success cue. Modal pause, cancellation/reopen, stale selection, preflight failure/repair/retry and provider failure checks pass. Default/custom whole records and Finance/Status/MailReader outcomes survive fresh processes without new writes. Ordinary file jobs gain no deadline. [Evidence](evidence/ordinary-missions.md#ms6b-abandonment-controller). |
| MS7a1 Contact fact storage, complete | MS1, MS2a plus Contact/criminal-record recovery | Body 13 preserves optional signed ceiling/producer-authorized information answers on offers and assignments, plus raw player convictions. Unknown and known-empty differ. Pure old-record decode does not infer terms or clean history. Selected producers/policy and Contact remain pending. [Evidence](evidence/ordinary-missions.md#ms7a1-contact-fact-storage). |
| MS7a2 selected Contact facts, complete | MS7a1 | Selected Lua supplies new/missing mission ceilings and information, and explicit registered-player criminal facts. Known values survive provider changes/fresh processes. Default single-file facts follow native numeric/text contracts; custom answers and raw data use the same API without fallback. Fact failures roll back initial/live generation with Data, IDs and RNG. [Evidence](evidence/ordinary-missions.md#ms7a2-selected-contact-facts). |
| MS7a3 Contact eligibility/negotiation, complete | MS7a2 | Selected Lua owns eligibility, information fallback, conditional RNG and money/upfront/attempt outcomes. C++ retains canonical flags/original terms, captures offer/access identity and publishes checked candidates. Refusal restores opening terms; interruption preserves current terms. Native/custom, 600 probability/RNG vectors, stale/cancelled/failed publication, assignment/payment/completion and fresh-process checks pass. Missing facts remain unsupported by default. [Evidence](evidence/ordinary-missions.md#ms7a3-contact-eligibility-and-negotiation). |
| MS7b Contact controller, complete | MS7a3 | C++ owns FIFO transcript, fourteen-row reveal, choices and checked board/navigation replacement. Lua supplies semantic replies and outcomes. Default/custom agreement, refusal, criminal/rejected starts, removed offers, disconnect, failed text/provider/notification preflight and explicit retry pass locally. Negotiated payment and upfront balance appear in Finance/Mission UI after a fresh process. [Evidence](evidence/ordinary-missions.md#ms7b-contact-controller). |
| MS8a1 deletion work rule, complete | MS7b plus task/native deletion recovery | Selected Lua chooses required work and progress/delete candidates, retaining nine units per GQ and zero-size first work by default. C++ validates scoped bounded candidates without bank/UI access. Default/custom, errors, cancellation and fresh-export checks pass locally. [Evidence](evidence/file-deleter.md). |
| MS8a2 playable File Deleter, complete | MS8a1 | Installed File_Deleter uses a C++ task and shared file-tool window through Memory/File Server targeting. Native visibility/phases/reset/selection/motion remain C++; Lua retains work/delete policy. Checked bank/UI publication covers replacement files, disconnect/other-route work, dropped/stale/reset targets, failed caption/remote-row preflight and save generations. Default/custom deletion and Memory pixels survive fresh processes. Local synthetic/retail-asset checks and affected Copier/Memory/File Server checks pass. [Evidence](evidence/file-deleter.md#ms8a2-task-and-window). |
| MS8a3a deletion storage and claims, complete | MS8a2 | Body 14 stores Lua-authored type-2 assignments/offers; selected claims observe actual target-bank absence at deferred processing. Incomplete claims keep assignments for retry. Existing checked mail publication preserves payment/order, +5 default Neuromancer score with signed wrap, and abandonment. Default/custom predicate/reward, Contact facts, admission, old-record boundaries, stale/provider failure and reload checks pass locally. ALL remains gated on news. [Evidence](evidence/file-deleter.md#ms8a3a-named-file-claims). |
| MS8a3b deletion generation and paid journey, complete | MS8a3a | Selected missions.generate under mission-generation-v3 creates real Data and type-1/2 offers using native numeric/text/Contact contracts and conditional RNG order. Twenty-one independent initial/live/sparse vectors, custom type, retired API and atomicity checks pass. Default 1500-credit/+5 score and custom 794-credit/+37 score board/tool/mail/Finance/Status journeys survive fresh processes with exact records and no writes. Existing theft/expiry checks pass. ALL/news and mainframes stay gated. [Evidence](evidence/file-deleter.md#ms8a3b-generated-deletion-missions). |
| MS8b1 Decrypter work rule, complete | MS8a3b plus bounded native decryption recovery | Selected Lua owns the size*90 cost, crossing-unit arithmetic, retained overshoot and version/encryption outcome. C++ validates fresh-query candidates without bank/UI mutation or duplicated policy. 1134 independent per-unit vectors, fractional/zero/large work, custom cost/eligibility/outcomes, scoped hosts, failure and cancellation pass locally. [Evidence](evidence/decrypter.md). MS8b2/3 connect the task and generated encrypted objectives. |
| MS8b2 playable Decrypter, complete | MS8b1 | Installed Decrypter uses selected work/outcomes through C++ phases, Memory/File Server targeting and the shared window. Native live-level observation, failure, hidden/reset timing, retained terminal captions and last-target selection are preserved. Checked bank/view publication covers replacement, disconnect, cancellation, stale source/world, failed captions and save generations. Default/custom UI and exact fresh-process records pass, as do affected Copier/Deleter/catalog checks and the app build. Zero-size entries remain absent from interval rows. [Evidence](evidence/decrypter.md#ms8b2-task-and-window). |
| MS8b3 encrypted theft generation and paid journey, complete | MS8b2 | mission-generation-v4 exposes Lua-authored encryption metadata and enables the native draw/brief branch. Thirty-four independent initial/live/sparse/connected vectors, custom level 17, retired API/old-arity and rollback checks pass. Default v3 decrypts level 3 for a 2800-credit reward; custom Lua permits v1, changes work/cadence/terms and pays 794. Actual board/shop/hack/copy/retry/decrypt/mail/Finance/Status and exact fresh-process state/recurring continuation pass case-wise. Deletion preserves same-ID metadata changes between ticks but rejects stale preflight. [Evidence](evidence/decrypter.md#ms8b3-generated-encrypted-theft). |
| MS8c1 canonical record storage, complete | MS8b3 plus RecordBank recovery | One C++ bank owns computer login/data records, with exact fields, ordered insertion and stable IDs. Body 15 converts older accounts without generation. Bank/codec/CLI/storage, default/custom naming, authentication and Password Breaker checks pass locally; app/journey targets build. Academic population, screens and type-4 jobs follow separately. [Evidence](evidence/academic-records.md). |
| MS8c2a academic record rules, complete | MS8c1 plus record numeric recovery | Selected records.academic Lua prepares ordinary and registered field/RNG candidates. C++ validates captured identity and field integrity; no bank or world publication yet. 180 independent field/RNG vectors, fixed registration, custom content and scoped/error/cancellation cases pass locally. Pack selection/lifecycle, company and record checks pass; the app builds. [Evidence](evidence/academic-records.md#ms8c2a-selected-record-rules). |
| MS8c2b1 person and owner storage, complete | MS8c2a plus native person/device/company recovery | C++ owns generated human IDs and host/phone/agent facts, an academic role and personal-owner companies without dummy services. Body 16 retains unknown facts on legacy decode. Six owner/CLI checks, a focused populated-record fresh-process save/load case and the app build pass locally. Population production/opening follows separately. [Evidence](evidence/academic-records.md#ms8c2b1-person-and-owner-storage). |
| MS8c2b academic population, complete | MS8c2b1 plus person/world numeric recovery | Selected Lua supplies the Government service pair, academic host/accounts, 50 humans/30 agents, devices and selected qualifications in one C++ candidate. 160 independent person/qualification and 326 device vectors, custom names/cohort/nested rules, rollback and new/missing-state opening pass. Fresh-process restore preserves known banks/RNG without reads or writes. Other native record families/draws and full startup remain explicit omissions. [Evidence](evidence/academic-records.md#ms8c2b-selected-population). |
| MS8c3 academic search/edit, complete | MS8c2b plus native screen/permission recovery | C++ owns the connected dialog, timed scan, qualification view/editor and checked publication. Lua owns search/edit/Proxy admission. MS8c3a/b close the default/custom, failure, input and fresh-process UI checks. View Logs and paid type-4 jobs follow separately. |
| MS8c3a academic edit kernel, complete | MS8c2b plus Commit/Proxy recovery | Selected academic-access Lua supplies edit/commit outcomes. C++ stages only College/University/Other and rejects stale, foreign, moved, consumed or cancelled publication. Data edits retain account/trace authority; credential changes still revoke it. Default/custom gates, field/ID preservation, rollback, complete-world stale rejection and fresh-process save retention pass locally. [Evidence](evidence/academic-records.md#ms8c3a-academic-edit-kernel). |
| MS8c3b academic search/edit controller, complete | MS8c3a plus recovered dialog/scan controls | Academic welcome/UserID/menu/search, bank-order scan and three multiline fields are live in C++. Twelve default/custom/admission/Proxy/stale/failure scenarios, strict scan boundaries, focus/IME and fresh-process field/UI restoration pass locally. English captions and result preflight are checked; no type-4 jobs are generated yet. [Evidence](evidence/academic-records.md#ms8c3b-academic-screens). |
| MS8c4 ChangeData claims, complete | MS8c3 plus full evaluator/reply recovery | Typed objectives and Lua authoring/predicates now use delivery-time canonical record snapshots and checked shared mail publication. Retry, payment once, Contact/abandonment, stale/provider failure and fresh-process claims pass across MS8c4a/b. Generation remains MS8c5. |
| MS8c4a record objective storage, complete | MS8c3 plus native completion-slot recovery | Typed record/field/two-fragment objectives persist under body 17 without overloading file identities. Assignment/offer round trips, malformed wire input, body-16 compatibility and fresh-process save retention pass locally. No generation or evaluation rule is enabled here. [Evidence](evidence/academic-records.md#ms8c4a-record-objective-storage). |
| MS8c4b selected ChangeData claims, complete | MS8c4a plus native evaluator/reply/reward recovery | Lua authoring and selected canonical-record evaluation connect incomplete retry and checked payment/removal. Default/custom rules, Contact/abandonment, stale/failed publication and restored claims pass locally. |
| MS8c4b1 selected record predicate, complete | MS8c4a plus native exact-lookup/comparison recovery | Fresh selected Lua evaluates captured record/field facts without publication. Twenty independent lookup/ASCII/substring vectors, maximum-length fields, custom policy and scoped/failure/cancellation guards pass locally. Selection/lifecycle checks and the app build pass. [Evidence](evidence/academic-records.md#ms8c4b1-selected-record-predicate). |
| MS8c4b2 authored and delivered ChangeData claims, complete | MS8c4b1 plus native reply/reward recovery | Lua-authored typed assignments/offers and Contact terms use deferred selected evaluation and shared mail publication. Incomplete retry, data changed after Send, default/custom rewards, fifteen signed-score vectors, full/half/already-paid handling, Contact, abandonment, failure/stale rollback and fresh-process claims pass. [Evidence](evidence/academic-records.md#ms8c4b2-authored-and-delivered-claims). |
| MS8c5 academic generation and paid journey, complete | MS8c4 plus complete generator/subtype recovery | Selected academic generation and independent vectors close in MS8c5a/b. MS8c5c checks default/custom earned access, board/Contact/hack/search/edit/retry/payment, saved fields and three-boundary continuation under catalog-only process restart. |
| MS8c5a academic generator recovery, complete | MS8c4 | Native family/subtype filters, subject/qualification pools, person selection, payment conversions, Contact terms and conditional draw/date order are recovered. The mission qualification pool differs from population data. No generator is enabled by this documentation checkpoint. [Evidence](evidence/academic-records.md#ms8c5a-academic-generator-recovery). |
| MS8c5b selected academic generation, complete | MS8c5a | Generation v5 adds canonical observations and atomic record offers/terms. Lua owns filters, names, numeric choices and draw order. 218 independent academic and 35 ordinary vectors, custom content, unsupported-family/no-reroll, failure rollback and affected default/custom paid file UI/restart checks pass. Populated idle updates defer full-world encoding until actual selected dispatch. [Evidence](evidence/academic-records.md#ms8c5b-selected-academic-generation). |
| MS8c5c academic paid journey, complete | MS8c5b | Default/custom generated jobs pass through earned Novice access, Contact, password discovery, canonical record search/edit and retry/payment in Desktop. Actual 3200/794-credit rewards, saved fields, Finance/Status, exact saved records and three controlled due boundaries survive process restart with changed display catalogs. Later academic offers reach the board. The representative file journey also passes. [Evidence](evidence/academic-records.md#ms8c5c-paid-academic-journey). |
| MS8d social-security missions, complete | MS8c5 plus social/Proxy recovery | Canonical database, selected record/access/generation rules, real Proxy work and search/edit are connected. Default/custom paid, recurring and fresh-process rule/catalog reselection journeys pass, including local retail-asset presentation. View Logs remains separate. |
| MS8d1 native social-security recovery, complete | MS8c5 | Recover role/accounts, five-draw fields, registration and bank ordering, timed search/commit, two ordinary objectives and the shared completion path. Identify Proxy task and security-reset dependencies without enabling a branch. [Evidence](evidence/social-security.md#ms8d1-native-recovery). |
| MS8d2a selected social record rules, complete | MS8d1 | Selected Lua owns ordinary/registered fields, raw pools and five-draw order. C++ validates owned field/RNG candidates through the shared person-record mechanism. 134 independent field/RNG vectors, custom/minimal/fresh providers, host/feature/error/cancellation guards and the affected academic/population checks pass. No world insertion or social offer is enabled. [Evidence](evidence/social-security.md#ms8d2a-selected-record-rules). |
| MS8d2b social world/storage integration, complete | MS8d2a | Body 18 stores the independent role/preparation fact and selected world.population v2 prepares missing computer/accounts/person records. Default/custom insertion, sources/RNG, known absence, cross-phase rollback and fresh-process preservation pass without regenerating known academic data. |
| MS8d2b1 social role storage, complete | MS8d2a | Body 18 stores independent unknown/known-absent/canonical-role state. C++ validates references without duplicating the computer bank. Codec/CLI malformed and legacy boundaries, explicit fresh-process saves and storage failure/retry checks pass. No initializer is connected. [Evidence](evidence/social-security.md#ms8d2b1-social-role-storage). |
| MS8d2b2 selected social world preparation, complete | MS8d2b1 | Selected Lua owns role/accounts/security, resources, captured person selection/order and insertion keys; C++ stages nested selected records/RNG and validates only new-object writes. Independent vectors, custom filtering/sorting, phase/error/cancellation guards, cross-phase opening rollback and fresh-process byte/mtime preservation pass. Eight core checks and four affected paid journey checks pass locally. Proxy/UI/social generation remain pending. [Evidence](evidence/social-security.md#ms8d2b2-selected-world-preparation). |
| MS8d3a Proxy disable rule and publication, complete | MS8d2b plus complete task/scheduler/reset recovery | Selected work/system publication and saved credential resets are implemented and checked before the playable task. Lua owns budgets, version checks, trace requests, partial outcomes, password generation and cadence. C++ validates canonical/derived authority, banks and the ordered queue, then publishes atomically. |
| MS8d3a1 native Proxy/reset recovery, complete | MS8d2b | Visible-only one-unit Tick, restart/close, partial multi-Proxy outcomes, trace requests, exposed-account disconnect resets, complex-password draws and eight-hour breach recurrence are recovered. Canonical/derived security and copied authentication must remain consistent; no rule/API is enabled. [Evidence](evidence/proxy-disable.md). |
| MS8d3a2 selected Proxy work and system publication, complete | MS8d3a1 | Selected work candidates and checked C++ system publication preserve partial outcomes, canonical/derived flags, valid authority and banks. Default/custom, scope/failure/cancellation and fresh-process saved flags pass across MS8d3a2a/b. The playable tool remains gated on reset integration. |
| MS8d3a2a selected Proxy work rule, complete | MS8d3a1 | Selected Lua prepares work/outcome/trace/captured-index candidates without live mutation. 1,764 independent native work/system comparisons, all budget counts, custom work/types/outcomes, fresh VMs and phase/scope/error/cancellation guards pass. Selection/lifecycle/gameplay-pack checks pass locally. [Evidence](evidence/proxy-disable.md#ms8d3a2a-selected-work-rule). |
| MS8d3a2b consistent system publication, complete | MS8d3a2a | Existing SessionSecurityChange publishes canonical flags, selected descriptions/trace and the authentication copy together. Valid grants/password targets, banks/IDs and bypasses survive. Native/custom trace events, Monitor observation, Guest isolation, complete-world/lifetime/cancellation guards, errors/RNG and fresh-process saved flags pass; eight affected owner/selection checks also pass. [Evidence](evidence/proxy-disable.md#ms8d3a2b-consistent-system-publication). |
| MS8d3a3 selected security resets and recurrence, complete | MS8d3a2 | Selected credential/reset policy and cadence use a retained mounted reader, checked bank/auth/security publication and one saved ordered breach event. Exposed routes, independent default/custom password/RNG outcomes, bank/ID preservation, stale grants/codes, rollback, missing/known restore and repeated save/reload/UI consequences pass locally. Logs/legal/damage and lost-login presentation remain unsupported. |
| MS8d3a3a selected reset candidates, complete | MS8d3a2 | Selected Lua owns reset account/password/resource/RNG rules, name-tree and exposed-route order, enable/lost-login outcomes and cadence. C++ validates owned candidates only. Independent default vectors, custom sources/content/deadlines, read-only no-ops, budgets/failure/cancellation and selection checks pass locally. No live publication or saved recurrence yet. [Evidence](evidence/proxy-disable.md#ms8d3a3a-selected-reset-candidates). |
| MS8d3a3b checked reset publication and runtime source, complete | MS8d3a3a | Retained mount readers and checked reset publication now cover sweeps, disconnect/redial, caught return and logoff. Banks/IDs/data and unrelated grants survive; target credential changes retire access/password scopes and remembered strings become stale. The b1/b2 checks pass locally; recurrence uses the same publication mechanism in MS8d3a3c. |
| MS8d3a3b1 retained mounted-data reader, complete | MS8d3a3a | Resources::Reader retains the selected archive owners/root/loose index across reload, failure and destruction. Lookup precedence and on-demand loose reads stay unchanged. Independent archive/lifecycle checks pass locally. Reset source binding/publication remains the next integration step. [Evidence](evidence/resource-mounts.md#retained-dataset-readers). |
| MS8d3a3b2 checked reset integration, complete | MS8d3a3b1 | Frontend/session binding and atomic bank/flag/description/authentication/RNG publication preserve IDs/data/bank objects and transient bypasses. Default/custom fields/RNG, multiple banks, exposed disconnect/redial/caught/logoff, stale/failure/cancellation, old cracking retirement and exact normalized fresh-process records pass. Seven core checks and all four affected paid Desktop journeys pass locally. Saved breach recurrence and lost-login UI remain separate. [Evidence](evidence/proxy-disable.md#ms8d3a3b2-checked-reset-integration). |
| MS8d3a3c saved breach recurrence, complete | MS8d3a3b | Body 19 saves the selected reset phase in native supported 2/3/8/9 order. Strict due-prefix/two-pass dispatch and prior-event cadence retain shared trace/mail/RNG ordering and atomic publication. Independent repeated default/custom outcomes, rollback and body-18 missing/known fresh-process phases pass. Eleven core checks, four affected paid journeys and the repeated stale-code/crack/login UI journey pass locally. The playable tool and lost-login presentation remain separate. [Evidence](evidence/proxy-disable.md#ms8d3a3c-saved-breach-recurrence). |
| MS8d3b playable Proxy Disable, complete | MS8d3a | Installed task/window supports Go, native visible phases, endpoint cancellation, terminal delay and Close through C++ controls. Default/custom work, Monitor trace, rollback, all six supported initialized targets and recurring save/reopen/live-provider continuation pass locally across b1/b2. Unknown read-only adapters reject mutation; unsupported destination operations remain explicit. |
| MS8d3b1 canonical task and window, complete | MS8d3a | Installed Proxy_Disable uses selected work and checked flags/trace publication with C++ Go/Close, hidden/endpoint lifetime, native progress conversion, caption reveal and strict terminal timer. Default/custom phases and partial outcomes, stale/error/caption rollback, same-endpoint resets, saved flags/reconnect and Desktop launch/Close pass locally. Read-only initialized adapters and the local gateway reject explicitly. Three focused checks and the app build pass. [Evidence](evidence/proxy-disable.md#ms8d3b1-canonical-task-and-window). |
| MS8d3b2 initialized-target state and tool coverage, complete | MS8d3b1 plus initialized-computer recovery | Six native initializers map to durable selected Lua facts and canonical C++ ownership, authority, resets and role routing. Default/custom real Desktop tools, exposed/unexposed disconnect, repeated reset/save/reopen and changed live providers pass. Unknown/empty roles retain distinct restoration and UI outcomes. |
| MS8d3b2a initialized-computer recovery, complete | MS8d3b1 | Constructors and six initializers establish raw identities, TYPE/security and empty versus actual accounts. Registration adds a member at security 5; bank insertion uses the decimal account number at security 3. Fixed service resets re-enable without credential rotation. Local Go has a real zero-system computer. Native creation order and the distinction between RecordBank and PasswordScreen credentials are recovered. No API or saved facts are enabled. [Evidence](evidence/initialized-computers.md). |
| MS8d3b2b selected initialized facts and storage, complete | MS8d3b2a | Selected world.initialized-computers prepares independent missing/known/known-empty roles, retaining one canonical bank/security owner under body 20. Default field/password/RNG outcomes, replacements, conflicts, rollback and fresh-process preservation pass. Known world data/banks/phases do not reroll, and unknown historical Created remains unknown. Opening integration and UI acceptance are complete under c. |
| MS8d3b2b1 initialized-role storage, complete | MS8d3b2a | Body 20 persists independent unknown/prepared-empty/sparse initialized roles referencing one canonical computer/bank each. C++ validates local gateway, account-bank and cross-role integrity, retaining physical/financial owners. Bodies 1..19 decode unknown without rules or writes. Codec, malformed-wire, storage rollback and fresh-process checks cover the new facts. [Contract](CONTENT_PACKS.md#initialized-computer-role-storage). |
| MS8d3b2b2 selected initialized candidates, complete | MS8d3b2b1 | Add selected world.initialized-computers and its bounded declarations/resources. Lua owns names/owners, initial security/accounts, password sources/draws and role choices. Preserve existing facts, missing historical Created and known phases. Check default fields/password/RNG, replacements/conflicts/rollback. Do not activate before b2c authority integration. |
| MS8d3b2c authority, resets and tool coverage, complete | MS8d3b2b | Authentication, credentials, HasAccount, trace/descriptions and disconnect/sweep publication consume saved initialized facts. Fixed TYPE-0 permissions/UI roles and known-absence suppression are preserved. Local zero-system and supported remote Proxy paths pass real default/custom window, saved-record, exposure, recurrence and live-rule continuation checks without a fake connection. |
| MS8d3b2c1 core initialized authority, complete | MS8d3b2b | Authentication/security snapshots observe the saved initialized phase and role; known absence suppresses legacy adapters. Canonical member/customer records supply credentials and HasAccount at 5/3, with role-based fixed-service permissions. Reset/flag publication retains banks, role authority and valid grants; external role edits invalidate scopes. Default/custom core, exposed disconnect, recurrence and fresh-process checks pass. Opening activation remains gated. [Contract](CONTENT_PACKS.md#initialized-authority-and-known-absence). |
| MS8d3b2c2 role routing, local tool and opening, complete | MS8d3b2c1 | C++ routes service pages/domain guards by saved roles, retaining fixed-IP compatibility only for unknown phases. Local canonical observation/flag publication creates no remote connection. Real default/custom local windows, built-in remote work, relocated Internal login/Help and missing/known opening rollback/preservation pass. Base 0.160.0/runtime v154/security-v8 version the singleton local evaluation input. Eighteen focused macOS checks and app build pass. [Evidence](evidence/initialized-computers.md#ms8d3b2c2-role-routing-local-tool-and-opening). |
| MS8d3b2c3 playable initialized acceptance, complete | MS8d3b2c2 | Actual default/custom Desktop login, credential/tool work, disconnect, saved resets and periodic re-enablement pass for supported targets. Exact fresh-process records, account/security observations, unknown/empty roles and changed live-provider outcomes are checked. C3a/b/c close the parent initialized-target and playable-tool gates. |
| MS8d3b2c3a supported initialized UI and recurrence, complete | MS8d3b2c2 | Exercise real local/public/test/Internal Proxy windows, selected initialized metadata and credential discovery, exposed versus unexposed disconnect, repeated default/custom reset policy, exact fresh-process records and recurring continuation under changed initialization. Bank Finance entry covers canonical setup/cancel only. Default/custom named journeys, exact three-boundary fresh-process continuation and unchanged storage pass locally. Bank/InterNIC continuation is checked separately in c3c. [Evidence](evidence/initialized-computers.md#ms8d3b2c3a-supported-initialized-ui-and-recurrence). |
| MS8d3b2c3b bank and InterNIC entry, complete | MS8d3b2c3a plus native service-entry recovery | Native public controllers and role routing now support real map/link entry without account auto-login. Separate bank customer metadata and public presentation preserve canonical Lua names and existing Finance ownership. No new PasswordScreen or saved facts are needed for entry. Full tool/reset/reopen acceptance is checked separately in c3c. |
| MS8d3b2c3b1 bank customer UserID facts, complete | Native GeneratePublicBankServer entry recovery | Correct missing-bank Lua login_difficulty to native customer UserID 100, separate from admin PasswordScreen 300. Preserve older zero/custom known metadata, credentials, banks and RNG. Five focused macOS checks pass. Full bank UI remains separate. [Evidence](evidence/initialized-computers.md#bank-customer-userid-correction). |
| MS8d3b2c3b2 public service-entry controllers, complete | MS8d3b2c3b1 plus native screen/callback recovery | C++ owns bank public menu and InterNIC welcome/menu, map/link connection publication, reveal/motion and page-bound callbacks/dialogs. Selected admission and Lua company names remain authoritative. Synthetic/retail-asset entry, native hover/timing, role/rollback/scope checks and full Desktop regression pass on macOS. Financial/admin/search destinations remain explicitly unavailable; Finance keeps its owner. [Evidence](evidence/initialized-computers.md#public-bank-and-internic-entry). |
| MS8d3b2c3c remaining initialized acceptance, complete | MS8d3b2c3b | Default/custom bank/InterNIC real work, exposed/unexposed disconnect and repeated saved resets pass. Three full-record continuation comparisons include bank/Internal work; both saved origins accept a reselected two-hour bank-only rule through two UI recurrences. Public menus remain live after flag publication. Saved unknown/empty role opening/UI and unchanged storage pass. Unsupported financial/admin/search/PasswordScreen operations remain explicit. [Evidence](evidence/initialized-computers.md#ms8d3b2c3c-bank-and-internic-continuation). |
| MS8d4 social search/edit, complete | MS8d2b plus MS8d3b | C++ owns welcome/login/menu/search, the timed bank scan and four single-line drafts. Selected Lua owns commit permissions. Default/custom checks cover Proxy denial/success, read-only access, field/ID/credential preservation, failure/lifetime guards and saved UI restoration. View Logs remains separate. |
| MS8d4a social edit permissions and publication, complete | MS8d2b plus native Create/Commit recovery | Selected records.social-security-access supplies Commit eligibility and live Proxy outcomes. C++ stages four raw fields and publishes one canonical bank after full-record/session/access/live-security/cancellation checks. Default/custom, malformed-provider, bypass/mixed Proxy, stale/foreign/moved/failure and fresh-process no-write checks pass. Academic uses the shared query mechanism and now observes transient bypasses. Its kernel/UI and pack-selection checks pass. [Evidence](evidence/social-security.md#ms8d4a-edit-permissions-and-checked-publication). |
| MS8d4b social search/edit controller, complete | MS8d4a | Shared C++ person-record controller supplies recovered welcome/UserID/menu/search and four single-line drafts. Strict scan, photo fallback, read-only/default/custom permissions, failures, stale/retired scope, actual Proxy work and fresh-process restoration pass. Retail-asset text/border/photo checks pass on macOS; corrected the shared default-theme photo key. View Logs and generic Records remain separate. [Evidence](evidence/social-security.md#ms8d4b-social-screens). |
| MS8d5 generated social jobs and paid journey, complete | MS8d4 plus complete numeric/generation recovery | Selected type-4 generation retains independent subtype/filter/payment/RNG contracts. Default/custom earned-access, board/Contact/tool/edit/retry/mail/Finance/Status and recurring jobs pass with exact saved records, changed-rule continuation and retail-asset presentation. |
| MS8d5a selected social generation, complete | MS8d4 and numeric recovery | Generation v6 adds the saved social role observation. Default Lua preserves both exact status filters, bank-order selection, player no-reroll, payment/rating/backdating and Contact text. 354 independent vectors, custom provider/terms, scope/error/cancellation/capacity rollback and codec round trips pass. Existing academic/file vectors and provider-selection checks pass. Runtime v156/base 0.163.0 retain body 20. [Evidence](evidence/social-security.md#ms8d5a-selected-social-generation). |
| MS8d5b paid social mission and recurrence acceptance, complete | MS8d5a | Default/custom generated paid/retry journeys, exact saved records and controlled recurring world/RNG/queue continuation pass. Live social assignments and changed rule/catalog selection also pass in fresh processes and with local retail assets. File/academic journeys retain their own acceptance. |
| MS8d5b1 paid social UI and saved continuation, complete | MS8d5a | Default/custom actual earned-rank, market/Contact/password/Proxy/edit/retry/payment and restored fields/Finance/Status/mail pass locally. Full saved records and three controlled world/RNG/queue continuations match without profile writes. Academic/file journeys also pass under the expanded generator. [Evidence](evidence/social-security.md#ms8d5b1-paid-social-journey). |
| MS8d5b2 live social recurrence and rule reselection, complete | MS8d5b1 | Default/custom live social assignments survive save/reload and changed catalogs. Both saved origins accept a new fifteen-minute Lua rule, UTF-8 objective and payment, with three exact future record comparisons and two live assignments. Synthetic and retail-asset saved presentation pass without profile writes. [Evidence](evidence/social-security.md#ms8d5b2-live-recurrence-and-rule-reselection). |
| MS8 further mission families | MS8b3 plus each family's mechanisms/recovery | Add broader file/record/finance/tracing/destruction families in dependency order. Recover each evaluator, permissions, consequences and world capabilities before enabling its generator. Add fine deadlines only with fine/legal mechanics. |
| MS9 NPC competition and plot | Agent/attempt/plot recovery and required world mechanisms | Model real NPC uptake/attempt effects and scripted story jobs. Do not fake competition by periodically deleting random player offers. Separate this work from ordinary offer expiry. |

MS2b enables the supported type-2 target journey. MS1 closes an existing visible
action gap without waiting for the whole company simulation. MS4 is the first ordinary
mission gameplay milestone, not a claim made by the intermediate fixture checks.
Recurring custom gameplay is established at MS5a with a save/reload/UI check.

## Native fidelity gates

Native startup includes mixed-family attempts, a larger generated population and
the warm-up loop. A first single-file world is a supported subset, not exact
native startup or RNG parity. Document its enabled generation policy explicitly;
do not silently filter then claim the original probability distribution. Full
rank-weighted generation stays gated on its enabled families and world facts.

The single-file generator can create encrypted files above its lowest
difficulty. MS8b1/b2 deliver decryption work and the task; MS8b3 now publishes
and completes these objectives. ALL-file and other family branches remain gated
on their mechanisms and consequences, without rerolling unsupported outcomes.
The [further-family dependency recovery](evidence/ordinary-missions.md#further-family-prerequisites-after-ms8b3)
confirms that ALL theft also calls news handling and generates a type-6 tracing
mission with NPC priority for a player hacker. Recover those effects and their
consumers before enabling that branch.

MS5a implements prior-event recurrence, strict due-prefix dispatch, equal-date
insertion order, the conditional second pass and native next-event clock mutation
for generation/interest after recipient mail. MS5b adds available-offer expiry to
that mechanism; other native event kinds remain unsupported. Keep cadence and age limits in Lua,
queue mechanics/order in C++.

Viewing rank, automatic-accept rank, Contact eligibility, assigned failure,
offer expiry and NPC uptake are different contracts. Regular single-file jobs
have null due dates. The recovered fine generator alone sets one. Do not add
generic timeouts or infer that opening the board should create jobs.

## Verification and scope

Use local macOS only under [TESTING.md](TESTING.md). Before each slice, name its
changed contract/owner and selected commands. For MS1, begin with targeted builds
of mission-board-contract and mission-board-page-contract and their named CTests;
add session-record-contract only if serialization changes, and world-mail-contract
when common payment/completion publication changes. Extend existing owning
assertions rather than repeating tutorial workflows.

MS2 checks the touched world/auth/security/recipient owners. MS3 checks generated
facts and numeric/RNG/order vectors, malformed candidates, capacity failures and
custom replacement. MS4 and MS5a justify broader actual-UI/fresh-process checks.
No other-OS, container, remote-host or hosted-CI work is required by this plan.
Build/pixel checks do not prove native gameplay, physical input or audible parity.

Completion marks describe focused checks, not full mission gameplay acceptance. Retail assets,
executables and personal saves remain outside tracked fixtures. Only English
ships; custom rule replacements stay in test fixtures. Keep diagnostics sparse,
off by default and free of private message bodies or saved payloads.
