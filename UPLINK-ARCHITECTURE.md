# Uplink native reference

This is the index of recovered native contracts. Current implementation belongs
in [the runtime inventory](docs/runtime-inventory.md), [architecture](ARCHITECTURE.md)
and [pack guide](docs/CONTENT_PACKS.md). [AUDIT](AUDIT.md) tracks delivered features;
[STATUS](docs/STATUS.md) tracks open acceptance.

Use the [Ghidra workflow](.agents/skills/ghidra-uplink/SKILL.md) before changing
behavior. Verify live binary identity, follow callers/state/timing/error paths,
and record observations separately from adaptations. Addresses and indexed
symbols alone do not establish parity. Keep full contracts in the focused
records below; update them in place instead of appending slice summaries here.

## Binary and resource identities

Ghidra project: `/Users/alex/Uplink.gpr`. The behavior reference is the unstripped
Linux x86 executable. All addresses below are loaded addresses in that exact
program, not file offsets. Its language is `x86:LE:32:default`, compiler `gcc`,
and image base `0x08048000`. `RunUplink` reports version `1.55` for `-v`.

| Label | Ghidra program | Imported-file SHA-256 | Scope |
| --- | --- | --- | --- |
| Linux x86 | `/Linux/uplink.bin.x86` | `ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d` | Primary behavior reference |
| macOS | `/macOS/Uplink` | `05d9fbee1da9aa4690354ceee20fc9c1d1df7a5103dab9568be6a7931994386c` | Binary identity recorded; no behavior mappings asserted here |

These imported hashes match the local files as checked on 2026-10-25. The macOS
program uses `x86:LE:64:default` with image base `0x100000000`; do not apply Linux
addresses to it. The available Linux x86_64 binary and Windows executable are
not behavior references for this document.

| Resource set | Local root |
| --- | --- |
| Linux GOG | `/Users/alex/Downloads/gog_uplink_hacker_elite_2.0.0.4-extracted/data/noarch/game` |
| Windows GOG | `/Users/alex/.wine/drive_c/GOG Games/Uplink` |
| macOS GOG | `/Users/alex/Downloads/uplink/package.pkg/payload/Contents/Resources` |

Windows and Linux have byte-identical game archives, including `world.dat`.
Windows also has an installer-owned `unins000.dat`; it is not a game archive.
Resource variants are selected independently of the host OS.

| Dataset | Archive | Bytes | Whole-file SHA-256 |
| --- | --- | ---: | --- |
| All three | `data.dat` | 34911 | `569e52f3b4c997f40e9d612cc748506172dcb3928635adbdf276ee3c639b83f8` |
| Windows/Linux | `graphics.dat` | 5645148 | `9def1f3f0df72979bb7395a8f73e1321f5d4c92457a4d384c97dd2b764b71197` |
| macOS | `graphics.dat` | 6551080 | `8103c82c716489acae0dde87f171a1f9ed40f0713e25c788182f3d9a9f280fc9` |

The current startup resources resolve as follows without loose overrides:

| Resource | Windows/Linux archive | macOS archive | Unpacked identity |
| --- | --- | --- | --- |
| `graphics/mainmenu/uplinklogo.tif` | `graphics.dat` | `graphics.dat` | 61500 bytes, SHA-256 `2d0108e173ed64589eb01eb292d834fea472d51664a2dd4ea4ad787cddce3f89` |
| `graphics/theme.txt` | `patch.dat` | `graphics.dat` | 1242 bytes, SHA-256 `182d09a638e5100129ccb00f068b387e84c712f7606d9c2313a88695906a07a9` |
| `fonts/dungeon.ttf` | `fonts.dat` | `fonts.dat` | Windows/Linux: 67904 bytes, SHA-256 `d7e85a2fd061f44f1df8fa909d1a6c44ec0dde242ad5447d926c78206ba64228`; macOS: 59544 bytes, SHA-256 `db57a78f35390010241f6148d70e3014b0836ee5a4a976e1354863dbe5380d6a` |

Matching archive/member names do not imply matching bytes or executable behavior.

[Player balance changes and overdrafts](docs/evidence/fines.md#player-balance-change-candidates)
map Person::ChangeBalance, BankAccount::ChangeBalance and software-sale total
versus current-account debit ordering to the selected balance candidate and live
software purchase publication.
[Assignment advances](docs/evidence/mission-board.md#automatic-admission) map
Agent::GiveMission's append/payment/grant order to the same selected balance
operation for automatic Accept and Contact agreement.
[Deferred rewards](docs/evidence/mission-mail.md#test-file-acceptance-and-effects)
map MissionCompleted's payment-before-consequence order to synchronous selected
balance changes and per-completion child composition in the private mail world.
[Fine-assignment advances](docs/evidence/fines.md#selected-fine-advances) preserve
GiveMission's append-before-ChangeBalance order, including nested overdraft fines.

[Firewall Disable](docs/evidence/firewall-disable.md) maps its separate 40/80 work
budgets, type-2 selection and disable-phase trace requests to a selected Lua rule.
Its C++ lifecycle now uses the shared security-disabling task and controls.
The [ALL-file theft](docs/evidence/all-file-theft.md#scaled-all-theft-draws)
and [ALL-file deletion](docs/evidence/file-deleter.md#scaled-all-deletion-draws)
constructors scale their bounded offer and file draws, including the delivery
account in theft. The [single-file constructors](docs/evidence/ordinary-missions.md#scaled-single-file-draws)
scale suffix, insertion and shuffle draws alongside the offer draws.
[Ordinary mission selection](docs/evidence/ordinary-missions.md#scaled-ordinary-mission-selection)
scales company, computer and file-family draws in scheduled and starter generation.
[Remove User for a mailbox](docs/evidence/ordinary-missions.md#remove-user-with-an-unknown-residence)
captures the actor's raw name and can publish when its residence is unknown.
[Procedural LAN selection](docs/evidence/session-start-date.md#scaled-lan-layout-selection)
uses the same conversion for layouts, terminal choices and rotation.
[Generated LAN radio](docs/evidence/ordinary-missions.md#scaled-lan-radio-channels)
shares whole-channel reservations across sections and scales both frequency draws.
[Company placement and modem numbering](docs/evidence/ordinary-missions.md#scaled-company-placement-and-modem-digits)
scale coordinates and generated phone digits before candidate publication.
[Opening world placement](docs/evidence/session-start-date.md#scaled-world-placement)
uses the same coordinate conversion for fixed services, record databases,
personal devices and financial computers.
[Generated identifiers](docs/evidence/session-start-date.md#generated-world-addresses)
scale the dotted address fields and voice-phone digits in native draw order.
[Generated credentials](docs/evidence/password-administration.md#scaled-credential-draws)
scale password slot selection, mutation count, byte offsets and letters.
[Bank account-number draws](docs/evidence/financial-missions.md#scaled-account-number-draws)
scale the initial cursor and signed increments during allocation.
[Bank and account selection](docs/evidence/financial-missions.md#financial-account-selection)
scales slot draws through the default financial record, mission, fine and Jury providers.
[Financial history](docs/evidence/financial-missions.md#ordinary-financial-generation)
uses scaled day, hour and minute increments through the account history loop.
[Financial offers](docs/evidence/financial-missions.md#type-3-offer-generation)
scale acceptance, subtype and backdate draws.
The [paid protected-source journey](docs/evidence/all-file-theft.md#paid-desktop-continuation)
checks default and replacement ALL-file theft through Firewall denial, live
disable, delivery, payment and saved recurrence with synthetic input.

## Native anchors

[Opening constructor arithmetic](docs/evidence/session-start-date.md#linux-x86-64-constructor-order-and-normal-draws)
maps the shared Linux draw order and the separate x86 and x86-64 numeric paths.
[Opening normal draws](docs/evidence/session-start-date.md#normal-draws-through-first-save)
carry that comparison through warm-up and registration and check file-bank rounding boundaries.
[Native world warm-up](docs/evidence/session-start-date.md#native-world-warm-up)
maps world and queue construction, the startup mission draws and calendar exit.
The [calendar conversion](docs/evidence/session-start-date.md#scaled-opening-calendar)
maps hour, minute and starter gates to the same bounded scaler.
[Scheduler dispatch](docs/evidence/session-start-date.md#testing-the-second-pass-on-matched-opening-prefixes)
records the pinned GOG Linux pass limit and the queue behavior in earlier builds.
[Windows opening](docs/evidence/session-start-date.md#windows-opening-rng-and-scheduler)
records its two-pass update and separate 15-bit C runtime draws.
The [opening calendar](docs/content/sessions.md#session-starting-date-and-world-warm-up)
runs supported updates and starter gates before the first save.
[Opening notifications and object updates](docs/evidence/session-start-date.md#opening-notifications-and-object-updates)
map the ordinary dispatch table, running-computer activity and the person inbox.
[Activity draws](docs/evidence/session-start-date.md#scaled-computer-activity-draws)
map the computer sweep's file and log gates, file metadata and log source.
[Inquiry draws](docs/evidence/ordinary-missions.md#scaled-inquiry-draws)
map the opening, successor hours and scene 4 log sources to the same scaler.
[Act 2 and 3 handoffs](docs/evidence/ordinary-missions.md#scaled-act-2-and-3-handoffs)
map recipient-before-launch dispatch and the deadline draws through Act 4.
[Player registration and delivery](docs/evidence/session-start-date.md#registration-delivery)
map the bank allocator, Player record order, welcome timestamp and test assignment
to Script33.
The [gateway boot handoff](docs/evidence/session-start-date.md#closing-the-opening-route-at-gateway-boot)
maps the public-server disconnect to Script36 and records both opening paths.
[Fixed-service order](docs/evidence/initialized-computers.md#ordering-resets-and-the-local-tool-path)
maps the Player gateway and [Government's company birth](docs/evidence/initialized-computers.md#government-company-opening)
to their opening phases.
[Fixed-site births](docs/evidence/initialized-computers.md#remaining-fixed-site-births)
map the sites and placement draws from InterNIC through the Player bank.
[Fixed-site entry](docs/evidence/initialized-computers.md#remaining-fixed-site-screens)
maps the three static notices and the Protovision and Introversion menu routes.
[Fixed-service password order](docs/evidence/password-administration.md#fixed-service-challenge-draw-order)
maps the InterNIC, Internal Services administrator and Player-bank draws.
[The recent-hack notification](docs/evidence/session-start-date.md#recent-hack-notification)
maps type 5 to the saved schedule and per-computer rollover and decay.
[Type-8 housekeeping](docs/evidence/ordinary-missions.md#type-8-log-and-news-housekeeping)
maps paired log compaction, news retention and offer expiry to one update.
[The Internal Services news reader](docs/content/services.md#internal-services-news-reader)
maps the authenticated news route, story order and article selection.
[Monthly membership fees](docs/evidence/session-start-date.md#monthly-membership-fee)
map type 7 to account debits, overdrafts and recipient notices.
[Company stock initialization](docs/evidence/ordinary-missions.md#company-stock-initialization)
maps the initial quotes and draw order for ordinary and bank companies.
[Monthly company growth](docs/evidence/session-start-date.md#monthly-company-growth)
maps type 1 to saved quotes, size, growth-rate variation and successor timing.
[Plot-company opening](docs/evidence/ordinary-missions.md#plot-company-opening)
maps the four initializers to new-session generation after mounted LANs,
including [Andromeda's public page order](docs/content/authentication.md#andromeda-bulletin).
The [campaign opening](docs/content/sessions.md#opening-campaign-state) maps the
initial Revelation version and scheduler deadline to saved session data.
[Campaign infection attempts](docs/evidence/ordinary-missions.md#campaign-infection-attempts)
cover clean-target resistance, the saved counter and the selected outbreak callback.
[Paired Act 2 launches](docs/evidence/ordinary-missions.md#paired-act-2-launches)
count both attempts, with a second report when an intervening sweep clears the infection.
[Console program entry](docs/evidence/ordinary-missions.md#console-program-entry)
maps the delayed executable, infection launch, primary-location disconnect
check, version-dependent disinfection and tracer installation.
Revelation launches and timed transmissions count enabled systems whose live
bypass flag is clear. [Timed transmission fallback](docs/evidence/ordinary-missions.md#transmission-fallback-during-a-computer-sweep)
maps two successive name lookups and the fixed computer update list.
[Revelation target selection](docs/evidence/ordinary-missions.md#scaled-revelation-target-draws)
maps the scaled draws for the filtered computer pool and fallback companies.
The [final ambient log](docs/evidence/ordinary-missions.md#new-location-in-a-shutdown-log)
can use locations created by those lookups during the same sweep.
Low-version scene launches and Console share the
[Revelation reports](docs/evidence/ordinary-missions.md#console-program-entry)
with exposure-specific details and company names in the first two headline groups.
Console presents the Faith result from the computer's post-run infection version.
[CounterAttack at Faith 0.0](docs/evidence/ordinary-missions.md#counterattack-with-faith-00)
uses the same inclusive cutoff with the zero version stored in the issued file.
[Faith and offline recovery](docs/evidence/ordinary-missions.md#infection-dates-after-recovery)
clear the version and preserve the last infection date through reload.
[Destruction claims after recovery](docs/evidence/ordinary-missions.md#destruction-claims-after-infected-recovery)
use saved destruction news. An infected restart clears the deletion flag without
producing a report.
[ARC's recurring Faith dispatch](docs/evidence/ordinary-missions.md#macos-arc-outbreak-with-tracked-infections)
scales the site and probability draws and keeps the independent defeat deadline.
[Revelation Tracker](docs/evidence/ordinary-missions.md#tracker-entries-after-inquiry-closure)
reads the saved address count for its heading and the live infection version
for each row. The Act 2 inquiry closure can leave a clean address in that list.
[Revelation release](docs/evidence/ordinary-missions.md#grand-tour-victory)
maps the automatic and installed launch paths and the timed gateway reset.
[Local Faith](docs/evidence/ordinary-missions.md#local-faith-task)
maps the CPU lookup, version comparison and task retirement.
[Campaign delivery accounts](docs/evidence/ordinary-missions.md#campaign-delivery-account-name-collisions)
preserve ordered File Server records when login names repeat.
[Campaign program delivery](docs/evidence/ordinary-missions.md#campaign-program-delivery)
maps the file-server factory, versioned program files and login grants to selected scenes.
[Offline campaign delivery](docs/evidence/ordinary-missions.md#offline-campaign-file-servers)
uses the existing named server for Tracer, Darwin and the Agent Directory.
[Directory settlement](docs/evidence/ordinary-missions.md#campaign-variable-delivery-awards)
reads the mission's saved completion address to choose the File Server.
[Darwin and Infiltration](docs/evidence/ordinary-missions.md#campaign-delivery-bank-name-order)
read the saved bank of the first exact computer-name match.
[Paired Darwin assignments](docs/evidence/ordinary-missions.md#paired-darwin-assignments)
retain both grants, file deposits and deadlines through the first settlement.
[Paired Jury assignments](docs/evidence/ordinary-missions.md#paired-jury-assignments)
retain both assignments and deadlines while the reply checks the latest juror and bank.
[macOS ARC save continuity](docs/evidence/ordinary-missions.md#macos-arc-continuation-from-maiden-flight-through-jury)
follows a paid Maiden Flight save through Darwin and Jury settlement and their bulletins.
[Paired ShinyHammer assignments](docs/evidence/ordinary-missions.md#paired-shinyhammer-assignments)
retain both file deposits and warning deadlines through the first settlement.
[Special-assignment settlement](docs/evidence/ordinary-missions.md#special-assignment-settlement)
maps payment, both rating changes and completed objective IDs to selected campaign rules.
[Completed missions in Status](docs/evidence/ordinary-missions.md#completed-missions-in-retail-status)
come from the saved completion bits when the pane opens.
[Campaign delivery objectives](docs/evidence/ordinary-missions.md#campaign-delivery-objectives)
map received claims to the captured File Server bank.
[Campaign infection objective](docs/evidence/ordinary-missions.md#campaign-infection-objective)
maps the target name lookup and positive saved infection version to selected replies.
[Campaign disruption objective](docs/evidence/ordinary-missions.md#campaign-disruption-objective)
maps the running and pending-deletion flags to independent reply inputs.
[Campaign program submissions](docs/evidence/ordinary-missions.md#campaign-program-submissions)
map the native file checks to the queued attachment snapshot.
[Campaign notice attachments](docs/evidence/ordinary-missions.md#campaign-notice-attachments)
map Player message delivery to an automatic first-fit gateway copy and the mail reader.
[Campaign program versions](docs/evidence/ordinary-missions.md#campaign-program-versions)
map Revelation and Faith to Lua-defined IDs in the saved program registry.
[Repeated report publication](docs/evidence/ordinary-missions.md#repeated-program-version-publication)
adds a menu entry each time while sharing one report.
[Campaign faction](docs/evidence/ordinary-missions.md#campaign-faction)
maps reply-driven side selection to one saved field shared with scenes.
[Current campaign phase](docs/evidence/ordinary-missions.md#campaign-phase)
maps the dispatcher and reply phase transitions to saved act and scene.
[The Act 2 inquiry transition](docs/evidence/ordinary-missions.md#act-2-inquiry-transition)
maps the native ARC dial flag to Player connection commit and the home
replacement to a selected scene and C++ notice page.
[Parallel campaign scenes](docs/evidence/ordinary-missions.md#parallel-campaign-scenes)
maps two independent successor insertions to the saved scene queue.
[Paired unaligned reports](docs/evidence/ordinary-missions.md#paired-unaligned-warnings-and-reports)
preserve both paths from the launch warning through the final Act 6 reports.
[Paired ARC launches](docs/evidence/ordinary-missions.md#paired-arc-launches)
append assignments and equipment notices and queue independent deadlines.
[Paired Arunmor launches](docs/evidence/ordinary-missions.md#paired-arunmor-launches)
replace equipment on the same File Server while retaining earlier access.
[Paired CounterAttack raids](docs/evidence/ordinary-missions.md#paired-counterattack-raids-and-recovery)
share one stop flag and settle the first assignment once.
[CounterAttack recovery without an assignment](docs/evidence/ordinary-missions.md#counterattack-recovery-without-an-assignment)
can schedule a containment report for each cleared outbreak while completion bit 4 is clear.
[Campaign endings](docs/evidence/ordinary-missions.md#campaign-endings)
map explicit game-over calls and timed presentation to the checked terminal save.
The [generated ending tie](docs/evidence/ordinary-missions.md#tied-endings-from-launch-and-infection)
preserves the defeat-then-victory order when the ARC launch and the
twentieth infection schedule the same deadline.
[Campaign victory and winning codes](docs/evidence/ordinary-missions.md#campaign-victory)
maps the saved result and optional code independently of terminal state.
[Campaign recovery reward](docs/evidence/ordinary-missions.md#campaign-recovery-reward)
maps the saved gate and assignment settlement to selected recovery.
[Direct scene infection launch](docs/evidence/ordinary-missions.md#scene-infection-launch)
maps computer selection, timed infection and immediate shutdown to the
selected scene hosts. The [timed shutdown check](docs/evidence/session-start-date.md#opening-notifications-and-object-updates)
matches the dialed address before tearing down a connection.
[Scheduled campaign expiry](docs/evidence/ordinary-missions.md#scheduled-campaign-expiry)
maps scene-driven removal of an active special assignment.
[Research reports at expiry](docs/evidence/ordinary-missions.md#research-report-and-board-expiry-in-one-sweep)
run in the recipient pass before the due board callback.
[Repeated Maiden Flight](docs/evidence/ordinary-missions.md#repeated-maiden-flight-recruitment-and-settlement)
keeps separate assignments and awards under one saved objective bit.
[Campaign board placement](docs/evidence/ordinary-missions.md#campaign-board-placement)
maps dated listings and transfer of the offer's identity and grants.
[Tied Tracer offers](docs/evidence/ordinary-missions.md#tied-tracer-offers-and-expiry)
retain separate missions and remove offers in board order at expiry.
[Repeated Leader and Infiltration offers](docs/evidence/ordinary-missions.md#repeated-leader-and-infiltration-offers)
keep their own accounts, briefing credentials and deadlines.
[Campaign abandonment](docs/evidence/ordinary-missions.md#campaign-assignment-abandonment)
maps the confirmation, Uplink penalty and failure notice.
[Campaign Agent status](docs/evidence/ordinary-missions.md#campaign-agent-status)
maps scene status changes and their company administrator consequences.
[Campaign computer logs](docs/evidence/ordinary-missions.md#campaign-computer-logs)
maps scene appends to paired computer log banks.
[Campaign Agent actions](docs/evidence/ordinary-missions.md#campaign-agent-actions)
maps NPC connections and personal file deposits to the shared route and bank owners.
The [plot personal computer](docs/content/authentication.md#plot-personal-computer)
maps the password, Files and Mail Settings pages to the shared controllers.
[Campaign personal mail](docs/evidence/ordinary-missions.md#campaign-personal-mail)
maps View, Cancel and scheduled delivery to saved per-message outcomes
and the shared notice path. [Tied warning events](docs/evidence/ordinary-missions.md#tied-inquiry-warning-deadlines)
retain separate notices and deadlines when the warning is uncancelled.
[Repeated inquiry loss](docs/evidence/ordinary-missions.md#repeated-inquiry-loss)
retains both deposits and mail copies, with one copy consumed per delivery.
[Lead replacement](docs/evidence/ordinary-missions.md#warning-delivery-after-lead-replacement)
uses the current home for delivery and honors cancellation at the former home.
[Late warning events](docs/evidence/ordinary-missions.md#warning-cancellation-after-home-closure)
use the saved cancellation after the lead's outbox is retired.
[Repeated inquiry closure](docs/evidence/ordinary-missions.md#repeated-inquiry-home-closure)
replaces the lead's home again and keeps each launch deadline.

[Central-mainframe access](docs/evidence/ordinary-missions.md#central-mainframe-access)
maps its password/voice parent, private route and file/log/console menu to the
shared checked controllers and selected permissions.

[External LAN router entry](docs/evidence/ordinary-missions.md#external-lan-router-entry)
maps ordinary dialling to the first router. [Staged LAN paths](docs/evidence/ordinary-missions.md#staged-lan-paths)
map discovered links, selection and connection to captured router and hub screens.
[Opening LAN View](docs/evidence/ordinary-missions.md#restaging-on-lan-view-open)
uses the same path extension and guard checks as selecting a node.
[Probe across a subnet reset](docs/evidence/ordinary-missions.md#probe-across-a-subnet-reset)
keeps active Probe work and reevaluates access after the spoof clears.
[LAN viewport movement](docs/evidence/session-start-date.md#lan-viewport-scaling-and-overlap)
maps shared node and wire translation to the Full size view.
[LAN node previews](docs/evidence/ordinary-missions.md#lan-node-preview-reveal)
map inspection and its timed description to the existing preview area.
[LAN main-server entry](docs/evidence/ordinary-missions.md#lan-main-server)
maps the password/voice parent, menu permissions and class-specific shutdown.
[Main-server guard locks](docs/evidence/ordinary-missions.md#main-server-guard-locks)
maps the three lock references to traversal, probe access and LAN View.
It also maps per-server screen creation in authored LANs.
[LAN administrator pursuit](docs/evidence/ordinary-missions.md#lan-administrator-pursuit)
maps the elapsed-time countdown, path following and scheduled investigation.
[Investigation factory draws](docs/evidence/access-log-tracing.md#scaled-trace-factory-draws)
map the acceptance rating and temporary account used by the shared type-6 factory.
[Modem dial-up entry](docs/evidence/ordinary-missions.md#lan-modem-dial-up)
maps the alternate location, guarded internal screen and physical log bank.
[LAN terminal entry](docs/evidence/ordinary-missions.md#lan-terminal-entry)
maps the node-local password and two status screens to LAN View.
[LAN authentication and locks](docs/evidence/ordinary-missions.md#lan-authentication-and-lock-controls)
maps the node-local password/cypher parent, the three assigned lock slots and
the active-node check in the lock dialog.
[LAN layout dispatch](docs/evidence/ordinary-missions.md#generated-lan-layout-dispatch)
identifies the company caller, level dispatch, and level-zero prerequisites.
[Generated entrance and exit anchors](docs/evidence/session-start-date.md#generated-lan-entrance-and-exit-anchors)
maps shared link offsets, rotation and merge to the generated LAN provider.
[Level-zero layouts](docs/evidence/ordinary-missions.md#level-zero-node-positions-and-anchors)
map local coordinates and wire anchors for the 200-unit sections.
[Level-one layouts](docs/evidence/ordinary-missions.md#level-one-node-positions-and-anchors)
map the node grid and the directed wire anchors for both section sizes.
[Generated LAN placement](docs/evidence/session-start-date.md#separating-generated-lan-placement-from-rotation)
compares positions relative to the entrance and records the limits of the
shared midpoint rule.
[Four-terminal LAN creation](docs/evidence/ordinary-missions.md#four-terminal-lan-creation)
maps the first complete layout, merge draws and computer contents to the
selected factory.
[Level-zero LAN lock layouts](docs/evidence/ordinary-missions.md#level-zero-lan-lock-layouts)
maps choices 1, 2 and 4 and their authentication-server assignments.
[LAN isolation bridge](docs/evidence/ordinary-missions.md#lan-isolation-bridge)
maps choice 3, opposing lock states and the conditional path reset. Retained
controls still require the bridge to be the active node.
[Generated LAN modem](docs/evidence/ordinary-missions.md#generated-lan-modem)
maps choice 6, its dial-up location and the bridge reset to the modem password.
[LAN Scan discovery](docs/evidence/ordinary-missions.md#lan-scan-discovery)
maps CPU work and captured thresholds to node visibility.
[LAN Probe discovery](docs/evidence/ordinary-missions.md#lan-probe-discovery)
maps node targeting and incident-link work to saved endpoint visibility.
[Probe after a redial](docs/evidence/ordinary-missions.md#probe-across-a-dial-to-another-destination)
maps the active monitor's access result to discovery on the captured LAN.
[LAN Spoof and subnet access](docs/evidence/ordinary-missions.md#lan-spoof-and-subnet-access)
maps choice 5, transient impersonation and subnet checks for traversal and probing.
[Spoof across redials](docs/evidence/ordinary-missions.md#spoof-across-redials)
maps the captured difficulty and the raw slot used by the connected LAN.
[LAN Force](docs/evidence/ordinary-missions.md#lan-force)
maps lock targeting, CPU work and the administrator wake-up on completion.
After [redial](docs/evidence/ordinary-missions.md#force-after-leaving-the-lan),
the lock stays bound to the original computer. The connected Player
update can announce a Force alert before checking for an active LAN.
[Level-one guarded LAN layouts](docs/evidence/ordinary-missions.md#level-one-guarded-lan-layouts)
maps the first three level-one choices and their guard associations.
[Level-one terminal dial-up note](docs/evidence/ordinary-missions.md#level-one-terminal-dial-up-note)
maps choice 5 and the modem number shown after terminal authentication.
[LAN radio traversal](docs/evidence/ordinary-missions.md#lan-radio-traversal)
maps terminal hints, tuning and receiver discovery. A
[node without an entry page](docs/evidence/ordinary-missions.md#radio-retained-at-a-node-with-no-entry-page)
leaves the transmitter's signal and controls active.
[Probe at a restricted receiver](docs/evidence/ordinary-missions.md#probing-from-a-subnet-restricted-radio-receiver)
checks the receiver's subnet even after direct radio entry.
[LAN log servers](docs/evidence/ordinary-missions.md#lan-log-servers)
map the authored node, password-to-Logs route and pursuit trigger.
[LAN File Server slot](docs/evidence/ordinary-missions.md#lan-file-server-slot)
records the kind-7 table entry and
[stock creation and load paths](docs/evidence/ordinary-missions.md#stock-creation-and-profile-loading).
Stock generation omits the kind. The saved record can supply it with
its entry and note pages. [Saved page resolution](docs/evidence/ordinary-missions.md#resolution-of-saved-lan-page-ids)
maps dispatch to the owning computer's screen array and the invalid-slot
failure. The [windowed control check](docs/evidence/ordinary-missions.md#macos-file-server-controls-after-reload)
follows the staged node's assigned page through drawing, a file access and
its configured return. [Creating the page](docs/evidence/file-servers.md#file-server-entry-from-a-menu)
writes one paired entry on the physical server. The [row callback](docs/evidence/file-servers.md#file-row-access)
checks the Firewall and logs occupied and free-space clicks on the physical
computer. The [no-entry branch](docs/evidence/ordinary-missions.md#administrator-wake-with-no-entry-page)
keeps LAN View and the previous page while still waking pursuit.
[Retained welcome controls](docs/evidence/ordinary-missions.md#retained-welcome-controls)
trace the previous page's OK and Return callbacks on the owning computer.
[Mounted LAN startup](docs/evidence/ordinary-missions.md#mounted-lan-definitions)
maps authored modem placement and dial-up locations in node order.
[Constructor log source order](docs/evidence/ordinary-missions.md#constructor-log-source-order)
maps the location tree traversal used during computer creation.
[Constructor file and log draws](docs/evidence/ordinary-missions.md#scaled-constructor-file-and-log-draws)
maps the bounded draws used by the Internal Services, mainframe and LAN factories.
[LAN fax printers and session key servers](docs/evidence/ordinary-missions.md#lan-fax-printers-and-session-key-servers)
map the loader, status screen and fax note.
[LAN discovery draws](docs/evidence/ordinary-missions.md#scaled-lan-discovery-thresholds)
map the node threshold and the final wire threshold at merge.
[Default radio layouts](docs/evidence/ordinary-missions.md#default-radio-layouts)
records the level-one password, frequency, note and link draw order.
[Default level-two layouts](docs/evidence/ordinary-missions.md#default-level-two-layouts)
records each section origin, joining anchor and final pivot alongside the
serial merge thresholds and guard layout.
[Multi-frequency terminal clues](docs/evidence/ordinary-missions.md#multi-frequency-terminal-clues)
maps the higher-level radio note to ordered receiver references.
[Default level-three and four layouts](docs/evidence/ordinary-missions.md#default-level-three-and-four-layouts)
records the shared dispatch, section origins, wire anchors and pivots for the
modem route, radio guards and serial merges.
[Saved retail LAN comparison](docs/evidence/session-start-date.md#comparing-the-current-factory-against-a-retail-save)
matches the compiled default's geometry and guard fields at corresponding
layout selections.
[Ordinary-company LAN population](docs/evidence/ordinary-missions.md#ordinary-company-lan-population)
maps the startup call order and composition of the selected mainframe and LAN factories.
[Ordinary-company access terminals](docs/evidence/ordinary-missions.md#ordinary-company-access-terminals)
maps the size threshold, address identity and message-page behavior.

[Internal Services creation](docs/evidence/all-file-theft.md#empty-pool-native-target-birth)
maps GenerateInternalServicesMachine to selected world.internal-services, including
background Data, paired logs, credentials and shared constructor draw order.
[The empty-pool mission caller](docs/evidence/all-file-theft.md#live-empty-pool-composition)
preserves company rejection draws, birth before employer comparison and later
attempt visibility through the selected missions.generate rule.

Every row belongs to `/Linux/uplink.bin.x86`. Function entries and their current
symbol identities were rechecked in Ghidra on 2026-10-25. The contracts below
come from the corresponding control/data flow; a matching address alone is not
a behavioral comparison with another release.

| Native function | Address | Contract or implementation correspondence |
| --- | --- | --- |
| `_start` | `0x0804cb10` | Calls the C runtime with `main` |
| `main` | `0x080ff260` | Installs native signal handlers, calls `RunUplink` |
| `RunUplink` | `0x080ff050` | Application startup sequence and version string |
| `Run_MainMenu` | `0x080fda70` | Chooses login or first-time loading from version/first-time options |
| `App::Initialise` | `0x0804ebd0` | Creates Options, Network, MainMenu |
| `Game::NewGame` | `0x0805b6f0` | Creates World, View, gameplay Interface |
| `Load_Data` | `0x080fe310` | Ordered nine-archive Linux manifest |
| `RsLoadArchive` | `0x0817d9b0` | Opens an archive through REDSHIRT and BGL |
| `decryptBuffer` | `0x0817ce00` | Adds 0x80 to each byte, equivalent to XOR 0x80 |
| `RsArchiveFileOpen(char *)` | `0x0817d2a0` | Loose file takes precedence over an archive member |
| `BglOpenZipFile(FILE *, char *, char *)` | `0x0817e840` | Inserts members into the archive path tree |
| `BTree<LocalFileHeader *>::PutData` | `0x0817f1e0` | Equal keys descend left and create another node; lookup returns the first equal node (earliest physical entry) |
| `Init_Fonts` | `0x080fdd70` | Dungeon font IDs 5/6/7, nominal sizes 9/11/16 |
| `GciLoadTrueTypeFont` | `0x08174640` | Nominal size to integer points at 96 DPI |
| `GciTextWidth(char *, int)` | `0x08174780` | Rounds FTFont bounding-box width |
| `FTFont::BBox(char const *, ...)` | `0x0818b4a0` | Byte-string outline bounds and advances |
| `FTGlyphContainer::Advance` | `0x0818bdc0` | Adds kerning to the glyph advance |
| `GciDrawText(int, int, char *, int)` | `0x081742c0` | Raster baseline followed by FTGL rendering |
| `wordwraptext` | `0x08054760` | Alphabet-width character budget and hard-break behavior |
| `Options::SetThemeName` | `0x080fc480` | Theme metadata, colour insertion/replacement |
| `Options::GetColour` | `0x080fadd0` | Named lookup and missing-colour warning/default |
| `MainMenu::RunScreen` | `0x080ec430` | Destroys the prior screen before constructing its replacement |
| `MainMenuScreen::Create` | `0x080ecae0` | Menu logo position and image-only button registration |
| `MainMenuScreen::RegisterButton(int, int, int, int, char *, char *)` | `0x080ec980` | Forwards geometry unchanged to ECL and retains the button name |
| `MainMenuScreen::RegisterButton(int, int, int, int, char *, char *, char *)` | `0x080eca00` | Tooltip overload also retains the registered name |
| `MainMenuScreen::Remove` | `0x080eca80` | Removes its recorded button names without clearing unrelated controls |
| `MainMenuScreen::~MainMenuScreen` | `0x080ecbc0` | Frees recorded names after the caller removes the screen controls |
| `button_assignbitmap(char *, char *)` | `0x08053020` | Loads the standard image, sets alpha 0.85, installs image drawing |
| `button_assignbitmaps(char *, char *, char *, char *)` | `0x08053400` | Loads all three opaque state images and sets alpha 0.85 on each |
| `Options::ThemeFilename` | `0x080fb4a0` | Default graphics prefix; optional loose custom-theme override |
| `Init_Options` | `0x080fe410` | Stores float window scales from width/640 and height/480 |
| `SetWindowScaleFactor` | `0x08052090` | Stores the two single-precision scales |
| `GetScaledXPosition` / `GetScaledYPosition` | `0x080520b0`, `0x080520e0` | Extended-precision multiplication of the stored float scale, truncated to integer |
| `imagebutton_draw(Button *, bool, bool)` | `0x08055b00` | Image selection and button scissor; no caption/background |
| `imagebutton_draw_blend` | `0x080558f0` | Same state-image selection with DrawBlend |
| `Image::Draw` | `0x08175530` | Unscaled RGBA pixels with blending disabled |
| `Image::SetAlpha` | `0x08174dd0` | Pixel alpha truncates alpha * 255 |
| `display` | `0x080517d0` | Top-left projection, 0.375 translation, ECL drawing |
| `GciMainLoop` | `0x08176200` | Display, queued events, timers, idle callback |
| `button_draw` | `0x08054490` | State palettes, colour quad, caption baseline and clipping |
| `border_draw` | `0x080529a0` | Current-colour line loop at inclusive button edges; a 1x1 loop has no segment |
| `clear_draw` | `0x08052ae0` | Fills the complete rectangle with Background |
| `Button::Draw` | `0x08176fb0` | Invokes the registered drawing callback without adding a scissor |
| `EclRegisterButton` | `0x08179710` | Unique names; newest button inserted at the front |
| `EclRegisterButtonCallbacks` | `0x08179580` | Draw/up/down/move callback order; null callbacks permitted |
| `EclGetButtonAtCoord` | `0x08177820` | Frontmost hit with inclusive right/bottom edges |
| `EclDrawAllButtons` | `0x08179480` | Back-to-front drawing; negative origins skipped |
| `EclDrawButton(int)` | `0x08179350` | Pressed buttons receive highlighted=false, pressed=true |
| `EclRemoveButton` | `0x081790e0` | Clears selection/click state for a removed button |
| `mouse` | `0x08051640` | Left down/up dispatch at event coordinates |
| `passivemouse` | `0x08051150` | Hover dispatch and native software-cursor position |
| `mousemove` | `0x08051490` | Drag update path and software-cursor position |
| `mousedraw` | `0x08051350` | White line cursor geometry |

## Native contract index

| Area | Recovery and implementation mappings |
| --- | --- |
| Archives and assets | [Archives](docs/evidence/archive-reader.md), [mount precedence](docs/evidence/resource-mounts.md), [directory discovery](docs/evidence/resource-mounts.md#directory-discovery), [mounted LAN startup](docs/evidence/ordinary-missions.md#mounted-lan-definitions), [LAN link anchors](docs/evidence/ordinary-missions.md#authored-lan-link-anchors), [TIFF](docs/evidence/tiff-images.md), [scaling](docs/evidence/image-transforms.md). |
| Fonts and text | [Font metrics](docs/evidence/fonts.md), [native drawing](docs/evidence/text-rendering.md), [wrapping](docs/evidence/text-wrapping.md), [Unicode boundaries](docs/evidence/unicode-text.md). |
| Controls and dialogs | [Pointer dispatch](docs/evidence/login-pointer.md), [input](docs/evidence/login-input.md), [composition](docs/evidence/login-composition.md), [dialogs](docs/evidence/message-boxes.md), [tooltips](docs/evidence/tooltips.md), [scrolling](docs/evidence/scroll-bar.md), [mission reader](docs/evidence/mission-details.md). |
| Login and profiles | [Login wording](docs/evidence/login-strings.md), [roster](docs/evidence/login-roster.md), [retirement](docs/evidence/profile-retirement.md), [loading frame](docs/evidence/login-loading.md#loading-frame), [restore](docs/evidence/login-restore.md). |
| Onboarding | [Initial loading](docs/evidence/initial-loading.md), [dialler](docs/evidence/loading-dialler.md), [registration](docs/evidence/registration.md), [gateway choice](docs/evidence/gateway-map.md), [completion](docs/evidence/gateway-completion.md), [boot](docs/evidence/gateway-boot.md). |
| Session and persistence | [Creation](docs/evidence/session-creation.md), [starting date/RNG](docs/evidence/session-start-date.md), [calendar](docs/evidence/game-calendar.md), [clock](docs/evidence/session-clock.md), [storage](docs/evidence/session-storage.md), [autosave](docs/evidence/session-autosave.md), [NPC status, grants and attempt queues](docs/evidence/access-log-tracing.md#npc-persistence). |
| Desktop and maps | [Desktop](docs/evidence/desktop.md), [compact map](docs/evidence/compact-map.md), [expanded map](docs/evidence/expanded-map.md), [route edits](docs/evidence/route-edits.md), [connections](docs/evidence/desktop-connection.md), [Links](docs/evidence/links.md), [InterNIC directory](docs/evidence/links.md#internic-public-directory), [company Links](docs/evidence/links.md#company-internal-services-links), [IP Lookup and link grants](docs/evidence/world-link-policy.md#ip-lookup-and-link-grants), [IP Probe](docs/evidence/world-link-policy.md#ip-probe-reports). |
| Local panes and mail UI | [Hardware](docs/evidence/hardware-pane.md), [Memory](docs/evidence/memory-pane.md), [Status](docs/evidence/status-pane.md), [Finance](docs/evidence/finance.md), [reader](docs/evidence/mail-reader.md), [composer](docs/evidence/mail-composer.md), [attachments](docs/evidence/mail-files.md). |
| Tools and task execution | [CPU](docs/evidence/task-cpu-policy.md), [arithmetic](docs/evidence/task-arithmetic.md), [Password Breaker](docs/evidence/password-breaker.md), [File Copier](docs/evidence/file-copier.md), [File Deleter](docs/evidence/file-deleter.md), [Decrypter](docs/evidence/decrypter.md), [Proxy Disable](docs/evidence/proxy-disable.md), [Trace Tracker](docs/evidence/trace-tracker.md), [Decypher and high security](docs/evidence/criminal-authentication.md), [bank parent setup](docs/evidence/password-administration.md#bank-parent-scope-and-state), [bank entry and checked returns](docs/evidence/password-administration.md#live-bank-administration). |
| Security | [Authentication](docs/evidence/internal-services-entry.md), [remote device levels](docs/evidence/criminal-authentication.md#remote-security-settings), [remembered codes](docs/evidence/access-codes.md), [password-only administration](docs/evidence/password-administration.md), [company administrator/director identity, preparation and administrator repair](docs/evidence/password-administration.md#company-administrator-identity), [voice identity, company contact discovery and phone calls](docs/evidence/voice-identification.md), [ordinary-company public entry](docs/evidence/voice-identification.md#ordinary-company-public-entry), [Voice Analyser phases, file metadata and work arithmetic](docs/evidence/voice-analyser.md), [tracing/caught/reset and shared active consequence composition](docs/evidence/connection-tracing.md), [disconnected lost-login presentation](docs/evidence/connection-tracing.md#disconnected-lost-login-list), [fine storage, generation, confirmation and deadlines](docs/evidence/fines.md), [bank administration records and Commit](docs/evidence/bank-records.md), [company Records](docs/evidence/bank-records.md#company-record-screen), [access logs, deletion and passive-trace recovery](docs/evidence/access-log-tracing.md), [Log Undeleter work and original copying](docs/evidence/access-log-tracing.md#log-undeleter-work), [Log Modifier work and paired edits](docs/evidence/access-log-tracing.md#log-modifier-commit), [hacked-computer news](docs/evidence/access-log-tracing.md#hacked-computer-news), [pending deletion news](docs/evidence/file-deleter.md#all-generation-and-destruction-news). |
| World and records | [Initialized computers](docs/evidence/initialized-computers.md), [academic and person creation](docs/evidence/academic-records.md), [social security](docs/evidence/social-security.md), [criminal](docs/evidence/criminal-records.md). |
| Missions and deferred outcomes | [Ordinary missions](docs/evidence/ordinary-missions.md), [live bypasses in single-file selection](docs/evidence/ordinary-missions.md#live-bypasses-in-single-file-selection), [Revelation release](docs/evidence/ordinary-missions.md#grand-tour-victory), [Act 3 attachment purchase](docs/evidence/ordinary-missions.md#act-3-revelation-submissions), [type-10 remove-user missions](docs/evidence/ordinary-missions.md#remove-user-generation-and-completion), [type-5 framing](docs/evidence/ordinary-missions.md#frame-user-claims), [framing with a blank residence](docs/evidence/ordinary-missions.md#framing-with-a-blank-residence-or-a-staged-player), [financial accounts and type-3 jobs](docs/evidence/financial-missions.md), [saved bank robbery events](docs/evidence/financial-missions.md#saved-bank-robbery-events), [robbery admission](docs/evidence/financial-missions.md#selected-bank-robbery-admission), [Player attempts](docs/evidence/financial-missions.md#player-bank-transfer-attempts), [robbery outcomes](docs/evidence/financial-missions.md#selected-bank-robbery-outcomes), [robbery dispatch](docs/evidence/financial-missions.md#live-bank-robbery-dispatch), [Player account ownership](docs/evidence/player-financial-accounts.md), [Player linked-balance policy](docs/evidence/player-financial-policy.md), [type-7 account changes](docs/evidence/account-change-missions.md), [trace-user completion queries](docs/evidence/account-change-missions.md#captured-investigation-receiver), [deferred trace-user claims](docs/evidence/account-change-missions.md#deferred-trace-user-claims), [generated trace UI](docs/evidence/account-change-missions.md#generated-trace-user-ui-continuation), [NPC uptake/attempts, canonical ratings/connections, selected births, caught phases and live Player teardown](docs/evidence/npc-trace-publication.md), [modem-linked investigations](docs/evidence/npc-trace-publication.md#investigations-linked-to-a-dial-up-modem), [NPC ALL-file attempts and bounce evidence](docs/evidence/npc-trace-publication.md#file-attempts-and-establishconnection), [NPC bank-transfer attempts](docs/evidence/npc-trace-publication.md#npc-bank-transfer-attempts), [NPC shutdown attempts](docs/evidence/npc-trace-publication.md#npc-shutdown-attempts), [caught legal scheduling, execution and arrest news](docs/evidence/caught-legal-events.md), [Gateway identity, seizure and escape ratings](docs/evidence/gateway-seizure.md), [saved obituary UI](docs/evidence/obituary-ui.md), [board](docs/evidence/mission-board.md), [mission mail](docs/evidence/mission-mail.md), [file banks](docs/evidence/file-banks.md), [ALL deletion generation, completion and trace admission](docs/evidence/file-deleter.md#all-generation-and-destruction-news), [ALL theft selection, generation, objectives, admission, delivery, news and completion consequences](docs/evidence/all-file-theft.md), [empty delivery-server creation and dedicated screen routing](docs/evidence/file-servers.md#live-dedicated-file-servers). |
| Services and purchases | [Help](docs/evidence/internal-services-help.md), [software market](docs/evidence/software-market.md), [Connection Analysis HUD](docs/evidence/software-market.md#connection-analysis-hud), [bypass targeting](docs/evidence/software-market.md#bypass-tasks), [hardware orders](docs/evidence/hardware-market.md), [security device drivers](docs/evidence/hardware-market.md#security-device-drivers), [gateway catalogue](docs/evidence/gateway-catalogue.md), [gateway exchange](docs/evidence/gateway-catalogue.md#gateway-exchange), [bank terms](docs/evidence/bank-loan-terms.md), [interest](docs/evidence/loan-interest.md). |
| Tutorial | [Progression](docs/evidence/tutorial-progression.md), [chapter two](docs/evidence/tutorial-chapter-two.md), [chapter three](docs/evidence/tutorial-chapter-three.md), [combined checks](docs/evidence/tutorial-sequence.md). |
| Audio | [WAV](docs/evidence/wav-effects.md), [UN05](docs/evidence/un05-decoder.md), [output](docs/evidence/audio-output.md), [preferences](docs/evidence/audio-settings.md), [music](docs/evidence/menu-music.md). |

[Content origins](docs/evidence/content-origins.json) retain additional qualified
addresses, text use sites and deliberate differences. Independent test inventories
remain test inputs. Recovered wording stays attributed to Introversion Software;
[NOTICE](NOTICE) retains copied-code and dependency attribution.
