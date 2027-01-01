# Implementation audit

<!-- audit-coverage:start -->

| Measure | Coverage | How it is counted |
| --- | ---: | --- |
| Strict completion | **55%** | 22 of 40 supported capabilities are Done. |
| Estimated playable coverage | **≈83%** | Partial credit brings the total to 33.05 of 40. |

**22 Done, 18 Partial, 0 Open.**

<!-- audit-coverage:end -->

Every supported capability has equal weight. Done earns full credit. Partial
earns the judgment-based credit below in the playable estimate. Open means
there is no playable scope yet. Both measures describe implementation coverage.
[Native comparisons](UPLINK-ARCHITECTURE.md#native-contract-index) and
[open acceptance](docs/STATUS.md#open-acceptance-and-reported-defects) track
fidelity and verification separately.

| Partial credit | Playable scope | Audit rows |
| ---: | --- | --- |
| 85% | Main journeys work through completion and payment. Some variants remain. | 23, 24 |
| 65% | Core interactions work, with gaps in tools, routes or outcomes. | 18, 19, 20, 21, 26, 31, 32, 33, 34 |
| 50% | Selected journeys work. Major branches or operations remain. | 27, 28, 29, 30, 35, 36, 39 |

Original Uplink save import and IRC are permanent exclusions. Standalone saves
are covered in row 4. Standalone additions such as
[pack-authored missions](docs/content/mission-authoring.md) earn no separate points.

## Capability checklist

| # | Capability | Status | Playable scope and main gap |
| --- | --- | --- | --- |
| 1 | Retail resources | Done | Load retail archives, loose overrides and authored LAN definitions. [Resource mounts](docs/evidence/resource-mounts.md). |
| 2 | Display, audio and input mechanisms | Done | Fonts, catalogs, controls, text input and sound/music playback. [Resource and UI architecture](ARCHITECTURE.md#resources-text-and-audio). |
| 3 | Profiles and onboarding | Done | Register, log in, retire and boot an agent. [Login and onboarding evidence](UPLINK-ARCHITECTURE.md#native-contract-index). |
| 4 | Standalone saves | Done | Load profiles, autosave, log off safely and manage five quicksaves per agent. Quicksaves can restore retired agents. [Save compatibility](docs/content/sessions.md#saves-and-compatibility). |
| 5 | Desktop and inspection | Done | HUD, launcher, Hardware, Memory, Status, Finance, Connection Analysis and supported administrator Security pages. [Pack-defined forms](docs/content/runtime.md#hud-toolbar) can open from the toolbar and schedule saved consequences. [Desktop owners](docs/runtime-inventory.md#c-controllers). |
| 6 | Map and connections | Done | Discover links, build bounce routes, dial and disconnect. Packs choose dial initiation and map handoff during page replacement. [Expired bookmarks](docs/content/tutorial.md#l2b-link-permission-and-c-links-view) stay removable after reopening. Both maps show active traces. The expanded map marks [remembered accounts](docs/evidence/expanded-map.md#remembered-account-outlines). [Route evidence](docs/evidence/route-edits.md). |
| 7 | Session clock and tasks | Done | Game clock, RNG, CPU allocation and scheduled tasks with saved continuation. [Clock evidence](docs/evidence/session-clock.md). |
| 8 | Tutorial | Done | Play all three chapters. [Tutorial contract](docs/content/tutorial.md). |
| 9 | Mail UI and outgoing delivery | Done | Read, compose, reply, delete and send with attachments and saved delivery queues. [Mail contract](docs/content/mail.md). |
| 10 | Software market | Done | Browse and buy 27 products across 73 versions with selected pricing and prerequisites. See rows 11–13, 30 and 32 for tool coverage. [Market contract](docs/content/software.md#software-market-contract). |
| 11 | Password Breaker | Done | Run account and standalone password challenges through the live tool, including InterNIC. [Password Breaker evidence](docs/evidence/password-breaker.md). |
| 12 | File Copier | Done | Copy files between local and supported remote banks, including dedicated delivery servers, and prepare attachments. [File Copier evidence](docs/evidence/file-copier.md). |
| 13 | Trace Tracker | Done | Use versions 1–4 to watch a live trace. [Trace Tracker evidence](docs/evidence/trace-tracker.md). |
| 14 | Internal Services Help | Done | Browse five menus, read 24 documents and request any of the six eligible Getting Started documents by mail. [Help contract](docs/content/services.md#internal-services-help). |
| 15 | Gateway catalogue | Done | Browse gateway models and trade-in quotes. Paid exchanges prepare in the background and install on login. [Exchange evidence](docs/evidence/gateway-catalogue.md#gateway-exchange). |
| 16 | Current bank account | Done | View the current account, get selected loan rates and receive recurring interest notices. Packs choose loan principal after interest and monthly membership collection order. [Banking contract](docs/content/banking.md). |
| 17 | Mission-board browsing | Done | Browse generated or saved offers by rank and read mission details. [Board contract](docs/content/missions.md#mission-board-data-and-visibility). |
| 18 | World generation | Partial | Opening and live generation cover companies, people, computers, records and accounts. Plot-company and object updates still have gaps. [World contract](docs/content/world.md), [opening verification](docs/MISSIONS_PLAN.md#native-fidelity-gates). |
| 19 | General remote computers | Partial | Use InterNIC, ordinary company services, mainframes, dedicated file servers and selected story sites. Some bank administration, Records and Links routes remain incomplete. [Remote access contract](docs/content/authentication.md). |
| 20 | Active security and tracing | Partial | Monitors, high-security entry, trace disconnects and credential resets work. Offline recovery requires known infection history. [Security contract](docs/content/security.md). |
| 21 | Mission generation | Partial | Starter and recurring offers generate and expire for supported families. The full family mix, aligned native warm-up and broader fine admission remain open. [Generation plan](docs/MISSIONS_PLAN.md#mission-families). |
| 22 | Mission acceptance/contact | Done | Accept, negotiate through Contact, receive advances and abandon supported assignments. [Contact contract](docs/content/mission-contact.md). |
| 23 | File-copy missions | Partial | Deliver named, encrypted and ALL-file jobs for payment, including generated mainframe and LAN routes. Older jobs with unknown ALL objectives remain unsupported. [Theft evidence](docs/evidence/all-file-theft.md), [remaining mission variants](docs/MISSIONS_PLAN.md#mission-families). |
| 24 | File-deletion missions | Partial | Complete named and ALL-file deletion jobs on ordinary, mainframe and LAN targets, with payment and deferred news. [Deletion evidence](docs/evidence/file-deleter.md), [remaining mission variants](docs/MISSIONS_PLAN.md#mission-families). |
| 25 | Database-change missions | Done | Generate, perform and get paid for academic, Social Security and criminal-record changes. [Record mission contract](docs/content/record-missions.md). |
| 26 | Financial missions | Partial | Balance, Loan, TraceTransfer, account-change and fine claims have playable paths. General Player transfers remain open. [Financial evidence](docs/evidence/financial-missions.md), [account-change evidence](docs/evidence/account-change-missions.md). |
| 27 | Trace/destruction missions | Partial | Trace Hacker, Remove Computer and several framing paths settle. Some LAN and Revelation-driven outcomes remain open. [Mission generation](docs/content/mission-generation.md), [mission plan](docs/MISSIONS_PLAN.md). |
| 28 | Story and news | Partial | Campaign assignments, replies, program handoffs, selected endings and news work. Other scenes, news families and earned retail ending comparisons remain open. [Campaign state](docs/content/sessions.md#opening-campaign-state), [open verification](docs/MISSIONS_PLAN.md#open-verification). |
| 29 | NPC/company simulation and mail | Partial | NPC and company activity includes incoming mail, queued NPC attempts, growth and fees. Broader economy and plot simulation and incoming attachments remain open. [NPC contract](docs/content/npc.md), [mail contract](docs/content/mail.md). |
| 30 | Other file tools | Partial | Use File Deleter, Decrypter, Defrag and Log Undeleter. Packs can replace [file-click task responses](docs/content/file-tools.md#file-click-task-response). Other file operations remain open. [File tools contract](docs/content/file-tools.md), [log tools contract](docs/content/logs.md). |
| 31 | Logs and passive tracing | Partial | Connection evidence, log editing and recovery, and selected passive investigations work. Packs can replace [log-click task responses](docs/content/logs.md#live-log-tools). Remaining caller and framing paths are tracked in the [tracing plan](docs/TRACING_PLAN.md) and [mission plan](docs/MISSIONS_PLAN.md). |
| 32 | Other password/network/security tools | Partial | Use IP Lookup, IP Probe, Dictionary Hacker, Decypher, disablers and targeted bypasses. Packs choose progress controls, panel motion, Decypher selection reactions and disabler retirement timing. Other analysis tools remain open. [Task contract](docs/content/tasks.md), [security contract](docs/content/security.md). |
| 33 | LAN systems and tools | Partial | Generated and authored LANs support discovery, Scan, Probe, Spoof, Force and selected guarded routes. Stock assigned-page File Server entry still needs verification. [LAN verification](docs/MISSIONS_PLAN.md#open-verification). |
| 34 | Voice systems | Partial | Call known contacts, record and replay samples, and use supported voice checks. Packs choose call views, Analyser layout, motion, focus, caption timing and audio, task phase dispatch, recording and playback timing, download sources, and file metadata. Non-population contacts remain unsupported. [Voice identification](docs/evidence/voice-identification.md), [Voice Analyser](docs/evidence/voice-analyser.md). |
| 35 | Record databases | Partial | Search and edit academic, Social Security and criminal records. Record forms support pack layout reload. Supported company and bank views expose Records and Commit. Other generic routes and administrative actions remain open. [Records contract](docs/content/records.md). |
| 36 | Full banking | Partial | Open multiple accounts, view statements, borrow and repay, and make supported transfers. General transfers and some administrative actions remain open. [Banking contract](docs/content/banking.md), [financial evidence](docs/evidence/financial-missions.md). |
| 37 | Stock market | Done | Browse quotes and price charts, register, trade, reopen holdings and view administrator logs. [Stock market contract](docs/content/authentication.md#stock-market-quotes). |
| 38 | Gateway/hardware purchasing | Done | Buy and install hardware, run supported drivers and order a replacement gateway. Packs can set refunds for failed installations. [Hardware upgrades](docs/content/services.md#hardware-upgrades), [gateway catalogue](docs/content/services.md#gateway-catalogue-recovery). |
| 39 | Legal consequences and endings | Partial | Pay or default on fines, face supported seizures or escapes, and reach selected campaign endings and obituary screens. Other arrest paths and ending variants remain open. [Fines evidence](docs/evidence/fines.md), [ending contract](docs/content/sessions.md#selected-campaign-endings). |
| 40 | Retail save import | Excluded | Import saves from the original Uplink. |
| 41 | Options UI | Done | Set and apply pack-defined resolutions and font sizes, button animation, music and sound from Login. [Options evidence](docs/evidence/audio-settings.md#options-screen). |
| 42 | IRC | Excluded | Connect to IRC and use channels or chat. |
