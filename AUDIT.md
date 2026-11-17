# Implementation audit

Updated 2026-11-16 against the working tree and live Ghidra reference.
Scope: full-game capabilities beyond the completed migration/tutorial path.

**Overall capability checklist: 40% (17/42 done).** Each numbered row has equal
weight; partial work earns no credit. This measures delivered capabilities, not
effort, function coverage or full native parity. Keep the checklist stable;
record scope changes when adding, splitting or removing rows.

17 Done, 8 Partial, 17 Open. Done means the stated scope is implemented with
recorded checks; Partial means a usable subset; Open means no usable implementation.

| # | Capability | Status | Delivered scope / remaining work |
| --- | --- | --- | --- |
| 1 | Retail resources | Done | Archives, loose-file precedence and asset decoding. |
| 2 | Display, audio and input mechanisms | Done | Fonts, catalogs, controls, text input, sound/music decoding and playback. |
| 3 | Profiles and onboarding | Done | Registration, login, retirement and boot. |
| 4 | Standalone saves | Done | Profiles, save/load, autosave and logoff. |
| 5 | Desktop and inspection | Done | HUD, launcher, Hardware, Memory, Status and Finance. |
| 6 | Map and connections | Done | Links, routes, bounces, dialling and disconnect. |
| 7 | Session clock and tasks | Done | Clock, RNG, CPU allocation and task scheduling. |
| 8 | Tutorial | Done | All three chapters and their supported gameplay sequence. |
| 9 | Mail UI and outgoing delivery | Done | Read, compose, reply, delete, attach, Send and saved queues. |
| 10 | Software market | Done | 27 products / 73 versions; purchases and prerequisites, not every tool runnable. |
| 11 | Password Breaker | Done | Selected rule, progress and live task/window. |
| 12 | File Copier | Done | Supported remote/local transfers and attachment workflow. |
| 13 | Trace Tracker | Done | Versions 1–4 and live trace presentation. |
| 14 | Internal Services Help | Done | Five menus, 24 documents and mail receipts. |
| 15 | Gateway catalogue | Done | Browse definitions and trade-in quotes; no exchange. |
| 16 | Current bank account | Done | Overview, loan rates and recurring saved interest/notices. |
| 17 | Mission-board browsing | Done | Saved offers, rank visibility and details; default board empty. |
| 18 | World generation | Partial | Lua-generated ordinary companies/public/internal facts with configurable naming; other computer families, background contents and native warm-up absent. Ordinary target routing remains pending. |
| 19 | General remote computers | Partial | Fixed tutorial/services routes; arbitrary hosts/accounts absent. |
| 20 | Active security and tracing | Partial | Supported hosts/monitors and test disconnect; wider effects absent. |
| 21 | Mission generation | Open | Startup/recurring offers, deadlines and replenishment. |
| 22 | Mission acceptance/contact | Partial | Automatic named-file acceptance, stable transfer/grants and upfront payment; Contact/negotiation absent. |
| 23 | File-copy missions | Partial | Preassigned claims/rewards work; general jobs and ALL targets absent. |
| 24 | File-deletion missions | Open | Targets, completion and consequences. |
| 25 | Database-change missions | Open | Academic, criminal and other record contracts. |
| 26 | Financial missions | Partial | [Canonical banks, authenticated customer views, Balance/Loan generation and deferred claims](docs/evidence/financial-missions.md) are implemented. Paid UI, recurring jobs and changed-rule saved journeys remain open. TraceTransfer, type-7 changes and general transfers need their own mechanisms/recovery. |
| 27 | Trace/destruction missions | Open | Trace-user and remove-computer contracts. |
| 28 | Story and news | Open | ARC/Arunmor, plot events and news progression. |
| 29 | NPC/company simulation and mail | Partial | Bounded mail outcomes; agent/economy simulation and incoming attachments absent. |
| 30 | Other file tools | Open | Delete, decrypt and defragment operations. |
| 31 | Logs and passive tracing | Open | Mutable log banks, log tools and investigations. |
| 32 | Other password/network/security tools | Open | Dictionary/decypher, IP tools, proxy/firewall bypass and analysis. |
| 33 | LAN systems and tools | Open | Topology, navigation, protection and LAN tools. |
| 34 | Voice systems | Open | Phone, recording/analysis and voice authentication. |
| 35 | Record databases | Open | General academic, criminal and social-security servers. |
| 36 | Full banking | Open | Multiple accounts, creation, transfers, borrowing and repayment. |
| 37 | Stock market | Open | Prices, holdings and trading. |
| 38 | Gateway/hardware purchasing | Open | Exchange, installation, capacity and delivery effects. |
| 39 | Legal consequences and endings | Open | Arrest, fines, seizure, gateway nuke, game-over and campaign endings. |
| 40 | Retail save import | Open | Original save formats and compatibility. |
| 41 | Options UI | Partial | Preferences storage exists; interactive options remain unavailable. |
| 42 | IRC | Open | Connection, channels and chat UI. |

**Ghidra:** live project `Uplink`, program `/Linux/uplink.bin.x86`, analyzed x86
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

**Next:** mission generation and acceptance, then general remote hosts/logs and
the tools needed by the next mission family. Update affected rows as each slice
lands; count Done rows and round `100 × done / total` to the nearest percent.
