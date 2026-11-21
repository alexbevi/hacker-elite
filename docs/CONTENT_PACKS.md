# Content pack contracts

Read the shared contract when changing its API; otherwise open the affected
domain and owning code. [Runtime inventory](runtime-inventory.md) maps behaviors
to code, evidence and checks. [Ownership](script-boundary.md) defines the C++/Lua
boundary. Update the current contract in place rather than appending slice logs.

| Topic | Contract |
| --- | --- |
| Ownership and recovery | [content/overview.md](content/overview.md) |
| Lua execution and replacement | [content/runtime.md](content/runtime.md) |
| Mail routing, mission results and gateway escape effects | [content/mail.md](content/mail.md), [account-change claims](content/mail.md#account-change-completion-mail), [remove-computer claims](content/mail.md#remove-computer-completion-mail), [remove-user claims](content/mail.md#remove-user-completion-mail) |
| Mission failure and contacts | [content/mission-contact.md](content/mission-contact.md) |
| Mission generation, fine factories/assignments, payment/failure queries, investigations and offers | [content/missions.md](content/missions.md), [live ALL theft generation](content/missions.md#live-all-theft-generation), [ALL deletion generation](content/missions.md#live-all-deletion-generation), [captured investigation facts](content/missions.md#breach-investigation-admission), [fine assignment](content/missions.md#selected-player-fine-assignment), [fine payment](content/missions.md#selected-fine-payment-query), [unpaid-fine requests](content/missions.md#unpaid-fine-legal-requests), [fine expiry](content/missions.md#selected-fine-expiry), [known daily dispatch](content/missions.md#known-daily-phase-dispatch), [saved daily phase](content/sessions.md#saved-mission-due-check-phase) |
| File tools, security-disabling work candidates, file missions and ALL theft delivery queries | [content/file-tools.md](content/file-tools.md) |
| Security, caught warning/fine/code and legal request candidates, pending legal publication, gateway seizures and ordinary terminal handoff | [content/security.md](content/security.md), [destruction news](content/security.md#all-deletion-news-candidates) |
| Software and challenges | [content/software.md](content/software.md), [market catalogue, quotes and purchases](content/software.md#software-market-contract) |
| Remote authentication and permissions | [content/authentication.md](content/authentication.md), [InterNIC directory](content/authentication.md#internic-directory), [public company entry](content/authentication.md#public-company-bank-and-internic-entry), [captured mainframe access](content/authentication.md#captured-mainframe-access) |
| File banks | [content/files.md](content/files.md) |
| Tasks and CPU policy | [content/tasks.md](content/tasks.md) |
| Tutorial, links and IP Lookup | [content/tutorial.md](content/tutorial.md), [lookup/discovery](content/tutorial.md#ip-lookup-and-discovered-links) |
| Bank loans, signed APR and Player-list interest | [content/banking.md](content/banking.md) |
| Pack manifests | [content/manifest.md](content/manifest.md) |
| Catalogs and text | [content/catalogs.md](content/catalogs.md) |
| Session lifecycle, player facts, legal/news storage, terminal reports and saves | [content/sessions.md](content/sessions.md), [saved world capacity](content/sessions.md#saved-world-capacity), [ALL-deletion category storage](content/sessions.md#saved-all-deletion-categories), [saved shutdown missions](content/sessions.md#saved-shutdown-missions), [Revelation observations](content/sessions.md#saved-revelation-observations) |
| Canonical actors, opening history preservation, connection creation/history, rating changes, incoming notices and NPC dispatch | [content/npc.md](content/npc.md), [checked uptake and NPC assignments](content/npc.md#checked-npc-uptake), [NPC attempt commands and bounce evidence](content/npc.md#npc-file-attempts-and-bounce-evidence) |
| Computer logs, canonical attempts, deletion and recovery | [content/logs.md](content/logs.md), [recovery rule](content/logs.md#selected-log-undeleter), [offline computer recovery](content/security.md#selected-offline-recovery), [console operations](content/security.md#selected-console-operations) |
| Financial world, Player accounts, balance changes, records, transfers and robbery evidence | [content/financial-world.md](content/financial-world.md), [current log storage](content/financial-world.md#current-account-log-storage), [Player account histories](content/financial-world.md#player-account-storage), [current-account selection](content/financial-world.md#current-account-selection-candidates), [Player balance changes](content/financial-world.md#selected-player-balance-changes), [robbery keys and evidence](content/financial-world.md#selected-bank-robbery-evidence), [saved robbery events](content/financial-world.md#saved-bank-robbery-events), [robbery admission](content/financial-world.md#selected-bank-robbery-admission), [Player attempts](content/financial-world.md#player-bank-transfer-attempts), [robbery outcomes](content/financial-world.md#selected-bank-robbery-outcomes), [live dispatch](content/financial-world.md#live-bank-robbery-dispatch) |
| Computer records and permissions | [content/records.md](content/records.md), [bank administration records](content/records.md#bank-administration-records) |
| Financial, investigation, destruction and record mission objectives | [content/record-missions.md](content/record-missions.md), [remove-computer generation and same-name fallback](content/missions.md#remove-computer-generation), [paid shutdown continuation](evidence/ordinary-missions.md#paid-remove-computer-continuation), [remove-user generation](content/missions.md#remove-user-generation), [trace-user completion query](content/record-missions.md#trace-user-completion-query), [trace-user mail](content/mail.md#trace-user-completion-mail) |
| World generation and computer storage | [content/world.md](content/world.md), [central-mainframe creation](content/world.md#selected-central-mainframe-creation), [Revelation birth observations](content/world.md#computer-revelation-birth-observations), [Internal Services creation](content/world.md#selected-internal-services-creation) |
| Record screens and Internal Services | [content/services.md](content/services.md), [bank record browser](content/records.md#bank-administration-records) |
