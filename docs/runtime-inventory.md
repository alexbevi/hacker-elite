# Current rules, hosts and saved state

## Runtime checkpoint

The base manifest is 0.195.0 with runtime contract
`org.hackerelite.lua-5.5.1.v189`, 49 Lua providers/scripts and 109 exports.
The English catalogue has 1521 messages. All state schemas are null. Every VM
has the bounded common `host.debug` binding in addition to its domain hosts. Numeric patches are unchanged by logging;
logging configuration is absent from content identity and saves. Record body 31
stores canonical company/computer facts, ordered world-event deadlines and
optional Contact terms/player-conviction/financial data and type-1/2/3/4/6/7 missions.
Type 6 retains its captured hacker and optional captured receiver. Mission-owned codes and NPC priority default
to empty/false when omitted. Breach sweeps publish selected investigation admission
with banks, credentials, counters and RNG. Selected NPC investigator/offer choices
now prepare private candidates. Optional NPC status/queues/grants and named events
are saved. Opening initializes missing status through the selected rule only with
known population; known facts skip that rule. Live dispatch remains unsupported.
The selected type-7 account-change query prepares read-only original-evidence
and captured-balance outcomes. Typed references, amount and both balances now
persist on player assignments, offers and NPC queues; authoring and live mail
remain unavailable, and C++ automatic/Contact admission rejects stored type 7.
Type 3 retains bank/account/mode and an optional captured trace receiver. Numeric
values are observed at delivery; TraceTransfer matches the captured name. Type 4 has
typed saved record/field/two-fragment objectives and a selected read-only predicate;
Lua authoring and deferred completion now use the same checked mail path as file claims. Selected preparation supplies
missing facts, preserving known values and RNG. Desktop's C++ MissionContactPage
presents the selected Contact runtime without Lua UI exports.
Body 18 also retains an independent social preparation fact: unknown, prepared
absence or a canonical computer role. Selected world preparation fills only
missing social facts, preserving existing people and academic records.
Body 20 adds independent initialized-computer preparation and canonical role
references. Storage preserves unknown/empty/known roles without generation;
selected initialization runs during new/missing-state opening and authority/reset
owners consume its roles. C++ routes service pages by role and supports canonical
local/built-in Proxy work without a fake local connection. Default/custom supported
service UI and exact recurring fresh-process continuation now pass. Bank/InterNIC
tool/reset/reopen, role restoration and live-rule reselection checks close the
supported initialized-target gate. Missing player-bank preparation now supplies native customer UserID difficulty 100; known
metadata, including older zero values, remains unchanged.
See [script logging](content/runtime.md#script-debug-logging).

The [manifest](../packs/org.hackerelite.base/manifest.json) defines signatures,
features and budgets. [Ownership](script-boundary.md) governs new work; versioned
sections of [the pack guide](CONTENT_PACKS.md) describing retired UI providers
are historical, not additional active APIs. The inventory originated in the L4a
audit at `8fb1244`; this checkpoint includes debug-host instrumentation and
automatic mission admission, company population and canonical target authority.
Use [STATUS](STATUS.md) for verified scope and remaining acceptance.

## Active exports

All targets below have prefix `org.hackerelite.base:`. All are game rules/data;
none owns a screen, input focus, animation or UI audio.

| Target | Exports | Rule responsibility |
| --- | --- | --- |
| session.start-date | choose | Initial world date and RNG draws. |
| world.gateway-locations | coordinate | Gateway coordinates for the admitted variants. |
| session.initialize | initialize, deliver, initialize_files, message_sender, computer_name | Initial world/data declarations, initial delivery and canonical raw identities. |
| session.clock | advance | Game-time steps, next-event head shift and forced world admission. |
| bank.loan-terms | annual_rate | Loan-rate thresholds. |
| bank.transfer | evaluate | Amount/funds/refusal decisions over captured canonical facts. C++ resolves NPC or captured Player actors and prepares wrapping balances/paired logs in one owned world candidate. Player candidates support NPC endpoints without granting live authority; current-account writes and theft/legal events remain unavailable. [Contract](content/financial-world.md#npc-bank-transfer-candidates), [check](../tests/bank_transfer.py). |
| bank.transfer-access | permits | Selected security-level/source-membership/Proxy decisions over captured facts. SessionBankTransfer binds numeric customer/management grants and the connected source, then preflights and publishes financial values under complete-world and transient-owner guards. The customer controller owns presentation; current-account writes and theft events remain unsupported. [Contract](content/financial-world.md#player-bank-transfer-authority), [check](../tests/bank_transfer_access.py). |
| world.link-policy | can_remove | Protected-link permission. |
| tutorial.progression | advance | Three-chapter objectives, retries, lesson IDs and semantic hints. |
| tasks.cpu-policy | allocate, work, cycle | Priority redistribution, accumulated work and task-cycle admission/budget. |
| world.initialized-computers | initialize, administration_cypher, password_challenges | Initial metadata/accounts/roles for existing fixed hosts, selected password sources and new-world Created fields. Opening also prepares missing cypher/password metadata; known values skip selected execution/resources. |
| world.authentication | authenticate, permits, credential, connection, cypher, password | Canonical account/initialized/criminal roles, account, password-only and cypher identities, operation permissions including bank.account.read/manage and bank.statement.read, and connection admission. GameSession keeps protected child identities partial until final aggregation. |
| world.high-security | initialize, review, finish, satisfied | Required challenge order/levels, returned-child capture and trace requests, final aggregation/principal/reset candidates and pure per-requirement satisfaction. Fresh queries feed checked GameSession publication and C++ status presentation without a second threshold. Opening prepares missing criminal facts before challenge authority. |
| software.market | catalogue, purchase | Product data, prices, prerequisites and purchase outcomes. |
| tasks.password-breaker | target, password, advance | Account-scaled and raw password-only targeting, variance, byte work and completion. |
| world.security | describe, evaluate, caught, idle, file_target_allowed, log_target_allowed | Supported security systems, trace/caught rules, shared world gate and file/log permissions. |
| tasks.decrypter | required, advance | Decryption work and level/outcome policy. C++ owns the task/window and checked encryption-field publication. |
| tasks.decypher | target, advance | Required work/variance and trace candidates, work/completion and monotonic locked-count candidates. C++ validates copied RNG, signed/count bounds and phases. C++ coordinates the purchased task, current page, staged cells, trace and window publication. |
| tasks.proxy-disable | required, advance | Two-stage work, trace requests and captured-system disable candidates. C++ publishes flags with derived security/authentication consistency; ProxyDisableTask/Window implement canonical connected targets and the known local gateway without a remote connection; unknown read-only adapters reject mutation. |
| world.security-reset | sweep, check, disconnect, next_deadline | Account/password selection, per-computer breach scanning, paired suspicion, investigation requests, exposed-route order and breach cadence. Checked C++ publication handles saved recurring sweeps and disconnect/redial/caught/logoff. |
| tasks.file-deleter | required, advance | Deletion work cost and progress/delete candidates. C++ owns the task/window and checked removal. |
| tasks.log-deleter | target, advance | Physical-slot admission, work, versioned evidence edits/compaction and semantic work samples. C++ owns scoped targeting, checked publication and the shared tool window. |
| world.log-trace | step, attempt, attribute | Physical log matching, skill gates, original recovery, target suspicion clearing and person attribution. C++ collects private chain/attempt candidates without repeat queries or live publication. |
| world.access-logs | prepare, connect, login, password, disconnect | Missing-bank capture and connection/login/password/disconnect evidence and suspicion decisions. C++ stages scoped bank candidates with each session action. |
| tasks.file-copier | evaluate | Copy work, phases and attach/store/reset outcomes. |
| missions.file-copy | evaluate | Claim/body/file acceptance and completion outcome. |
| missions.file-delete | evaluate | Named deletion claim predicate over copied target-bank existence. |
| missions.record-change | evaluate | Fresh read-only record predicate over a captured computer bank and exact objective field. Selected world.mail turns its result into completion/reply candidates. |
| missions.financial-query | evaluate | Fresh read-only Balance/Loan/TraceTransfer predicate over delivery-time source facts and the captured claim/receiver. world.mail owns reward/reply candidates. |
| missions.account-change | evaluate | Read-only type-7 original-evidence/balance predicate over a captured objective and current account snapshots. Typed objectives are saved separately; no admission, settlement or reward publication. |
| world.mail | initialize, route, process, targetable | Mailbox data, routing, completion/failure score/payment/log/narrative candidates and targetability. |
| missions.board | initialize, visible, admit | Missing bank declaration, viewing/admission policy and upfront payment candidates. |
| missions.generate | initialize, generate, computer_hacked, money_transferred, next_deadline | Initial/live theft/deletion/academic/social/criminal/Balance/Loan/TraceTransfer offers and breach-driven type-6 investigations, temporary accounts/codes, counters, terms, placement and cadence. The separate bank investigation command captures existing source credentials and receiver, with a new-offer/RNG-only candidate. Known boards/schedules restore without reseeding. |
| missions.npc-dispatch | initialize, choose_agent, choose_mission, next_deadline | Selected missing player/person status preparation, private investigator preorder/status/rating selection, agent-factory requests, priority/age/difficulty assignment choices and attempt/recurrence dates. C++ validates candidates without live queues, grants or event publication. |
| missions.expire | expire, next_deadline | Available-offer age/removal decisions and cadence. Saved expiry phase restores without reseeding. |
| missions.contact-facts | mission, convictions | Missing ceiling/information and raw registered-player record declarations. Known values are retained. |
| missions.contact | eligible, question | Eligibility, information fallbacks, conditional RNG, negotiation terms/attempt outcomes and Contact agreement/refusal policy. |
| gateway.catalogue | catalogue, quote | Admitted/sorted gateway offers, text references and quote. Exchange is unavailable. |
| bank.loan-interest | evaluate, initialize | Recurring charge/notice/deadline and missing-deadline seeding. |
| records.academic-access | permits | Edit eligibility and Proxy commit outcomes. Fresh query, no bank or UI hosts. |
| records.social-security-access | permits | Commit-control eligibility and Proxy commit outcomes. Local draft editing remains C++ UI flow. Fresh query, no bank or UI hosts. |
| records.academic | generate, registered | Raw academic field content and conditional qualification RNG. Candidate fields/RNG are inserted by selected population preparation. |
| records.social-security | generate, registered | Raw social fields, status pools and five-draw RNG order. Selected social preparation inserts the candidates. |
| records.criminal | generate, registered | Raw conviction lists, ordinary/agent probability/counts and conditional RNG. Supplies nested criminal-world candidates during normal opening. |
| records.criminal-edit | can_edit, change | Edit permission, Proxy denial and optional Convictions replacement/append/Clear candidates. C++ binds full canonical authority and publishes one checked bank after criminal-view preflight. Ordinary offers and their paid/recurring acceptance use missions.generate and the existing mail/record mechanisms. |
| world.financial | initialize | Bank names/pools, supported bank-company factories, account terms/passwords/credit/current selection and paired seeded history. Normal new/missing-state opening prepares the candidate before initial offers and preserves known domains. |
| world.criminal | initialize | Independent criminal metadata/accounts, password sources/draws, cohort/order, selected ordinary/registered records and known legacy history copying. Returns a checked world/RNG candidate during normal new/missing-state opening; known roles/history stay intact. |
| world.population | initialize, social_security | Human names/pools, devices, Government/academic declarations and selected qualifications; independent social computer/accounts, captured cohort selection and selected social records. |
| world.companies | initialize | Company names/pools, population, ownership/mailbox/target facts, security and credentials. |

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
| [SessionClock](../src/game/session_clock.cpp) | step, a checked date/head/world-cursor candidate. |
| [SessionStartDate](../src/game/session_start_date.cpp) | random, date |
| [Session creation/delivery](../src/game/session_creation.cpp) | random, land_count, land_coordinate, gateway_coordinate, occupied, has_host, stats, hardware, cpu, gateway_file, add_host, account, code, link, world_date, message, message_link, mission, mission_link, mission_record, mission_detail_text, mission_contact |
| [Missing remote files](../src/game/session_files.cpp), separate session.initialize activation | has_host, remote_bank, remote_file |
| session.initialize raw sender/computer-name queries, separate activations | None. C++ validates returned bytes and producer-authorized name references. |
| [TaskCpuPolicy](../src/game/task_cpu_policy.cpp) | priority, publish_priority, publish_work, publish_cycle |
| [TutorialProgression](../src/game/tutorial_progression.cpp) | is_connected, remote_host, remote_page, software_menu_open, attachment_title, route_count, route_host, file_count, file_title, file_version, task_count, task_title, task_phase, selected_task, lesson, hint, suspend |
| [WorldAuthentication](../src/game/world_authentication.cpp) | grant, deny, credential, computer_type, initialized_known, criminal_known, computer_role, cypher_known, cypher_difficulty, password_known, password_code, account_count, account_name, account_code, account_security, login_difficulty |
| [SoftwareMarket](../src/game/software_market.cpp) | product, version, charge_description |
| [PasswordBreaker](../src/game/password_breaker.cpp) | random31, publish |
| [WorldSecurity](../src/game/world_security.cpp) | computer, unavailable, system, has_computer, initialized_known, computer_role, computer_type, trace_speed, trace_action, system_count, route_size, account, system_type, system_level, system_enabled, system_bypassed, random31, publish, caught |
| [DecrypterRule](../src/game/decrypter.cpp) | publish. One work/outcome candidate during advance; required has no domain hosts. |
| [DecypherRule](../src/game/decypher.cpp) | Scoped binary80 helpers and binary32 store. Target alone exposes random31 and required; advance alone exposes publish. Fresh candidates have no live page, cell coordinates, grant or session mutation. |
| [CriminalEditRule](../src/game/criminal_edit.cpp) | publish(outcome, write_history, history) during change only. Permission queries have no domain hosts; neither query exposes live state, UI, RNG or credentials. |
| [ProxyDisableRule](../src/game/proxy_disable.cpp) | system_count, system_type, system_level, system_enabled, system_bypassed, disable, publish. Captured-list reads/indices and one work/outcome/trace candidate during advance; required has no domain hosts. No live mutation. |
| [SecurityResetRule](../src/game/security_reset.cpp) | computer_count, computer_name, computer_address, computer_role, computer_type, computer_running, computer_writable, name_compare, system_count, system_type, system_level, system_enabled, system_bypassed, account_count, account_name, account_index, resource, random, password, enable, enable_all, lost_login; disconnect additionally exposes route_count, route_computer, route_account. Invocation-only captured reads/staged outcomes; lost_login rejects in sweep and deadlines have no domain hosts. |
| [FileDeleterRule](../src/game/file_deleter.cpp) | publish. One progress/delete candidate during advance; required has no domain hosts. |
| [LogDeleterRule](../src/game/log_deleter.cpp) | work, count, present, date, source, replace, copy, set_data, clear, shift, resize, location_count, location, random, file_access_text, sample, publish. One copied bank/work/RNG scope; edits, samples and RNG are advance-only. No originals, other owners or financial-value access. |
| [LogTraceRule](../src/game/log_trace.cpp) | next_visible, integer, equal_original, matches, has_source, restore, reject, publish. One copied computer bank and captured source identities; no RNG, credentials, financial values or live mutation. Original comparisons/recovery and continuation remain selected Lua decisions. |
| [FileCopier](../src/game/file_copier.cpp) | target_kind, target_available, target_size, modem, bandwidth_limit, source_available, placement_free, visible, source_bound, source_remote, connected, units, publish |
| [FileMissionRule](../src/game/file_mission.cpp) | contains |
| [FileDeleteMissionRule](../src/game/file_delete_mission.cpp) | contains |
| [Record-change evaluation](../src/game/record_change_mission.cpp) | computer_known, record_exists, field_present, field_value, contains. Read-only captured bank and objective-field scope; fresh VM per query. |
| [Financial mission evaluation](../src/game/financial_mission.cpp) | account_known, balance, loan, contains, ascii_contains. Only the delivery-time objective account is visible; each query activates a fresh selected provider. |
| [Account-change evaluation](../src/game/account_change_mission.cpp) | known, balance, log_count, log_exists, log_type, log_data_mask, log_data, contains. Original-only captured bank reads with physical slots and nullable fields; fresh selected VM and no live mutation. |
| [MailRule](../src/game/mail_rule.cpp) | mailbox_count, mailbox_name, agent, sender, mailbox, body, analysis, mission_count, balance, mission, contact, has_claim, file_result, record_result, financial_result, encryption, rating, ratings, pay, reply, text, integer, reference, employer, hide_links, complete, failure, employer_name, mission_description |
| [Mission-board initialization](../src/game/mission_board.cpp) | bank, offer, offer_link, offer_text, offer_integer, offer_reference, offer_record, offer_financial, offer_financial_trace, offer_contact |
| [Initialized-computer preparation](../src/game/initialized_computers.cpp) | has_world, agent_name, agent_code, bank_address, account_number, date_part, host_exists, has_computer, has_company, resource, random, random31, company, computer, system, account, account_field, role. Missing-password invocation separately binds password_kind, password, resource, random and random31. Captured facts and scoped candidate declarations only; known values skip activation/resources. |
| [Company/population preparation](../src/game/company_world.cpp) | world, resource, random, random31, land, occupied, company, computer, system, account, bank. Population initialize adds person, agent, academic, academic_record, registered_record. social_security instead adds company_exists, person_count, person_id, person_name, person_age, social, account_field, social_record, social_registered_record. Queries read captured facts; new-object writes and nested selected record RNG remain candidate-only. |
| [High-security candidates](../src/game/high_security.cpp) | require during initialize; count, kind, security, level during review/finish; trace during review; grant/deny during finish. Fresh captured queries only, without live grants, world mutation, time/RNG, credentials or UX hosts. |
| [Academic access](../src/game/academic_access.cpp) | No domain hosts. Semantic edit/commit permission outcomes. |
| [Social-security access](../src/game/social_security_access.cpp) | No domain hosts. Semantic Commit eligibility/Proxy outcomes through the same fresh query mechanism as academic access. |
| [Person record candidates](../src/game/person_record.cpp) | field, random. Academic/criminal records also expose random31 and the eleven math bindings; social records expose neither. Criminal generate additionally takes captured Uplink rating. One name-bound candidate per fresh export, with no live bank/session mutation. |
| [NPC preparation/dispatch](../src/game/npc_mission_dispatch.cpp) | initialize: person_id, person_name, person_targetable, set_player_status, set_person_status. These hosts read captured identities and require complete exactly-once int32 status writes. Other exports use separate contexts. No RNG or event seeding during initialization. [Contract](content/npc.md#npc-mission-dispatch-candidates). |
| [Mission generation](../src/game/mission_generation.cpp) | company_count, company_name, company_type, computer_count, computer_text, computer_integer, computer_flag, academic_computer, social_security_computer, criminal_computer, financial_bank, financial_count, financial_number, financial_owner, financial_player_account, financial_person, financial_credit, financial_transfer, player_name, person_known, record_count, record_has, record_value, contains, system_enabled, bank_capacity, bank_count, bank_live_count, bank_fits, bank_resize, file_offer, record_offer, financial_offer, financial_trace_offer, offer_contact, bank_swap, bank_pack, offer_count, offer_date, offer_move, offer_text, offer_integer, offer_reference, random, random31. Candidate-only; initial and scheduled typed theft/deletion/academic/social/criminal/financial attempts. TraceTransfer composes silent owned-account credit and selected NPC settlement with typed offers and RNG; current Player writes remain unavailable. next_deadline has no domain hosts. |
| [MissionExpiry](../src/game/mission_expiry.cpp) | offer_count, offer_id, offer_date, remove. Captured offers and candidate-only removals; next_deadline has no domain hosts. |
| [Contact fact preparation](../src/game/mission_contact_facts.cpp) | mission_integer, mission_text, terms, answer_text, answer_integer, answer_reference. Mission-only captured reads/declarations; convictions has no domain hosts. |
| [MissionContactRule](../src/game/mission_contact.cpp) | mission_integer, mission_flag, random, terms, pay, answer, reply, reply_integer, reply_text, reply_reference. Question-only copied observations/candidates; eligibility has no domain hosts. |
| [MissionBoardRule admission](../src/game/mission_board.cpp) | pay. Forbidden outside admit; stages an account/log candidate only. |
| [GatewayCatalogue](../src/game/gateway_catalogue.cpp) | count, name, description, value, offer |
| [BankLoanInterest](../src/game/bank_loan_interest.cpp) | annual_rate, schedule, charge. initialize uses a separate host-free activation. |
| [Access-log writes](../src/game/access_log_rule.cpp) | computer_count/address, known/capture_empty, route_count/address/computer, now, count/present, visible date/type/source/owner, append, set_data, mark_suspicious and catalog-backed login_text/password_text. Selected preparation and connection/login/password/disconnect decisions edit private canonical bank candidates; C++ limits writable scope and publishes alongside session actions. [Contract](content/logs.md#selected-access-log-writes). |
| [Financial preparation](../src/game/company_world.cpp) | Common company-world hosts plus company_count, company_name, person_count, person_id, person_name, current_bank, reference_current, financial_bank, financial_count, financial_host, financial_text, financial_flag, financial_previous, financial_has, financial_accounts, financial_number, financial_owner, financial_value, financial_account, financial_person, financial_log, world_date, date, advance_date. Candidate-only canonical accounts/credentials/references/history; current player money/logs remain read-only. |
| [Company-world preparation](../src/game/company_world.cpp) | world, resource, random, random31, land, occupied, company, computer, system, account, bank. All declarations are candidate-only. |

GatewayLocations, BankLoanTerms, WorldLinkPolicy and the live
MissionBoardRule visibility activation register no hosts. Scalar export arguments
are still inputs to these rules. Tutorial observations are copied semantic facts;
they expose no credentials, widget pointers, navigation or live mutation handles.
The C++ daemon resolves hint IDs to controls and owns reveal/dragging. The CPU
view renders actual registry tasks beneath the meter; a missing row is a display
failure to investigate, not permission to invent a tutorial-only task list.

[ScriptExtendedMath](../src/scripts/extended_math.cpp) supplies ten hosts to
TaskCpuPolicy, PasswordBreaker, WorldSecurity, FileCopier, BankLoanInterest and
company/mission generation, academic record generation and Contact fact preparation:
ext_number, ext_integer, ext_add, ext_sub, ext_mul, ext_div, ext_neg, ext_compare,
ext_store and ext_truncate. PasswordBreaker, WorldSecurity, FileCopier, company
generation, academic records and mission generation also receive ext_store_float. These implement
recovered binary80/binary32 stores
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

The optional NPC domain belongs to SessionState. It captures complete person
status alongside ordered grants/queues and independent player status. Attempt
events identify a person name, never an assigned mission. Body 28 preserves
these facts, shared mission allocation and repeated event order without running
rules. Pure decoding preserves unknown domains. Opening prepares missing status
only with known population; live execution remains separate. Due NPC events reject
world preparation atomically. See the
[storage contract](content/npc.md#npc-status-queues-and-attempt-storage).

| Lifetime | Owner and restore contract |
| --- | --- |
| Selection | [ContentSet](../src/content/content_set.cpp) resolves explicit replacements and activates every game provider through the same path. Conflicts, incompatible exports and replacement chains reject. No consumer loads a default Lua file directly after a provider error. Catalog-only contributions do not change gameplay identity. |
| Mounted data reader | [Resources::Reader](../src/resources/resources.h) retains one mount's archive owners, absolute root and loose index across owner reload/destruction. Loose bytes are still read on demand. SessionSecurity binds it by value for selected reset reads; opening callbacks remain synchronous and unretained. No mount, callback or resource byte payload is saved. |
| Durable world | [SessionState](../src/game/session_state.h) owns date/RNG, account/loan/logs, files, remembered codes, missions, messages/draft/queues/claims/ratings, offer bank, world-update cursor, ordered world events, optional company/computer/person/social/initialized/criminal/financial facts, Contact/conviction facts and high-security requirements/levels/score. Current [record body 30](../src/game/session_record.cpp) retains these canonical facts and typed type-3/4/6/7 objectives. Bodies 1..29 decode structurally without Lua or writes. Selected preparation fills implemented missing domains before live use; financial preparation runs after criminal facts and before initial offers with an explicit new/legacy history policy. World preparation needs the application's explicit dataset/mask source. |
| Rule instances | All state schemas are null. Required non-null provider state rejects as UnsupportedState. No schema export/import or serialized Lua heap exists. Canonical world fields, including the recurring deadline, persist independently of transient VM locals. |
| Confirmed assignment failure | [MissionPane](../src/ui/mission_pane.cpp) retains the captured index/ID and confirmation. [Desktop](../src/app/desktop.cpp) preflights notification/control/sound changes before the retained mail owner publishes failure and retires the pane. Confirmation is transient; world effects persist under body 17. |
| Contact conversation | [GameSession](../src/game/mission_contact.cpp) captures available ID, opening terms, eligibility, attempt flags, session/access identity and conversation epoch. Checked publication persists live terms/RNG/assignment in body 17. Explicit refusal selects the opening terms; interruption/reset/disconnect retires transient state without restoration. Save/reload starts no active conversation. |
| Contact presentation | [MissionContactPage](../src/app/mission_contact_page.cpp) owns transient FIFO/reveal, fourteen rows, choices and context-bound callbacks. [Desktop](../src/app/desktop.cpp) preflights text, board and notifications before publishing selected outcomes. No UI Lua behavior/host or implicit save exists. |
| File deletion | [FileDeleterTask](../src/game/file_deleter_task.cpp) owns transient phases/source identity and checked removal, using selected work policy. [FileToolWindow](../src/ui/file_tool_window.h) and Desktop preflight captions and affected Memory/File Server views. Body 17 saves bank changes, without a task, VM, pending target or implicit write. |
| Transient session | Task handles, priorities/work/targets, Tutorial cursor, connection grants and trace state retire on restore/reset/logoff. The replay flag starts a fresh Tutorial; it does not recover a saved task. |
| Generated-person facts | SessionState owns optional SessionPopulation with ordered stable IDs, local/remote/phone references, agent facts and an academic-host role. Body 16 distinguishes unknown from empty; bodies 1..15 leave it unknown. Personal-owner services may be absent. Selected world.population prepares missing facts and nested academic records. The C++ PersonRecordPage searches and presents these records without generating new people. |
| Social preparation | SessionState owns optional SessionSocialSecurity under body 18, independently of existing population. Unknown differs from known absence; a known role references one canonical computer, distinct from the academic role. Its accounts/records/security remain in their existing owners. Bodies 1..17 decode unknown without generation. Selected world.population.social_security prepares missing facts after the academic population, before initial offers. Known facts skip changed providers/resources; restoring or publishing adds no implicit save. [Schema](content/records.md#social-security-role-storage), [API](content/records.md#selected-social-world-preparation). |
| High-security child identities | C++ prepares only missing criminal requirements through world.high-security, preserving known arrays, banks, score and RNG. Password/cypher identities are partial; GameSession denies live/prepared remote operations until final aggregation. CypherTarget binds a weak current view and exact cell count to connection/session epochs; closing it retires pending identity publication. Known facts survive changed selection and fresh-process restore without grants or writes. [Contract](content/authentication.md#criminal-and-cypher-child-authority). |
| High-security publication | GameSession stages selected parent levels and ordered trace requests, or final levels/principal and one known-score increment. Authenticated child return combines unpublished identity, Login security effects and parent capture/tracing in one command tied to its source page. Complete-world/account/connection/epoch and live-page/proof guards precede publication without Lua/draws. Denied custom outcomes can retain level edits; unknown score history stays unknown. New players start at zero; signed-32 counts wrap. Entry controllers preflight destinations before publication. [Contract](content/software.md#checked-high-security-publication). |
| Cypher matrix | [CypherGrid](../src/ui/cypher_grid.h) owns transient column-first digits/locks/count and sampled UI animation time. Conditional digit draws and occupied-cell retries use an independent presentation stream. Prepared locks clone owned cells/RNG and reject changed, foreign or retired sources before swap publication. Borrowed random callables support direct operations only. It has no session/Lua/storage authority. HighSecurityPage renders the matrix and uses staged locking for the C++ tool mechanism. [Contract](evidence/criminal-authentication.md#grid-and-presentation). |
| Criminal entry | [HighSecurityPage](../src/app/high_security_page.h), RemoteComputerPage and Desktop own canonical-role welcome/parent/UserID/cypher/menu navigation. Selected status and permissions feed prepared rendering; checked child/final publication precedes source retirement. Grid clicks target the selected tool; admitted Decypher work publishes staged cells. Normal opening prepares canonical roles before authority. Search/Add/Clear uses CriminalRecordPage; Logs and Security remain unavailable. [Contract](content/software.md#criminal-entry-presentation), [UI/restore check](../tests/criminal_entry.py). |
| Decypher | GameSession owns transient Idle/Work/Finished state and selected-rule dispatch. [DecypherWindow](../src/ui/decypher_window.h) and Desktop own controls, targeting, movement, visibility and retirement; HighSecurityPage supplies weak staged-cell proofs. Each work tick resolves the current grid without retaining the original endpoint. CPU Show recreates missing controls; navigation reveals tasks, normal connection installation does not. No task/cells/grant survive restore. [Contract](content/software.md#decypher-task-and-current-page-publication), [check](../tests/decypher_task.py). |
| Criminal history | A present SessionCriminalDatabase role makes the registered Name/Convictions in its canonical bank authoritative for Contact. Unknown/absent roles retain the legacy carrier; missing canonical record/field stays unknown. Fact preparation supplies only missing terms and never initializes canonical history. Missing-phase world candidates preserve known legacy history before publication. [Contract](content/records.md#canonical-player-criminal-history). |
| Criminal opening | Full-world creation defers compatibility Contact facts. GameSession prepares missing criminal roles/banks after initialized computers and before challenges/offers/Contact. Known history, levels and RNG survive changed providers and fresh-process no-write restore; password-only access remains partial. [Contract](content/records.md#criminal-session-opening), [check](../tests/criminal_opening.py). |
| Criminal edits | [GameSession](../src/game/session_criminal_edit.cpp) stages one Convictions write and validates complete-world/account/connection/security lifetime before swapping the bank. IDs, other fields, compatibility history, score/RNG and storage remain intact. [CriminalRecordPage](../src/app/criminal_record_page.h) owns dialog/scan/cursor, photos, input clearing, clipped captions and result feedback, with original-view/input preflight before publication. No scan or draft is saved. [Rule contract](content/records.md#criminal-edit-rules-and-publication), [controller contract](content/records.md#criminal-record-presentation), [kernel check](../tests/criminal_edit.py), [UI check](../tests/criminal_record_page.py). |
| Person-record UI | [PersonRecordPage](../src/app/person_record_page.h) owns academic/social dialogs, bank-order scans, independent retained presentation ticks, photos and transient field edits. RemoteComputerPage owns welcome/login/menu and Desktop owns replacement/cleanup. LoginInput TextArea owns multiline academic fields; BoxedText owns single-line social fields with permanent borders. No UI Lua provider or persisted scan/input state exists. |
| Public service entry | [PublicServicePage](../src/app/public_service_page.h) owns the bank public menu and InterNIC welcome/menu, reveal/motion and page-bound callbacks/dialogs. Desktop preflights map/link connection and frame before publication. Titles read Lua-owned canonical company names. Entry grants no account access. Manage opens customer UserID for declared financial banks; admin/search and other public destinations remain unavailable. [Contract](content/authentication.md#public-bank-and-internic-entry), [entry/restore check](../tests/public_service_entry.py), [recurring tool/reselection acceptance](evidence/initialized-computers.md#ms8d3b2c3c-bank-and-internic-continuation). |
| Password-only challenge storage | SessionComputer optionally owns a separate bounded secret and signed difficulty. Body 30 saves known values and omits unknown challenges; earlier bodies retain unknown without Lua/RNG/writes. Complete-world guards and slot publication include these facts. Selected opening fills missing secrets after financial facts; known challenges skip provider/resources. Checked InterNIC authentication publishes its password-specific log without a UserID security event; the shared scoped task now targets these facts without account scaling. Visible navigation and bank parent integration remain separate. [Contract](content/records.md#password-only-challenge-storage), [native mapping](evidence/password-administration.md). |
| Investigation receiver | SessionMission optionally captures a type-6 receiver name independently of current population/account owners. Body 31 preserves the bounded UTF-8 value across assignments, offers and NPC queues; older bodies retain absence without Lua/RNG/writes. Complete-world comparison and checked slot saves include it. The selected factory captures it; receiver-specific claim outcomes remain unimplemented. [Contract](content/record-missions.md#investigation-receiver-storage), [native mapping](evidence/account-change-missions.md#captured-investigation-receiver), [codec](../tests/session_record.cpp), [restart](../tests/session_storage.py). |
| Computer records | SessionComputer owns one [RecordBank](../src/game/record_bank.h), shared by login/data records. Stable bank-local IDs, ordered fields and next ID persist once. Account hosts project Password-bearing records; bodies 10..14 convert the old typed accounts without Lua/RNG/writes. Selected preparation inserts academic and social records only into the corresponding new canonical banks. GameSession stages atomic academic three-field and social four-field changes by stable record ID, capturing full-world and session/access/live-security epochs. PersonRecordPage preflights both academic and social result presentation. |
| Computer access logs | [AccessLogBank](../src/game/access_log.h) owns shared sparse visible/original values. SessionComputer keeps an optional bank independently of financial accounts. Body 25 preserves unknown, empty and populated banks, and complete-world comparison includes every original. Earlier bodies retain unknown banks without Lua/RNG/writes. Selected world.access-logs preparation captures missing banks; connection/login/password/disconnect edits and paired suspicion publish with their actions. Live Log Deleter publishes checked edits on these banks; passive investigations remain unimplemented. [Contract](content/logs.md#computer-access-log-storage), [record check](../tests/session_record.cpp), [slot/restart check](../tests/session_storage.py). |
| Customer transfer | [BankTransferPage](../src/app/bank_transfer_page.h) owns native form/result flow, exact protocol parsing, focused newline/Escape behavior, UI-only reveal timing and result preflight. Selected permission/settlement commands publish accepted financial values once. Missing exact keys reach the selected rule without fabricated references; current-account/legal paths remain unsupported. [Contract](content/financial-world.md#customer-transfer-controls), [UI check](../tests/bank_transfer_page.py). |
| Computer Logs presentation | [LogScreenPage](../src/app/log_screen_page.h) owns fifteen reverse physical rows, stable scroll controls, native action/date formatting and captured read authority. GameSession::remoteComputerLogs returns an owned bank under selected logs.read permission; unavailable differs from known empty. Existing direct Logs menus publish the view after preflight and Close/Escape restores their authenticated menu. Rows dispatch typed physical-slot targets under selected Proxy permission. Company and Uplink administration return through their submenus. Uplink uses a scoped standalone cypher grant, existing selected permissions and missing-only selected difficulty preparation; InterNIC/bank administration remains separate. Customer statements use the same controller with a captured financial reference and independent permission; current recipes stay distinct from raw banks. [Contract](content/logs.md#remote-computer-logs), [Desktop check](../tests/remote_logs.py). |
| Log Deleter rule | [LogDeleterRule](../src/game/log_deleter.h) activates selected tasks.log-deleter admission and work policy over a copied bank, work state and session RNG. Lua owns versioned replacement/compaction and per-unit transitions; C++ validates scoped storage operations and ordered index-only edit descriptors. [LogDeleterTask](../src/game/log_deleter_task.cpp) binds typed computer/NPC-account sources under selected Proxy permission, stages Monitor tracing and preflights bank/RNG publication with the tool and Logs view. Work samples retain batched presentation. Current-account recipes reject edits. Transient work drops on restore; accepted edits persist in unchanged body 25. [Contract](content/logs.md#log-deleter-rule), [independent oracle](../tests/log_deleter.py), [live task](../tests/log_deleter_task.py), [Desktop](../tests/log_deleter_ui.py). |
| Passive log lookup | [LogTraceRule](../src/game/log_trace.h) activates selected world.log-trace steps over copied computer logs. Lua owns matching, restoration and current-computer/company skill gates. Selected target attempts restore/clear paired evidence and invoke fresh selected person-attribution queries. C++ follows explicit continuations, carries child edits into the outer scan, retains ordered observations/changed-bank candidates and bounds cycles/depth. Unknown computer/company/bank outcomes remain distinct. No scheduling, live publication or saved investigation exists yet. [Contract](content/logs.md#passive-log-lookup), [independent vectors/chains](../tests/log_trace.py), [evidence](evidence/access-log-tracing.md#route-lookup). |
| Financial accounts | [FinancialBank](../src/game/financial_bank.h) owns decimal-key preorder, known/unknown allocation cursors and paired raw logs. [SessionFinancialWorld](../src/game/session_financial.cpp) binds owned money/person lists/credit to canonical people and bank credentials; current-account tags resolve SessionAccount without duplicated money/logs. Body 23 preserves unknown/empty and complete references. Selected Lua preparation runs during normal opening; known domains skip generation. Authenticated account and statement reads resolve exact bank/account references through GameSession::remoteBankAccount/remoteBankStatement without retargeting Finance. Independent statement permission returns owned sparse raw logs or existing current-account catalog recipes; the shared LogScreenPage presents both variants under customer scope. Raw NPC-account logs admit scoped Log Deleter work; current recipes explicitly reject editing. Desktop and the existing C++ public/UserID/bank pages own scoped customer login/navigation/polls, selected read/manage presentation and preflight publication. [Storage](content/financial-world.md#financial-world-storage), [value check](../tests/financial_bank.cpp), [access check](../tests/financial_access.py), [customer UI check](../tests/financial_customer.py), [record check](../tests/session_record.cpp), [publication/restart](../tests/session_storage.py). |
| Canonical target authority | Authentication owns a preparation-time copy of company/computer and initialized/criminal-role facts, including password/cypher metadata and high-security requirements/levels. Security derives descriptions from the same facts/phase. Known absence suppresses legacy adapters; external account/security/role changes invalidate authority. Checked system/reset publication updates canonical flags/records, descriptions/trace and authentication atomically, preserving bank object addresses. Target credential changes retire access/password scopes; unrelated computers and flag-only changes preserve valid grants. Older preparations retire through complete-world/epoch guards. General credential/metadata editing remains unsupported. [Reset contract](content/security.md#checked-reset-publication). |
| Prepared effects | [SessionSecurity](../src/game/session_security.cpp) prepares computer/security, recipient mail and interleaved due generation/reset/expiry/interest in recovered order under the shared world gate. [Desktop](../src/app/desktop.cpp) preflights affected views/notifications/cues before one checked publication. Preparation does not itself save. Stale/unsupported/failed candidates leave the captured world unpublished and never fall back to defaults. |

Saved gameplay fingerprints are diagnostic. The active selection owns live
rules; a mismatching old fingerprint alone does not reject a profile. Checksums,
versions, identities, schemas and text/reference authority still validate. Known
saved facts survive provider and locale changes. See the full
[save contract](content/sessions.md#saves-and-compatibility) and
[recurring restart proof](evidence/recurring-interest.md). Original retail save
import, arbitrary provider state and full multi-account simulation remain absent.

## Text and provenance

Only English ships with the base pack. Custom-provider regression fixtures are
kept under `tests/fixtures/rule-packs`; they are not installed or maintained as
public authoring samples. They declare no durable provider state.

C++ owns UI lookup; game-authored SessionText retains producer authority and named arguments. Raw
filenames, addresses, senders and other protocol identities stay independent of
translated captions. See [the catalog contracts](CONTENT_PACKS.md).

The [native evidence index](../UPLINK-ARCHITECTURE.md), [behavior registry](#selected-behavior-registry) and
[consolidated content origins](evidence/content-origins.json) link recovered
rules and text to the pinned Linux reference. The recovery notes cover computer
names and tutorial/mail/banking additions, including deliberate adaptations.
Current APIs and release identity are recorded above; origins do not prove
native runtime/raster/audio parity.
Copied-code attribution remains in [NOTICE](../NOTICE). Sparse files and copied
Data are supported; native code-bank display ordering uses the documented
byte-sort adapter. General customer banking,
overdraft/legal effects, mutable logs and gateway exchange remain separate
unsupported operations.

## Selected behavior registry

Each host activates its target through ContentSet::activate and resolves the
selected provider. No consumer loads a default script after a provider error.
These are current source/check mappings; a listed contract does not imply native
runtime parity. IDs have prefix `org.hackerelite.base:`.

| Behavior and Lua source | C++ host owner | Focused contract and recovery |
| --- | --- | --- |
| [session.start-date](../packs/org.hackerelite.base/scripts/session_start_date.lua) | [session_start_date.cpp](../src/game/session_start_date.cpp) | [session-start-date-probe](../tests/session_start_date.py), [evidence](evidence/session-start-date.md) |
| [records.social-security-access](../packs/org.hackerelite.base/scripts/social_security_access.lua) | [social_security_access.cpp](../src/game/social_security_access.cpp), [social_security_edit.cpp](../src/game/social_security_edit.cpp) | [social-security-edit-contract](../tests/social_security_edit.py), [API](content/records.md#social-security-edit-permissions-and-publication), [evidence](evidence/social-security.md#ms8d4a-edit-permissions-and-checked-publication) |
| [records.social-security](../packs/org.hackerelite.base/scripts/social_security_record.lua) | [social_security_record.cpp](../src/game/social_security_record.cpp), shared [PersonRecordRule](../src/game/person_record.cpp) candidate validation | [social-security-record-contract](../tests/social_security_record.py), affected [academic contract](../tests/academic_record.py), [evidence](evidence/social-security.md#ms8d2a-selected-record-rules) |
| [records.criminal](../packs/org.hackerelite.base/scripts/criminal_record.lua) | [criminal_record.cpp](../src/game/criminal_record.cpp), shared [PersonRecordRule](../src/game/person_record.cpp) candidate validation | [criminal-record-contract](../tests/criminal_record.py), [API](content/records.md#selected-criminal-record-generation), [evidence](evidence/criminal-records.md#ms8e2-selected-criminal-record-rules) |
| [records.criminal-edit](../packs/org.hackerelite.base/scripts/criminal_edit.lua) | [rule](../src/game/criminal_edit.cpp), [checked publication](../src/game/session_criminal_edit.cpp) | [criminal-edit-contract](../tests/criminal_edit.py), [API](content/records.md#criminal-edit-rules-and-publication), [evidence](evidence/criminal-records.md#search-and-mutations) |
| [tasks.proxy-disable](../packs/org.hackerelite.base/scripts/proxy_disable.lua) | [proxy_disable.cpp](../src/game/proxy_disable.cpp), captured candidates; [proxy_disable_task.cpp](../src/game/proxy_disable_task.cpp)/[window](../src/ui/proxy_disable_window.cpp), transient work/controls/timer; [session_security.cpp](../src/game/session_security.cpp), checked publication | [proxy-disable-contract](../tests/proxy_disable.py), [session-system-security-contract](../tests/session_system_security.py), [proxy-disable-task-contract](../tests/proxy_disable_task.py), [evidence](evidence/proxy-disable.md) |
| [world.initialized-computers](../packs/org.hackerelite.base/scripts/initialized_computers.lua) | [initialized_computers.cpp](../src/game/initialized_computers.cpp) | [initialized-computers-contract](../tests/initialized_computers.py), [password-challenges-contract](../tests/password_challenges.py), [API](content/records.md#selected-initialized-computer-candidates), [opening integration](content/authentication.md#initialized-opening-and-local-tool-routing), [UI acceptance](content/authentication.md#initialized-service-ui-acceptance), [evidence](evidence/initialized-computers.md#ms8d3b2c2-role-routing-local-tool-and-opening) |
| [world.financial](../packs/org.hackerelite.base/scripts/financial_world.lua) | [company_world.cpp](../src/game/company_world.cpp), [world_population.h](../src/game/world_population.h) candidate preparation | [financial-world-contract](../tests/financial_world.py), [opening](../tests/financial_opening.py), [API](content/financial-world.md#selected-financial-world-preparation), [evidence](evidence/financial-missions.md#selected-financial-preparation) |
| [world.criminal](../packs/org.hackerelite.base/scripts/criminal_world.lua) | [company_world.cpp](../src/game/company_world.cpp), [world_population.h](../src/game/world_population.h) candidate preparation | [criminal-world-contract](../tests/criminal_world.py), [API](content/world.md#selected-criminal-world-preparation), [evidence](evidence/criminal-records.md#ms8e3b-selected-criminal-world-candidates) |
| [world.population](../packs/org.hackerelite.base/scripts/world_population.lua) | [company_world.cpp](../src/game/company_world.cpp), [world_population.h](../src/game/world_population.h), [session opening](../src/game/game_session.cpp) | [world-population-contract](../tests/world_population.py), [social-security-world-contract](../tests/social_security_world.py), [academic evidence](evidence/academic-records.md#ms8c2b-selected-population), [social evidence](evidence/social-security.md#ms8d2b2-selected-world-preparation) |
| [world.gateway-locations](../packs/org.hackerelite.base/scripts/gateway_locations.lua) | [gateway_locations.cpp](../src/game/gateway_locations.cpp) | [session-creation-probe](../tests/session_creation.py), [evidence](evidence/session-creation.md) |
| [session.initialize](../packs/org.hackerelite.base/scripts/session_initialize.lua) | [session_creation.cpp](../src/game/session_creation.cpp), [missing-file preparation](../src/game/session_files.cpp) and raw identity queries | [session-creation-probe](../tests/session_creation.py), [evidence](evidence/session-creation.md) |
| [bank.loan-interest](../packs/org.hackerelite.base/scripts/bank_loan_interest.lua) | [bank_loan_interest.cpp](../src/game/bank_loan_interest.cpp), candidate/seed preparation and [shared world publication](../src/game/session_security.cpp) | [bank-loan-interest-contract](../tests/bank_loan_interest.py), [session-interest-contract](../tests/session_interest.py), [recurring-interest-contract](../tests/recurring_interest.py), [evidence](evidence/loan-interest.md) |
| [session.clock](../packs/org.hackerelite.base/scripts/session_clock.lua) | [session_clock.cpp](../src/game/session_clock.cpp) | [session-clock-contract](../tests/session_clock.py), [evidence](evidence/session-clock.md) |
| [world.link-policy](../packs/org.hackerelite.base/scripts/world_link_policy.lua) | [world_link_policy.cpp](../src/game/world_link_policy.cpp), GameSession | [links-contract](../tests/links.py), [evidence](evidence/world-link-policy.md) |
| [world.authentication](../packs/org.hackerelite.base/scripts/world_authentication.lua) | [world_authentication.cpp](../src/game/world_authentication.cpp), GameSession | [world-authentication-contract](../tests/world_authentication.py), [password-authority-contract](../tests/password_authority.py), [initialized-authority-contract](../tests/initialized_authority.py), [evidence](evidence/internal-services-entry.md#session-owned-authentication) |
| [tutorial.progression](../packs/org.hackerelite.base/scripts/tutorial.lua) | [tutorial_progression.cpp](../src/game/tutorial_progression.cpp), independent GameSession task context | [tutorial-progression-contract](../tests/tutorial_progression.py), [registry/session dispatch](../tests/task_registry.py), [evidence](evidence/task-registry.md) |
| [tasks.password-breaker](../packs/org.hackerelite.base/scripts/password_breaker.lua) | [password_breaker.cpp](../src/game/password_breaker.cpp), candidate evaluation, session-owned task and C++ [window](../src/ui/password_breaker_window.cpp) | [password-breaker-contract](../tests/password_breaker.py), [password-screen-task-contract](../tests/password_screen_task.py), [raw-target evidence](evidence/password-administration.md), [evidence](evidence/password-breaker.md) |
| [tasks.cpu-policy](../packs/org.hackerelite.base/scripts/task_cpu_policy.lua) | [task_cpu_policy.cpp](../src/game/task_cpu_policy.cpp), consumed by session-owned TaskRegistry | [task-cpu-policy-contract](../tests/task_cpu_policy.py), [registry/session dispatch](../tests/task_registry.py), [evidence](evidence/task-registry.md) |
| [bank.loan-terms](../packs/org.hackerelite.base/scripts/bank_loan_terms.lua) | [bank_loan_terms.cpp](../src/game/bank_loan_terms.cpp), GameSession | [bank-account-contract](../tests/bank_account.py), [evidence](evidence/bank-loan-terms.md) |
| [world.log-trace](../packs/org.hackerelite.base/scripts/log_trace.lua) | [log_trace.cpp](../src/game/log_trace.cpp), copied-bank continuation/recovery candidates | [log-trace-contract](../tests/log_trace.py), [API](content/logs.md#passive-log-lookup), [evidence](evidence/access-log-tracing.md#route-lookup) |
| [world.security](../packs/org.hackerelite.base/scripts/world_security.lua) | [world_security.cpp](../src/game/world_security.cpp), GameSession | [world-security-contract](../tests/world_security.py), [evidence](evidence/connection-tracing.md) |
| [tasks.decrypter](../packs/org.hackerelite.base/scripts/decrypter.lua) | [decrypter.cpp](../src/game/decrypter.cpp), [task](../src/game/decrypter_task.cpp) and shared C++ file-tool window | [decrypter-contract](../tests/decrypter.py), [task/UI/restart](../tests/decrypter_task.py), [evidence](evidence/decrypter.md) |
| [tasks.decypher](../packs/org.hackerelite.base/scripts/decypher.lua) | [decypher.cpp](../src/game/decypher.cpp), [task coordinator](../src/game/decypher_task.cpp), [window](../src/ui/decypher_window.cpp) and [page grid](../src/app/high_security_page.cpp) | [decypher-contract](../tests/decypher.py), [decypher-task-contract](../tests/decypher_task.py), [API](content/software.md#decypher-work-candidates), [evidence](evidence/criminal-authentication.md#selected-decypher-candidates) |
| [tasks.file-deleter](../packs/org.hackerelite.base/scripts/file_deleter.lua) | [file_deleter.cpp](../src/game/file_deleter.cpp), [session-owned task](../src/game/file_deleter_task.cpp) and [C++ window](../src/ui/file_tool_window.h) | [file-deleter-contract](../tests/file_deleter.py), [task/UI/restart](../tests/file_deleter_task.py), [evidence](evidence/file-deleter.md) |
| [tasks.file-copier](../packs/org.hackerelite.base/scripts/file_copier.lua) | [file_copier.cpp](../src/game/file_copier.cpp), session-owned task | [file-copier-contract](../tests/file_copier.py), [evidence](evidence/file-copier.md) |
| [missions.file-copy](../packs/org.hackerelite.base/scripts/file_mission.lua) | [file_mission.cpp](../src/game/file_mission.cpp), selected query used by checked Send and prepared-world dispatch | [file-mission-contract](../tests/file_mission.py), [desktop-world-contract](../tests/desktop_world.py), [evidence](evidence/mission-mail.md) |
| [missions.file-delete](../packs/org.hackerelite.base/scripts/file_delete_mission.lua) | [file_delete_mission.cpp](../src/game/file_delete_mission.cpp), selected predicate over deferred target-bank facts | [world-mail-contract](../tests/world_mail.py), [session-mail-contract](../tests/session_mail.py), [evidence](evidence/file-deleter.md#ms8a3a-named-file-claims) |
| [world.mail](../packs/org.hackerelite.base/scripts/world_mail.lua) | [mail_rule.cpp](../src/game/mail_rule.cpp), [session_mail.cpp](../src/game/session_mail.cpp) and [Desktop](../src/app/desktop.cpp), checked admission/publication and UI preflight | [world-mail-contract](../tests/world_mail.py), [session-mail-contract](../tests/session_mail.py), [desktop-world-contract](../tests/desktop_world.py), [failure UI/restart](../tests/mission_pane.py), [evidence](evidence/mission-mail.md#t10b4c2-composer-send) |
| [missions.board](../packs/org.hackerelite.base/scripts/mission_board.lua) | [mission_board.cpp](../src/game/mission_board.cpp), selected missing-state preparation and GameSession-owned visibility; [MissionBoardPage](../src/app/mission_board_page.cpp) | [mission-board-contract](../tests/mission_board.py), [mission-board-page-contract](../tests/mission_board_page.py), [evidence](evidence/mission-board.md#t12a1c-authenticated-c-page) |
| [missions.generate](../packs/org.hackerelite.base/scripts/mission_generation.lua) | [mission_generation.cpp](../src/game/mission_generation.cpp), opening preparation and shared event dispatch in GameSession/SessionSecurity | [mission-generation-contract](../tests/mission_generation.py), [money-transfer investigation](../tests/money_transfer_investigation.py), [academic generation](../tests/academic_mission_generation.py), [social generation](../tests/social_mission_generation.py), [criminal generation](../tests/criminal_mission_generation.py), [financial generation](../tests/financial_mission_generation.py), [paid criminal acceptance](evidence/criminal-records.md#paid-missions-and-saved-continuation), [file/record/financial UI/restart](../tests/mission_journey.py), [financial rule reselection](evidence/financial-missions.md#custom-rules-and-saved-recurrence), [theft](evidence/ordinary-missions.md#ms3-initial-supported-offers), [deletion](evidence/file-deleter.md#ms8a3b-generated-deletion-missions), [encryption](evidence/decrypter.md#ms8b3-generated-encrypted-theft), [academic generation](evidence/academic-records.md#ms8c5b-selected-academic-generation), [paid academic acceptance](evidence/academic-records.md#ms8c5c-paid-academic-journey), [paid social acceptance](evidence/social-security.md#ms8d5b1-paid-social-journey), [social rule reselection](evidence/social-security.md#ms8d5b2-live-recurrence-and-rule-reselection) |
| [missions.expire](../packs/org.hackerelite.base/scripts/mission_expiry.lua) | [mission_expiry.cpp](../src/game/mission_expiry.cpp), shared SessionSecurity event dispatch and board preflight | [mission-expiry-contract](../tests/mission_expiry.py), [board UI](../tests/mission_board_page.py), [evidence](evidence/ordinary-missions.md#ms5b-offer-ageing) |
| [software.market](../packs/org.hackerelite.base/scripts/software_market.lua) | [software_market.cpp](../src/game/software_market.cpp), GameSession-owned catalogue/purchase rule and [SoftwareMarketPage](../src/app/software_market_page.cpp) | [software-market-contract](../tests/software_market.py), [software-market-page-contract](../tests/software_market_page.py), [evidence](evidence/software-market.md) |
| [gateway.catalogue](../packs/org.hackerelite.base/scripts/gateway_catalogue.lua) | [gateway_catalogue.cpp](../src/game/gateway_catalogue.cpp), frozen resource snapshot, selected declarations/quotes and reference integrity; [C++ view](../src/app/gateway_catalogue_page.cpp) consumes this read-only data | [gateway-catalogue-contract](../tests/gateway_catalogue.py), [page contract](../tests/gateway_catalogue_page.py), [evidence](evidence/gateway-catalogue.md#t12a3b2-selected-catalogue-and-quotes) |

Desktop navigation additionally uses the [connection](../tests/desktop_connection.py),
[quick-link](../tests/desktop_quick_link.py), [bank](../tests/bank.py),
[map handoff](../tests/map_handoff.py) and [mail](../tests/mail_composer.py) drivers.
The [ordinary-target journey](../tests/ordinary_target.py) covers selected Lua
company population, canonical UserID/menu/file screens, HUD password discovery,
copy/Memory placement, company administration/Logs, grant-epoch retirement,
failed view rollback, live deletion, return/disconnect and reopened data with
synthetic assets.
Notification cues additionally use [notification-sounds-contract](../tests/notification_sounds.cpp)
and [recovery](evidence/notification-sounds.md), including Frontend publication,
retry, restoration and dummy-device PCM. Legacy component harnesses explicitly
consume checked startup cues before inspecting other pane/map/dialler commands.
Composer coverage includes [editing/reply](../tests/mail_composer.cpp) and
[address selection](../tests/mail_address_book.cpp), alongside file selection.
The [provider resolver](../src/content/content_set.cpp) and
[restricted VM](../src/scripts/detail/context.c) have independent conflict,
typed-result, resource-budget and cancellation checks.
