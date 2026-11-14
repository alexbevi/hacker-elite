# Current rules, hosts and saved state

## Debug-host extension, 2026-11-13

D2 advances base to 0.125.0 and the runtime contract to
org.hackerelite.lua-5.5.1.v124. All VMs receive the common bounded host.debug
binding in addition to the domain hosts below. Eighteen game-rule/data behaviors,
38 exports, null state schemas, numeric patches and body 9 are unchanged. The
base selection SHA-256 at this extension is
c78231b833f252f5bdc4bd62c7a65d434084e7c990435b477c0c3947a6eb9753.
Logging configuration is absent from content identity and saves. See
[the contract](CONTENT_PACKS.md#script-debug-logging). The earlier audit remains
the provenance of the domain inventory; later rule-source logging changes retain
normal content identity.

## Audit checkpoint

L4a audits runtime commit `8fb1244` on 2026-11-12. It changes documentation only.
The base is 0.124.0, with runtime contract `org.hackerelite.lua-5.5.1.v123`,
18 Lua modules, 18 declared behaviors and 38 exports. Every behavior has a null
state schema. The resolved base gameplay SHA-256 is
`0e54ea5804bab651882b16fc48d32f77250f4d9a10504e1134d25bc835d56de6`.
The catalog totals below include L4b4b's Tutorial CPU caption on 2026-11-13;
that presentation change leaves this runtime contract and gameplay digest fixed.

The [manifest](../packs/org.hackerelite.base/manifest.json) defines signatures,
features and budgets. The [behavior registry](migration-result.md#selected-behavior-registry)
maps each module to its C++ owner, focused checks and native evidence. The
[ownership decision](script-boundary.md#accepted-ownership) applies to new work.
Its L0 inventory and the versioned sections in [the pack guide](CONTENT_PACKS.md)
are history, not additional active APIs. Update this checkpoint when contracts
change; a provenance file's landed version need not equal the current base.

## Active exports

All targets below have prefix `org.hackerelite.base:`. All are game rules/data;
none owns a screen, input focus, animation or UI audio.

| Target | Exports | Rule responsibility |
| --- | --- | --- |
| session.start-date | choose | Initial world date and RNG draws. |
| world.gateway-locations | coordinate | Gateway coordinates for the admitted variants. |
| session.initialize | initialize, deliver, initialize_files, message_sender, computer_name | Initial world/data declarations, initial delivery and canonical raw identities. |
| session.clock | advance | Game-time increments and admission delays. |
| bank.loan-terms | annual_rate | Loan-rate thresholds. |
| world.link-policy | can_remove | Protected-link permission. |
| tutorial.progression | advance | Three-chapter objectives, retries, lesson IDs and semantic hints. |
| tasks.cpu-policy | allocate, work, cycle | Priority redistribution, accumulated work and task-cycle admission/budget. |
| world.authentication | authenticate, permits, credential | Supported account data, authentication and operation permissions. |
| software.market | catalogue, purchase | Product data, prices, prerequisites and purchase outcomes. |
| tasks.password-breaker | target, advance | Cracking progress, variance, guesses and completion. |
| world.security | describe, evaluate, caught, idle, file_target_allowed | Supported security systems, trace/caught rules, shared world gate and file permission. |
| tasks.file-copier | evaluate | Copy work, phases and attach/store/reset outcomes. |
| missions.file-copy | evaluate | Claim/body/file acceptance and completion outcome. |
| world.mail | initialize, route, process, targetable | Mailbox data, routing, score/payment/log/narrative candidates and targetability. |
| missions.board | initialize, visible | Initial offer bank and rating eligibility. The default bank is empty. |
| gateway.catalogue | catalogue, quote | Admitted/sorted gateway offers, text references and quote. Exchange is unavailable. |
| bank.loan-interest | evaluate, initialize | Recurring charge/notice/deadline and missing-deadline seeding. |

## Host capabilities

These are the complete named host sets registered by the listed game owners at
this checkpoint. Hosts validate the active invocation phase; registration does
not authorize every operation from every export. Result hosts stage candidates
or declarations. Their names, including `publish` and `pay`, do not grant direct
access to the live world. C++ validates identity, bounds, references and lifetime
before publication. See each linked implementation and the pack guide for exact
arguments, phase restrictions, outcomes and failure semantics.

| Owner/context | Named hosts, excluding common numeric operations |
| --- | --- |
| [SessionStartDate](../src/game/session_start_date.cpp) | random, date |
| [Session creation/delivery](../src/game/session_creation.cpp) | random, land_count, land_coordinate, gateway_coordinate, occupied, has_host, stats, hardware, cpu, gateway_file, add_host, account, code, link, world_date, message, message_link, mission, mission_link |
| [Missing remote files](../src/game/session_files.cpp), separate session.initialize activation | has_host, remote_bank, remote_file |
| session.initialize raw sender/computer-name queries, separate activations | None. C++ validates returned bytes and producer-authorized name references. |
| [TaskCpuPolicy](../src/game/task_cpu_policy.cpp) | priority, publish_priority, publish_work, publish_cycle |
| [TutorialProgression](../src/game/tutorial_progression.cpp) | is_connected, remote_host, remote_page, software_menu_open, attachment_title, route_count, route_host, file_count, file_title, file_version, task_count, task_title, task_phase, selected_task, lesson, hint, suspend |
| [WorldAuthentication](../src/game/world_authentication.cpp) | grant, deny, credential |
| [SoftwareMarket](../src/game/software_market.cpp) | product, version, charge_description |
| [PasswordBreaker](../src/game/password_breaker.cpp) | random31, publish |
| [WorldSecurity](../src/game/world_security.cpp) | computer, unavailable, system, computer_type, trace_speed, trace_action, system_count, route_size, account, system_type, system_enabled, system_bypassed, random31, publish, caught |
| [FileCopier](../src/game/file_copier.cpp) | target_kind, target_available, target_size, modem, bandwidth_limit, source_available, placement_free, visible, source_bound, source_remote, connected, units, publish |
| [FileMissionRule](../src/game/file_mission.cpp) | contains |
| [MailRule](../src/game/mail_rule.cpp) | agent, sender, mailbox, body, analysis, mission_count, balance, mission, contact, has_claim, file_result, encryption, rating, ratings, pay, reply, text, integer, reference, employer, hide_links, complete |
| [Mission-board initialization](../src/game/mission_board.cpp) | bank, offer, offer_link, offer_text, offer_integer, offer_reference |
| [GatewayCatalogue](../src/game/gateway_catalogue.cpp) | count, name, description, value, offer |
| [BankLoanInterest](../src/game/bank_loan_interest.cpp) | annual_rate, schedule, charge. initialize uses a separate host-free activation. |

GatewayLocations, SessionClock, BankLoanTerms, WorldLinkPolicy and the live
MissionBoardRule visibility activation register no hosts. Scalar export arguments
are still inputs to these rules. Tutorial observations are copied semantic facts;
they expose no credentials, widget pointers, navigation or live mutation handles.
The C++ daemon resolves hint IDs to controls and owns reveal/dragging. The CPU
view renders actual registry tasks beneath the meter; a missing row is a display
failure to investigate, not permission to invent a tutorial-only task list.

[ScriptExtendedMath](../src/scripts/extended_math.cpp) supplies ten hosts to
TaskCpuPolicy, PasswordBreaker, WorldSecurity, FileCopier and BankLoanInterest:
ext_number, ext_integer, ext_add, ext_sub, ext_mul, ext_div, ext_neg, ext_compare,
ext_store and ext_truncate. Only PasswordBreaker, WorldSecurity and FileCopier
also receive ext_store_float. These implement recovered binary80/binary32 stores
where ordinary Lua arithmetic differs. Handles last one invocation and cannot be
saved. Game rules choose when to draw from the supplied session RNG; there is
no general wall-clock or RNG host in the VM.

The [restricted VM](../src/scripts/detail/context.c) opens base, math, string,
table and utf8 only. It removes dynamic loading, printing/warnings, GC control,
protected calls, metatable access, string dumping/pattern operations and
math.random/randomseed. It opens no io, os, package, debug or coroutine library.
Scripts return a typed exports table and run under the manifest's heap,
instruction and host-call budgets. The [runtime contract](../src/scripts/contract.h)
and numeric patches are part of gameplay identity.

## State and publication

| Lifetime | Owner and restore contract |
| --- | --- |
| Selection | [ContentSet](../src/content/content_set.cpp) resolves explicit replacements and activates every game provider through the same path. Conflicts, incompatible exports and replacement chains reject. No consumer loads a default Lua file directly after a provider error. Catalog-only contributions do not change gameplay identity. |
| Durable world | [SessionState](../src/game/session_state.h) owns date/RNG, account/loan/logs, files, remembered codes, missions, messages/draft/queues/claims/ratings, offer bank, world-update cursor and interest deadline. Current [record body 9](../src/game/session_record.cpp) requires a nonzero deadline. Bodies 1–8 decode structurally without Lua or writes; selected preparation fills only missing facts before live use. |
| Rule instances | All 18 state schemas are null. Required non-null provider state rejects as UnsupportedState. No schema export/import or serialized Lua heap exists. Canonical world fields, including the recurring deadline, persist independently of transient VM locals. |
| Transient session | Task handles, priorities/work/targets, Tutorial cursor, connection grants and trace state retire on restore/reset/logoff. The replay flag starts a fresh Tutorial; it does not recover a saved task. |
| Prepared effects | [SessionSecurity](../src/game/session_security.cpp) prepares computer/security, recipient mail and due interest in recovered order under the shared world gate. [Desktop](../src/app/desktop.cpp) preflights affected views/notifications/cues before one checked publication. Preparation does not itself save. Stale/unsupported/failed candidates leave the captured world unpublished and never fall back to defaults. |

Saved gameplay fingerprints are diagnostic. The active selection owns live
rules; a mismatching old fingerprint alone does not reject a profile. Checksums,
versions, identities, schemas and text/reference authority still validate. Known
saved facts survive provider and locale changes. See the full
[save contract](CONTENT_PACKS.md#saves-and-compatibility) and
[recurring restart proof](evidence/recurring-interest.md). Original retail save
import, arbitrary provider state and full multi-account simulation remain absent.

## Examples, text and provenance

The installed [examples](../examples/packs) contain 14 game replacements:
authentication, cpu-policy, file-copier, file-mission, gateway-catalogue,
link-policy, loan-interest, loan-terms, mail, mission-board, password-breaker,
security, software-market and tutorial. Each explicitly replaces its matching
base target. org.example.help is the fifteenth example and contributes catalogs
only. It no longer replaces a help flow. No example declares durable provider
state. These examples do not implement mission generation, pack ZIP loading,
online distribution or hot reload.

The English catalog has 1,129 messages: 1,045 plain and 84 ICU MessageFormat 1.
en-xa has 950: 896 plain and 54 formatted. Its 179 missing IDs use English
fallback: 36 boot, 134 desktop and nine gateway entries. This inventory is not
a visual-fit or translated-language acceptance result. C++ owns UI lookup;
game-authored SessionText retains producer authority and named arguments. Raw
filenames, addresses, senders and other protocol identities stay independent of
translated captions. See [the catalog contracts](CONTENT_PACKS.md).

The [native evidence index](../UPLINK-ARCHITECTURE.md), behavior registry and
[pack provenance records](../packs/org.hackerelite.base/provenance) link recovered
rules and text to the pinned Linux reference. Separate records cover computer
names and each later tutorial/mail/banking addition. They retain landed versions
and deliberate adapters; they do not prove native runtime/raster/audio parity.
The [source manifest and dated comparisons](migration-source.md) remain the
authority for copied ScummVM inputs. That checkout is read-only. Sparse files
and copied Data now exist beyond the original source model; native code-bank
display ordering still uses the documented byte-sort adapter. General account
banks, overdraft/legal effects, mutable logs and gateway exchange remain separate
unsupported operations.

## Remaining acceptance

L4a closes the current inventory/documentation audit only. Keep both plans.
The [local-only development policy](../ARCHITECTURE.md#development-verification)
supersedes historical cross-platform gates: validate natively on macOS and defer
Windows/Linux, other architectures and hosted execution unless explicitly requested.

| Next work | Required evidence |
| --- | --- |
| L4b / M14b5 localization | [Installed Linux journeys](tutorial-acceptance.md) now cover onboarding/Desktop, all default chapters, custom catalogs/mail and retained facts. Cocoa/physical/IME acceptance remains. The 179 fallback entries are explicit limits, not proof of arbitrary translated fit. |
| T13c / T5b interactive and missing row | Generated OS-input default/custom journeys pass on Linux. [Cocoa observation](evidence/cocoa-input-readiness.md) works but pointer releases arrive at different positions; its walkthrough is incomplete. Physical checks and the absent Tutorial row's original launch/session remain open. |
| Listening | Hear intro/music continuity and tutorial/UI cues on a real audio device, including the reported stutter. Dummy audio is insufficient. |
| Local platform/input | [Current checks](evidence/current-platforms.md) record Intel macOS results and historical Linux coverage. Local physical/IME and Cocoa walkthrough remain unchecked; Windows/Linux, hosted jobs and other architectures are deferred, not blockers. |
| Installed content/notices | [M14b6](evidence/installed-content-audit.md) verifies existing Linux/Intel macOS file sets, a fresh macOS install, notices, default/fifteen example selections, dependency listings and retail/save exclusion. Further other-platform checks are deferred; publication is separate. |
| Retirement | Audit every original and tutorial acceptance requirement after these checks. Move durable results, then remove PLAN/PROGRESS and their guidance dependencies in a separate final slice. |

L4b1 subsequently records [installed font/startup preparation](evidence/installed-localization.md).
It does not complete the remaining journey or visual/input/audio gates.
Only the inventory/install checks recorded in L4a's progress entry belong to this audit.
Earlier focused tests retain their exact revision/scope. A registry entry, a
manifest count or a successful build cannot close any remaining acceptance gate.
