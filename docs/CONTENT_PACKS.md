# Content pack contracts

Read the shared contract when changing its API; otherwise open the affected
domain and owning code. [Runtime inventory](runtime-inventory.md) maps behaviors
to code, evidence and checks. [Ownership](script-boundary.md) defines the C++/Lua
boundary. Update the current contract in place rather than appending slice logs.

| Topic | Contract |
| --- | --- |
| Ownership and recovery | [content/overview.md](content/overview.md) |
| Lua execution and replacement | [content/runtime.md](content/runtime.md) |
| Mail routing, mission results and gateway escape effects | [content/mail.md](content/mail.md) |
| Mission failure and contacts | [content/mission-contact.md](content/mission-contact.md) |
| Mission generation, fine factories/assignments, payment/failure queries, investigations and offers | [content/missions.md](content/missions.md), [fine payment](content/missions.md#selected-fine-payment-query), [unpaid-fine requests](content/missions.md#unpaid-fine-legal-requests), [fine expiry](content/missions.md#selected-fine-expiry), [known daily dispatch](content/missions.md#known-daily-phase-dispatch), [saved daily phase](content/sessions.md#saved-mission-due-check-phase) |
| File tools, file missions and ALL theft delivery queries | [content/file-tools.md](content/file-tools.md) |
| Security, caught warning/fine/code and legal request candidates, pending legal publication, gateway seizures and ordinary terminal handoff | [content/security.md](content/security.md) |
| Software and challenges | [content/software.md](content/software.md) |
| Remote authentication and permissions | [content/authentication.md](content/authentication.md) |
| File banks | [content/files.md](content/files.md) |
| Tasks and CPU policy | [content/tasks.md](content/tasks.md) |
| Tutorial and links | [content/tutorial.md](content/tutorial.md) |
| Bank loans and interest | [content/banking.md](content/banking.md) |
| Pack manifests | [content/manifest.md](content/manifest.md) |
| Catalogs and text | [content/catalogs.md](content/catalogs.md) |
| Session lifecycle, player facts, legal/news storage, terminal reports and saves | [content/sessions.md](content/sessions.md) |
| Canonical actors, opening history preservation, connection creation/history, rating changes, incoming notices and NPC dispatch | [content/npc.md](content/npc.md) |
| Computer logs, canonical attempts and deletion | [content/logs.md](content/logs.md) |
| Financial world, Player accounts, records, transfers and robbery evidence | [content/financial-world.md](content/financial-world.md), [current log storage](content/financial-world.md#current-account-log-storage), [robbery keys and evidence](content/financial-world.md#selected-bank-robbery-evidence), [saved robbery events](content/financial-world.md#saved-bank-robbery-events), [robbery admission](content/financial-world.md#selected-bank-robbery-admission), [Player attempts](content/financial-world.md#player-bank-transfer-attempts), [robbery outcomes](content/financial-world.md#selected-bank-robbery-outcomes), [live dispatch](content/financial-world.md#live-bank-robbery-dispatch) |
| Computer records and permissions | [content/records.md](content/records.md) |
| Financial, investigation and record mission objectives | [content/record-missions.md](content/record-missions.md) |
| World generation and computer storage | [content/world.md](content/world.md) |
| Record screens and Internal Services | [content/services.md](content/services.md) |

## Previous section links

Existing heading links remain available here; new links should target the domain
page directly.

<a id="shipped-content"></a>
[Shipped content](content/overview.md#shipped-content)

<a id="script-debug-logging"></a>
[Script debug logging](content/runtime.md#script-debug-logging)

<a id="ownership-decision-and-current-api"></a>
[Ownership decision and current API](content/overview.md#ownership-decision-and-current-api)

<a id="mail-routing-and-result-candidates"></a>
[Mail routing and result candidates](content/mail.md#mail-routing-and-result-candidates)

[ALL theft completion mail](content/mail.md#all-theft-completion-mail)

<a id="canonical-employer-routing"></a>
[Canonical employer routing](content/mail.md#canonical-employer-routing)

<a id="mail-storage-in-body-7"></a>
[Mail storage in body 7](content/mail.md#mail-storage-in-body-7)

<a id="prepared-world-mail"></a>
[Prepared world mail](content/mail.md#prepared-world-mail)

<a id="composed-mission-claims"></a>
[Composed mission claims](content/mail.md#composed-mission-claims)

<a id="raw-sender-facts"></a>
[Raw sender facts](content/mail.md#raw-sender-facts)

<a id="canonical-computer-names"></a>
[Canonical computer names](content/mail.md#canonical-computer-names)

<a id="send-admission"></a>
[Send admission](content/mail.md#send-admission)

<a id="composer-send"></a>
[Composer Send](content/mail.md#composer-send)

<a id="assigned-mission-failure-preparation"></a>
[Assigned-mission failure preparation](content/mission-contact.md#assigned-mission-failure-preparation)

<a id="abandon-confirmation-and-publication"></a>
[Abandon confirmation and publication](content/mission-contact.md#abandon-confirmation-and-publication),
[explicit fine abandonment](content/mission-contact.md#explicit-fine-abandonment)

<a id="contact-eligibility-and-negotiation"></a>
[Contact eligibility and negotiation](content/mission-contact.md#contact-eligibility-and-negotiation)

<a id="contact-presentation"></a>
[Contact presentation](content/mission-contact.md#contact-presentation)

<a id="contact-fact-preparation"></a>
[Contact fact preparation](content/mission-contact.md#contact-fact-preparation)

<a id="initial-ordinary-mission-generation"></a>
[Initial ordinary mission generation](content/missions.md#initial-ordinary-mission-generation)

[ALL theft generation candidates](content/missions.md#all-theft-generation-candidates)

<a id="breach-investigation-admission"></a>
[Breach investigation admission](content/missions.md#breach-investigation-admission)

<a id="ordinary-generation-context"></a>
[Ordinary generation context](content/missions.md#ordinary-generation-context)

<a id="scheduled-world-events"></a>
[Scheduled world events](content/missions.md#scheduled-world-events)

<a id="offer-ageing-and-expiry"></a>
[Offer ageing and expiry](content/missions.md#offer-ageing-and-expiry)

<a id="financial-generation-policy"></a>
[Financial generation policy](content/missions.md#financial-generation-policy)

<a id="mission-board-data-and-visibility"></a>
[Mission board data and visibility](content/missions.md#mission-board-data-and-visibility)

<a id="automatic-admission"></a>
[Automatic admission](content/missions.md#automatic-admission)

<a id="mission-board-presentation"></a>
[Mission board presentation](content/missions.md#mission-board-presentation)

<a id="file-mission-acceptance"></a>
[File-mission acceptance](content/missions.md#file-mission-acceptance)

<a id="decrypter-work-rule"></a>
[Decrypter work rule](content/file-tools.md#decrypter-work-rule)

<a id="proxy-disable-work-candidates"></a>
[Proxy Disable work candidates](content/file-tools.md#proxy-disable-work-candidates)

<a id="file-deleter-work-rule"></a>
[File Deleter work rule](content/file-tools.md#file-deleter-work-rule)

<a id="file-deleter-task-and-window"></a>
[File Deleter task and window](content/file-tools.md#file-deleter-task-and-window)

<a id="named-file-deletion-missions"></a>
[File-deletion mission claims](content/file-tools.md#named-file-deletion-missions)

[Saved ALL file-theft objectives](content/sessions.md#saved-all-file-theft-objectives)

[ALL theft news and investigation candidates](content/missions.md#all-theft-news-and-investigation-candidates)

<a id="file-copier-rule"></a>
[File Copier rule](content/file-tools.md#file-copier-rule)

<a id="security-rule"></a>
[Security rule](content/security.md#security-rule)

<a id="checked-system-disable-publication"></a>
[Checked system disable publication](content/security.md#checked-system-disable-publication)

<a id="selected-security-reset-candidates"></a>
[Selected security reset candidates](content/security.md#selected-security-reset-candidates)

<a id="checked-reset-publication"></a>
[Checked reset publication](content/security.md#checked-reset-publication)

<a id="scheduled-security-resets"></a>
[Scheduled security resets](content/security.md#scheduled-security-resets)

<a id="playable-proxy-disable-on-canonical-targets"></a>
[Playable Proxy Disable on canonical targets](content/security.md#playable-proxy-disable-on-canonical-targets)

<a id="initialized-computer-recovery-boundary"></a>
[Initialized-computer recovery boundary](content/security.md#initialized-computer-recovery-boundary)

<a id="file-target-permission"></a>
[File-target permission](content/security.md#file-target-permission)

<a id="authorized-remote-file-server"></a>
[Authorized remote file server](content/security.md#authorized-remote-file-server)

<a id="session-authority-and-publication"></a>
[Session authority and publication](content/security.md#session-authority-and-publication)

<a id="saved-counters-and-transient-tracing"></a>
[Saved counters and transient tracing](content/security.md#saved-counters-and-transient-tracing)

<a id="trace-tracker-presentation"></a>
[Trace Tracker presentation](content/security.md#trace-tracker-presentation)

<a id="software-market-contract"></a>
[Software market catalogue, quotes and purchase contract](content/software.md#software-market-contract)

<a id="decypher-work-candidates"></a>
[Decypher work candidates](content/software.md#decypher-work-candidates)

<a id="decypher-task-and-current-page-publication"></a>
[Decypher task and current-page publication](content/software.md#decypher-task-and-current-page-publication)

<a id="high-security-challenge-policy"></a>
[High-security challenge policy](content/software.md#high-security-challenge-policy)
defines selected criminal/bank setup and three-kind review through high-security-v3.

<a id="checked-high-security-publication"></a>
[Checked high-security publication](content/software.md#checked-high-security-publication)

<a id="criminal-entry-presentation"></a>
[Criminal entry presentation](content/software.md#criminal-entry-presentation)

<a id="remote-authentication-and-permissions"></a>
[Remote authentication and permissions](content/authentication.md#remote-authentication-and-permissions)

<a id="customer-bank-account-authority"></a>
[Customer bank account authority](content/authentication.md#customer-bank-account-authority)

<a id="customer-bank-statement-authority"></a>
[Customer bank statement authority](content/authentication.md#customer-bank-statement-authority)

<a id="customer-bank-pages"></a>
[Customer bank pages](content/authentication.md#customer-bank-pages)

<a id="criminal-and-cypher-child-authority"></a>
[Criminal and cypher child authority](content/authentication.md#criminal-and-cypher-child-authority)

<a id="initialized-authority-and-known-absence"></a>
[Initialized authority and known absence](content/authentication.md#initialized-authority-and-known-absence)

<a id="initialized-opening-and-local-tool-routing"></a>
[Initialized opening and local tool routing](content/authentication.md#initialized-opening-and-local-tool-routing)

<a id="initialized-service-ui-acceptance"></a>
[Initialized service UI acceptance](content/authentication.md#initialized-service-ui-acceptance)

<a id="bank-customer-userid-difficulty"></a>
[Bank customer UserID difficulty](content/authentication.md#bank-customer-userid-difficulty)

<a id="public-bank-and-internic-entry"></a>
[Public bank and InterNIC entry](content/authentication.md#public-bank-and-internic-entry)

<a id="voice-phone-calls"></a>
[Voice phone calls](content/authentication.md#voice-phone-calls)

<a id="company-contact-discovery"></a>
[Company contact discovery](content/authentication.md#company-contact-discovery)

<a id="voice-analyser-download-work"></a>
[Voice Analyser download work](content/file-tools.md#voice-analyser-download-work)

<a id="voice-analyser-task-and-window"></a>
[Voice Analyser task and window](content/file-tools.md#voice-analyser-task-and-window)

<a id="voice-identification-candidates"></a>
[Voice identification candidates](content/authentication.md#voice-identification-candidates)

<a id="voice-child-and-playback-publication"></a>
[Voice child and playback publication](content/authentication.md#voice-child-and-playback-publication)

<a id="bank-administration-and-computer-logs"></a>
[Bank administration and computer Logs](content/authentication.md#bank-administration-and-computer-logs)

<a id="dedicated-file-server-interface"></a>
[Dedicated file-server interface](content/authentication.md#dedicated-file-server-interface)

<a id="saved-computer-layout"></a>
[Saved computer layout](content/sessions.md#saved-computer-layout)

<a id="connection-admission"></a>
[Connection admission](content/authentication.md#connection-admission)

<a id="ordinary-target-interface"></a>
[Ordinary target interface](content/authentication.md#ordinary-target-interface)

<a id="canonical-account-observations"></a>
[Canonical account observations](content/authentication.md#canonical-account-observations)

<a id="internal-services-presentation"></a>
[Internal Services presentation](content/authentication.md#internal-services-presentation)

<a id="test-machine-presentation"></a>
[Test-machine presentation](content/authentication.md#test-machine-presentation)

<a id="gateway-file-bank-contract"></a>
[Gateway file-bank contract](content/files.md#gateway-file-bank-contract)

<a id="remote-banks-and-one-time-file-initialization"></a>
[Remote banks and one-time file initialization](content/files.md#remote-banks-and-one-time-file-initialization)

<a id="session-owned-transient-tasks"></a>
[Session-owned transient tasks](content/tasks.md#session-owned-transient-tasks)

<a id="remembered-code-storage"></a>
[Remembered-code storage](content/authentication.md#remembered-code-storage)

<a id="password-breaker-rule"></a>
[Password Breaker rule](content/tasks.md#password-breaker-rule)

<a id="live-task-publication"></a>
[Live task publication](content/tasks.md#live-task-publication)

<a id="task-cpu-policy"></a>
[Task CPU policy](content/tasks.md#task-cpu-policy)

<a id="cycle-allocation-and-work-outcomes"></a>
[Cycle, allocation and work outcomes](content/tasks.md#cycle-allocation-and-work-outcomes)

<a id="extended-numeric-operations"></a>
[Extended numeric operations](content/tasks.md#extended-numeric-operations)

<a id="failure-identity-and-extension-checks"></a>
[Failure, identity and extension checks](content/tasks.md#failure-identity-and-extension-checks)

<a id="tutorial-progression-chapter-1"></a>
[Tutorial progression, chapter 1](content/tutorial.md#tutorial-progression-chapter-1)

<a id="chapter-two-observation-reads"></a>
[Chapter-two observation reads](content/tutorial.md#chapter-two-observation-reads)

<a id="chapter-two-progression"></a>
[Chapter-two progression](content/tutorial.md#chapter-two-progression)

<a id="l2b-link-permission-and-c-links-view"></a>
[L2b link permission and C++ Links view](content/tutorial.md#l2b-link-permission-and-c-links-view)

<a id="l3b1-loan-interest-candidates"></a>
[L3b1 loan-interest candidates](content/banking.md#l3b1-loan-interest-candidates)

<a id="l3b2-persisted-loan-interest-schedule"></a>
[L3b2 persisted loan-interest schedule](content/banking.md#l3b2-persisted-loan-interest-schedule)

<a id="l3b3b-live-loan-interest"></a>
[L3b3b live loan interest](content/banking.md#l3b3b-live-loan-interest)

<a id="l2a-bank-loan-terms-and-c-account-view"></a>
[L2a bank loan terms and C++ account view](content/banking.md#l2a-bank-loan-terms-and-c-account-view)

<a id="document-ownership"></a>
[Document ownership](content/overview.md#document-ownership)

<a id="default-and-custom-content"></a>
[Default and custom content](content/manifest.md#default-and-custom-content)

<a id="structure-and-manifest"></a>
[Structure and manifest](content/manifest.md#structure-and-manifest)

<a id="implemented-m4a-manifest-and-plain-catalogs"></a>
[Implemented M4a manifest and plain catalogs](content/manifest.md#implemented-m4a-manifest-and-plain-catalogs)

<a id="implemented-m4b-translation-selection"></a>
[Implemented M4b translation selection](content/catalogs.md#implemented-m4b-translation-selection)

<a id="m4c1-formatter-boundary"></a>
[M4c1 formatter boundary](content/catalogs.md#m4c1-formatter-boundary)

<a id="implemented-m4c2-formatted-catalogs"></a>
[Implemented M4c2 formatted catalogs](content/catalogs.md#implemented-m4c2-formatted-catalogs)

<a id="m4c3a-unicode-text-boundaries"></a>
[M4c3a Unicode text boundaries](content/catalogs.md#m4c3a-unicode-text-boundaries)

<a id="m4c3b1-shaped-run-boundary"></a>
[M4c3b1 shaped run boundary](content/catalogs.md#m4c3b1-shaped-run-boundary)

<a id="m4c3b2-paragraph-boundary"></a>
[M4c3b2 paragraph boundary](content/catalogs.md#m4c3b2-paragraph-boundary)

<a id="m4c3b3-wrapped-text-boundary"></a>
[M4c3b3 wrapped text boundary](content/catalogs.md#m4c3b3-wrapped-text-boundary)

<a id="m4c3b4-font-fallback-boundary"></a>
[M4c3b4 font fallback boundary](content/catalogs.md#m4c3b4-font-fallback-boundary)

<a id="m4c3b5-drawing-boundary"></a>
[M4c3b5 drawing boundary](content/catalogs.md#m4c3b5-drawing-boundary)

<a id="selection-and-replacement"></a>
[Selection and replacement](content/runtime.md#selection-and-replacement)

<a id="host-api-and-mission-lifecycle"></a>
[Host API and mission lifecycle](content/runtime.md#host-api-and-mission-lifecycle)

<a id="implemented-m5a-execution-boundary"></a>
[Implemented M5a execution boundary](content/runtime.md#implemented-m5a-execution-boundary)

<a id="implemented-m5b1-behavior-candidates"></a>
[Implemented M5b1 behavior candidates](content/runtime.md#implemented-m5b1-behavior-candidates)

<a id="implemented-m5b2-selection-and-activation"></a>
[Implemented M5b2 selection and activation](content/runtime.md#implemented-m5b2-selection-and-activation)

<a id="strings-and-translation-packs"></a>
[Strings and translation packs](content/catalogs.md#strings-and-translation-packs)

<a id="implemented-m9a2-session-starting-date"></a>
[Implemented M9a2 session starting date](content/sessions.md#implemented-m9a2-session-starting-date)

<a id="implemented-m9a3-session-creation"></a>
[Implemented M9a3 session creation](content/sessions.md#implemented-m9a3-session-creation)

<a id="implemented-m9b1-session-records"></a>
[Implemented M9b1 session records](content/sessions.md#implemented-m9b1-session-records)

<a id="implemented-m9b2-session-storage"></a>
[Implemented M9b2 session storage](content/sessions.md#implemented-m9b2-session-storage)

<a id="implemented-m9c1-session-opening"></a>
[Implemented M9c1 session opening](content/sessions.md#implemented-m9c1-session-opening)

<a id="saves-and-compatibility"></a>
[Saves and compatibility](content/sessions.md#saves-and-compatibility)

<a id="npc-status-queues-and-attempt-storage"></a>
[NPC status, queues and attempt storage](content/npc.md#npc-status-queues-and-attempt-storage)

<a id="contact-and-criminal-record-storage"></a>
[Contact and criminal record storage](content/npc.md#contact-and-criminal-record-storage)

<a id="company-and-computer-facts"></a>
[Company and computer facts](content/npc.md#company-and-computer-facts)

<a id="criminal-database-role-and-cypher-storage"></a>
[Criminal-database role and cypher storage](content/world.md#criminal-database-role-and-cypher-storage)

<a id="high-security-challenge-and-score-storage"></a>
[High-security challenge and score storage](content/world.md#high-security-challenge-and-score-storage)

<a id="computer-access-log-storage"></a>
[Computer access-log storage](content/logs.md#computer-access-log-storage)

<a id="selected-access-log-writes"></a>
[Selected access-log writes](content/logs.md#selected-access-log-writes)

<a id="remote-computer-logs"></a>
[Remote computer Logs](content/logs.md#remote-computer-logs)

<a id="log-deleter-rule"></a>
[Log Deleter rule](content/logs.md#log-deleter-rule)

<a id="live-log-deleter"></a>
[Live Log Deleter](content/logs.md#live-log-deleter)

<a id="passive-log-lookup"></a>
[Passive log lookup](content/logs.md#passive-log-lookup)

<a id="target-bank-attempts"></a>
[Target-bank attempts](content/logs.md#target-bank-attempts)

<a id="npc-mission-dispatch-candidates"></a>
[NPC mission dispatch candidates](content/npc.md#npc-mission-dispatch-candidates)

<a id="financial-world-storage"></a>
[Financial world storage](content/financial-world.md#financial-world-storage)

<a id="selected-player-links-and-balance"></a>
[Selected Player links and balance](content/financial-world.md#selected-player-links-and-balance)

<a id="selected-financial-world-preparation"></a>
[Selected financial world preparation](content/financial-world.md#selected-financial-world-preparation)

<a id="selected-per-person-financial-records"></a>
[Selected per-person financial records](content/financial-world.md#selected-per-person-financial-records)

<a id="npc-bank-transfer-candidates"></a>
[NPC bank transfer candidates](content/financial-world.md#npc-bank-transfer-candidates),
[bank robbery evidence](content/financial-world.md#selected-bank-robbery-evidence)

<a id="player-bank-transfer-authority"></a>
[Player bank transfer authority](content/financial-world.md#player-bank-transfer-authority)

<a id="customer-transfer-controls"></a>
[Customer transfer controls](content/financial-world.md#customer-transfer-controls)

<a id="financial-session-opening"></a>
[Financial session opening](content/financial-world.md#financial-session-opening)

<a id="criminal-session-opening"></a>
[Criminal session opening](content/records.md#criminal-session-opening)

<a id="canonical-player-criminal-history"></a>
[Canonical player criminal history](content/records.md#canonical-player-criminal-history)

<a id="initialized-computer-role-storage"></a>
[Initialized-computer role storage](content/records.md#initialized-computer-role-storage)

<a id="password-only-challenge-storage"></a>
[Password-only challenge storage](content/records.md#password-only-challenge-storage)

<a id="selected-initialized-computer-candidates"></a>
[Selected initialized-computer candidates](content/records.md#selected-initialized-computer-candidates)

<a id="computer-record-banks"></a>
[Computer record banks](content/records.md#computer-record-banks)

<a id="generated-person-and-service-storage"></a>
[Generated-person and service storage](content/records.md#generated-person-and-service-storage)

<a id="social-security-role-storage"></a>
[Social-security role storage](content/records.md#social-security-role-storage)

<a id="selected-academic-record-generation"></a>
[Selected academic record generation](content/records.md#selected-academic-record-generation)

<a id="selected-social-security-record-generation"></a>
[Selected social-security record generation](content/records.md#selected-social-security-record-generation)

<a id="selected-criminal-record-generation"></a>
[Selected criminal-record generation](content/records.md#selected-criminal-record-generation)

<a id="criminal-edit-rules-and-publication"></a>
[Criminal edit rules and publication](content/records.md#criminal-edit-rules-and-publication)

<a id="criminal-record-presentation"></a>
[Criminal record presentation](content/records.md#criminal-record-presentation)

<a id="academic-edit-permissions-and-publication"></a>
[Academic edit permissions and publication](content/records.md#academic-edit-permissions-and-publication)

<a id="social-security-edit-permissions-and-publication"></a>
[Social-security edit permissions and publication](content/records.md#social-security-edit-permissions-and-publication)

<a id="social-security-screens"></a>
[Social-security screens](content/services.md#social-security-screens)

<a id="financial-mission-objectives-and-claims"></a>
[Financial mission objectives and claims](content/record-missions.md#financial-mission-objectives-and-claims)

<a id="account-change-mission-completion-candidates"></a>
[Account-change mission completion candidates](content/record-missions.md#account-change-mission-completion-candidates)

<a id="account-change-objective-storage"></a>
[Account-change objective storage](content/record-missions.md#account-change-objective-storage)

<a id="record-change-objective-storage"></a>
[Record-change objective storage](content/record-missions.md#record-change-objective-storage)

<a id="selected-record-change-predicate"></a>
[Selected record-change predicate](content/record-missions.md#selected-record-change-predicate)

<a id="authored-and-delivered-record-missions"></a>
[Authored and delivered record missions](content/record-missions.md#authored-and-delivered-record-missions)

<a id="academic-screens-and-text-areas"></a>
[Academic screens and text areas](content/records.md#academic-screens-and-text-areas)

<a id="selected-person-and-agent-creation"></a>
[Selected person and agent creation](content/records.md#selected-person-and-agent-creation)

<a id="selected-company-administrators"></a>
[Selected company administrators and director capture](content/records.md#selected-company-administrators)

<a id="selected-status-and-administrator-replacement"></a>
[Selected status and administrator replacement](content/records.md#selected-status-and-administrator-replacement)

<a id="selected-academic-population"></a>
[Selected academic population](content/records.md#selected-academic-population)

<a id="selected-social-world-preparation"></a>
[Selected social world preparation](content/records.md#selected-social-world-preparation)

<a id="selected-criminal-world-preparation"></a>
[Selected criminal world preparation](content/world.md#selected-criminal-world-preparation)

<a id="selected-company-generation"></a>
[Selected company generation](content/world.md#selected-company-generation)

[Selected empty file servers](content/world.md#selected-empty-file-servers)

<a id="implemented-m9d-session-clock"></a>
[Implemented M9d session clock](content/sessions.md#implemented-m9d-session-clock)

<a id="downloaded-code-and-failure-handling"></a>
[Downloaded code and failure handling](content/runtime.md#downloaded-code-and-failure-handling)

<a id="mapping-recovered-behavior-into-packs"></a>
[Mapping recovered behavior into packs](content/overview.md#mapping-recovered-behavior-into-packs)

<a id="internal-services-help"></a>
[Internal Services Help](content/services.md#internal-services-help)

<a id="help-document-receipts"></a>
[Help document receipts](content/services.md#help-document-receipts)

<a id="gateway-catalogue-recovery"></a>
[Gateway catalogue recovery](content/services.md#gateway-catalogue-recovery)

<a id="gateway-catalogue-contract"></a>
[Gateway catalogue contract](content/services.md#gateway-catalogue-contract)

<a id="gateway-catalogue-presentation"></a>
[Gateway catalogue presentation](content/services.md#gateway-catalogue-presentation)

<a id="chapter-three-progression"></a>
[Chapter-three progression](content/services.md#chapter-three-progression)
