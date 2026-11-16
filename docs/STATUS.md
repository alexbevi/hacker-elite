# Development status

The ScummVM migration implementation is complete. The standalone application,
resource/text/audio mechanisms, profiles and saves, onboarding, Desktop and mail
are implemented. The C++/Lua ownership correction is complete, as are all three
tutorial chapters and their supported gameplay mechanics. The former M0–M13,
L1/L2 and tutorial implementation checklists no longer schedule development.

Migration acceptance still has the open checks below. Retiring the temporary
plans does not mark those checks as passed or declare the full game complete.
Use this page for outstanding work, [ARCHITECTURE.md](../ARCHITECTURE.md) for
decisions and [runtime-inventory.md](runtime-inventory.md) for active owners,
exports, hosts and saved state. Update this page when status changes; keep
per-change results in Git rather than adding another progress diary.

## Verified scope

- Selected default/custom Lua rules drive the supported tutorial hack, software
  purchases, authentication, tracing, copying and deferred mission-mail results.
  C++ owns their controls, navigation, presentation and validated publication.
  [Combined sequence](evidence/tutorial-sequence.md) and
  [custom gameplay](evidence/tutorial-custom-gameplay.md) record the checks.
- A recurring loan-interest replacement changes saved consequences across due
  boundaries and session/process restarts, displayed by the existing bank/mail
  UI. This completes the bounded gameplay/save/reload/UI acceptance, separately
  from a one-shot tutorial reward. See [the proof](evidence/recurring-interest.md).
- Default and custom generated ordinary single-file missions complete through
  the board, password/copier tools and deferred mail UI. Paid state, the complete
  record and Finance/Status/employer replies survive a fresh process. Retail
  assets also present those saved synthetic worlds on macOS. See
  [the scope and checks](evidence/ordinary-missions.md#ms4-paid-mission-ui-and-restart).
- Default/custom Lua generation adds live jobs to the already-open mission board.
  The ordered generation/interest queue, target Data and new offers survive a fresh
  process, then continue under the selected rule. Native fast-clock head mutation
  and bounded dispatch are implemented. See [scheduled generation](evidence/ordinary-missions.md#ms5a-scheduled-generation).
- Historical installed Linux journeys cover both retail layouts: localized
  [onboarding/chapter one](evidence/installed-localized-journey.md),
  [Desktop and draft restoration](evidence/installed-localized-desktop.md),
  [chapter two](evidence/installed-second-tutorial.md),
  [chapter three](evidence/installed-third-tutorial.md) and
  [a custom mission result](evidence/installed-custom-gameplay.md).
- [Platform checks](evidence/current-platforms.md) record 177/177 Dev contracts
  on Intel macOS and Linux at `0101351`, plus focused caption checks at `0559bcc`.
  These are revision-scoped results, not a claim that every later commit ran
  that suite. [Installed content/notices](evidence/installed-content-audit.md)
  and the [runtime packaging decision](../ARCHITECTURE.md#pack-attribution-and-development-evidence)
  record distribution scope. Only English ships; regression packs stay in tests.

## Open acceptance and reported defects

| Item | What remains |
| --- | --- |
| Installed Cocoa walkthrough | Check default/custom views, focus, daemon movement, cleanup and saved restoration with disposable state. Window observation and F12 shutdown work, but generated pointer coordinates miss controls even after activation. Resolve delivery or use physical input; do not infer a native dispatch defect. [Cocoa record](evidence/cocoa-input-readiness.md). |
| Physical input and IME | Check typing, composition, cancellation, candidate selection and focus. Generated Tab/Option+E/E entered Café; generated Escape did not deliver the game keydown needed to check cancellation. Physical input and CJK remain unverified. [Event-delivery record](evidence/cocoa-input-readiness.md#composition-event-delivery-2026-11-13). |
| Missing Tutorial CPU row | Reproduce the user's original launch/session path at the CPU/Finance lesson. Synthetic/software and macOS Metal checks show the row with Software open and closed. The reported failure remains unexplained; no production fix is claimed. [Row checks](evidence/hud-cpu.md) and [sequence](evidence/tutorial-sequence.md). |
| Intro stutter and audible output | Listen to new-agent intro/music continuity and tutorial/UI cues on a real audio device. Decoder/refill tests and dummy audio do not resolve the reported stutter. [Audio mechanism](evidence/audio-output.md). |

These carry forward the unfinished M14/L4 and T13c/T5b acceptance work. Native
full-flow visual, audio and gameplay parity is still unverified. Do not replace
missing observations with a successful build, a screenshot or a synthetic test.
Start with the Cocoa input/walkthrough item when resuming acceptance; obtain
physical-input/listening observations separately.

During development, test only on the local macOS host. Windows/Linux execution,
other architectures, test VMs/containers and hosted CI require a new explicit
request. Existing CI configuration remains; deferred platforms do not block
development or retirement of migration paperwork. See
[verification policy](../ARCHITECTURE.md#development-verification) and
[check selection](TESTING.md).

## Further game development

These are future features, not unfinished ports of the original ScummVM engine:

- Later mission families and campaign
  simulation. Automatic Accept for supported named-file offers is implemented
  through selected Lua policy and checked C++ publication. MS3 now generates
  initial unencrypted single-file theft offers and real target Data through
  selected Lua policy, preserving existing saved boards. MS2a stores and
  generates the supported ordinary company facts
  through selected Lua policy, including configurable name pools, security and
  credentials. Known saved worlds are preserved. The MS2b1 kernel now uses
  those facts for authentication, password discovery,
  tracing and file permissions through selected Lua rules. Continue the
  [ordinary-missions plan](MISSIONS_PLAN.md) with the remaining MS8 families,
  recovering each family's native mechanisms and consequences before generation.
  MS8a1/a2 add selected deletion work and the C++ File Deleter task/window, checked
  through Memory/File Server with rollback, cancellation and default/custom
  fresh-process bank/UI restoration. Local synthetic and retail-asset checks pass;
  MS8a3a stores Lua-authored type-2 assignments/offers and evaluates deferred
  target-bank absence through selected Lua, preserving retry, payment, signed
  Neuromancer score and abandonment. Default/custom predicates/rewards, Contact
  facts, stale/failure guards and record/reload checks pass locally. Default
  deletion generation now participates in the mixed initial/live attempt policy.
  MS8a3b checks 21 independent vectors and paid default/custom deletion through
  the board, tool and attachment-free mail, with Finance/Status/replies and exact
  saved records surviving fresh processes. ALL/news, mainframes and further
  families remain open. MS8b1 adds selected Decrypter work/outcome
  policy, checked against 1134 native per-unit vectors plus custom/failure cases.
  MS8b2 connects installed tasks, Memory/File Server controls and checked encryption
  publication. Default/custom UI, rollback and exact fresh-process records pass
  locally. MS8b3 now checks encrypted generation with 34 independent vectors and
  paid default/custom board/shop/copy/retry/decrypt/mail/UI outcomes, exact
  fresh-process records and selected recurring continuation. Acceptance is
  case-wise; native executable, retail-font and audible parity remain unverified.
  MS8c1 adds one canonical C++ bank for computer login/data records, with stable
  IDs and body-15 account conversion. Academic population, editing and type-4
  jobs remain open; see [record evidence](evidence/academic-records.md).
  MS8c2a prepares Lua-owned ordinary and registered academic record candidates,
  checked against 180 independent field/RNG vectors and custom/failure cases.
  MS8c2b1 adds body-16 generated-person references and personal-owner storage.
  MS8c2b now prepares the supported Lua population and nested academic records
  during new/missing-state opening, retaining known facts on restore. Independent
  population/field/RNG vectors, custom content, rollback and fresh-process
  preservation pass locally. Search/edit and type-4 jobs remain open; full native
  startup and other record families/draws remain explicit omissions.
  MS8c3a adds selected edit/Proxy permission and checked C++ qualification-field
  publication, preserving record IDs/accounts and live authority through data edits.
  Default/custom, stale/failure/cancellation and fresh-process storage checks pass;
  MS8c3b connects the academic welcome/login/menu, native timed search and C++
  qualification view/editor. Default/custom permissions, multiline/IME input,
  failure rollback and fresh-process UI restoration pass locally. View Logs,
  physical input/native executable parity and paid type-4 missions remain open.
  MS8c4a adds body-17 typed record-change objectives for assignments/offers.
  record/CLI, malformed/legacy input and fresh-process save checks pass locally.
  MS8c4b1 adds selected Lua record predicates with scoped captured-bank reads.
  Native comparison vectors, custom policy and failure/budget guards pass locally;
  MS8c4b2 now connects Lua-authored objectives/Contact terms to deferred canonical
  record observations and shared mail publication. Default/custom retries/rewards,
  signed-score/payment cases, Contact, abandonment, stale/failure rollback and
  fresh-process claims pass locally. MS8c5c closes the generated academic paid
  UI/recurring journey below.
  MS8c5a recovers native academic family/subtype selection, payment conversions,
  qualification pools, Contact terms and conditional draw order. MS8c5b enables
  selected Lua academic offers and terms with bounded canonical observations and
  atomic C++ publication. Independent initial/live vectors and custom/error
  checks pass. Populated idle updates avoid complete save encoding while retaining
  full guards for actual dispatch. MS8c5c checks default/custom earned access,
  board/Contact/hack/search/edit/retry/payment and Finance/Status through Desktop.
  Saved fields and exact records survive fresh processes with catalog-only
  changes; three due boundaries match world/RNG/schedule, and later academic
  offers reach the existing UI. Broader mission families and NPC/plot work remain.
  MS8d1 now recovers the social-security role, records, search/commit and two
  ordinary type-4 objectives. Its default Proxy requires a usable disabling
  mechanism before generation. MS8d2a adds selected ordinary/registered social
  field/RNG candidates with 134 independent vectors and custom/guard checks.
  Academic fields share the C++ validation mechanism with unchanged APIs and
  outcomes. MS8d2b1 stores the independent social preparation fact and canonical
  role in body 18, with malformed/legacy and fresh-process save checks. MS8d2b2
  connects selected missing-state social preparation after the academic population.
  Default/custom role/accounts, person filtering, insertion keys and nested social
  fields pass independent ordering/RNG, rollback and fresh-process no-write checks.
  Known people/academic data are preserved; all four affected default/custom paid
  file/encrypted/academic journeys pass with the expanded world. Full native
  startup ordering/warm-up remain omitted. MS8d3a1 recovers visible-only Proxy work,
  partial disables, trace requests and both disconnect/eight-hour credential
  reset paths. MS8d3a2a adds selected work/trace/disable candidates with 1,764
  independent native comparisons, custom policy and scoped guard checks. It
  changes no live system. MS8d3a2b connects checked C++ canonical/derived flag,
  trace and authentication publication, preserving valid grants/password work
  and bank addresses. Default/custom, Guest isolation, Monitor observation,
  rollback/cancellation and fresh-process flag retention pass, alongside eight
  affected owner/selection checks. MS8d3a3a adds selected reset account/password,
  resource/RNG, tree/route-order, enable/lost-login and cadence candidates with
  independent default vectors and custom/error/lifetime checks. MS8d3a3b1 adds a
  retained dataset reader with reload/destruction and unchanged lookup checks.
  MS8d3a3b2 binds that reader and publishes banks, flags, descriptions,
  authentication and RNG together for sweep/disconnect/redial/caught/logoff.
  Seven core checks and all four affected paid Desktop journeys pass locally,
  including bank/ID preservation, old cracking retirement, failures and exact
  normalized fresh-process records. MS8d3a3c now saves selected breach recurrence
  under body 19 in native supported event order, preserving known phases and
  preparing only missing ones. Eleven core checks, all four paid journeys and
  repeated default/custom stale-code/crack/login UI with fresh-process continuation
  pass locally. MS8d3b1 now adds the installed Proxy Disable task/window on canonical
  connected targets. Selected work, partial flags, trace, hidden/endpoint/timer
  lifetime, caption rollback, same-endpoint resets, saved reconnect and Desktop
  launch/Close pass with the shared software/CPU checks and app build. MS8d3b2a
  recovers the six-host initialization and separate admin/member/customer records,
  fixed-service re-enablement and local zero-system work. MS8d3b2b1 now persists
  independent initialized roles in body 20, retaining one canonical bank/security
  owner and pure legacy decoding. Selected b2b2 now prepares Lua initial metadata,
  roles and account candidates, preserving known data and unknown historical Created.
  Base 0.158.0/runtime v152 add the provider. MS8d3b2c1 now connects canonical
  initialized authentication, HasAccount, description/reset role observations and
  checked flag/bank publication. Base 0.159.0/runtime v153 suppress known-absent
  legacy adapters and preserve fixed TYPE-0 permissions. Role edits invalidate
  cached authority. MS8d3b2c2 now activates selected preparation during new/missing
  opening, binds C++ service pages/domain guards by saved roles and supports local/
  built-in Proxy work. Local canonical flag publication creates no remote connection
  and rejects trace/monitor outcomes. Base 0.160.0/runtime v154/security-v8 version
  the singleton local evaluation input. Eighteen focused macOS checks and the app
  build pass. MS8d3b2c3a now checks default/custom local/public/test/Internal Desktop
  work, fixed bank identities, exposed disconnect, periodic credentials and exact
  fresh-process recurrence across three boundaries. Both named journeys pass with
  unchanged saved bytes/timestamps under broken changed initialization. Bank
  Finance covers canonical Go setup/cancel. Native bank customer UserID difficulty
  is now 100 in missing-bank Lua preparation under base 0.161.0; older zero/custom
  facts are retained. Five initializer/authority/pack checks pass locally.
  C3b2 now adds bank public map/link entry and InterNIC welcome/menu in C++, with
  Lua company titles, selected admission and atomic frame/connection publication.
  Synthetic and retail-asset entry/pixel/rollback/scope checks and the full Desktop
  regression pass locally. Unimplemented financial/admin/search destinations give
  explicit unavailable feedback. C3c now completes bank/InterNIC tool/reset/reopen,
  exact three-boundary fresh-process records, changed live bank-only reset policy
  and saved unknown/empty role UI checks. Default/custom journeys, both provider
  reselections and the post-flag menu callback check pass locally. The supported
  initialized-target/Proxy gate is complete; unknown read-only adapters still
  reject Go. [Continuation evidence](evidence/initialized-computers.md#ms8d3b2c3c-bank-and-internic-continuation).
  [Public entry evidence](evidence/initialized-computers.md#public-bank-and-internic-entry).
  [Initialized UI evidence](evidence/initialized-computers.md#ms8d3b2c3a-supported-initialized-ui-and-recurrence).
  [Opening/tool evidence](evidence/initialized-computers.md#ms8d3b2c2-role-routing-local-tool-and-opening).
  MS8d4a now adds selected social Commit/Proxy policy and checked four-field
  publication. Default/custom permission, fields/identity/order, mixed/bypassed
  Proxies, stale/transient-security/cancellation and fresh-process no-write checks
  pass. Academic gates now observe live bypasses through the shared query owner;
  academic kernel/UI and pack-selection checks pass. Base 0.162.0/runtime v155 add
  one provider/export without changing body 20 or catalogs. MS8d4b now connects
  social welcome/login/menu/search and four single-line fields through the shared
  C++ person-record controller. Real Proxy-earned edits, default/custom/read-only
  permissions, failure/lifetime guards, pixels and fresh-process no-write UI
  restoration pass locally. Retail rendering exposed and verified the corrected
  graphics/photos resource key shared with academic screens. The English catalog
  now has 1344 entries; gameplay/runtime/save contracts remain unchanged.
  [Screen evidence](evidence/social-security.md#ms8d4b-social-screens) and
  [edit evidence](evidence/social-security.md#ms8d4a-edit-permissions-and-checked-publication). Lost-login
  presentation remains separate. See [recurrence evidence](evidence/proxy-disable.md#ms8d3a3c-saved-breach-recurrence).
  MS8d5a now enables selected social offers through generation v6/runtime v156
  and base 0.163.0. Both native subtype/filter/payment/RNG/text contracts pass
  354 independent vectors, custom-provider/error/rollback and codec checks;
  existing academic/file generation and pack selection pass. Eight English
  recipes bring the catalog to 1352. Body 20 is unchanged.
  [Generator evidence](evidence/social-security.md#ms8d5a-selected-social-generation).
  MS8d5b1 now checks actual earned-rank and purchased-tool social play for default
  and custom Lua selections. Contact/password/search, retry, Proxy denial/work,
  editing, deferred rewards and Finance/Status/mail pass locally. Fresh processes
  restore all four fields, match full records and three controlled world/RNG/queue
  projections, and leave profile bytes/names/mtimes unchanged. The affected file
  and academic journeys also pass. MS8d5b2 now adds live social assignment before
  and after restart, changed catalog captions and both saved origins under a new
  fifteen-minute Lua rule, payment and UTF-8 objective. Three complete future
  record comparisons and two further assigned briefs match the active selection.
  Synthetic and retail-asset saved views pass without profile writes. The ordinary
  social-family acceptance gate is complete; View Logs remains separate.
  [Paid social evidence](evidence/social-security.md#ms8d5b1-paid-social-journey).
  [Live social and reselection evidence](evidence/social-security.md#ms8d5b2-live-recurrence-and-rule-reselection).
  See [social-security evidence](evidence/social-security.md).
  The next family is criminal records. MS8e1 recovers its raw fields, conditional
  draws, three ordinary objectives and the cypher/saved-challenge dependencies.
  MS8e2 now adds selected ordinary/registered criminal fields through shared
  candidate validation and a captured rating input. Native conditional draws,
  raw lists and signed count wrapping pass 234 independent vectors; custom lists,
  API/error/budget/cancellation and academic/social regressions pass. Runtime v157/
  base 0.164.0 have 36 providers/72 exports, unchanged body 20 and catalog.
  MS8e3a adds body-21 storage for an independent criminal role and optional
  cypher difficulty, separate from password difficulty. Codec/CLI, legacy and
  fresh-process publication/retry/no-write checks pass. Selected world/history
  authority and playable entry remain subsequent gates.
  Role activation, partial/final authority, Decypher, editing and generation stay
  gated behind their own checks; arrest needs a separate saved event and real
  consequences.
  [Criminal foundation](evidence/criminal-records.md#ms8e1-native-record-foundation).
  [Selected criminal records](evidence/criminal-records.md#ms8e2-selected-criminal-record-rules).
  [Criminal role storage](evidence/criminal-records.md#ms8e3a-role-and-cypher-storage).
  MS5a adds live
  generation through the saved shared event queue and event-aware clock.
  MS2c connects saved company mailbox IDs to selected routing and the existing
  deferred evaluator, including post-removal delivery and changed-display reload.
  MS2b2b connects canonical type-2 targets to company UserID/menu/file screens,
  with HUD password discovery and file copying checked through Memory and reopen.
  MS2b2a adds selected connection admission and native offline/private gateway
  screens; same-company trust uses the immediate preceding canonical computer.
  Paid ordinary default/custom jobs have the MS4 UI/restart check and MS5a adds
  recurring board/restart continuation. MS5b adds Lua-selected available-offer
  expiry with the strict 30-day boundary, native first-entry exception, saved phase
  and selected-row removal checked in the live board. MS6a adds selected failure
  candidates and checked publication. MS6b connects native confirmation,
  notification preflight and pane retirement, with default/custom outcomes checked
  in Finance/Status/MailReader after fresh-process restoration. MS7a1 stores optional
  Contact terms and raw player convictions in body 13, retaining unknown facts on
  old-record decode. MS7a2 prepares missing terms/records through selected Lua,
  preserving known facts across provider changes and fresh processes. MS7a3 adds
  selected eligibility/negotiation and checked C++ conversation state, including
  conditional RNG, assignment, explicit refusal and interruption. Terms survive
  reload without resuming a chat. MS7b connects Contact to the C++ transcript,
  reveal and choice controller, with checked agreement/refusal return to the
  board. Default/custom upfront outcomes survive fresh-process reload and appear
  in Finance/Mission UI. Local synthetic and retail-asset controller checks pass;
  physical input, audible output and native full-flow parity remain unverified.
- General-purpose tool coverage and mutable remote log banks.
- Gateway purchasing/exchange and dynamic definition discovery.
- Full multi-account simulation, charging, overdraft and legal consequences.
- Original retail-save import and arbitrary persistent Lua-provider state.
- Online pack distribution and release signing/notarization/installers.

[AUDIT.md](../AUDIT.md) tracks broader game capabilities. Keep it and the active
missions plan; neither is a completed migration checklist.

Recover each new behavior through Ghidra and implement a bounded slice using
[the development workflow](../.agents/skills/development-slice/SKILL.md).
Do not add UX Lua APIs or invent a successful action to satisfy tutorial narration.

## Historical checks

Git retains the retired plans, migration result, source-check diary and progress
log. The pre-cleanup snapshot is `1c37442a9bf77e85195d16f8be408c078cc8d89e`.
For exact historical commands, counts, revisions and limitations:

```sh
git show 1c37442:PROGRESS.md
git show 1c37442:PLAN.md
git show 1c37442:docs/TUTORIAL_PLAN.md
git show 1c37442:docs/migration-result.md
git show 1c37442:docs/migration-source.md
git show 1c37442:README.md
```

Older evidence links to the historical slice log lead here for retrieval. Their
results and pending-work statements apply to their recorded revisions. Current
status is above; native findings stay in the linked evidence and
[UPLINK-ARCHITECTURE.md](../UPLINK-ARCHITECTURE.md), and copied-code attribution
stays in [migration-source.md](migration-source.md), its inventories and NOTICE.
