# Implementation audit

Updated 2026-11-18 from completed slices in the [mission plan](docs/MISSIONS_PLAN.md)
and linked implementation evidence. Unfinished acceptance work earns no credit.
Scope: full-game capabilities beyond the completed migration/tutorial path.

**Overall capability checklist: 45% (19/42 done).** Each numbered row has equal
weight; partial work earns no credit. This measures delivered capabilities, not
effort, function coverage or full native parity. Keep the checklist stable;
record scope changes when adding, splitting or removing rows.

19 Done, 17 Partial, 6 Open. Done means the stated scope is implemented with
recorded checks; Partial means a usable subset; Open means no usable implementation.

| # | Capability | Status | Delivered scope / remaining work |
| --- | --- | --- | --- |
| 1 | Retail resources | Done | Archives, loose-file precedence and asset decoding. |
| 2 | Display, audio and input mechanisms | Done | Fonts, catalogs, controls, text input, sound/music decoding and playback. |
| 3 | Profiles and onboarding | Done | Registration, login, retirement and boot. |
| 4 | Standalone saves | Done | Profiles, save/load, background autosave and checked logoff. |
| 5 | Desktop and inspection | Done | HUD, launcher, Hardware, Memory, Status and Finance. |
| 6 | Map and connections | Done | Links, routes, bounces, dialling and disconnect. |
| 7 | Session clock and tasks | Done | Clock, RNG, CPU allocation and task scheduling. |
| 8 | Tutorial | Done | All three chapters and their supported gameplay sequence. |
| 9 | Mail UI and outgoing delivery | Done | Read, compose, reply, delete, attach, Send and saved queues. |
| 10 | Software market | Done | 27 products / 73 versions; purchases and prerequisites, not every tool runnable. |
| 11 | Password Breaker | Done | Selected account/raw-challenge rules and shared live task/window; standalone InterNIC raw targeting is available through its password field. |
| 12 | File Copier | Done | Supported remote/local transfers and attachment workflow. |
| 13 | Trace Tracker | Done | Versions 1–4 and live trace presentation. |
| 14 | Internal Services Help | Done | Five menus, 24 documents and mail receipts. |
| 15 | Gateway catalogue | Done | Browse definitions and trade-in quotes; no exchange. |
| 16 | Current bank account | Done | Overview, loan rates and recurring saved interest/notices. |
| 17 | Mission-board browsing | Done | Generated/saved offers, rank visibility, selection and details. |
| 18 | World generation | Partial | Ordinary companies, people, initialized services, record databases and financial accounts. Initial population captures consumed naming pools for saved continuation; selected per-person financial generation reuses existing banks; selected dynamic person/agent creation now returns complete constructor/actor/record candidates. Selected opening now assigns missing company administrators with native selection order and ordinary-person fallback, retaining the first managing-director selection without another draw; restored opening repairs invalid captured administrators. Investigator factory integration, other computer families, background simulation and native warm-up remain absent. |
| 19 | General remote computers | Partial | Canonical ordinary type-2 targets and initialized services have account authority and routing; company and Uplink cypher administration reach Logs. Password-only challenges persist separately and selected opening fills missing secrets; checked InterNIC authority publishes its native accepted-password log. Scoped raw Password Breaker work now remembers CODE-only values without logging in. InterNIC password input, automatic acceptance and administration/Logs navigation are usable. Company administrator/director names persist separately from login records; historical unknown directors remain unknown when administrators are already known; selected opening fills missing identities and repairs resolved nonzero owners on restore. A separate selected voice query now prepares raw-name child identities without live access. Protected account UserID now requires a live session/epoch-bound password page; bank customer authority remains independent of captured parent requirements. Body 40 saves voice requirements; selected setup/review now supports the native three-child bank order and missing cypher difficulty while retaining known facts. Bank About contact discovery is usable. Live bank parent authority and remaining admin destinations are incomplete. Generic public and record/link routes remain incomplete. |
| 20 | Active security and tracing | Partial | Canonical monitors/traces, high-security entry with session/epoch-bound password pages, caught disconnects and saved credential/system resets; broader caught/legal effects absent. |
| 21 | Mission generation | Partial | Initial/recurring offers and expiry for enabled file, record and Balance/Loan/TraceTransfer families; full family mix, fine deadlines and native warm-up absent. |
| 22 | Mission acceptance/contact | Done | Accept, Contact negotiation, upfront terms, abandonment and stable saved assignment/payment publication for enabled families. [Checks](docs/evidence/ordinary-missions.md#ms7b-contact-controller). |
| 23 | File-copy missions | Partial | Generated named-file and encrypted theft, paid default/custom UI and recurring saved journeys; ALL/news/retaliation absent. |
| 24 | File-deletion missions | Partial | Generated named-file jobs, live Deleter and paid default/custom saved journeys. Authored/restored ALL deletion jobs now use captured news evidence and publish rewards/removal plus selected trace investigations, temporary accounts and RNG atomically, with default/custom, stale/failure and fresh-process checks. Default ALL generation and destruction-news production remain absent. [Checks](docs/evidence/file-deleter.md#ms8a3b-generated-deletion-missions). |
| 25 | Database-change missions | Done | Academic, social-security and criminal jobs have selected generation, edits, deferred rewards and paid default/custom recurring save/reload/UI checks. [Academic](docs/evidence/academic-records.md#ms8c5c-paid-academic-journey), [social](docs/evidence/social-security.md#ms8d5b2-live-recurrence-and-rule-reselection), [criminal](docs/evidence/criminal-records.md#paid-missions-and-saved-continuation). |
| 26 | Financial missions | Partial | [Canonical banks, customer views, single-line statements, Balance/Loan generation and deferred claims](docs/evidence/financial-missions.md). [Default/custom paid jobs, retained assignments, deterministic recurrence, changed-rule/catalog continuation and local retail-asset UI](docs/evidence/financial-missions.md#custom-rules-and-saved-recurrence) pass without profile writes during inspection. TraceTransfer generation composes selected settlement, money/log/offer/RNG publication and captured-name claims. Independent default/custom vectors, complete live financial publication and paid statement-to-receiver recurring save/reload/UI journeys pass. The selected type-7 query checks original evidence and captured balances; typed objectives persist across assignments/offers/NPC queues with unsupported admission and quiescent inspection. Player settlement for NPC endpoints now has selected access/Proxy rules and scoped atomic session authority, with default/custom, stale/cancel and saved continuation checks. Customer transfer controls now preserve exact input/keyboard behavior, selected outcomes and failed-result rollback; default/custom saved journeys and Desktop entry/cancel pass. Selected bank investigation candidates now preserve the existing source grant, receiver and offer/RNG boundaries under native Player/NPC admission. Live completion, type-7 jobs and general Player-account transfers remain unavailable. |
| 27 | Trace/destruction missions | Open | Trace-user and remove-computer contracts. |
| 28 | Story and news | Partial | Body 46 preserves optional ordered news with date, signed type/raw metadata and literal/catalog/null text. Strict read-only inspection, save/reload and changed-provider continuation retain captured facts without Lua/RNG. Selected arrest-news/status candidates, new-session news initialization and checked pending arrest-news publication are implemented; known history skips preparation. Breach sweeps now publish selected hacked-computer news with native variants, occurrence dates and shared RNG before investigation eligibility. Caught-event admission, the news UI, other news families, ARC/Arunmor and plot progression remain absent. |
| 29 | NPC/company simulation and mail | Partial | Generated people/companies, employer delivery, selected status preparation, atomic status/administrator-replacement candidates, saved NPC grants/queues/named attempts and nullable Connection history with selected Lua birth/missing-history capture. Canonical ratings have selected Lua construction/missing-history preparation; incoming notices have selected head consumption and saved submission order. Selected uniform preservation now keeps missing actor history with one query per domain while legacy/custom per-actor preparation stays isolated. Body 46 retains arrest/shooting and independent warning payloads. Pending legal events now publish status/administrator replacement, complete fallback births, arrest news/RNG and event removal atomically while preserving borrowed owners. Selected Lua prepares independent ordinary/fast captured requests; complete caught admission, live agent competition, economy/plot simulation and incoming attachments remain absent. |
| 30 | Other file tools | Partial | Playable File Deleter and Decrypter; Defragmenter and remaining file operations absent. |
| 31 | Logs and passive tracing | Partial | Paired storage/writes, authenticated computer/NPC-account Logs, company and Uplink cypher administration and playable selected Log Deleter with committed-edit diagnostics. Breach sweeps publish selected investigation admission with saved jobs, credentials, flags, counters, hacked-computer news and RNG. ALL deletion completion now has a distinct selected admission path without breach action/dedup gates. Private lookup/attempt/dispatch candidates cover recovery, attribution, investigator/offer selection and deadlines. Selected private caught prefixes now compose counters, criminal edits and ordered canonical rating notices. Scoped direct security-code candidates reuse selected reset policy; private warning/code composition preserves canonical recipient order, double rotation and RNG with default/custom and saved checks. Player fines and full caught publication remain unfinished. Body 45 also preserves raw NPC connection history independently of grants, including through live opening; selected Lua now captures final-kind birth routes and explicitly prepares missing history. Body 28 preserves NPC status/grants/queues and named attempts; selected opening prepares missing status without rerunning known facts; live NPC dispatch/consequences and current-account editing remain. Bank computer Logs now use the complete three-child administration gate. |
| 32 | Other password/network/security tools | Partial | Playable Proxy Disable and Decypher; Dictionary Hacker, IP tools, bypassers and remaining analysis absent. |
| 33 | LAN systems and tools | Open | Topology, navigation, protection and LAN tools. |
| 34 | Voice systems | Partial | Saved phone links now use selected status-based answering and C++ native-timed ringing/speech/audio through normal connection/log publication. Bank About exposes raw director/administrator contact details and checked phone Add/reveal, including historical unknown-director fallback. Private voice-identity candidates preserve raw administrator comparison. Installed Voice Analyser now records/analyses phone speech, requests native-timed playback and publishes version-2 file loads/stores with selected work, placement/stale guards and fresh-process stored-file playback. The separate C++ voice child now has selected playback outcomes and checked partial parent capture with replay/epoch guards. Desktop now wires the complete bank parent, native menu/Logs returns and version-4 computer-log deletion, with customer-scope isolation. Non-population phone contacts remain unsupported. |
| 35 | Record databases | Partial | Academic/social/criminal banks, authentication, specialized search/edit UIs and direct Logs; generic Records, Security/admin and Arrest remain unavailable. |
| 36 | Full banking | Partial | Canonical multiple/person-owned accounts, scoped customer account/statement pages and NPC-account log deletion. Additional Player-owned account values and ordered links survive storage/inspection; selected Lua opening prepares missing primary links and queries wrapping totals. Additional-account live opening remains gated until the remaining consumers are wired. Selected NPC settlement candidates preserve wrapping balances and paired logs atomically; current-account editing, player transfers, account creation, borrowing and repayment remain unavailable. |
| 37 | Stock market | Open | Prices, holdings and trading. |
| 38 | Gateway/hardware purchasing | Open | Exchange, installation, capacity and delivery effects. |
| 39 | Legal consequences and endings | Partial | Saved obituary reporting opens without live gameplay or save changes. Canonical capture uses selected linked-balance/calculation rules and rejects missing history. Supported pending Player gateway seizures now save atomically and enter the timed Disavowed screen; Return opens Login and a later load reads the frozen obituary. Pending escapes publish selected rating changes and ordered notices atomically. Private caught prefixes prepare company-size penalties, existing convictions and Player/NPC notices together. Caught-event admission, arrest, fines, gateway nuke, other live ending variants and campaign endings remain open. |
| 40 | Retail save import | Open | Original save formats and compatibility. |
| 41 | Options UI | Partial | Preferences storage exists; interactive options remain unavailable. |
| 42 | IRC | Open | Connection, channels and chat UI. |

**Recorded Ghidra reference:** project `Uplink`, program `/Linux/uplink.bin.x86`, analyzed x86
ELF, 6,710 functions; SHA-256 `ed9321f9…d17106d` matches the pinned reference.
The native index includes mission/world generators, NPCs, tools, LAN, banking,
records, plot/news and legal events. Indexed symbols are leads, not recovered
contracts. Existing behavior recovery is linked from the
[native architecture](UPLINK-ARCHITECTURE.md) and
[runtime inventory](docs/runtime-inventory.md). New slices must use or extend
those recovered contracts.

Standalone additions already implemented: selected Lua rule packs, validated
hosts, English string catalogs and focused diagnostics. These do not add points.
Current automated/recorded checks do not establish full native visual/audio
parity. Cocoa walkthrough, physical input/IME, the reported Tutorial CPU-row
failure and audible intro stutter remain acceptance work.

**Next:** further mission families, general player transfers and their legal
consequences, then NPC/plot work. Each capability-changing
slice updates its affected rows, totals and rounded `100 × done / total` percentage
under [the working agreement](AGENTS.md#finish-and-commit).
