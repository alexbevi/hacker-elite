# Remaining mission development

[AUDIT](../AUDIT.md) tracks delivered scope. The [missions](content/missions.md),
[mail](content/mail.md) and [save](content/sessions.md) contracts own implemented
behavior. Update this plan when the next action, acceptance criterion or blocker
changes. Put new native observations in the linked evidence record.

<a id="implementation-sequence"></a>

## Gameplay priorities

[Development status](STATUS.md#further-game-development) lists the next playable
slice. When a mission change is ready, name the player action or defect, the
expected result after saving and reopening when relevant, and any missing input.
Keep evidence and regression checks with the behavior they establish.

<a id="open-work"></a>

## Open verification

Four comparisons are waiting for evidence: the player-operated retail
GrandTour run, an unstaged kind-7 LAN save with an assigned entry page, the
aligned opening-generation capture and the legacy inbox arrival record. The
generated-offer and saved callback checks below describe the standalone
coverage available while those inputs are missing.

1. **Built-in campaign.** The [standalone Console journey](evidence/ordinary-missions.md#macos-grandtour-victory)
   exercises player-operated GrandTour through the terminal save. The
   [checkpoint replay](content/sessions.md#revelation-deadline-and-counterattack-recovery) also verifies
   defeat from the same earned launch in a separate save branch. The
   [macOS continuation](evidence/ordinary-missions.md#macos-grandtour-continuation-from-paid-shinyhammer)
   verifies the saved assignment and ending with debugger-driven infections.
   The open comparison needs a retail recording of the player-operated trigger
   from the earned assignment, the resulting outbreak or recovery checkpoint,
   and the outcome after reopening. Compare assignment, tracked infections,
   deadlines and settlement at those boundaries. Check remaining NPC
   actions, objectives, replies, grants, program handoffs and ending variants
   against their triggers and saved effects. Use the [campaign actions](content/sessions.md#campaign-agent-actions)
   and [endings](content/sessions.md#selected-campaign-endings) contracts.

   Legacy inbox ordering needs a pre-save arrival record for a notice and a
   pending submission with the same timestamp and recipient.
   [Body 42](content/npc.md#non-player-incoming-mail-storage) can encode
   opposite equal-time orders identically. Use the
   [compound reply replay](evidence/ordinary-missions.md#compound-act-4-replies-after-native-inbox-reload)
   for the known-order case.

2. **In-game LAN nodes and guarded access.** Stock kind-7 File Server entry
   needs an unstaged retail save with an assigned entry page. On that save,
   capture the layout and reachable route, enter the page with the recorded
   permissions, and check where Close returns on the same map.
   The [constructor audit](evidence/ordinary-missions.md#stock-creation-and-profile-loading)
   and [profile inventory](evidence/ordinary-missions.md#locally-saved-macos-profile-inventory)
   explain the missing input. The [staged Guest page](evidence/ordinary-missions.md#macos-file-server-controls-after-reload)
   verifies the page controls on the staged layout. The
   [synthetic main-server replay](content/authentication.md#main-server-guard-locks)
   covers the saved approach, authentication, Files and return to the hub.
   For other LAN tools and guarded routes, compare the
   [saved graph and reachable path](evidence/session-start-date.md#comparing-saved-lan-graphs-and-guarded-reach)
   before using a generated layout as evidence. Include the active node,
   staged hops and retained page in [LAN entry](content/authentication.md#external-lan-router)
   checks.

## Mission families

- **Generation.** As native constructors become available, check remaining
  no-offer paths. Compare employer draws, same-owner declines, starter redraws,
  and world changes retained on failure. Preserve unsupported branches'
  probability.
  Use the [dispatch evidence](evidence/ordinary-missions.md#where-offers-come-from),
  [weighted endpoints](evidence/ordinary-missions.md#weighted-no-offer-endpoints-across-builds),
  [financial cases](evidence/financial-missions.md) and
  [scheduled generation contract](content/missions.md#scheduled-world-events).
  The [empty-bank fixture](evidence/financial-missions.md#public-bank-birth-before-an-empty-account-assertion)
  already covers scheduled births, declines and the next saved tick for both
  affected types.
- **Admission and continuation.** Verify board visibility, Accept, Contact,
  failure, expiry and NPC uptake independently for each affected family and
  deadline. Follow the same offer ID across the board, assignment or NPC queue,
  and the next saved boundary. Preserve the scope limits of the
  [account-change journey](evidence/account-change-missions.md#generated-paid-ui-continuation)
  and [career checks](testing/recipes.md#career-progression).
  The [Frame User check](content/missions.md#frame-user-generation) covers
  Accept, Contact, expiry and a saved NPC attempt from copies of the same
  generated offer. The [Remove Computer check](content/missions.md#remove-computer-generation)
  also verifies expiry of a generated offer while retaining its mainframe.
  The [generated record-offer checks](content/missions.md#ordinary-generation-context)
  cover expiry and saved NPC attempts for academic, Social Security and
  criminal-record offers, plus separate Accept and Contact saves for a
  generated offer of each kind.
  The [ALL-file theft](content/missions.md#live-all-theft-generation)
  and [deletion](content/missions.md#live-all-deletion-generation) checks
  verify Accept, Contact, expiry and saved NPC attempts for generated offers.
  The [financial-offer check](content/missions.md#ordinary-generation-context)
  covers Accept, Contact, expiry and saved NPC attempts for Balance, Loan and
  TraceTransfer. All four paths preserve the TraceTransfer settlement made
  during generation.
  The [single-file check](content/missions.md#single-file-target-selection)
  covers Accept, Contact, expiry and saved NPC attempts for generated theft
  and deletion offers.
  The [Trace Hacker checks](content/missions.md#offer-ageing-and-expiry)
  cover both saved orders for tied expiry and NPC dispatch, Player refusal
  for a generated self-trace, and saved Accept and Contact for a generated
  offer naming another Agent.

## Native fidelity gates

- **Opening and live scheduler.** Compare construction, warm-up, registration
  and live updates at the same boundaries. Record the build, input stream,
  adapters, scheduler passes and save/reopen point. Distinguish
  [macOS opening draws](evidence/session-start-date.md#recorded-macos-opening-draws)
  from the Linux two-pass scheduler. The existing Linux comparisons reach
  Act 6 for [seed 7](evidence/session-start-date.md#seeded-linux-registered-ticks-through-act-6)
  and [seed 123456](evidence/session-start-date.md#independent-linux-unaligned-ending-at-seed-123456).
  Full draw parity and [other breach inputs](evidence/session-start-date.md#matching-the-three-confirmed-breaches)
  remain open. The [seed-7 first-offer comparison](evidence/session-start-date.md#seed-7-initial-board-and-first-tracetransfer)
  separates the unadapted opening from the captured-input board comparison.
  The equal numeric seed produces different streams from draw one. To isolate
  a remaining constructor difference, align the pre-attempt employer slots
  and bank state and compare request bounds under a shared sample stream.
  The retained type-only substitution differs at the first employer sample
  and cannot locate a differing constructor request. The
  [opening generation probe](TESTING.md#compare-opening-generation-requests)
  observes either a saved checkpoint or the New Game boundary before initial
  generation. It retains parent RNG requests separately from the preorder
  setup budget. Its report comparison checks the computer roster and the
  account order within each bank before checking the requests. The retained
  macOS comparison gives the draw span for the first attempt. The comparison
  needs a pre-attempt capture with ordered
  employer slots and canonical bank/account state, plus the ordered request
  bounds and results under the shared stream. A draw span alone leaves this
  comparison open.
- **Callback effects.** Check person and computer updates, notification triggers
  and plot outcomes. Observe replies, grants, Agent status at investigator
  selection and birth, and scene-appended logs. For each new plot callback,
  check equal-date ordering against the nine ordinary notifications across reload.
  The inquiry doubts, inquiry response, investigator selection at the
  inquiry loss, warning delivery and report, the Act 3 incident, program version
  report, Arunmor findings, federal investigation, Tracer issue and expiry,
  Darwin issue,
  the Arunmor controlled-test handoff and expiry, Jury target selection,
  Infiltration issue and expiry, ShinyHammer issue, the launch warning,
  GrandTour launch and victory, the outbreak report, the outbreak-window
  closure, CounterAttack outbreak stop, the containment report, the six
  [Act 4 result bulletins](content/sessions.md#current-campaign-phase) and the
  three Act 6 investigation reports already have both saved orders. The
  [inquiry home closure](content/sessions.md#closing-the-inquiry-home) covers
  both orders from the saved warning cancellation. The
  [first unaligned Arunmor launch](content/sessions.md#campaign-scene-infection-launches)
  covers recovery when the security sweep follows the launch. The
  [earned Maiden Flight counteroffer](content/mail.md#maiden-flight-contact-and-counteroffer)
  covers both saved orders and retains the separate launch deadline. The
  [opening inquiry](content/sessions.md#first-campaign-scene) checks the
  equal-score ranking and lead's home in both saved orders. The
  [queued opening scene](content/sessions.md#campaign-scene-queue) preserves
  both scene 2 deadlines in each saved order. The
  [Agent Directory launch replay](content/tasks.md#agent-directory-launch-rule)
  checks both orders from two saved launches and verifies the issued
  assignment against its delivery account. The [Directory retirement
  replay](content/sessions.md#campaign-agent-status) also covers both orders
  with the Agent attempt and all nine ordinary notifications. The
  [focused recovery replay](testing/recipes.md#counterattack-resume) checks the
  two CounterAttack callbacks from the earned raid save.
  See [opening callbacks](evidence/session-start-date.md#opening-notifications-and-object-updates),
  [parallel deadlines](content/sessions.md#campaign-scene-queue) and
  [investigator selection](evidence/ordinary-missions.md#investigator-selection-at-the-inquiry-loss-deadline).
- Use [focused checks](TESTING.md). A new recurring family must meet the
  [default and custom gameplay acceptance](script-boundary.md#required-gameplay-acceptance).
  Verify stale or failed publication for rules that change multiple owners.
