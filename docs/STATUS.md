# Development status

[AUDIT](../AUDIT.md) tracks game coverage. [The runtime inventory](runtime-inventory.md)
points to code and checks. The work below covers open acceptance and development
priorities.

## Open acceptance and reported defects

| Item | What remains |
| --- | --- |
| Login latency | Restore shares the initial decoded snapshot and skips decoding unchanged slot bytes during publication. Actor-history phases share one private candidate and two complete validations. Default missing history now uses one preservation query per domain; legacy/custom per-actor policies keep isolated VMs. Synthetic comparisons and v2 phase diagnostics cover the mechanisms; interactive login timing remains unmeasured. |
| Click latency | Prepared mail and Decrypter work check live values for freshness. Mail keeps one capacity encode, and Decrypter prepares only the changed bank. Focused tests count encodes for Contact reads, market version switches and file work. The frame loop can report slow input, update, draw and present phases. Interactive timing on a played save remains open. |
| Session ownership | Speed, world dispatch, and mail enter through typed session commands. World updates now wait for an explicit presentation reply tied to a session revision and proposal sequence. Desktop publishes owned header, notification and file-tool window values. Other views and task windows still read the session on the SDL thread. Disconnected Very Fast due ticks with the bundled gameplay providers use a serial worker. Connected ticks and task execution still run on SDL. |
| Very Fast latency | Empty live sweeps avoid whole-world snapshots. Due events skip empty recipient preparation and reuse validation of unchanged profile identity. World diagnostics time slow dispatch stages and scheduled events. Interactive speed during due events and the reported paused draw/present delays remain open. [Clock mapping](evidence/session-clock.md#very-fast-dispatch). |
| Installed Cocoa walkthrough | Check default/custom views, focus, movement, cleanup and restore. Generated pointer coordinates missed controls; resolve delivery or use physical input. [Record](evidence/cocoa-input-readiness.md). |
| Physical input and IME | Physical typing, composition/cancellation, candidate selection and CJK remain unverified. Generated input is not physical-input evidence. [Delivery checks](evidence/cocoa-input-readiness.md#composition-event-delivery-2026-11-13). |
| Tutorial CPU row | Reproduce the reported missing row at the CPU/Finance lesson. Synthetic and Metal checks show the row; the original failure remains unexplained. [Checks](evidence/hud-cpu.md). |
| Intro stutter and audible output | Listen on a real device for intro/music continuity and tutorial/UI cues. Decoder/refill and dummy-audio checks do not resolve the report. [Mechanism](evidence/audio-output.md). |

Start acceptance work with the Cocoa walkthrough. Obtain physical-input and
listening observations separately. During development, run only local macOS
checks under the [verification policy](../ARCHITECTURE.md#development-verification)
and [test-selection policy](TESTING.md).

## Further game development

- Internal Services orders CPUs, memory, modems and security devices. Installation
  and refunds continue from a saved order. Security installations add a driver
  to gateway memory when space permits. The Drivers menu launches Motion Sensor
  and Gateway Nuke. [Gateway exchanges](content/services.md#gateway-exchanges)
  can be ordered at Internal Services and installed by logging back in after
  the Ready mail. [Hardware upgrades](content/services.md#hardware-upgrades).
- Connection Analysis draws the mounted device bitmaps on an animated route.
  Proxy, Firewall and Monitor Bypass use its device icons to target the current
  host. The Global Criminal Database and company Internal Services Security pages
  show device levels under the administrator grant. Remote Security page toggles
  remain open. [Analyser evidence](evidence/software-market.md#connection-analysis-hud)
  · [Security page evidence](evidence/criminal-authentication.md#remote-security-settings).
- Follow the [mission plan](MISSIONS_PLAN.md) for incomplete mission families.
  The [saved LAN graph comparison](evidence/session-start-date.md#comparing-saved-lan-graphs-and-guarded-reach)
  tracks remaining layout differences. Generated router entrances and
  shared main-server exits keep their [rotated link anchors](evidence/session-start-date.md#generated-lan-entrance-and-exit-anchors).
  Saved wires draw their discovered endpoints independently of node
  discovery. Staged wire highlights use the first occurrence of each node
  and distinguish the portion the administrator has followed.
  [LAN rendering](content/authentication.md#lan-administrator-pursuit).
  Choice-4 radio transmitters are reachable before the terminal lock opens.
  The [tracing plan](TRACING_PLAN.md) maps implemented diagnostics and acceptance.
  [Mounted LAN startup](content/world.md#mounted-lan-definitions) creates the
  company and supported authored network after the initial offer attempts and
  ordinary company officials. The first save retains its router order, coordinates,
  anchors, declared or generated modem numbers, subnet references,
  radio frequencies, parallel and loopback links, and notes on eligible status
  pages. Startup skips a LAN definition whose subnet guard refers to a missing
  allowed node. Later modem placements check earlier dial-up positions.
  Router, hub and open-lock status pages reveal their body and note over two
  seconds. The router uses that timing without the LAN View upgrade.
  Untunable receivers retain their wired routes and status notes. Internal
  Services, mainframe and LAN constructors draw
  [background log sources](content/world.md#generated-computer-log-sources) in
  address-tree order.
  Default ALL-deletion parent generation, selected source/file factories and
  running-computer destruction news are implemented. The [Internal Services news reader](content/services.md#internal-services-news-reader)
  displays saved deletion reports after default and replacement recent-hack
  updates. Date and Subject head the list, and selected articles reveal below
  it over two seconds.
  [Saved mission generation](content/missions.md#scheduled-world-events)
  gives each pending event one attempt and retains its successor even when
  no offer results.
  [Type-8 housekeeping](content/missions.md#type-8-housekeeping) ages computer logs and news before available offers. Paid default/custom ordinary
  type-2 journeys now retain pending news, rewards and two generation boundaries
  across saved restarts. The [paid mainframe deletion journey](evidence/file-deleter.md#paid-mainframe-all-deletion)
  checks private access, real file removal, pending-news restart and payment under
  default and replacement rules. The [paid mainframe theft journey](evidence/all-file-theft.md#paid-mainframe-all-theft)
  checks private access, batch copies and decryption, earned delivery and saved
  payment under both rulesets. [Paid generated LAN theft](evidence/all-file-theft.md#paid-generated-lan-all-theft)
  and [deletion](evidence/file-deleter.md#paid-generated-lan-all-deletion) cover LAN
  discovery, main-server file access, payment and recurrence.
  [Captured external LAN routers](content/authentication.md#external-lan-router)
  open through normal dialling and retain their layout across saved restart.
  LAN View can stage and traverse captured unprotected hub paths. Full size
  mode pans saved node positions and wire anchors together. New
  [level-zero](evidence/ordinary-missions.md#level-zero-node-positions-and-anchors)
  and [level-one sections](evidence/ordinary-missions.md#level-one-node-positions-and-anchors)
  use the original local coordinates and wire anchors. The
  [level-two](evidence/ordinary-missions.md#default-level-two-layouts)
  and [upper-tier layouts](evidence/ordinary-missions.md#default-level-three-and-four-layouts)
  also use the original section placements, joining wires and pivots. Inspecting
  a visible Unknown node shows its kind and reveals a description over two
  seconds while preserving the staged selection.
  Reopening LAN View restores a retracted active hop when its link and
  guards allow it.
  Inspecting a visible main server marks its guards at any discovery level.
  Inspecting a lock marks its authentication servers and isolation bridges.
  An authentication server's preview marks the lock in its first slot.
  An isolation bridge's preview labels its two lock slots. A restricted node's
  preview underlines its allowed subnets. [LAN Scan](content/tasks.md#lan-scan)
  publishes saved node discoveries on captured topologies and finishes at the
  gateway with an empty progress bar. [LAN Probe](content/tasks.md#lan-probe)
  identifies nodes and reveals partial and full links through the live LAN View.
  Probe, Force and Spoof keep their targets when a redial reaches the same LAN
  between CPU dispatches. [Force](content/tasks.md#lan-force) also finishes
  work on its original lock after dialling another destination. A public
  connection can announce the alert on the installed LAN View control while
  the monitor has no active path.
  [Spoof](content/tasks.md#lan-spoof) completes on its captured node after
  a redial. The connected LAN checks the resulting ID against its own subnets.
  Probe also keeps its captured topology after a redial. The active monitor
  supplies link admission, and a public connection finishes with the
  captured wires undiscovered.
  Authored link anchors persist and draw at the discovered endpoints after reopening.
  [Captured LAN main servers](content/authentication.md#captured-lan-main-server)
  use a staged path, password/voice checks and scoped Files, Logs and Console.
  Entering a [page-less File Server](content/authentication.md#saved-lan-file-server-without-an-entry-page)
  keeps prior Files, computer Logs, Console and LAN authentication screens
  visible while clearing their authority. A retained transmitter can finish
  its signal. Retained bridge and authentication dialogs draw their lock
  controls. Main-server, log-server, terminal and authentication-server
  welcomes retain OK. Log-server and terminal welcomes open their password
  prompts after the hop. Open log-server, terminal and modem prompts keep
  their input and Password Breaker target and open their success pages
  without leaving the active node. The retained authentication-server
  welcome, password and cypher can proceed to its lock dialog. Lock commands
  require the active controller and its grant. The retained main-server
  welcome and password/voice checks can open Files, Logs and Console at
  their granted security levels. The menu completes its opening animation
  after a hop revokes the grant. Its enabled rows can still open Files,
  Logs and Console as Guest. Files and Console add paired entry logs. Close
  on retained Files or Logs and Exit from a retained Console return to the
  main menu with its service rows disabled. Retained Files rows record paired
  access logs. Retained Files and Logs hand tools the physical LAN banks
  subject to the Firewall and Proxy checks. A retained Console keeps input and
  runs queued commands on the physical LAN. World updates continue.
  Main and log server welcomes reveal over two seconds. OK or Return can
  open their authentication gates while the text is still appearing.
  Missing-kernel shutdown disconnects while leaving the LAN running.
  LAN View shows the administrator's alert, pursuit and arrival phases.
  [Administrator pursuit](content/authentication.md#lan-administrator-pursuit)
  follows the captured route, starts an active trace and can disconnect the
  Player and schedule a saved NPC investigation.
  The default pursuit checks its timer on admitted world ticks. The monitor
  can start a trace before a same-tick LAN catch. The
  physical trace advances only if pursuit leaves the Player connected.
  [Due radio replies](evidence/ordinary-missions.md#radio-reply-on-a-pursuit-tick)
  enter the receiver before pursuit checks the active node.
  Computer activity runs first and can disconnect the Player before either trace update.
  Connected recipient mail runs on either side of the Player's trace according
  to the captured person tree.
  [LAN Force](content/tasks.md#lan-force) opens a selected lock and wakes a
  dormant administrator. The primary lock state survives reload.
  [Dedicated LAN log servers](content/authentication.md#captured-lan-log-servers)
  wake pursuit on entry and give scoped access to the physical log bank after
  their node-local password is accepted.
  [Captured fax printers and session key servers](content/authentication.md#captured-fax-printers-and-session-key-servers)
  show node status and retain authored fax clues across reload.
  The [kind-7 LAN File Server audit](evidence/ordinary-missions.md#stock-creation-and-profile-loading)
  found no stock creation path in the inspected retail builds.
  [Saved nodes without an entry page](content/authentication.md#saved-lan-file-server-without-an-entry-page)
  retain the current page and start pursuit. An unstaged capture with an
  assigned page and its permissions remains open.
  [Captured dial-up entry](content/authentication.md#lan-dial-up-entry) uses the
  modem node and the owning computer's logs. LAN View and Reset use its
  separate password challenge. Direct dialling and password acceptance reveal
  the modem status and note over two seconds. [Captured terminals](content/authentication.md#captured-lan-terminals)
  open their own password field and return to a scoped success page.
  [Captured authentication servers and locks](content/authentication.md#captured-lan-authentication-servers-and-locks)
  gate staged traversal and probe discovery until the assigned lock is open.
  [The selected LAN factory](content/world.md#selected-lan-creation) stages the
  all seven level-zero layouts. [LAN Spoof](content/tasks.md#lan-spoof) admits
  new paths and probe work when its live identity matches the restricted
  node's allowed list. The [first three level-one layouts](evidence/ordinary-missions.md#level-one-guarded-lan-layouts)
  combine authentication, subnet restrictions and bridge controls. A fourth
  [reveals its modem number after terminal authentication](evidence/ordinary-missions.md#level-one-terminal-dial-up-note).
  [Level-one radio choices](evidence/ordinary-missions.md#default-radio-layouts)
  use original routes with one receiver each. One puts the clue before
  the transmitter's lock. The other chooses one of three terminals behind
  the lock. Repeated Test Signal activation advances the pending sequence.
  Changing transmitters retires the previous signal. The factory supports
  all six level-one choices. [Main-server guard locks](content/authentication.md#main-server-guard-locks)
  gate traversal and link discovery in authored topologies. Multiple main
  servers keep separate guards, passwords and challenge progress. LAN Probe can
  finish on inaccessible nodes without captured link parameters. The four [level-two layouts](evidence/ordinary-missions.md#default-level-two-layouts)
  compose lower-level sections with cross-branch authentication, a serial
  merge, or three separate main-server guards.
  A terminal can display [up to three receiver frequencies](content/authentication.md#lan-radio)
  after password acceptance. A successful hop closes LAN View and presents the
  receiver status page, which reveals its body and note over two seconds. A
  second hop to the same receiver keeps the intervening route.
  [Levels 3 and 4](evidence/ordinary-missions.md#default-level-three-and-four-layouts)
  share four routes. Choice 0 joins four sections with two temporary merges.
  Choice 1 draws three level-one sections with separate
  clue, lock control and dial-up branches. Choice 2 merges three radio
  branches with separate main-server guards. Choice 3 draws one level-zero
  and two level-one sections in series. The selected factory covers all five
  security levels. [Ordinary startup](evidence/ordinary-missions.md#ordinary-company-lan-population)
  saves one generated mainframe and LAN per ordinary company. Companies add
  [access terminals](evidence/ordinary-missions.md#ordinary-company-access-terminals)
  by size. [New games create the local gateway first](content/world.md#fixed-services-during-session-opening),
  then generate Government's Internal Services, mainframe and LAN with their
  own contents before the record databases. The [ordered warm-up](content/sessions.md#session-starting-date-and-world-warm-up)
  uses the native localhost reservation and saves the chosen gateway city.
  The default factories use [scaled coordinate draws](evidence/session-start-date.md#scaled-world-placement)
  for company, fixed-service, record, personal and financial locations.
  Their [generated addresses and voice-phone numbers](evidence/session-start-date.md#generated-world-addresses)
  use scaled fields in native draw order.
  The [Linux New Game comparison](evidence/session-start-date.md#linux-first-placement-with-seeded-libc-draws)
  matches the first location and winning-code mask for two seeds on
  shared samples. The [seed-7 construction replay](evidence/session-start-date.md#seeded-linux-opening-through-government-and-the-fixed-sites)
  matches Government's services and the first fixed sites through
  Protovision's location. The [first Player connection replay](evidence/session-start-date.md#seeded-linux-opening-through-the-first-player-connection)
  matches the later fixed sites, pending bank and paired opening logs
  before ordinary-company generation. The [company replay](evidence/session-start-date.md#seeded-linux-opening-through-the-company-cohorts)
  matches 30 ordinary companies and seven banks through the population
  handoff. The [seeded population replay](evidence/session-start-date.md#seeded-linux-opening-through-population)
  matches 80 births and their records through the first mission-generation
  call. The [seeded board and officials replay](evidence/session-start-date.md#seeded-linux-initial-mission-board-and-company-officials)
  matches all 20 opening offers in board order and both officials for each
  of 121 companies. The [authored LAN and opening-events replay](evidence/session-start-date.md#seeded-linux-authored-lan-and-opening-events)
  matches Sample LAN loading, plot-company sites and the opening deadlines.
  The [first computer activity pass](evidence/session-start-date.md#seeded-linux-first-warm-up-computer-activity)
  matches 387 updates. The [first due-event replay](evidence/session-start-date.md#seeded-linux-first-warm-up-due-events)
  matches seven callbacks, their successor deadlines and the first scheduled offer.
  The [warm-up calendar replay](evidence/session-start-date.md#seeded-linux-warm-up-calendar)
  matches the remaining sweeps before registration. The [seeded registration replay](evidence/session-start-date.md#seeded-linux-registration-and-first-standalone-save)
  matches the first menu update, registration handoff and pending queue.
  The first standalone save reopens with the account, offer order and pending
  events in place. The [registered inquiry replay](evidence/session-start-date.md#seeded-linux-registered-ticks-through-the-inquiry)
  matches 21 live callbacks through Act 1 scene 2 and the resulting queue.
  The [scene 3 continuation](evidence/session-start-date.md#seeded-linux-registered-ticks-through-act-1-scene-3)
  matches 17 more callbacks, the runner-up bulletin and the scene 4 deadline.
  The [April response replay](evidence/session-start-date.md#seeded-linux-april-notifications-and-act-1-scene-4)
  matches the monthly debit, the three ARC mainframe logs and the scene 5 deadline.
  The [April expiry replay](evidence/session-start-date.md#seeded-linux-april-offer-expiry)
  matches 570 aged log pairs. The [scene 5 replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-1-scene-5)
  matches 13 callbacks, eight retained log pairs, the home deposit, the
  board and the scene 7 deadline. The standalone save reopens with both
  pending mail rows. The [scene 7 replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-1-scene-7)
  matches 12 callbacks, the warning and its grants, retirement of the
  second mail row and the scene 8 deadline. The [scene 8 replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-1-scene-8)
  matches eleven callbacks, the formal warning bulletin and the home closure
  deadline. The Player's original warning and grants survive reopening.
  The [home closure replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-2-scene-1)
  matches 12 callbacks, the closed home and the Revelation 1.0 update.
  The standalone save retains the prior warning and grants and the Act 2 launch deadline.
  The [Act 2 launch replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-2-scene-2)
  matches 14 callbacks, the launch and recovery of Arunmor Internal Services,
  its bulletin and Faith 0.2. The recovered site and Act 3 deadline survive reopening.
  The [Act 3 incident replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-3-scene-1)
  matches eleven callbacks, the objective expiry check and unaligned bulletin.
  The standalone save retains the existing assignment and version report deadline.
  The [version report replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-3-scene-2)
  matches eleven callbacks, both bulletins, the report installation and
  the findings deadline. Standalone reopens with Faith and Revelation in order.
  The [findings replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-3-scene-3)
  matches eleven callbacks, the unaligned bulletin and the investigation deadline.
  The findings and earlier version report survive reopening.
  The [federal bulletin replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-3-scene-4)
  matches thirteen callbacks, the saved lead's name in the bulletin and the Act 4
  deadline. Standalone reopens with those results and the earlier reports.
  The [Tracer board replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-1)
  matches ten callbacks, the unaccepted offer, its delivery account and file,
  and both successors. The offer and delivery setup survive reopening.
  The [May expiry replay](evidence/session-start-date.md#seeded-linux-may-offer-expiry)
  matches ten callbacks, twenty retired log rows and two retired news items.
  Standalone reopens with the Tracer offer and both campaign deadlines.
  The [Darwin replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-7)
  matches eleven callbacks, the Revelation 3.0 update and both new deadlines.
  Standalone reopens with the update, resolution flag and Tracer offer.
  The [Digital Life replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-10)
  matches ten callbacks and the dated bulletin. Standalone reopens with the
  bulletin, Tracer offer and both pending Act 4 deadlines.
  The [Tracer expiry replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-13)
  matches twelve callbacks, the removed board offer, Faith 1.2 and the
  intrusion deadline. The delivery account and file survive reopening.
  The [intrusion bulletin replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-4)
  matches ten callbacks, the dated report and the next Act 4 deadline.
  Standalone reopens with the report and the earlier Tracer expiry outcome.
  The [11 May housekeeping replay](evidence/session-start-date.md#seeded-linux-11-may-offer-expiry)
  matches ten callbacks, seventy-four retired log rows and one retired news
  item. The pending Leader dispatch survives reopening.
  The [Leader board replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-2)
  matches ten callbacks, the unaccepted offer and both successors. The
  Revelation executable and account reopen alongside the Tracer delivery.
  The [15 May recent-hack replay](evidence/session-start-date.md#seeded-linux-15-may-recent-hack-check)
  matches eleven callbacks, 403 counter visits and the pending arrest and
  warning. Standalone reopens with the Leader offer and Jury deadline.
  The [Jury replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-8)
  matches thirteen callbacks, the NPC arrest bulletin, the Faith reduction
  and both new deadlines. The Leader offer and its expiry survive reopening.
  The [Jury bulletin replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-11)
  matches eleven callbacks and the dated arrest bulletin. Standalone reopens
  with the bulletin, Leader offer and both pending Act 4 deadlines.
  The [18 May housekeeping replay](evidence/session-start-date.md#seeded-linux-18-may-offer-expiry)
  matches eleven callbacks, eight retired log rows and the retired April
  warning bulletin. The warning mail, grants and Leader offer survive reopening.
  The [Leader expiry replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-14)
  matches eleven callbacks, the expired offer, Faith 1.2 and the follow-up
  deadline. Both campaign deadlines and the delivery setup survive reopening.
  The [Leader arrest bulletin replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-5)
  matches ten callbacks and the bulletin. The expiry outcome and Infiltration
  deadline survive reopening.
  The [Infiltration replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-3)
  matches ten callbacks, the board offer, all nine research fragments and
  both deadlines. The standalone save reopened with the earlier deliveries.
  The [22 May counter replay](evidence/session-start-date.md#seeded-linux-22-may-recent-hack-check)
  matches eleven callbacks, 404 computer visits and the 1 June deadline.
  The Infiltration offer and both plot events survive reopening.
  The [loan replay](evidence/session-start-date.md#seeded-linux-registered-loan-interest)
  matches the 101-credit charge, Player notice and 24 June deadline.
  The standalone save reopened with the compounded loan and both notices.
  The [Shiny Hammer replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-9)
  matches the unaligned resolution, Faith 0.2 and both queued successors.
  The [Shiny Hammer bulletin replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-12)
  matches publication on the first eligible world update. The Infiltration
  offer and both pending plot events survive reopening.
  The [25 May housekeeping replay](evidence/session-start-date.md#seeded-linux-25-may-offer-expiry)
  matches nine callbacks, fourteen retired log rows and one retired offer.
  The Infiltration offer and both plot deadlines survive reopening.
  The [Infiltration expiry replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-15)
  matches the expired offer, Faith 2.2, the delivery data and both plot
  deadlines through a fresh standalone reopen.
  The [Infiltration bulletin replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-4-scene-6)
  matches nine callbacks and publication after the world update gate.
  The delivery data and the Act 5 deadline survive reopening.
  The [June company growth replay](evidence/session-start-date.md#seeded-linux-1-june-company-growth)
  matches eleven callbacks, 128 company records and the 1 July deadline.
  The two 1 June notifications and the Act 5 deadline survive reopening.
  The [1 June notification replay](evidence/session-start-date.md#seeded-linux-1-june-membership-and-counter-checks)
  matches twelve callbacks, the 300-credit debit and nineteen changed
  counter rows. Both successor deadlines survive reopening.
  The [2 June housekeeping replay](evidence/session-start-date.md#seeded-linux-2-june-offer-expiry)
  matches ten callbacks, three retired offers, eleven retired news items
  and four retired log rows. The next campaign deadline survives reopening.
  The [Act 5 warning replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-5-scene-1)
  matches eleven callbacks, the dated warning and the queued launch.
  The standalone save reopened with the earlier Infiltration resolution.
  The [unaligned launch replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-5-scene-2)
  matches nine callbacks and the unaligned launch's damage-report deadline.
  The versions and empty infection list survive reopening.
  The [damage report replay](evidence/session-start-date.md#seeded-linux-registered-tick-through-act-5-scene-4)
  matches nine callbacks, the damage report and the first investigation
  deadline. The report and deadline survive reopening.
  The [seeded ending replay](evidence/session-start-date.md#seeded-linux-registered-ticks-through-act-6)
  matches the three investigation reports and the final reopened state.
  Ten ordinary events remain queued after the campaign's final report.
  The [production Linux stream](evidence/session-start-date.md#resuming-the-production-linux-stream-from-the-game-save)
  matches seed-7 registration and all 46 live ticks through Act 6 using the
  standalone save alone. The [independent seed-123456 opening](evidence/session-start-date.md#independent-linux-opening-at-seed-123456)
  matches through registration and the first reopened save. The
  [independent registered replay](evidence/session-start-date.md#independent-linux-unaligned-ending-at-seed-123456)
  matches forty-four live ticks through the unaligned ending. The final
  standalone save reopened with four ending reports, ten ordinary events
  and all nine Infiltration fragments.
  Scheduled births during warm-up use the opening's placement mask and data source.
  Phased world creation records the first Uplink connection in both computer
  log banks before ordinary company generation.
  Fixed services, company factories and all three record databases retry vacant
  wordlist slots with [scaled draws](evidence/password-administration.md#scaled-credential-draws).
  Scheduled security resets use the same draws for rotated
  passwords and keep separate deadlines through [paired dispatch and reload](evidence/session-start-date.md#paired-security-checks-across-reload).
  Computer investigations and
  ALL theft delivery use them for temporary credentials. Financial generation
  uses them for bank administration and individual accounts. InterNIC and Player-bank
  challenges draw during fixed construction, before ordinary companies.
  [Bank companies](evidence/financial-missions.md#selected-financial-preparation)
  generate their mainframes and LANs before their public banks. [Default opening](content/financial-world.md#financial-session-opening)
  creates the bank companies before people and agents. Full warm-up carries
  unused ordinary-company prefixes and reusable suffixes into bank creation.
  Repeated bank names keep distinct saved companies, with first-match sizing
  for named services. The [Linux bank replay](evidence/session-start-date.md#linux-opening-through-the-bank-companies)
  checks all seven banks before warm-up. The [population replay](evidence/session-start-date.md#linux-opening-through-the-population)
  matches all 80 births and four records per person. The
  [opening offer replay](evidence/session-start-date.md#first-two-linux-opening-offers)
  includes type-zero personal owners in the company draw.
  The [complete batch and official assignments](evidence/session-start-date.md#linux-complete-initial-batch-and-company-officials)
  match 19 offers and 242 official selections. The
  [Sample Company handoff](evidence/session-start-date.md#linux-authored-sample-company-handoff)
  matches its facilities, both officials and the authored LAN topology.
  The [plot-company comparison](evidence/session-start-date.md#linux-opening-plot-company-construction)
  matches 32 site placements and six officials. The
  [scene 2 deadline](evidence/session-start-date.md#linux-scene-2-deadline-after-plot-company-construction)
  matches the native first campaign date and RNG state. The
  [first warm-up activity pass](evidence/session-start-date.md#linux-first-warm-up-computer-activity)
  matches the computer traversal before the first scheduled callbacks.
  The [first company-growth callback](evidence/session-start-date.md#linux-first-scheduled-company-growth)
  matches all 128 company histories. The
  [first scheduled offer](evidence/session-start-date.md#linux-first-scheduled-offer-during-warm-up)
  matches the live offer and its successor. The
  [first security and mission due checks](evidence/session-start-date.md#linux-first-security-and-mission-due-checks)
  match on the resulting world. The [first NPC, housekeeping and loan-interest checks](evidence/session-start-date.md#linux-first-npc-dispatch-housekeeping-and-loan-interest)
  match their effects and successors. The [second sweep entry and computer pass](evidence/session-start-date.md#linux-second-warm-up-entry-and-computer-activity)
  match the date, RNG and log pairs. The [second notification batch](evidence/session-start-date.md#linux-second-warm-up-notification-batch)
  matches both passes, both NPC selections and both offers. The [first starter offer](evidence/session-start-date.md#linux-first-warm-up-starter-offer)
  matches through the [third computer pass](evidence/session-start-date.md#linux-third-warm-up-computer-activity).
  The [standalone replay](evidence/session-start-date.md#standalone-first-save-endpoint-for-the-linux-replay-inputs)
  reaches registration, first save and reopen. The [continued native replay](evidence/session-start-date.md#linux-third-and-fourth-warm-up-notifications)
  matches the third and fourth notification batches and the fifth
  computer pass. The [first NPC transfer](evidence/session-start-date.md#linux-first-npc-assignment-during-warm-up)
  matches through consumption of the single-file objective. The [continued warm-up](evidence/session-start-date.md#linux-warm-up-through-the-first-npc-connection)
  matches the first connected NPC theft and the following security reset
  in sweep nine. The [next callback batches](evidence/session-start-date.md#linux-warm-up-after-the-first-connected-theft)
  match ambient file creation and the first ALL-files deletion in
  sweep nineteen. The [remaining warm-up comparison](evidence/session-start-date.md#linux-warm-up-after-the-first-all-files-deletion)
  matches the deletion report, investigation offer and callbacks through
  the last sweep. The [pre-registration check](evidence/session-start-date.md#linux-pre-registration-update-and-account-allocation)
  matches the next update, pending schedule and account draw. The
  [registration callback replay](evidence/session-start-date.md#linux-registration-records-and-welcome-handoff)
  matches the records, opening handoff and gateway move. The
  [native scheduler round trip](evidence/session-start-date.md#linux-first-save-scheduler-round-trip)
  preserves all 11 pending events. The [Player and bank round trips](evidence/session-start-date.md#linux-first-save-player-and-bank-round-trips)
  preserve the account, its reference and opening grants. The
  [combined native profile](evidence/session-start-date.md#linux-native-profile-publication-and-cold-reopen)
  publishes and cold-reopens a fixture containing those owners. The
  [generated World registry check](evidence/session-start-date.md#linux-generated-world-registries-and-location-save)
  matches all four rosters and round-trips 412 locations and their
  modem bindings. The [generated Company round trip](evidence/session-start-date.md#linux-generated-company-tree-and-uplink-lists)
  preserves all 128 company records and Uplink's saved lists. The
  [generated Person round trip](evidence/session-start-date.md#linux-generated-person-tree-and-retained-assignments)
  preserves all 128 actors, remembered grants, retained assignments and the
  starter Gateway. The [Computer file and log round trip](evidence/session-start-date.md#linux-generated-computer-fields-files-and-opening-logs)
  preserves matched Computer fields, file allocation and paired logs.
  The [Computer record and account round trip](evidence/session-start-date.md#linux-generated-computer-record-banks-and-bank-accounts)
  preserves all record fields, bank accounts and receipts. The
  [Computer security and LAN round trip](evidence/session-start-date.md#linux-generated-computer-security-devices-and-lan-graphs)
  preserves security devices and all 44 LAN graphs. The
  [Computer screen round trip](evidence/session-start-date.md#linux-generated-computer-screen-payloads)
  preserves all 2,635 native screens and their terminal notes. The
  [full native profile check](evidence/session-start-date.md#linux-full-opening-profile-publication-and-cold-reopen)
  adds the Gateway pages and verifies all four World trees, 11 pending
  events and 14 modem aliases through a fresh native App reopen.
  [Scaled account draws](evidence/financial-missions.md#scaled-account-number-draws)
  cover bank cursors, Player registration and public account creation.
  [Opening company name pools](content/financial-world.md#opening-company-name-pools)
  The selected public-bank factory captures administration passwords at birth,
  so later preparation skips those draws. [Public bank factory](content/world.md#selected-public-bank-creation)
  The same opening seeds the ordinary and bank companies' Internal Services
  files and paired logs before their administrator passwords. [Internal Services creation](content/world.md#selected-internal-services-creation)
  [Constructor file and log draws](evidence/ordinary-missions.md#scaled-constructor-file-and-log-draws)
  use the native scale for file metadata and log source slots.
  The [record sequence](content/records.md#new-session-record-opening)
  prepares social, criminal, academic and financial records during each
  person's creation. [Social Security fields](evidence/session-start-date.md#social-security-birth-dates)
  use scaled draws in Linux order. [Criminal records](evidence/criminal-records.md#records)
  scale the gate and conditional attempt-count draws. [Academic records](content/records.md#selected-academic-record-generation)
  scale subject counts and qualification choices. [Population selection](evidence/academic-records.md#person-naming-pool-lifetime)
  scales names, aliases, portraits and voices. [Financial records](content/financial-world.md#selected-per-person-financial-records)
  select account and history banks in computer-name tree preorder during full
  opening and later person or agent creation. [Scaled bank and account selection](evidence/financial-missions.md#financial-account-selection)
  also covers generated financial offers, account changes, fines and Jury.
  [Financial offer terms](evidence/financial-missions.md#type-3-offer-generation)
  use scaled draws for acceptance, inquiry subtype and backdating.
  [Financial history intervals](evidence/financial-missions.md#ordinary-financial-generation)
  scale the day, hour and minute draws after each transfer attempt.
  An empty eligible bank pool can create a bank and its first account on the
  same candidate. New Agents save the codes for their own bank accounts.
  [Housekeeping](content/missions.md#type-8-housekeeping) retains multiple
  pending expiry events across reload. Each ages offers, news and paired
  logs and schedules its own successor.
  The [recent-hack notification](content/security.md#scheduled-recent-hack-updates)
  updates saved per-computer counters and retains each pending deadline on
  reload. Tied callbacks update the counters in sequence and each schedule a
  successor.
  The [monthly membership fee](content/financial-world.md#monthly-membership-fee)
  debits selected accounts and delivers notices through the saved scheduler.
  A [matched replay](evidence/session-start-date.md#monthly-membership-fee)
  checks all 30 native March debits, paired logs and delivered notices.
  Tied fees each charge and retain separate successor deadlines across reload.
  Government, ordinary and bank company births
  [initialize their stock histories](content/world.md#company-stock-initialization).
  [Monthly growth](content/world.md#monthly-company-growth) updates captured
  company sizes, prices and growth rates through the saved scheduler. Tied
  callbacks update the same month in order and each retain a successor.
  Full new-game creation consumes the four native prefix draws before
  fixed-service generation. [macOS retail
  captures](evidence/session-start-date.md#recorded-macos-opening-draws) record
  the stream through New Game with two seeds. With the password and stock
  adapters, the [composed LAN replay](evidence/session-start-date.md#rejoining-after-the-fixed-service-lan-graph)
  matches all 72 graph draws on the captured level-two branch and the next
  386 requests through the fixed services. The [company
  comparison](evidence/session-start-date.md#comparing-ordinary-and-bank-company-construction)
  verifies the constructor sequence and replays size, growth and alignment
  for 30 ordinary and seven bank companies. The [computer replay](evidence/session-start-date.md#comparing-generated-computer-contents)
  covers file and log generation in their 111 Internal Services, mainframe
  and LAN computers. The [population
  comparison](evidence/session-start-date.md#comparing-person-and-agent-construction)
  checks constructor order and [record draws](evidence/session-start-date.md#comparing-the-records-after-each-birth)
  at their own boundaries. The [full callback
  comparison](evidence/session-start-date.md#comparing-all-warm-up-callbacks-and-carryover)
  checks the dispatched deadlines, measured draw spans and final queues,
  including standalone's Linux-style second pass. The
  [ALL-file theft replay](evidence/session-start-date.md#matching-scheduled-all-file-theft-offers)
  matches all three offers, source banks and delivery-server births. The
  [ALL-file deletion replay](evidence/session-start-date.md#matching-scheduled-all-file-deletion-offers)
  matches the five offers and file banks on the captured inputs. The
  [record offer replay](evidence/session-start-date.md#matching-scheduled-record-change-offers)
  matches eleven scheduled offers on their captured record banks. The
  [financial offer replay](evidence/session-start-date.md#matching-scheduled-financial-offers)
  matches four type-3 offers, including two transfers and their paired
  receipts. The [single-file offer replay](evidence/session-start-date.md#matching-scheduled-single-file-offers)
  matches all eight scheduled single-file offers and file banks, completing
  matched generation replays for the 31 scheduled offers in the macOS capture.
  The [initial offer replay](evidence/session-start-date.md#matching-initial-offer-dates-and-single-file-offers)
  verifies native backdating and board order, and matches the four initial
  single-file cases and the same-owner decline in the standalone initializer.
  The [initial ALL-file replay](evidence/session-start-date.md#matching-initial-all-file-offers)
  matches nine more offers, including source-bank growth in each and
  delivery-bank growth in one of the five theft cases.
  The [initial financial and record replay](evidence/session-start-date.md#matching-initial-financial-and-record-offers)
  matches the last six offers. All 19 published initial offers and the
  same-owner decline have individual replays. The [combined initial replay](evidence/session-start-date.md#replaying-the-complete-initial-batch)
  also matches the final board and banks across all 20 attempts on one
  starting fixture.
  The [starter replay](evidence/session-start-date.md#matching-the-retail-starter-offers)
  matches the fourteen offers and file banks, including both offers on
  one board when the two gates fire on tick 19.
  The [background activity replay](evidence/session-start-date.md#matching-retail-background-file-and-log-banks)
  matches the four native file inserts, including the `com-data-` names,
  and nine paired log appends on their captured banks.
  Opening financial-record replay covers all 80 records after
  accounting for the macOS/Linux account traversal difference. The
  [unregistered Player replay](evidence/session-start-date.md#comparing-unregistered-player-deadlines-and-interest)
  matches the empty assigned-deadline and interest callbacks. The
  [retail housekeeping replay](evidence/session-start-date.md#matched-retail-housekeeping-replay)
  matches the offer, news and log retention. The
  [retail growth replay](evidence/session-start-date.md#matched-retail-company-growth-replay)
  matches both monthly passes on the captured company histories and draws.
  The [retail recent-hack replay](evidence/session-start-date.md#matched-retail-recent-hack-replay)
  matches all four callbacks on the captured counters. The
  [native attempt capture](evidence/session-start-date.md#retail-attempt-effects-and-breach-counters)
  traces all three counter increments to separate breach checks of NPC logs.
  The [route replay](evidence/session-start-date.md#matching-the-retail-npc-routes-and-cleanup)
  matches the three ALL-attempt routes, cleanup banks and disconnect results.
  The [confirmed breach replay](evidence/session-start-date.md#matching-the-three-confirmed-breaches)
  matches the final log flags, counter increments and investigation gates.
  The [detection replay](evidence/session-start-date.md#matching-detection-deletion-news-and-the-admin-reset)
  matches the earlier log flags, admin resets and deletion report after
  accounting for the Linux password draw. Other breach inputs still need
  matched replays.
  The [opening warm-up](content/sessions.md#session-starting-date-and-world-warm-up)
  starts its first sweep one second after midnight. It runs [background
  computer activity](content/world.md#computer-activity) before mail and due
  events. The [mail sweep](content/mail.md#canonical-employer-routing)
  visits captured recipients in person-name tree order. Both starter gates run before the first save.
  The first interactive menu update evaluates the clock before running the
  first due sweep. An opening prepared at connection checks for a due sweep
  at cutover before creating the Player account. While registration is
  pending, due interest advances its deadline with an empty account list.
  The bundled interactive opening advances its private world from the public
  server through registration and gateway connection. Registration uses the
  date and RNG of the last frame. Later sweeps can charge the registered Player's
  loan before the first save. Boot records the paired public-server disconnect
  whether the world was prepared in the menus or at the connected checkpoint.
  Restoring a profile from Login starts a fresh world-update cadence. The first
  unpaused sweep can run at the saved date. Quickload keeps its saved cursor.
  The [recovered macOS opening](evidence/session-start-date.md#saved-lan-graphs-from-the-recovered-hud-opening)
  matches all 42 saved LANs after replay with private macOS adapters.
  Full retail draw parity remains open.
  The live world uses the same activity rule for sessions with a captured gateway.
  The [welcome message and test mission](content/sessions.md#opening-delivery)
  grant the Internal Services and Test Machine links on the warmed candidate,
  after [Player bank and record registration](content/sessions.md#opening-player-registration).
  [Mounted LAN startup](content/world.md#mounted-lan-definitions) truncates its
  company dimensions from the extended draws. [Plot-company startup](content/world.md#plot-company-startup)
  follows mounted LANs, saving the computers, officer selections, mailboxes
  and stock quotes. The saved Andromeda terminal opens its
  [public bulletin](content/authentication.md#andromeda-bulletin). [Campaign opening](content/sessions.md#opening-campaign-state)
  stores the initial program versions and opening deadlines selected by Lua.
  The scheduler retains each deadline's queue identity. A restored
  [Act 1 scene 1](content/sessions.md#campaign-scene-queue) resets Revelation
  and adds a scene 2 deadline. The default scene 2
  publishes its bulletin, records the two ranked Agents' names and IDs,
  and protects the lead's home. Scene 3 resolves the runner-up by name
  for the alias. Scene 4 publishes both aliases, appends three ARC
  mainframe logs and schedules scene 5. The [loss scene](content/sessions.md#campaign-agent-actions)
  runs the lead's mainframe connection, deposits an encrypted file, queues two
  outgoing messages and publishes the lead's new status and bulletin. A
  repeated loss saves another deposit, both pending mail copies and another
  warning deadline. The
  [warning scene](content/sessions.md#personal-computer-mail) honors saved
  cancellation across homes or delivers the ARC link and code, consuming a
  pending warning copy at the current lead's home when present. The
  [native compatibility check](evidence/ordinary-missions.md#inquiry-warning-compatibility-branches)
  confirms that a missing home preserves delivery while skipping the
  successor. Scene 8 reads the saved cancellation for its bulletin and
  saves the first Act 2 deadline.
  A committed dial to ARC records the [campaign visit](content/sessions.md#campaign-site-visits)
  before authentication. The Lua rule stores it in [pack-owned campaign state](content/sessions.md#pack-owned-campaign-state). [Act 2 scene 1](content/sessions.md#closing-the-inquiry-home)
  locates the home by the lead's saved name, installs a public notice at
  the same address and chooses which banks and records to discard. It
  preserves cancellation for scenes 7 and 8 that dispatch after closure and raises
  Revelation to `1.0`, selects ARC's mail from the saved facts and queues
  scene 2. A second closure repeats those effects and retains a separate
  scene 2 deadline. The [Maiden Flight reply](content/mail.md#maiden-flight-contact-and-counteroffer)
  delivers the program, deposit, assignment and two-minute deadline for
  Arunmor's counteroffer. Repeat recruitment preserves each assignment and
  deadline. ARC can pay each assignment when a positive infection and eligible
  reply phase permit it. A missing target triggers the program, deposit and
  two compatibility notices before ordinary claim evaluation. An eligible
  Arunmor reply pays the reward, copies the attached version into Faith,
  records objective 0 and schedules Act 3.
  ARC's settlement now pays and records objective 5 after a positive infection,
  selects ARC, and schedules the same Act 3 entry through its own deadline draw.
  The [Arunmor launch](content/sessions.md#campaign-scene-infection-launches)
  now shuts down a clean target, publishes the report and sets Faith 0.2
  before scheduling the first Act 3 deadline. A missing named target still
  increments the attempt count and sends the compatibility notice.
  [Act 3 scene 1](content/sessions.md#scheduled-campaign-expiry)
  expires objective 5 and publishes the faction bulletin. Scene 2 publishes
  two stories and adds a [program version report entry](content/services.md#campaign-program-version-report).
  Repeat publications keep each entry and update the shared Lua-selected rows.
  The [native service check](evidence/ordinary-missions.md#linux-version-report-service-checks)
  verifies news order, the menu checks and report restoration after reload.
  [Scene 3](content/sessions.md#arunmors-findings) publishes Arunmor's findings.
  [Paired findings](evidence/ordinary-missions.md#paired-findings-and-federal-investigation-deadlines)
  retain both federal reports and both Act 4 deadlines through reopening.
  [Act 3 Revelation submissions](content/mail.md#act-3-revelation-submissions)
  buy eligible attachments and save the new Faith version.
  [Scene 4](content/sessions.md#federal-investigation-bulletin) names the saved
  lead Agent in the investigation report and retains the first Act 4 deadline.
  [Act 4 scene 1](content/sessions.md#tracer-assignment) issues Tracer with
  its File Server executable, direct or board assignment, grants and follow-up deadlines.
  Repeated issue keeps the grants and terms on each mission. Each expiry
  removes one matching board offer.
  [Campaign delivery](content/sessions.md#campaign-program-delivery) reuses
  offline File Servers for Tracer, Darwin and the Agent Directory. The
  [Directory claim](content/mail.md#directory-delivery-claims) uses the
  completion address saved on the assignment.
  [NPC uptake](evidence/ordinary-missions.md#campaign-board-placement)
  assigns the ordinary offer while leaving Tracer and its grant on the board.
  [Console installation](content/security.md#tracer-installation) reports
  the install and conceals the copy when it is within the native scan.
  [Tracer confirmation](content/mail.md#tracer-confirmation) uses the saved
  run address to settle objective 1. Scene 13 removes an unaccepted offer.
  Both outcomes advance Faith and schedule the scene 4 bulletin.
  The [paired Linux Tracer route](evidence/session-start-date.md#running-the-earned-tracer-console-route-in-linux-x86)
  retained the Console outcome, one payment and both ordered gateway
  events through fresh-process reopen.
  [Act 4 scene 7](content/sessions.md#darwin-assignment) issues Darwin and its
  encrypted LAN fragments to ARC allies. A repeat dispatch preserves both
  grants, fragment sets and deadlines. Other faction paths advance Revelation.
  The [Darwin delivery reply](content/mail.md#darwin-delivery-reply) settles
  the first saved assignment and queues the scene 10 bulletin.
  The [paired Linux replay](evidence/ordinary-missions.md#linux-darwin-replies-at-the-45-gq-boundary)
  matches the zero-size retry, both paid claims and the 45 Gq version
  boundary across reopening.
  Darwin and Infiltration use the first exact computer-name match for
  [delivery evidence](content/mail.md#delivery-bank-evidence), including an
  offline bank. [Same-name File Servers](content/sessions.md#saved-computer-layout)
  keep their separate addresses and banks through reload. Darwin issues its
  grant and settles delivery at the first match.
  [Act 4 scene 2](content/sessions.md#arunmors-controlled-test) issues
  objective 2 from the existing Arunmor File Server and queues its deadlines.
  The [reply](content/mail.md#arunmors-controlled-test-reply) settles the test,
  and scene 14 can expire an unaccepted offer. Both paths can queue the
  scene 5 arrest bulletin. The [Linux offline-target replay](evidence/ordinary-missions.md#linux-leader-replies-for-an-offline-target)
  checks silent consumption, settlement and the reopened bulletin.
  [Act 4 scene 8](content/sessions.md#arcs-jury-assignment)
  saves the target's real name and the bank for ARC's next assignment. Repeat dispatches
  keep both briefings and deadlines. Other factions reduce Faith and queue
  the alternate bulletin. [ARC's reply](content/mail.md#arcs-jury-reply)
  checks the latest target and bank and settles the first assignment on a
  matching trace or arrest. Scene 11 publishes the report from either branch.
  The [Linux arrest-story replay](evidence/ordinary-missions.md#linux-jury-arrest-story-fallback)
  verifies the three evidence fields and dispatches the bulletin after reopen.
  [Act 4 scene 3](content/sessions.md#arunmors-revelation-research-assignment)
  deposits the nine encrypted Revelation files in the ARC LAN and issues
  Arunmor's research assignment with the saved File Server account. Repeated
  Leader and Infiltration dispatches each keep their credentials, deposits
  and deadlines. The [LAN journey](evidence/ordinary-missions.md#arc-infiltration-assignment)
  verifies the tool and login path from encrypted research to a paid claim.
  The [delivery reply](content/mail.md#revelation-research-delivery-reply) settles
  readable research, and scene 15 expires an unaccepted offer. Both outcomes
  can publish the scene 6 bulletin. [Act 4 scene 9](content/sessions.md#shinyhammer-assignment)
  deposits ten Faith files and issues ShinyHammer to ARC allies. A repeat
  dispatch adds another assignment, file set and Act 5 warning. Other
  factions reduce Faith and queue a bulletin. Both branches schedule Act 5.
  The [ShinyHammer reply](content/mail.md#shinyhammer-reply) settles the
  successful shutdown and deletion outcomes. The campaign check earns the
  deletion flag through an authenticated Arunmor LAN Console and verifies
  that a failed-kernel shutdown leaves the LAN running. Scene 12 publishes the
  disruption bulletin. The [paired Linux claim replay](evidence/ordinary-missions.md#paired-linux-shinyhammer-claims)
  matches the LAN flag outcomes, Faith floor and bulletin after reopen.
  [Act 5 scene 1](content/sessions.md#revelation-launch-warning)
  publishes the Revelation launch warning and saves the launch deadline.
  [Scene 2](content/sessions.md#revelation-launch) starts the selected
  faction path with its equipment, infection seeds and independent deadlines.
  Two ARC launches retain separate GrandTour assignments and deadline pairs
  through reopening. The earlier defeat freezes both assignments and the
  later deadline. Two Arunmor launches retain separate CounterAttack
  assignments, File Server grants and deadline pairs. A repeated login
  draw preserves both account records and assignments through reopening.
  [CounterAttack at Faith 0.0](evidence/ordinary-missions.md#counterattack-with-faith-00)
  retains the version-zero program and both launch deadlines on reopen.
  [Scenes 3 and 4](content/sessions.md#revelation-aftermath) report containment
  or widespread damage and save the Act 6 deadline.
  [Act 5 scene 5](content/sessions.md#recurring-revelation-outbreak) repeats
  Revelation launches or Faith cleanup using the saved versions.
  The [Act 5 deadline](content/sessions.md#revelation-deadline-and-counterattack-recovery)
  ends the ARC run or opens the final CounterAttack cleanup. Eligible
  cleanup pays objective 4 and saves the playable victory and aftermath deadline.
  Two raids before the next tick share one stop flag. The surviving tick can
  renew infection after victory. Clearing it leaves the first award and
  containment deadline intact.
  [Remote Faith](evidence/ordinary-missions.md#remote-faith-results) reports
  the resulting infection state in Console.
  [GrandTour](content/sessions.md#grandtour-victory) queues ARC's victory
  after a qualifying infection. Each due victory can settle one issued
  assignment. The terminal save retains the settlements and report.
  The [paired Linux ARC victory replay](evidence/ordinary-missions.md#linux-grandtour-launch-through-arc-victory)
  matches the twentieth tracked infection, ten-second deadline, award
  and reopened victory report.
  The [tied Linux ARC replay](evidence/ordinary-missions.md#linux-continuation-with-tied-arc-deadlines)
  matches defeat before victory after queue reopen and preserves the
  single award and final report.
  [Status](content/sessions.md#completed-missions-in-status) lists completed
  campaign missions when opened.
  ARC defeat and GrandTour show distinct narratives on the
  [timed interstitial](content/sessions.md#selected-campaign-endings) and reopen as frozen reports.
  The [paired Linux ARC defeat replay](evidence/ordinary-missions.md#linux-grandtour-launch-through-arc-defeat)
  matches 15 outbreak ticks, strict deadline dispatch and the reopened
  defeat report from the fragmented launch.
  Each published deadline starts the [Revelation release task](content/tasks.md#revelation-release)
  with its CPU row and launch sound. Running the installed program uses the
  same task and checks the release flag before the timed gateway reset.
  [Local Faith](content/tasks.md#local-faith-executable) compares the live task
  versions and can purge Revelation before that reset. The purge takes effect
  [within Faith's CPU turn](evidence/ordinary-missions.md#faith-purge-during-a-cpu-cycle).
  Both faction victories [derive their winning codes](content/sessions.md#campaign-victory)
  from the four saved New Game draws.
  The [macOS Arunmor replay](evidence/ordinary-missions.md#arunmor-winning-code-after-native-reload)
  retained the full code and description after the original game reopened
  the live recovery save and ran the containment scene.
  The [Revelation Tracker](content/tasks.md#revelation-tracker) opens from Software
  and shows the current tracked infections after its listening delay.
  [Act 6](content/sessions.md#revelation-investigation-reports) publishes
  the statement, verdict and retrospective through the same saved queue.
  A saved [plot personal computer](content/authentication.md#plot-personal-computer)
  opens its password field, Files and Mail settings. Selected scene rules can
  publish news and queue [several scene deadlines](content/sessions.md#campaign-scene-queue),
  read saved Agent facts and protect an Agent's
  personal computer through the live scheduler. Scene mail delivers saved
  links and codes to the Player and to Agents. [Player notice attachments](content/mail.md#incoming-campaign-programs)
  copy into available gateway memory on delivery. The notice retains its
  attachment through reopen if the bank lacks contiguous space or file IDs.
  Selected scene and reply rules share Agent roles that persist across saves.
  Selected reply rules can act on queued and restored Player mail and use
  [delivery-bank evidence](content/mail.md#delivery-bank-evidence) or a
  [target's infection version](content/mail.md#computer-infection-evidence)
  for objective checks. They also read the target's
  [running and pending-deletion flags](content/mail.md#computer-disruption-evidence)
  independently. Selected replies can read an [attached program's metadata](content/mail.md#attached-programs)
  from the saved submission and compare it with a
  [saved campaign version](content/sessions.md#campaign-program-versions).
  A selected reply can choose the [pack-owned faction](content/sessions.md#campaign-faction)
  that later scenes and replies read. [Current act and scene](content/sessions.md#current-campaign-phase)
  update at dispatch or through a selected reply and survive reopening.
  A [selected ending scene](content/sessions.md#selected-campaign-endings)
  saves a terminal report with the final world effects and presents its authored
  message. [Selected recovery victories](content/sessions.md#campaign-victory)
  retain an authored result and optional code and can leave live play running.
  Selected recovery can read the [saved reward gate](content/sessions.md#campaign-recovery-rewards)
  and publish the assignment settlement with cleanup.
  [Selected scene launches](content/sessions.md#campaign-scene-infection-launches)
  can draw through the transmission selector, including empty-pool births.
  Lua selects whether to stop the target, format its file bank or clear its
  logs at launch. The console program uses the same choices.
  The [offline sweep](content/security.md#selected-offline-recovery) lets Lua
  choose which recovery effects to apply when a computer restarts. The base
  rule clears tracked infections and invokes the campaign callback. Dated
  running infections can shut down a computer after two selected transmission
  draws, including empty-pool
  Internal Services births. [Timed shutdown](content/world.md#computer-activity)
  lets Lua choose transmission, bank changes, infection tracking and the
  campaign callback. Disconnect and ordinary log activity follow those effects. The campaign
  saves attempts on clean targets, including resisted attempts. Selected rules
  can publish outbreak news and a follow-up scene after a new infection.
  [Console RUN](content/security.md#selected-console-programs) can invoke a
  selected campaign program rule after its delayed file lookup. The default
  cleanup program can clear a tracked infection and invoke a selected recovery
  callback. Faith and offline recovery preserve the
  [last infection date](content/sessions.md#saved-revelation-observations).
  The tracer saves the last computer it ran on for selected campaign
  replies. Console infection launch applies trace resistance, writes the
  low-version report and publishes the resulting disconnect with the world.
  Selected scenes can
  create or reuse a file server, place versioned programs and send access
  grants. [Selected special assignments](content/sessions.md#special-assignments)
  use saved objective IDs, including IDs above the legacy mask range.
  Repeat scenes can check for an active
  assignment before drawing RNG. Selected replies can settle one with
  [a file-based award](content/mail.md#variable-awards-for-delivery-replies),
  independent rating changes and a scheduled follow-up. Selected scenes
  can list offers with deferred grants. Accept and Contact transfer the
  saved mission into the Player's assignments. Confirmed Abandon retires an
  assigned special mission via the shared failure rule. A
  [scheduled scene](content/sessions.md#scheduled-campaign-expiry) can expire
  an active campaign assignment. Selected scenes can
  update an Agent's saved status, replace affected company administrators and
  append paired computer logs. Scenes can queue
  [personal computer mail](content/sessions.md#personal-computer-mail)
  and deliver a pending copy with grants. Mail Settings retires cancelled
  and delivered rows during the visit. Newly queued rows and any remaining
  copies appear when the topic reopens. Selected scenes can run
  an [Agent connection and file deposit](content/sessions.md#campaign-agent-actions)
  with saved route evidence and a personal file bank.
  Remaining campaign NPC actions,
  built-in objectives, program handoffs, replies, outbreak and recovery
  responses, and endings remain open.
  [Campaign board offers](content/sessions.md#campaign-board-offers)
  [Campaign status changes](content/sessions.md#campaign-agent-status) can
  draw from the current investigator pool before applying administrator replacement.
  [Campaign computer logs](content/sessions.md#campaign-computer-logs)
  The [fixed-site opening](content/world.md#fixed-services-during-session-opening)
  includes the stock market, Protovision, OCP, Steve Jackson Games, Introversion
  and Uplink credits, with captured security and company mailboxes. Full
  opening builds the game site's owning company and its five services before
  the site computer. InterNIC
  and the Uplink sites draw their positions during their constructors. The bank
  draws its address, account cursor and password after its position. The stock
  market role is saved at birth and can be recovered for older worlds with the
  existing site. The [stock market](content/authentication.md#stock-market-quotes)
  opens through public entry and UserID sign-in. Quotes and twelve-month
  history are available. The [administration menu](content/authentication.md#stock-market-administration)
  opens the market's access logs. [Account registration](content/authentication.md#stock-market-registration)
  saves the new credential and starts a signed-in session.
  [Stock trading](content/authentication.md#stock-market-holdings-and-trades)
  shows holdings, settles trades against the selected account and retains
  positions in the save. OCP, Steve Jackson Games and Uplink credits open their
  [static notices](content/authentication.md#fixed-site-notices) from saved or
  recovered roles. The [Introversion notebook](content/authentication.md#introversion-notebook)
  opens through IP Lookup and its saved password challenge. The
  [Protovision game server](content/authentication.md#protovision-game-server)
  opens its standalone password gate, briefing, hints and interactive exercise.
  Closing the exercise disconnects and records its special mission and news
  once across save and reload.
  Scheduled kind-8 generation can publish a same-name mainframe at a distinct
  address while the earlier machine is offline. The assignment and successor
  survive reopening. [Native name-index mapping](evidence/ordinary-missions.md#same-name-mainframe-fallback).
  Mainframe and Internal Services births now create type-1 background logs with
  suspicion zero. Older space-owned entries can pass a due sweep without a
  fabricated actor or investigation. [Log evidence](evidence/access-log-tracing.md#generated-background-logs).
  Active tracing and saved type-6 attempts now compose selected caught effects,
  matching Player teardown and committed tracing diagnostics. Manual and caught
  disconnects now publish the native ordered lost-login list, with default/custom
  reset, reveal, rendered-pixel and rollback checks. Checked uptake now
  composes selected investigator creation, advances/grants, named attempts and
  recurring timing. Investigator selection and attempt delays scale the
  saved stream's 31-bit samples with the native Linux conversion.
  [Paired dispatches](evidence/session-start-date.md#paired-npc-handoffs-across-reload)
  retain independent deadlines and consume an eligible offer once across reload.
  New uptake skips people with nonpositive ranks. Named
  attempts can run after their investigator's status changes. NPC ALL-file
  attempts compose bounce evidence, visible cleanup, source formatting and
  selected consequences. [Dial-up file objectives](evidence/npc-trace-publication.md#all-file-objectives-at-dial-up-locations)
  resolve the source and investigation link independently. [Player file claims](evidence/file-deleter.md#claims-for-a-dial-up-target)
  use the modem's owning bank for named deletion and delivery checks. The shared
  [NPC route rule](evidence/npc-trace-publication.md#low-rank-route-selection)
  uses the local cleanup bank at ranks zero through two. NPC bank-transfer attempts
  now compose selected settlement and investigation consequences, with refusal,
  saved recurring default/custom balance UI checks and computer-log follow-up.
  NPC shutdown now publishes running state, bounce evidence and head consumption,
  with default/custom recurring restart and offline UI checks. [Dial-up
  shutdown objectives](evidence/npc-trace-publication.md#shutdown-objectives-at-a-dial-up-location)
  preserve the saved modem number in bounce evidence and news matching. The
  [combined tracing journey](evidence/access-log-tracing.md#combined-diagnostic-journey)
  now compares live bounces, versioned deletion, due investigation and warning UI
  across two saved boundaries and logging modes for default/custom recovery.
  Custom NPC assignment now selects a lower-ranked investigator and changes
  recovery/attribution; saved attempts retain their investigator and timing under
  a failing dispatch producer.
  [Typed Player account-change claims](evidence/account-change-missions.md#deferred-player-claims)
  now compose delivery-time evidence/balances, retries, rewards, native moral delta
  and bank investigations atomically, with default/custom, rollback, tracing and
  fresh-process checks. Typed account-change offers now use automatic/Contact
  admission, selected advances/grants and source-account transfers through saved
  claims. Default generation now preserves native bank/account draws, amount/payment
  conversions and backdate RNG in typed saved offers.
  The [original macOS claim replay](evidence/account-change-missions.md#macos-account-change-claims-after-reload)
  verified both retries and the receipt-driven reward after reopen, with
  the completed assignment removed and its bank investigation retained.
  [Empty-bank recurrence](evidence/account-change-missions.md#empty-public-banks)
  advances the deadline and consumes draws for populated sides after a
  financial framing bank reopens with no accounts. The type-3 generator
  also declines an empty source or receiver at its account-selection boundary.
  [Generated paid account-change UI](evidence/account-change-missions.md#generated-paid-ui-continuation)
  now covers default/custom admission, actual transfers, both retries, rewards
  and investigations across three saved boundaries, recurring offers, catalog
  changes and tracing modes. Earlier career progression and the remaining
  callers/views remain outside that account-change acceptance.
  The [selected trace-user completion query](content/record-missions.md#trace-user-completion-query)
  now checks captured culprit/receiver names with default/custom and bounded
  failure checks. Body 59 preserves known empty receivers separately from omitted
  history across assignments, offers and NPC queues, with codec and read-only
  saved/reselected checks. New computer/file investigations now capture that fact;
  generated offers retain it through default/custom NPC uptake and saved inspection.
  [Deferred trace-user mail](content/mail.md#trace-user-completion-mail) now composes
  lives-ruined tracking, common rewards, -30 moral changes, distinct retries and
  selected caught effects atomically. Backend default/custom and saved continuation
  checks cover this boundary. Non-self jobs now use automatic/Contact admission,
  selected advances and grants, with saved agreement-to-claim checks.
  [Modem-linked trace jobs](evidence/npc-trace-publication.md#investigations-linked-to-a-dial-up-modem)
  now resolve the owning LAN for caught effects. Player claims hide the modem
  link when its owning computer is targetable.
  [Generated trace-user UI](evidence/account-change-missions.md#generated-trace-user-ui-continuation)
  now covers a rank-9 NPC deletion incident, granted/cracked log access, four
  rendered relay hops and Log Undeleter recovery of forged evidence before retry
  and payment. Three saved boundaries and two recurring resets retain default/custom
  payment, recovery work and complete world/RNG state. Installed IP Lookup now
  discovers the four relays and origin from rendered addresses, adds their saved
  Links and reveals their map locations before navigation. Earlier career
  progression and arbitrary-network investigation remain outside this proof.
  [Paid remove-computer continuation](evidence/ordinary-missions.md#paid-remove-computer-continuation)
  now composes generated kind-8 mainframes, automatic/Contact admission, InterNIC
  discovery, company contacts and a recorded administrator voice. Actual
  Proxy/Firewall Disable, Password Breaker and voice playback earn the private
  parent grant before Console deletion/shutdown. No-news retries before and after
  shutdown retain the assignment; the scheduled sweep publishes full/partial news
  before deferred payment, ratings and full-only destruction tracking. Default
  and custom rules retain complete world/RNG equality across assigned, offline,
  queued-claim and paid restarts, then two further kind-8 offers. The custom pack
  changes payment, USR erasure and recurrence. Independent arithmetic, failure
  rollback and captured-mainframe permission checks remain separate.
  [InterNIC Browse/Search](evidence/links.md#internic-public-directory) also covers
  name filtering, Add/direct dialing, Close, failure preflight and saved discovery.
  Selected computer births preserve clean Revelation observations, custom values,
  omission and older saved history. The selected
  [offline reset](content/security.md#selected-offline-recovery) publishes news,
  running state and deletion-flag consumption together.
  The [type-4 empty-record replay](evidence/ordinary-missions.md#empty-record-pools-in-type-4-offers)
  matches the no-offer draw cutoff for all three record families.
  [Remove User generation](content/missions.md#remove-user-generation) selects an
  eligible person or creates one through the selected factory. The offer can be
  accepted directly or through Contact. Saved assignments can settle via the
  selected arrest-news claim. [Earned default/custom journeys](evidence/ordinary-missions.md#earned-remove-user-arrest-and-payment)
  cover investigation through the rendered logs, the scheduled arrest, paid
  Desktop views and further offers after four saved checkpoints.
  [Saved type-5 framing](content/mail.md#frame-user-completion-mail) can settle
  from ordered arrest and corroborating news. Wrong-crime claims apply the
  native rating penalty and retain the assignment. [Generated type-5 offers](content/missions.md#frame-user-generation)
  support Accept and Contact for all three variants, including fresh Internal
  Services and public-bank targets. A selected mailbox with no saved residence
  leaves the bank, RNG and recurrence in place without an offer.
  [Log Modifier](content/logs.md#selected-log-modifier)
  now edits the visible row and its original copy through the authenticated
  Desktop Logs and statement target path. The
  [HACKING framing journey](evidence/ordinary-missions.md#earned-hacking-framing)
  earns a different person's arrest through edited logs and NPC attribution,
  then verifies payment and recurrence through four save checkpoints.
  The [DESTROYALL journey](evidence/ordinary-missions.md#earned-destroyall-framing)
  verifies the wrong-crime reply, same-site deletion news, paid claims and
  recurring offers through five checkpoints. The
  [FINANCIAL journey](evidence/ordinary-missions.md#earned-financial-framing)
  verifies the NPC bank transfer, same-bank breach and arrest, paid claim and
  recurring offers through five checkpoints.
  The [earned career journey](testing/recipes.md#career-progression) earns
  rank 6 from a fresh world through paid file and bank-balance jobs. It reopens
  a generated remove-computer offer, spends earned credits on tools and
  records the generated administrator's voice. Console shutdown and scheduled
  recovery lead to deferred payment. A later reopen displays the saved receipt
  and a new offer. In the same world, further paid bank-balance claims earn
  Experienced. A generated account-change job transfers the objective amount,
  pays the claim, and leaves receipts on both accounts and a priority
  investigation. A fresh process reopens the receipt and follows that
  investigation from the board to the NPC's attempt. The trace exhausts the
  route and clears suspicion from both copies of the bank's connection log.
  The career then shows another live account-change offer. NPC ALL theft
  connects while preserving its target files, and ALL deletion formats a
  populated target bank. A scheduled NPC shutdown records a connection and
  takes its running target offline. A subsequent NPC bank job debits and
  credits its two accounts and records both receipts under the investigator's name.
  Further paid bank-balance claims earn Knowledgeable. Status shows the
  earned rank. A new process reopens that world and follows its recurring
  board through account-change, shutdown and remove-user generation.
  Internal Services displays the newly generated remove-user brief.
  Further paid account changes earn Uber-Skilled. A newly generated framing
  brief opens at rank 9 and remains on the board after reopening the earned
  save. Further account-change payments earn Professional and the live
  board produces new framing, account-change and remove-user jobs. A fresh
  process checks the saved Professional record and displays the rank.
  More paid transfers earn Elite in that world. Its scheduler generates
  earlier-rank work again, along with framing, account-change, shutdown
  and remove-user offers. The next process checks the saved Elite record and
  Status, then earns Mage through more paid transfers on the same career.
  A fresh process checks the Mage record and Status. The opt-in career follow-up
  earns Expert, Veteren, Techno-mage and TERMINAL through funded transfers.
  It reopens each promotion and checks its record and Status without rewriting
  its saved profile. Startup parity, remaining LAN behavior and built-in
  campaign outcomes remain open. [Career progression](testing/recipes.md#career-progression)
- [Earned fine payment](evidence/fines.md#earned-primary-account-payment) now has
  default/custom active-catch, bank-transfer, confirmation-mail and saved daily
  continuation checks. [Earned expiry](evidence/fines.md#earned-unpaid-fine-expiry)
  now covers default/custom daily checks, saved pending/warned requests, known-phase
  loading under a changed expiry provider and the live Disavowed/frozen report UI.
  [Tied daily checks](evidence/fines.md#tied-daily-checks) remove each overdue fine
  once and retain both successors across reload.
  [Earned abandonment](evidence/fines.md#earned-fine-abandonment) now checks the
  two-release confirmation, failure mail, committed diagnostics and saved legal/UI
  continuation under default/custom rules.
  [Additional-account payment](evidence/fines.md#earned-additional-account-payment)
  now retains a second-bank payer across Finance selection, the actual transfer,
  saved receipt/confirmation mail and two daily boundaries under default/custom
  caught rules. [Additional-account failure](evidence/fines.md#earned-additional-account-failure)
  now covers expiry and abandonment with second-account selection, unchanged
  histories and the combined balance in saved terminal reports.
  [Payment rule selection after reload](evidence/fines.md#fine-payment-rule-selection-after-reload)
  now checks paid/unpaid decisions under replacements against the same earned
  checkpoints, preserving money, receipts and profile files.
  [Expiry/failure rule selection after reload](evidence/fines.md#fine-expiry-and-failure-rule-selection-after-reload)
  now checks earlier active expiry and changed legal timing with unchanged opening
  facts, retained daily phase and saved pending/warned requests.
- Finance displays the ordered Player account list and selected total. Checked
  selection preserves signed money and loans, histories, connection and trace
  progress, and customer scope. Dialing and open bank
  pages retain their captured account after selection changes. Default/custom
  saved UI checks cover two banks, stale/failed commands, reopening and interest
  charged across all Player accounts. The [paired interest check](evidence/loan-interest.md#paired-interest-callbacks-in-macos-retail)
  preserves equal and adjacent deadlines, ordered compounding and both
  successors through reload.
  [Public bank opening](content/financial-world.md#opening-an-additional-bank-account)
  creates a new Player account and signs into it. Borrowing, withdrawal and
  account closure remain open. Earned additional-account fine payment has saved
  UI checks.
  Player histories retain mixed catalog/raw pairs and the shared 4,096-slot bound.
  [Bank records recovery](evidence/bank-records.md) establishes the separate
  login-name/account-number and duplicate-match contracts needed by View All Accounts.
  Canonical validation, authentication and customer reads now preserve those
  distinctions, with renamed-credential codec, default/custom access and saved customer
  UI checks. The bank Records view now browses inherited records, projects owners
  without editing, and publishes selected Proxy-gated Commit, paired evidence and
  authentication updates together. Default/custom refusal, failure rollback and
  fresh-process accepted/denied continuation are checked.
  [Company Internal Services](content/authentication.md#ordinary-target-interface)
  now opens its Records and Links pages from the authenticated menu. Records
  browses the host bank and publishes selected Commit evidence. Links stores
  and dials matching company locations. Both Close actions return to the same
  authenticated menu.
  Use the
  [selected balance change](content/financial-world.md#selected-player-balance-changes)
  for current-account changes.
  See the [account contract](content/financial-world.md#player-account-storage).
- Ordinary [single-file theft and deletion](content/missions.md#single-file-target-selection)
  create an Internal Services target when their filtered pool is empty. A
  same-owner or protected target keeps the birth and its RNG without an offer.
  Financial kinds 3 and 7 [create a bank for an empty target pool](content/missions.md#financial-generation-policy)
  when financial history is known. The empty account lists leave no offer.
  TraceTransfer also declines saved additional Player accounts at either
  endpoint before drawing an amount.
  A [missing type-4 record service](evidence/ordinary-missions.md#missing-record-services-in-type-4-offers)
  ends the attempt after the family and difficulty draws.
- Default ALL-file and remove-computer offers
  [draw their targets in computer-name index order](content/missions.md#remove-computer-generation).
  Ordinary and starter attempts [draw employers and fallback owners in company-name index order](content/missions.md#employer-and-fallback-owner-draws).
- [Notice delivery](content/npc.md#selected-incoming-notices-and-update-order)
  imports supplied links and codes into the recipient Agent or Player at arrival.
  Mail Send can [address saved people and Agents](content/mail.md#named-recipient-routing)
  by exact name. Saved ordinary PLAYER replies with a literal Body use
  [mission settlement](content/mail.md#saved-player-replies). [Campaign replies](content/mail.md#lua-owned-campaign-mail-routing)
  can issue an initial assignment from a Player message. At a known phase,
  ARC and Arunmor replies that the campaign declines reach ordinary mission
  settlement on the same tick. The [compound Act 4 replay](evidence/ordinary-missions.md#compound-act-4-replies-through-the-retail-inbox)
  checks both faction priorities. Standalone reopens the saved order of
  submissions and an inbox reply for the same recipient. Older mixed inbox
  histories still need independent order evidence. The
  [body-42 check](content/npc.md#non-player-incoming-mail-storage) verifies that
  inspection and resaving preserve the unknown order and that live opening
  leaves those saves untouched. Remaining built-in outcomes are open.
- Full news and story gameplay, remaining services/tools and other ending
  variants are tracked in [AUDIT](../AUDIT.md). Release signing, notarization,
  installers and online pack distribution remain separate delivery work.

## Historical checks

Use Git for completed work and its validation limits. The former migration log
is available with `git show 1c37442:PROGRESS.md`. The installed Linux journeys
(onboarding, tutorial chapters, Desktop and custom gameplay) and Linux/Intel
macOS install audit are in `docs/evidence/installed-*` at `abf1a702`. The journeys
used generated input and apply to their recorded binaries and assets. The
physical-input and audible checks above remain open. Copied-code and dependency
attribution is in [NOTICE](../NOTICE).
