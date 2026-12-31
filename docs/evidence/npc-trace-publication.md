# NPC investigation publication

## Scope and identity

Read-only recovery on 2026-11-17 uses `/Users/alex/Uplink.gpr`, exact program
`/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function responses retain revision `1792877132011:770c9b27:4`, unsaved false.
No native execution, annotation or binary mutation was performed.

This establishes the state adapter and publication requirements around the
existing selected [log-attempt candidates](../content/logs.md#target-bank-attempts).
Saved type-6 NPC attempt events now execute through checked world publication.
Active tracing now uses the same selected caught phases, with its
[separate native trigger](connection-tracing.md#shared-active-caught-composition).
[Checked uptake](../content/npc.md#checked-npc-uptake) now publishes investigator
selection/birth, assignment and attempt scheduling. Selected ALL-file execution
and native no-op head consumption now share this publisher. NPC bank transfers
now compose selected settlement and money-transfer consequences. NPC shutdown
now publishes its running flag, bounce evidence and head consumption together.

## Native call order

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| Agent::AttemptMission | `0x08100b10` | Dispatch queue index zero by type, then destroy/remove that head. Type 6 invokes AttemptMission_TraceUser; types 3/4 have no attempt branch but still lose the head. Empty queues have no mission effect. |
| Agent::AttemptMission_TraceUser | `0x08100200` | Resolve the captured hacker and first link, use that Computer's logs and investigator rating, retain cumulative recovery/clearing, then invoke the consequence dispatcher on attribution. |
| ConsequenceGenerator::MissionCompleted | `0x08123d90` | Dispatch type 6 directly to MissionCompleted_TraceUser. This is separate from MissionGenerator::MissionCompleted and its player claim/reward path. |
| ConsequenceGenerator::MissionCompleted_TraceUser | `0x08123be0` | Resolve the first-link computer and attributed hacker, then invoke CaughtHacking only when the hacker's status is zero. |
| ConsequenceGenerator::CaughtHacking | `0x08122ff0` | Increment target recent-hack counters before interpreting action bits. Perform warning/code changes and request legal events according to those bits. |

The investigator receives no completion payment or rating award through this
call path. CaughtHacking may separately penalize the attributed culprit's ratings.
Do not reuse the player claim publisher to finish an NPC investigation.

An exhausted attempt retains earlier evidence recovery and paired suspicion
clearing, then loses the queue head. An attributed attempt can replace the
mission's hacker with another person's name before consequences. The name must
fit 63 bytes. All consequence requests occur before the outer queue-head removal.
A standalone late failure must retain the accepted queue and every original
bank, rather than publishing just recovery or deleting the mission first.
The [attempt record](access-log-tracing.md#investigation-attempts-and-attribution)
describes the physical-slot scan and nested lookup in detail.

The live saved-event mapping follows this order through selected log attempts,
world.caught-immediate admit/prepare, world.caught-response disconnect/respond and
world.caught-legal schedule. Read-only rechecks on 2026-11-19 at the same revision
of AttemptMissionEvent::Run
0x08168240 confirm that it applies no investigator-status or subclass gate.
Rating::SetUplinkRating 0x08166720 confirms the already recovered +0x84 rank write.

The default Lua queue rule selects the current head. The host captures its
first link, applies cumulative evidence and invokes status admission and
supported caught mechanisms before removing the mission. Known nonzero status
skips default caught effects. Player admission can compose prefix, matching live
teardown, fines, codes and legal requests.
The Player operation comes from the live security owner; a standalone candidate
without that operation rejects requested teardown. No reward/claim route is used.
Missing target banks and unknown required facts reject rather than becoming successful exhaustion.
The selected attempt dispatcher below now handles ALL-file and native no-op
cases. Bank transfers and shutdown use the compositions below.
The [canonical contract](../content/npc.md#saved-trace-attempt-execution) owns
this API and publication scope. Attempt execution adds no stored fields; current
saves use body 56.

### Attempt dispatch across retail builds

Static disassembly of the unchanged Linux x86-64 and Windows x86 retail
executables checks the queue switch and action entry points from the Linux x86
recovery above. The Linux x86-64 SHA-256 is
`528ad882edf20519c6b8243512eca0c5aab81a5528ac2506558899fcd157b3db`. The
Windows x86 SHA-256 is
`806bf0015e88bb61ecd390f9f51b8590adae08024852cb6e17d5a87328a3d1da`.

| Function | Linux x86-64 | Windows x86 |
| --- | --- | --- |
| AttemptMissionEvent::Run | `0x004ff4a0` | `0x0040c680` |
| Agent::AttemptMission | `0x004a2860` | `0x00407da0` |
| Agent::AttemptMission_StealFile | `0x004a1f40` | `0x004078c0` |
| Agent::AttemptMission_DeleteFile | `0x004a2740` | `0x004079f0` |
| Agent::AttemptMission_TraceUser | `0x004a2050` | `0x004067d0` |
| Agent::AttemptMission_ChangeAccount | `0x004a2600` | `0x00407b30` |
| Agent::AttemptMission_RemoveComputer | `0x004a1e20` | `0x00407c90` |
| ConsequenceGenerator::MissionCompleted | `0x004c29d0` | `0x0041c6f0` |

When `EVT_AME` runs, it resolves its saved agent name and attempts the current
queue head. An empty queue returns immediately. The switches at `0x004a28c7`
and `0x00407e19` invoke handlers for kinds 1, 2, 6, 7 and 8. Other kinds
go straight to head removal at `0x004a289f` and `0x00407e4b`. The handlers
also converge there, so each event consumes at most one queued mission.

File kinds 1 and 2 require the complete, case-sensitive `ALL` marker, including
its terminator at Linux `0x0054fdf0` and Windows `0x0056d164`. Other data
returns from the handler before connecting. For valid targets, both kinds
establish a connection and call the consequence dispatcher. Deletion also
formats the file bank before calling consequences. Kind 7 calls the consequence
dispatcher after transfer without testing the transfer return value. Kind 8
sets the computer running flag to false. Its call to the consequence dispatcher
has no kind-8 branch in either executable.

The shipped `missions.npc-attempt` Lua rule matched 25 synthetic dispatch cases
with a recording host. These exercised the action order, unsupported kinds,
nonmatching file markers, and a false transfer return. The check covers the
commands requested by the rule. Queue mutation and world effects are covered
by the separate attempt and save checks below.

### Investigations linked to a dial-up modem

In Linux `/Linux/uplink.bin.x86` revision `1792877132011:0c9fe5fc:3`,
`Agent::AttemptMission_TraceUser` (`0x08100200`) resolves the stored first
link with `World::GetVLocation` and `VLocation::GetComputer`. It scans that
computer's logs and uses its primary address as the destination for the
relay lookup. The shared `ConsequenceGenerator::MissionCompleted_TraceUser`
(`0x08123be0`) resolves the first link the same way before passing the
computer to `CaughtHacking` (`0x08122ff0`). The disconnect branch compares
the culprit's literal route endpoint with the computer's primary address.
A culprit dialled through a modem can therefore receive caught effects
while the modem route stays connected.

Standalone saves retain the raw first link. Validation, NPC attempts and
[Player claims](../content/mail.md#trace-user-completion-mail) resolve its
owning computer for the evidence and caught effects.
`MissionGenerator::MissionCompleted` (`0x0812f480`) reads the physical
computer's targetable byte at `0xb4` before hiding the literal link location.
`Computer::SetIsTargetable` (`0x08109a10`) writes that byte. Standalone uses
the same owner check for preparation and publication.
`npc-mission-attempt-contract` reopens a modem-linked objective and checks
paired suspicion clearing, the physical LAN's counters, the retained dial-up route,
legal requests
and queue consumption. `trace-user-mail-contract` reopens a matching claim
and verifies payment and caught publication. It checks link hiding for both
targetable and untargetable owning computers. These cases use synthetic saved
objectives and read-only native evidence.

### Tied attempts for one agent

Ghidra revision `1792877132011:0c9fe5fc:3` shows
`AttemptMissionEvent::Run` at `0x08168240` resolving the saved name
before `Agent::AttemptMission` reads the current head.
`EventScheduler::ScheduleEvent` at `0x08169de0` inserts before the first
strictly later deadline. `UpdateProcessEvents` at `0x08169b70` detaches
the strictly overdue prefix and runs it in order. Tied events for the same
name can therefore reach successive heads or an empty queue.

The standalone fixture reloads three tied events for one investigator
with two assignments. At deadline equality all three remain pending.
One second later the first consumes a named-file head without effects,
the second processes the investigation, and the third finds an empty
queue. The test checks insertion order, one breach-counter increment and
unchanged RNG. In the replacement case the investigation fails in the
legal phase. The world and all three events remain as they were before
the update.

A windowed macOS run used `/macOS/Uplink`, Ghidra revision
`1792887617858:aebc3458:3`. The debugger staged a named-file deletion
and a shutdown for one Agent with status 1, saved three events at the
same deadline, and reopened the save. Calling `EventScheduler::UpdateProcessEvents`
at `0x1001427f0` at equality left both assignments, all pending events,
and the running target intact. One second later, `AttemptMissionEvent::Run`
at `0x100140900` and `Agent::AttemptMission` at `0x1000d0cc0` consumed
both heads and the third event found an empty queue. The target stopped
and each of its two log copies gained one connection and one disconnect,
both with zero suspicion. Reopening again preserved the shutdown, paired
logs, empty assignment queue, Agent status, and unrelated scheduled events.

The uptake journey also loads a cohort with one negative-rank bystander,
assigns the offer to the eligible investigator, and saves that investigator
with an inactive status. After reopening, the named attempt still runs
against the original head and keeps the later assignment. This follows
the distinct [uptake rank and status checks](access-log-tracing.md#investigator-selection-and-scheduling)
and saved-name dispatch.

### A LAN catch with an attempt already due

Linux `/Linux/uplink.bin.x86` at revision `1792877132011:0c9fe5fc:3`
runs the person tree before the scheduler in `World::Update` (`0x081702f0`).
The Player update (`0x08165760`) calls `LanMonitor::Update` (`0x081194f0`),
which prepends the investigation, schedules a separate attempt, and
disconnects the Player. When the scheduler reaches an already overdue
`AttemptMissionEvent::Run` (`0x08168240`) for the same investigator,
`Agent::AttemptMission` (`0x08100b10`) reads and removes the new queue head.
The later event remains pending with the previous assignment still in the queue.

`lan-pursuit-contract` stages an overdue attempt for the investigator on
the catch tick. It checks that the live update disconnects the Player,
consumes the new investigation and leaves the former head and the new
event. After reopening, the saved event waits at equality and consumes
the remaining head on the next admitted update. The scenario uses
synthetic save data and static native evidence.

## File attempts and EstablishConnection

Read-only rechecks on 2026-11-19 used the same project, program, imported hash and
revision recorded above. No database mutation or native execution occurred.
The constant at 0x081b7f24 is exactly `41 4c 4c 00`, ALL followed by NUL.

| Qualified function | Address | Recovered behavior |
| --- | --- | --- |
| Agent::AttemptMission | `0x08100b10` | Kinds 1/2/6/7/8 dispatch before head destruction/removal. Other kinds have no branch and still lose the head. |
| Agent::AttemptMission_StealFile | `0x081000e0` | Only exact ALL establishes a connection and calls the consequence dispatcher. It does not move or delete source files. Named-file jobs do nothing before outer consumption. |
| Agent::AttemptMission_DeleteFile | `0x081009e0` | Only exact ALL establishes a connection, formats the source DataBank and calls consequences, in that order. Named-file jobs do nothing. |
| DataBank::Format | `0x08112ca0` | Delete/empty file objects, clear memory references while retaining memory extent, set the formatted flag. |
| Agent::EstablishConnection | `0x080ffab0` | Reset, choose unique non-target relays, connect/begin trace, choose one route segment, edit visible matching logs, disconnect and reset. |
| WorldGenerator::GetRandomComputer | `0x0815a0d0` | Convert the raw-name computer tree, filter requested type bits, running and targetable, then exclude Government. Draw from that complete filtered list. An empty list calls GetRandomCompany and GenerateComputer with the original mask. |
| WorldGenerator::GetRandomCompany / GenerateComputer | `0x08154c80` / `0x0815a050` | Company-tree rejection sampling excludes fixed/plot/type-zero owners. GenerateComputer uses the first set type bit; mask 14 therefore creates Internal Services, without another type draw. |
| WorldGenerator::GetRandomLocation | `0x08154e50` | Draw from the complete converted location tree, independent of computer eligibility. |
| NumberGenerator::RandomNumber | `0x08143e80` | rand is consumed even for bound zero; its final clamp returns -1 for R(0). |
| Connection::Connect / Disconnect / Reset | `0x08120520` / `0x0811fff0` / `0x08120a40` | Connect sets remote target and writes route-order type 4/5/2 logs. Disconnect writes type 3 and paired suspicion for an unfinished trace, restores the local remote-host and clears trace/cursor. Reset retains only the owner's local location. |
| Connection::BeginTrace | `0x0811fe60` | Activate trace when the destination's trace action is positive. The cursor starts at zero. |
| ConsequenceGenerator::MissionCompleted_StealFile | `0x081226f0` | Exact ALL publishes stolen-file news before the NPC R(100) chance. Values below 30 call Generate_TraceHacker. |
| ConsequenceGenerator::MissionCompleted_DestroyFile | `0x081225f0` | Exact ALL uses the separate NPC R(100) chance, then Generate_TraceHacker. It does not directly produce destruction news. |

EstablishConnection reads the signed Uplink rank at Person+0x20c. It draws
R(rank/3), adds two for the relay count, and rejects repeated/local/target relay
draws without changing their RNG consumption. It appends the target through
AddVLocation's ordinary duplicate suppression, then connects and explicitly
begins tracing. It draws R(first_result+1) to choose adjacent source/bank entries.
No world-time update occurs inside this routine.

Cleanup visits physical visible slots. It compares both raw owner and source.
Ranks 2/3 replace matching visible entries with date-preserving Unknown/type -1
markers. Ranks at least 4 first clear the match, then copy the first surviving
different-source visible entry, replacing its date and clearing suspicion. When
none exists, GetRandomLocation supplies a source, with single-space owner, type
1 and Accessed File in data1. Original log copies are not edited. Later
disconnect may mark both copies at the separate destination.

The standalone [current contract](../content/npc.md#npc-file-attempts-and-bounce-evidence)
maps dispatch/head-consumption policy to missions.npc-attempt and route/editing
policy to world.npc-connection. C++ provides scoped operations, canonical
person/computer/file/log ownership and complete-world publication. Existing
world.access-logs handles both NPC Connect and Disconnect. Existing
world.internal-services supplies requested births; existing missions.generate
supplies file consequences using the NPC identity. No Player reward rule or
second active consequence policy is added.

The default scales portable draws with the Linux bounded conversion.
EstablishConnection calls the scaler at `0x080ffae6` for the relay count and
`0x080ffb86` for the cleanup segment. GetRandomComputer calls it at `0x0815a275`
for relay sites, GetRandomCompany at `0x08154cc4` for fallback owners, and
GetRandomLocation at `0x08154e8f` for fallback log sources. The same conversion
keeps the [recovered low-rank route selection](#low-rank-route-selection).
Insufficient distinct relays can exhaust the script budget. Unknown required
domains or banks and late selected child errors reject the complete command.
Earlier private births and RNG are discarded. FileBank::format retains its
independent monotonic FileId counter. Destruction reports now run through
[ordered breach checks](file-deleter.md#all-generation-and-destruction-news),
separately from NPC file-completion consequences. Type 7 uses the composition
below; type 8 uses the shutdown composition.
Runtime v254 records the new commands/non-Player connect binding; base remains
0.1.0. These commands add no stored fields. Body 55 separately adds
captured ALL-deletion categories.

[Independent vectors and live checks](../../tests/npc_file_attempt.py) compare
142 tree/RNG/route and visible/original evidence vectors, including quiet/traced
destinations, low ranks, copy/fallback cleanup and later recovery. Full
512-computer/location and 4096-slot cleanup checks retain the same budgets.
Saved recurring default/custom
checks use the existing file-server page, separate-process restarts and catalog-only
selection. The retained-head [trace regression](../../tests/npc_mission_attempt.py)
also verifies that caught record publication follows actual effects, independently
of the custom head-consumption result.

### ALL-file objectives at dial-up locations

A 2026-11-26 Ghidra recheck of the Linux program at revision
`1792877132011:0c9fe5fc:3` follows two independent addresses. Both
Agent::AttemptMission_StealFile (`0x081000e0`) and AttemptMission_DeleteFile
(`0x081009e0`) dial the raw source at Mission+0x184, then resolve its computer
through World::GetVLocation and VLocation::GetComputer. Deletion formats that
computer's DataBank before running consequences. Theft leaves its files in
place. MissionCompleted_StealFile (`0x081226f0`) resolves the same raw source
for AllFilesStolen (`0x08142090`), which writes the owning computer's primary
address to the bulletin. Deletion's consequence (`0x081225f0`) adds no news
during the attempt.

Both consequences retain their existing NPC chance draw. On admission,
Generate_TraceHacker(Mission*, Person*) (`0x08134cc0`) takes the first link
at Mission+0x2e0 and resolves its owning computer before passing it to the
computer overload (`0x081343b0`). The resulting investigation takes that
computer's primary address. The source and the first link can point to
different computers.

The existing connection rule preserves the dialled address. The C++
`missions.npc-attempt` formatting host resolves the source bank and the
`missions.generate` hosts resolve the theft news source and the first-link
investigation computer independently. Runtime v484 records the binding change.
The [NPC attempt contract](../../tests/npc_file_attempt.py) opens theft and
deletion jobs with two different saved modems, checks their route evidence,
news, investigation and file effects, then reopens the committed state.

### Relay selection with repeated computer names

Linux x86 `Agent::EstablishConnection` at `0x080ffab0` calls
`GetRandomComputer(14)` at `0x0815a0d0` for each relay draw. The
name-index walk at `0x08162840` produces one key per occupied tree node.
Insertion at `0x08172aa0` sends equal keys left. The selector looks up
each key through `World::GetComputer` at `0x081706a0`, whose search at
`0x08170220` stops on equality. Eligibility therefore uses the first
matching computer's state for every occurrence, and the accepted route
uses its address. Rechecked in Ghidra revision `1792877132011:0c9fe5fc:3`.

The NPC connection vectors cover both a running first match with offline
duplicates and an offline first match with running duplicates. They
compare the selected route, RNG and both log copies against a separate
name-tree model. These cases use synthetic worlds and static native evidence.

### Trace action during NPC connection

Linux `Agent::EstablishConnection` calls `Connection::Connect` at
`0x08120520` and then `BeginTrace` at `0x0811fe60`. The latter tests
the destination's action at `Computer+0xb0`. The macOS connection at
`0x1000d1b70` also calls its trace start at `0x1000f24f0`, which
tests the action at `+0xc0`. Ghidra revisions
`1792877132011:0c9fe5fc:3` and `1792887617858:aebc3458:3`.

A windowed macOS 1.6.9 probe ran the connection directly on private copies
of the seed-123456 save, using the same Agent, destination and RNG seed.
With action 0, both copies of the target's connection log had suspicion 0
at speeds 0 and 10. With action 1, both copies had suspicion 1 at either
speed. All four cases kept suspicion 0 on the paired disconnect log and
consumed the same four route draws. The NPC returned to its local host.
The speed, action, log flags and returned NPC location survived reopening.
The standalone NPC file vectors exercise the same four combinations.
The bank transfer check also issues an investigation at actions 0 and 1.
`Agent::AttemptMission_TraceUser` at `0x08100200` requires nonzero
suspicion on the target evidence. In the check, the action-0 investigation
consumes its assignment without a catch. Action 1 reaches attribution.

### Low-rank route selection

Linux x86 `Agent::EstablishConnection` at `0x080ffab0` truncates the
signed rank divided by three at `0x080ffad5`–`0x080ffae1`.
`RandomNumber` at `0x08143e80` consumes a draw for a nonpositive
bound and returns bound minus one. At ranks zero through two the
first draw gives −1, so the route has one relay. The second
zero-bound draw gives −1 again. The two list reads at `0x080ffb9e`
and `0x080ffbad` then request indices −1 and zero.

The list getter at `0x08055d00` returns the head for the first
nonpositive index and caches the requested position. If that position
is −1, its next call ignores the cache and reads the head again. Both
the cleanup source and bank therefore use the local host at ranks
zero through two. When the first index is below −1, the next lookup
advances from the cached head and selects the second route entry.
Ghidra disassembly confirms these branches at revision
`1792877132011:0c9fe5fc:3`.

The bundled `world.npc-connection` rule resolves these positions before
calling the existing bounded hosts. The rank-two scheduled deletion
fixture follows the route, file change, head removal and reload.
Independent vectors compare both log copies, including rank-two cleanup on
the local bank, signed inputs and the retained RNG. A missing local bank
still rejects the private attempt. These checks use synthetic worlds and
static native evidence.

## NPC bank-transfer attempts

Read-only rechecks on 2026-11-19 reused the project, exact program, imported hash,
language/compiler/base and revision recorded above. Agent::AttemptMission_ChangeAccount
at `0x081008b0` reads the current head's source bank/account, destination
bank/account and signed amount. It establishes a connection to the source bank,
asserts the source account exists, calls BankAccount::TransferMoney at `0x08108360`,
then calls ConsequenceGenerator::MissionCompleted. It ignores settlement's boolean.
The outer AttemptMission removes the head afterward. No source prefunding or
Player claim/reward call appears in this path.

ConsequenceGenerator::MissionCompleted_ChangeAccount at `0x08122240` draws R(100)
for an NPC before resolving accounts and returns for values at least 30. Otherwise
it resolves both banks/accounts and the source company, then calls the existing
money-transfer investigation factory with the requested amount and actual actor.
It does not test settlement success. Actual Player skips this chance; a matching
human caption does not confer Player identity. The
[account-change recovery](account-change-missions.md#money-transfer-investigation-dependency)
records the factory's numeric/grant/receiver contract. Bank-target type-6 attempts
still use the shared computer-log path, without a new account-log tracing subtype.

The [canonical attempt API](../content/npc.md#npc-file-attempts-and-bounce-evidence)
adds invocation-only transfer and money_completed hosts. Default selected
missions.npc-attempt orders establish, selected bank.transfer and selected
missions.generate money_transferred before head removal. C++ owns typed references,
paired writes, candidate composition and complete-world publication. Lua owns
settlement policy, consequence admission and operation order. Refusal changes no
balances/receipts but still runs the default consequence. Unsupported settlement,
unknown source, capacity failure, cancellation or any later child failure discards
the complete private command. There is no default fallback or Player robbery
admission. Custom attempt rules can omit a phase, inspect settlement's boolean or
retain the head; publication follows effects independently of consumption.

Runtime v257 records the additive hosts. Base remains 0.1.0; the existing v1
attempt export/feature, provider counts and body-55 typed queue storage are
unchanged. Committed diagnostics separate settlement, selected child provider,
investigation and head consumption without account numbers or raw receipts.

[Live default/custom checks](../../tests/npc_transfer_attempt.py) cover transferred,
refused, aliased and current-Player destination settlement, retained heads,
consequences without settlement, custom overdraft and conditional consequence
omission. Failure vectors cover child ordering/provider attribution, late errors,
unsupported outcomes, repeated/module calls, missing source, second-receipt capacity,
cancellation and stale publication. Generated bank-target
investigations reopen with suspicious computer evidence, ordinary connection
evidence or account receipts alone. Each attempt consumes the assignment and
preserves the account state. Only the suspicious connection increases the
breach count. Three recurring uptake/attempt
boundaries compare continuous execution with a separate-process restart for both
default and refused settlement. The account overview displays
the retained balances under SDL dummy rendering. Changed-provider inspection does
not replay transfers or write saves; logging on/off produces equal saved records.
The standalone checks use synthetic saves on macOS.
[Player claims](account-change-missions.md#macos-account-change-claims-after-reload)
have their own original-game replay.

### A saved bank investigation with account receipts and computer evidence

Windowed macOS 1.6.9 replay `route-tgvzop06` opened the completed
[Player Bank Transfer save](account-change-missions.md#macos-account-change-claims-after-reload).
The source account bank held two outgoing receipts, and the computer's
separate log had no suspicious Player connection. The probe staged one
eligible investigator and deferred the inherited events. The type-6 uptake
notification at `0x100144310` took the existing priority offer at its next
admitted dispatch and queued an attempt one game hour after the notification's
deadline. The attempt and investigator assignment survived reopening.

Two private copies started from that assigned save. One retained the account
receipts alone. The other made a Player connection through a relay and
disconnected through the original in-game connection functions. Both copies
reached the same investigator attempt at `0x100140900`, with the type-6 head
dispatched to `0x1000d1250`. Each consumed the assignment. The receipts-only
copy kept both computer breach counters fixed. The copy with the relay
connection cleared the suspicion on both computer log copies and increased
each breach counter by one. Both retained two outgoing Player receipts at the
source bank and reopened with the same counters and empty investigator queue.
The addresses refer to `/macOS/Uplink`, Ghidra revision
`1792887617858:aebc3458:3`.

## NPC shutdown attempts

Read-only rechecks on 2026-11-19 reused the verified project/program/hash and
revision above. Agent::AttemptMission_RemoveComputer at `0x080fffd0` resolves the
current head's raw first completion field at Mission+0x184 as a location/computer,
then calls EstablishConnection with that same address. It calls
Computer::SetIsRunning(false) at `0x08109a50` and the consequence dispatcher before
outer queue-head removal. SetIsRunning writes only Computer+0xb6. It neither
deletes the computer nor formats files, removes accounts or disconnects Player.
ConsequenceGenerator::MissionCompleted at `0x08123d90` dispatches kinds 1, 2, 6
and 7 only. Its kind-8 call returns without RNG, reward, investigation or news.
No target-running eligibility gate appears in this attempt.

The selected missions.npc-attempt default now orders establish() and shutdown().
The scoped C++ operation uses the raw data address rather than the separate generic
target, first link or display text. Lua can omit setup/shutdown or retain the head.
C++ resolves the owning computer, allows one call, stages the flag and
records its previous value. SessionSecurity preserves object addresses when
publishing the running flag and authentication world together.
Existing Player connections remain unchanged; selected later connection admission
sees the new flag. Default authentication rejects it as offline through the existing
Desktop message page. No new consequence policy, provider or catalog is introduced.

Body 56 adds kind 8 to the shared saved mission representation. The 23-byte
location limit is a standalone integrity contract. Native storage uses the
existing fixed completion buffer. Older bodies reject the new kind.
Current source mapping and [storage](../content/sessions.md#saved-shutdown-missions)
keep all owners, raw/display separation and read-only decoding explicit. Runtime
v259 records shutdown's additive host; base stays 0.1.0. Player generation,
admission, Console shutdown and
[paid continuation](ordinary-missions.md#paid-remove-computer-continuation) use
their separate selected rules and checked UI mechanisms. Captured Player
assignments use [selected deferred claims](../content/mail.md#remove-computer-completion-mail).

[Live checks](../../tests/npc_shutdown_attempt.py) compare actual bounce logs/RNG,
changed and already-offline targets, a decoy generic/display target, connected
Player preservation, custom omission, setup omission and retained heads. Complete
world equality, authentication outcomes and stable borrowed owners cover publication
when only running changes. Late/module/repeated/wrong-kind calls, a failing connection child,
cancellation, stale state and dropped candidates retain the original world.
Three recurring uptake/attempt boundaries compare uninterrupted and separate-process
restart for default/custom rules, followed by the existing Desktop connection and
offline-page path. Logging on/off produces equal saved records. Changed-provider
inspection preserves bytes/mtime without executing attempts. Codec checks cover
all mission owners and older-body rejection. These synthetic macOS checks do not
establish native execution, physical input or broader remove-computer gameplay.

### Shutdown objectives at a dial-up location

The 2026-11-26 Ghidra recheck used the Linux program and imported SHA-256
above at revision `1792877132011:0c9fe5fc:3`. The NPC attempt passes the
raw Mission+0x184 value to Agent::EstablishConnection (`0x080ffab0`).
That routine excludes relay addresses by exact comparison, appends the
literal destination and resolves the chosen cleanup location through
World::GetVLocation and VLocation::GetComputer. Connection::Connect
(`0x08120520`) and Connection::Disconnect (`0x0811fff0`) follow the same
lookup for the log banks. The preceding relay records the literal modem
number in data1 and the destination events go to the owning computer.

MissionGenerator::IsMissionComplete_RemoveComputer (`0x08130790`) also
resolves the raw location but compares that raw value to news+0xb0 (data1).
A bulletin naming only the parent address leaves a modem-linked claim pending.
The native generator still draws from mask-4 computers, so the checks exercise
captured obligations. Save layout and default offer generation stay the same.

The [NPC shutdown contract](../../tests/npc_shutdown_attempt.py) opens a
saved modem objective, dispatches it and verifies the relay data, the owning
computer's paired logs and running flag, and the reopened world.
A replacement connection rule selects the modem hop's owning bank for cleanup.
The [mail contract](../../tests/remove_computer_mail.py) covers both a full
literal match and a retry when only the owning address is in data1.
The existing Lua rules handle both paths through the location-aware C++
adapters. Runtime v483 records the extended NPC connection and mail hosts.

## Complete attribution cohort

The primitive lookup deliberately accepts a captured creation-order list. A live
caller cannot reconstruct the native people tree by placing Player first or last
in the current standalone population vector.

| Qualified function | Address | Observed creation |
| --- | --- | --- |
| WorldGenerator::GenerateAll | `0x08162650` | GenerateSpecifics, GeneratePlayer, GenerateRandomWorld, then LoadDynamics. |
| WorldGenerator::GenerateSpecifics | `0x081625e0` | Creates fixed companies/services, with Government, Protovision, OCP, SJGames, Introversion and Uplink in that order, before GeneratePlayer. |
| World::CreatePerson(char*, char*) | `0x08170be0` | Construct a Person, insert it into the people tree under the supplied name, and set both local and remote host to the supplied address. |
| World::CreatePerson(Person*) | `0x081709e0` | Person-pointer insertion used by GeneratePlayer, GeneratePerson and GenerateAgent. |
| WorldGenerator::GenerateIntroversion | `0x0815ae30` | Creates `internal@Introversion Software.net` as a Person and marks it untargetable. |
| WorldGenerator::GenerateOCP | `0x0815b950` | Creates untargetable `internal@OCP.net` at the computer named OCP remote monitoring system. |
| WorldGenerator::GenerateSJGames | `0x0815b650` | Creates `internal@Steve Jackson Games.net` as a Person and marks it untargetable. |
| WorldGenerator::GenerateCompanyUplink | `0x081622c0` | Creates untargetable Person `internal@Uplink.net` at local/remote host `128.185.0.8`. |
| WorldGenerator::GeneratePlayer | `0x08155e70` | Creates Person name PLAYER, keeps the registered handle separate, sets local host `127.0.0.1`, marks it untargetable and inserts it before random-world generation. |
| WorldGenerator::GenerateCompany | `0x0815a770` | After creating the company's computers, resolves GeneratePublicAccessServerName, asserts the computer exists, then creates untargetable internal@company.net at that public server's address. |
| WorldGenerator::GenerateRandomWorld | `0x0815abb0` | Creates 30 ordinary companies, seven banks, 50 people and 30 agents before further warm-up work. |

Untargetability excludes these records from investigator selection; it does not
remove their nodes from attribution's converted people-tree array. The fallback
attribution loop in `0x08100200` compares local hosts without a targetability,
rating, status or Agent-subclass filter. Mailbox people can affect tree shape and
the first matching host. A Player insertion index among ordinary generated people
alone would not capture that complete order.

SessionPopulation owns generated people in creation order. Player and company
mailbox adapters retain separate owners. [Body-32 actor storage](../content/npc.md#canonical-actor-cohort-storage)
now preserves the combined reference order and nullable mailbox local-host/status
facts. It validates complete coverage and raw-name uniqueness without duplicating
Player or ordinary person identities/status. Type-6 validation can resolve a
captured mailbox through a known cohort. This does not infer the order, a mailbox
host from its public server, or a constructor status during pure decoding.

The generic mailbox address is the public server, despite its internal@ name.
GenerateSJGames resolves Steve Jackson Games Server; GenerateIntroversion resolves
Introversion Software. Uplink's literal address corresponds to its internal
services computer, distinct from its public server. The fixed creators assert
their named computer lookup succeeds. These are raw identities, not translated
captions. Person construction supplies status zero; it does not establish the
past status of an older standalone record.

Selected [world.actors preparation](../content/npc.md#selected-actor-preparation)
now owns the covered insertion order, host mapping and explicit missing-status
policy in actor_world.lua. C++ owns immutable identity capture, checked reference
and field writes, coverage and save validation. Opening invokes it after NPC
status preparation. The fixed order includes the [Protovision mailbox](initialized-computers.md#remaining-fixed-site-births)
when full opening builds its company. The recovered order and public-host
choices apply to the supported cohort.
Missing fixed servers/roles retain unknown hosts. Plot-specific companies,
complete retail world generation and warm-up remain outside this bounded mapping.
For legacy worlds, the provider's reconstructed order and zero status are declared
migration policy, not recovered historical facts. Custom replacement may change
that policy through the same public API.

The actor-world check independently compares default order/host outcomes, including
a relocated Uplink role and a named developer host. It also covers a custom order,
host and negative status, 513-entry cohorts, failures/cancellation, immutable input,
save round trips and normal opening without preparation writes. No native game
execution was performed. These checks establish capture and storage. The saved
type-6 publisher now composes canonical ratings, connections and caught effects
through its separately checked transaction.

LogTraceRule's SessionState overload now captures all saved canonical references
in order, resolving name/local host without filtering untargetable mailbox people.
Unknown cohort/hosts or an unresolved suspect reject before VM activation. It
returns private banks/observations and an index into that exact saved order.
It changes no state, queue, reward, event or storage. The underlying primitive
accepts the full 513-actor bound and rejects 514 entries without retiring a healthy
provider. The selected default attribution reconstructs the same insertion tree
by sorting raw names and building the Cartesian tree with creation index as
priority. This changes construction cost, not native traversal or match precedence.
It avoids the 131328 name comparisons of a degenerate 513-entry insertion tree,
which would exceed the existing 65536 host-call budget. No VM limit was raised.

Independent insertion-tree oracles cover sorted/reverse/shuffled 513-entry cohorts,
dense paired logs and ambiguous hosts. Canonical default/custom checks prove
mailbox inclusion, saved-order indices, unchanged input, missing-fact rejection
and the full stored cohort bound. These establish adapter and selected-candidate
scope. The saved type-6 transaction now publishes their accepted results with
caught effects and queue-head removal.

## Passive caught consequences

The [shared caught contract](connection-tracing.md#host-defaults-and-caught-effects)
also applies to passive attribution. Do not treat a passive finding as an
unconditional disconnect. Bit 1 disconnects only when the culprit's connection
currently targets this computer. Bit 2 sends the warning and changes security
codes. Raw action values at least 4 also update criminal history when its record
exists and penalize the culprit's Uplink/Neuromancer scores before the individual
bit branches. Bit 4 creates the Player fine and changes security codes. Bits 8/16 schedule legal work
and do not themselves rotate codes.

The retail public-bank generator uses action 9. For an attributed status-zero
PLAYER, CaughtHacking therefore requests the current gateway's seizure at current
date plus 180 minutes, with a warning two minutes before it. It captures the
gateway ID when constructing the event. [Seizure recovery](gateway-seizure.md)
now establishes the warning, same-ID game-over and changed-ID escape branches.
Pending warning/fatal/escape execution, saved captures and terminal presentation
are now implemented through the linked seizure contract. Saved type-6 admission
composes immediate effects before scheduling those events. Current
active-security support for none/disconnect cannot silently stand in for this path.

SessionGateway now preserves an optional raw instance ID under body 34, independently
of hardware/files and its definition key. Unknown historical identity stays unknown;
pure storage performs no initialization or advance. Pending events preserve the
captured ID and checked effects. Saved type-6 admission uses that identity; live
gateway ID advance remains separate. A definition name alone does not establish
whether the delayed event still targets the same gateway.

Native exhausted/nonzero-status cases and custom alternatives must be checked
separately from caught effects. Unsupported warnings, code rotation, connection
facts or legal work must preserve the whole accepted candidate, including its
evidence and queue. Only after these effects and the canonical cohort are owned
can scheduled attempts and type-7 completion publish their full transactions.

## Rating facts required by caught admission

Read-only follow-up uses the same imported binary with revision
`1792877132011:770c9b27:4`, unsaved false. CaughtHacking (`0x08122ff0`)
computes `company_size / 10 + 1` with signed integer division. Company::SetSize
(`0x08102660`) establishes that the observed field is Company+0x178. For signed
raw action values at least 4, it updates an existing criminal record's
Convictions before applying the negative amount to Uplink and then Neuromancer.
It preserves old conviction text with an additional newline only when the field
exists and contains no case-sensitive None substring; it then appends
Unauthorised systems access and a newline. A missing criminal record skips only the record edit, not ratings.
These immediate effects precede disconnect, warning, fine and legal-event bits.
Bits 8 and 16 are independent: Player bit 8 schedules seizure at +180 minutes
with warning at +178; bit 16 schedules another at +5 with warning at +4. Both
capture the then-current gateway ID. Non-Player branches request arrest or
ShotByFeds instead of using the Player seizure event.

[Legal event recovery](caught-legal-events.md) now establishes captured payloads,
warning-before-event insertion, no-op NPC warnings, status/administrator order
and arrest news/RNG requirements. These remain prerequisites for live admission.

| Qualified function | Address | Rating initialization |
| --- | --- | --- |
| Rating::Rating | `0x08167450`, `0x081674d0` | Clears Uplink rank/raw score, Neuromancer rank/raw score and credit to zero independently. |
| Person::Person | `0x081650b0` | Constructs that Rating as part of the Person. |
| Agent::Agent | `0x08102110`, `0x08102160` | Calls Person construction without changing its ratings. |
| WorldGenerator::GeneratePerson | `0x08156cc0` | Uses Person construction and does not call a rating setter. |
| WorldGenerator::GenerateAgent | `0x08156780` | Uses Agent construction, then applies the drawn Uplink rank through SetUplinkRating. |
| Rating::SetUplinkRating | `0x08166720` | Stores rank and its threshold raw score; raises credit to at least that rank. |
| Rating::SetNeuromancerRating | `0x081666c0` | Stores rank and its threshold raw score. |
| World::CreatePerson | `0x08170be0` | Calls Person construction, inserts the raw name, then sets name/local/remote host. It performs no rating assignment beyond construction. |
| WorldGenerator::GenerateCompany / GenerateCompanyUplink | `0x0815a770`, `0x081622c0` | Creates the company mailbox through World::CreatePerson and marks it untargetable. Uplink uses the literal internal@Uplink.net identity at 128.185.0.8. |
| Person::SetName / Rating::SetOwner | `0x08164d70`, `0x08167330` | Associates the rating with the raw person name; SetOwner copies only its bounded name and terminator. |
| Rating::Save / Load | `0x081668f0`, `0x081669e0` | Persists raw Uplink score, raw Neuromancer score, Uplink rank, Neuromancer rank and credit as five independent four-byte values after the name. Load checks every required read and never recomputes from rank. |

Mailbox creation was followed through the generic company generator and the
special Uplink generator at the same saved revision. Bank and Government company
generators (`0x0815a9a0`, `0x0815adf0`) delegate to generic company creation.
These paths establish the mailbox's constructor facts at birth. They do not
justify filling unknown ratings on a restored mailbox that may have received
later score changes. Selected capture must distinguish the creation boundary
from preparation of an older cohort.

Constructor rank zero and raw Neuromancer score zero are distinct facts even
though the score-based threshold query would classify zero differently. Later
score changes also separate raw values from displayed rank and credit. Deriving
an NPC's current raw scores from its displayed agent rank would therefore lose
native state.

Current standalone Player mail state retains the complete rating observations.
Body 41 now owns five independently nullable signed-int32 rating fields on
population/mailbox people. Agent identity no longer duplicates Uplink rank and
financial-person references no longer duplicate credit. Decoding older bodies
moves only their retained values, preserving all other history as unknown.
Existing generation hosts keep their signatures while storing rank and credit
on the canonical person. Selected construction now supplies the other raw facts.
[The canonical contract](../content/npc.md#canonical-non-player-ratings) defines
shapes, bounds and checks. C++ owns integrity and persistence; pure decoding
runs no game rules or threshold queries.

Selected world.actor-ratings now supplies constructor/setter facts through the
population/factory creation hosts and explicit new-mailbox context. The base
functions share the existing world_mail.lua threshold table without a second C++
rule. C++ stages validated candidates and exposes only captured scalar fields.
Explicit missing-history preparation preserves known facts; the default leaves
unknown old values untouched. The rule has no RNG, resource or UI authority.
Constructor rank zero and raw Neuromancer score zero remain independent before
the first score change. Private caught penalties, criminal edits and rating
notices now compose through selected rules. Complete action bits and legal
scheduling now join that same candidate through the
[saved attempt publisher](../content/npc.md#saved-trace-attempt-execution).
[Player type-7 claims](account-change-missions.md#deferred-player-claims) share
checked rewards and investigation publication. No native gameplay execution was
performed in this recovery.

Read-only follow-up on 2026-11-18 at the same identity/revision also checked
RecordGenerator::GenerateRecord_Criminal (`0x08154470`). It reads the person's
Uplink rank at Person+0x20c without an Agent-type test. Known canonical ordinary
ranks now reach that selected record query; an independent rank-8 ordinary-person
fixture checks the resulting draws and fields. The old unknown-rank record
observation remains a documented compatibility adapter, not a source of captured
rating history. [Constructor and preparation mapping](../content/npc.md#selected-construction-and-missing-rating-history)
records API ownership, extension choices, checks and remaining limits.

### Caught rating notices and recipient queues

Read-only follow-up at the same binary identity and saved revision traced
Rating::ChangeUplinkScore (`0x08166e00`),
Rating::ChangeNeuromancerScore (`0x08166b60`) and Message::Send
(`0x08163620`). The rating setters send their notices to the raw rating owner's
name. Those sends are not restricted to Player. Send stamps the current world
date and resolves the recipient before invoking virtual GiveMessage.

Person::GiveMessage (`0x081645f0`) appends to Person+0xd8. Agent::GiveMessage
(`0x081019e0`) first appends through Person, then imports links and codes.
Player::GiveMessage (`0x081661d0`) additionally copies attached Data into its
DataBank. Person::Update (`0x08163a20`) returns immediately for Player, but
consumes at most the first queued message for every other person. Only a raw
PLAYER sender reaches the mission scan; other notices still occupy and consume
that update's queue head. Person::Save/Load (`0x08163d60`, `0x08163f10`) preserve
that ordered list. [The mail recovery](mission-mail.md#saved-state-and-standalone-mapping)
separately records attached Data's omission from Message saves.

The standalone population/mailbox owners now retain optional incoming queues
alongside canonical ratings under body 42. Older missing queues stay unknown.
SessionMail's pending Player submissions are a different owner and cannot represent a rating notice delivered
to an NPC. Complete caught publication must preserve notice delivery and its
recipient queue position alongside the rating/criminal/event candidate. Dropping
NPC notices or consuming them immediately would change the next Person update.
Person::Person (`0x081650b0`) constructs LList<Message*> at Person+0xd8. New
standalone Person/Agent and new-mailbox construction capture that empty container.
Old missing inbox history remains distinct and selected preparation may explicitly
capture empty history. The default preserves unknown old queues.

SessionMail now stages canonical non-Player notice delivery and selected one-head
consumption. Player submissions retain owned Data/claims in their existing
pending owner. Body 43 captures each submission's preceding notice ID to preserve
one combined recipient order without reconstructing it from dates. This is a
standalone adaptation. Native messages occupy one Person list. Unknown mixed
history still rejects live opening. [Saved ordinary Player replies](../content/mail.md#saved-player-replies)
use the selected recipient rule.

Agent::GiveMessage at 0x081019e0 calls Person::GiveMessage before copying the
message link list and code tree. Agent::GiveLink at 0x08100cf0 prepends an
absent link and reveals its location even when the link already exists.
Agent::GiveCode at 0x08101540 keeps an exact duplicate and replaces an existing
code with the same address and parsed login key. Player::GiveMessage at
0x081661d0 uses the Agent path before its separate Data handling. Read-only
checks used the Linux program at revision 1792877132011:57ded7a6:3.

The [notice delivery contract](../content/npc.md#selected-incoming-notices-and-update-order)
copies grants into the corresponding saved owner at arrival. The
[caught response owner](../content/security.md#caught-warning-and-code-change-candidates)
now composes canonical notice delivery with its other accepted effects.
Campaign scene callbacks [use the same delivery path](../content/sessions.md#opening-campaign-state).
The personal-computer journey checks that a scheduled scene sends separate
Player and Agent notices, persists both grant owners and reveals the Player's
granted link and password in the existing mail and computer UI.
[The incoming-mail contract](../content/npc.md#non-player-incoming-mail-storage)
defines the standalone local IDs, integrity bounds and codec/slot checks.

## Immediate caught candidates

Read-only follow-up at revision `1792877132011:770c9b27:4` rechecked
ConsequenceGenerator::CaughtHacking (`0x08122ff0`), Rating::ChangeUplinkScore
(`0x08166e00`) and Rating::ChangeNeuromancerScore (`0x08166b60`) in the imported
Linux reference identified above. No database mutation or native execution was
performed. The counter/criminal/score order and signed company-size formula are
the prefix before any action-bit branch. Missing criminal records skip only
Convictions. Missing criminal-database authority is a native assertion, not an
empty-record success case.

ChangeUplinkScore ignores delta zero and negative deltas below old rank three.
It wraps the raw addition, floors negative changes at two, selects a threshold
rank, then floors a remaining score below two to score/rank two. Credit rises
only on promotion. The Player-only Skilled information message precedes its
promotion message and requires exactly new rank six, old rank below six and no
connection analyser. Ordinary Person/Agent/mailbox owners receive their own raw
name, while canonical PLAYER uses the registered handle in message text.
ChangeNeuromancerScore wraps and recomputes even for delta zero. Constructor
rank zero/raw zero can therefore emit a notice on its first score update.
Its up/down text uses a 256-byte snprintf buffer with failure on overflow. The
supported 127-byte raw names and default English recipes fit that bound; the
focused check includes the longest name. Custom catalog text retains standalone
message bounds instead of gaining a native buffer-sized host/API.

Selected world.caught-immediate now owns this private prefix in world_security.lua;
its wrapped-counter helper is also used by the existing bounded world.security
caught adapter. Selected world.rating-change uses world_mail.lua's existing
threshold/transition helpers. C++ scopes the canonical source/actor/record,
requires complete rating history and composes ordered notices through the shared
recipe/delivery mechanisms. No default policy is reapplied after replacement.
All edits remain in one private candidate, including a late nested notice error.

The API is a standalone boundary, not a recovered native scripting interface.
The original check covered nonnegative company sizes and security action
0..31. [Monthly growth](../content/world.md#monthly-company-growth) now
supports signed sizes. Existing canonical Convictions bytes retain
the case-sensitive None test and trailing newline without catalog substitution.
No save shape changes. Full connection/warning/fine/code/legal branches and live
caught/NPC/type-7 publication remain separate. [Authoring contract](../content/security.md#immediate-caught-effect-candidates),
[rating operation](../content/npc.md#selected-rating-changes),
[independent default/custom checks](../../tests/caught_immediate.py).

## Direct caught security-code changes

Read-only follow-up on 2026-11-18 reused the pinned Linux identity and revision
above. CaughtHacking at 0x08122ff0 sends the bit-2 warning before calling
Computer::ChangeSecurityCodes at 0x0810ac40. Bit 4 calls it again after the
Player-only fine branch; NPCs also receive that second rotation. Both bits can
therefore rotate the same computer twice. Disconnect precedes these branches and
legal scheduling follows them. No log scan, investigation admission, running-state
check or disabled-system predicate guards these direct calls.

ChangeSecurityCodes uses the already recovered TYPE-2/4 admin and three literal
TYPE-0 database-account choices. It rotates even when every system is enabled.
Other kinds still enable each nonnull system without password draws. It preserves
bypass flags and returns whether the password branch ran. The caller does not
interpret that return in either caught branch. The native enabled-system loop and
password selection match the shared security_reset.lua helper.

SecurityResetRule::changeCodes now activates selected world.security-reset
change_codes in a fresh VM scoped to one writable captured computer. Lua reuses
the existing helper; C++ validates password/system candidates and staged RNG.
No route/log/investigation authority or lost-login result is provided. Existing
role mapping and atomic candidate/failure bounds remain deliberate standalone
contracts. This is a new scripting operation defined from the caught use case,
not a recovered native API. It changes no saved shape and emits no committed
tracing success itself. Saved type-6 attempts now compose warning/fine/code
effects in their checked world publication.
[The contract](../content/security.md#selected-security-reset-candidates) owns the
API; [independent vectors](../../tests/security_reset.py) cover exact passwords,
account/draw order, all-enabled/offline targets, the highest captured index,
custom replacement, missing hosts, scope violations and late failure.
No native executable or physical UI parity was checked.

## Caught warning and code composition

Read-only follow-up on 2026-11-18 reused the pinned Linux identity and revision
above. CaughtHacking at 0x08122ff0 sets the bit-2 Message recipient to the culprit's
raw name and its sender to Computer's raw company. It uses the exact warning
subject/body now held in caught.warning.subject/body, sends the message and then
calls ChangeSecurityCodes. The warning text says the culprit was disconnected;
this branch does not itself perform a disconnect. Bit 1's preceding target check
owns that separate effect. Message::Send at 0x08163620 stamps the current world
date, resolves the recipient Person and invokes virtual GiveMessage. It does not
restrict this warning to Player or consume an NPC inbox head.

The bit-4 branch creates a fine only for raw PLAYER and then calls
ChangeSecurityCodes for every culprit. Combined bits therefore retain warning,
first rotation, Player fine if applicable, and second rotation, before bit-8/16
legal requests. No status filter occurs inside CaughtHacking. Its caller owns
that eligibility decision. PayFine generation uses type 20;
[the fine contract](fines.md) maps storage, private generation/assignment and queued
confirmation, live caught admission, recurring due checks and supported legal
continuation through their selected owners.

Selected world.caught-response now owns warning/fine/code decisions. C++ captures
one actor/computer, formats recipes, composes canonical notice delivery, selected
fine generation/assignment and direct code changes in one private world. It applies
no second native rule after replacement. Staged notices precede the first rotation; a full
or unknown recipient queue fails before password work. A late reset/provider
failure discards the earlier notice and all assignment/ID/record/RNG effects.
Saved type-6 attempts now publish NPC bit-4 rotation and supported Player fine
assignment, with prefix, connection and legal phases. Matching live Player
teardown now publishes with the same accepted world.
[Generated paid account-change UI](account-change-missions.md#generated-paid-ui-continuation)
and [earned fine UI](fines.md#earned-primary-account-payment) cover the supported
Player consequence paths.
[Fine mapping](fines.md#caught-fine-assignment-candidates). Catalog recipes, scoped
immutable inputs and candidate rollback are standalone adaptations.

[The authoring contract](../content/security.md#caught-warning-and-code-change-candidates)
defines this new API independently of the executable. The
[focused check](../../tests/caught_response.py) compares all action masks and
Player/Person/Agent/mailbox delivery, exact warning bytes, independent native
password/RNG oracles, double rotation, retained notices/submission order,
replacements, failure rollback and saved fresh-process continuation. No private
candidate emits a committed tracing record or starts a scheduled investigation.
No native executable, physical input, visual or audio parity was checked.

## Caught disconnect connection facts

Read-only recovery at the same verified Linux binary/revision establishes the
bit-1 branch before warning/code and legal scheduling. The selected private
non-Player stage now composes evidence, remote-host change and Connection reset.
Saved type-6 publication now composes Player monitor/code/UI teardown with the
remaining caught phases. Active tracing uses the same phases without the passive
caller's status admission.

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| Person::GetConnection | `0x08163850` | Returns the embedded Connection at Person+0x104. |
| Connection::GetTarget | `0x0811fac0` | Returns the last route entry when index zero exists, otherwise null. It does not test the trace byte or a connected predicate. |
| Connection::TraceInProgress / Traced | `0x0811fa20`, `0x0811fa50` | Observe Connection+0x58; traced additionally compares the cursor at +0x5c with route size minus one. |
| Connection::Disconnect | `0x0811fff0` | Resolves the target computer, appends disconnect evidence with the previous route source, applies trace-dependent suspicion, then resets remote host/trace state. The Player branch also ends monitors and rotates exposed-route account codes. |
| Connection::Reset | `0x08120a40` | Deletes the route entries, adds the owner's local host and clears trace byte/cursor. |
| Person::SetRemoteHost | `0x08164b50` | Copies the supplied address to Person+0xa8, terminates the 24-byte field and requires its world location. |
| Person::Save | `0x08163d60` | Saves its embedded Connection before Rating, independently of local/remote/phone strings and incoming-message lists. |
| Connection::Save | `0x0811fc00` | Saves the bounded owner name, trace byte, four-byte cursor and ordered route list. |

CaughtHacking tests bit 1, obtains this Connection's target and compares it with
the caught Computer address. A null or different target skips disconnection.
A match calls Disconnect then Reset. Only the Player additionally runs the new
location/disconnected-screen presentation. The comparison is independent of
whether tracing is active. A reset Connection's remaining local-host route is
therefore distinct from an absent route.

Read-only rechecks on 2026-11-19 of CaughtHacking, Disconnect and Reset at the
same revision confirm no connected-state gate. Player Disconnect appends evidence,
calls SecurityMonitor::EndAttack and LanMonitor::EndAttack, then rotates exposed
route accounts. Its signed counter begins at cursor minus floor((route_size-1)/2)
and descends through zero. Each iteration reads route_size-counter-1 and calls
ChangeSecurityCodes only for a captured account. The cursor is cleared after
those rotations; Reset then replaces the route with the local host.

GameSession now supplies a synchronous private Player operation to the selected
caught disconnect host. It records logs, evaluates selected monitor retirement,
rotates exposed-route codes using the retained prepared cursor and resets the
route before warning/fine/legal phases. The existing active disconnect shares
this mechanism. C++ retains current bypass flags when projecting earlier private
system changes. Desktop prepares the disconnected view before publication,
including a matching draft route. View collisions and later rules must retain
the source world, access and trace. Runtime v248 records the expanded operation
and monitor-before-code order; body 54, providers and Lua host signatures do not
change. Lost-login addresses survive in the command and diagnostics. Desktop
now preflights their ordered names and publishes the native lost-login list
with the accepted world. [Presentation evidence](connection-tracing.md#disconnected-lost-login-list)
owns its geometry, independent reveal and acknowledgement lifetime.
[Canonical contract](../content/security.md#caught-warning-and-code-change-candidates).

Disconnect's suspicion path depends on trace active but not yet traced. Its
ordinary target log uses type 3 and the previous route source. Missing target
location/computer hit native assertions. The previous-hop lookup also requires
captured route history; its malformed-route failure path is not established
here. The existing
[connection-log contract](access-log-tracing.md#connection-login-and-disconnect-writes)
owns the detailed paired-evidence scan and selected log/reset mapping.

Standalone NPC links represent Agent's granted-link list at +0x228, as recovered
in [NPC persistence](access-log-tracing.md#npc-persistence). They are not this
Connection's route at Person+0x148. Current population/mailbox local/remote facts,
grants and mission first links cannot reconstruct its current route, trace byte
or cursor. Player has its existing route/security owners. Body 45 now retains
independent canonical non-Player connection facts as described below. General
caught bit-1 composition now has a private selected non-Player disconnect/reset
stage. C++ resolves canonical facts, the selected access-log writer prepares
owner/source evidence first, then C++ sets remote host to local host and replaces
the route with that one local hop, trace byte zero and cursor zero. It does not
infer the old remote host or require it before overwriting it. Body 54 retains
new mailbox remote-host observations and leaves absent older history unknown.
The stage requires a two-hop matching route and known local location; malformed
native previous-hop failures remain outside this supported scope. Saved type-6
publication composes the supported prefix/connection/response/legal path. No
live fact is inferred from an NPC grant or current remote-host string.


### Connection facts at creation

Constructor/setter follow-up at the same revision distinguishes an empty new
Connection from the later Reset operation:

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| Connection::Connection | `0x08120d50` | Constructs an empty route and zero trace byte/cursor. |
| Person::Person / Agent::Agent | `0x081650b0`, `0x08102110` | Person constructs that Connection; Agent adds its independent granted links/codes/missions without resetting it. |
| Person::SetName / Connection::SetOwner | `0x08164d70`, `0x08120b20` | SetName sets Connection and Rating owners. Connection copies a name of at most 63 bytes and changes no route or trace state. |
| Person::SetLocalHost / SetRemoteHost | `0x08164c60`, `0x08164b50` | Copy local/remote hosts of at most 23 bytes and assert location lookup succeeds. Neither resets or populates the route. |
| World::CreatePerson(Person*) | `0x081709e0` | Inserts the supplied person without connection changes. |
| World::CreatePerson(char*, char*) | `0x08170be0` | Constructs a Person and sets name/local/remote host, leaving its route empty. This is the recovered mailbox creation path. |
| WorldGenerator::GeneratePerson | `0x08156cc0` | Sets person/host facts, inserts the person, then explicitly resets its Connection before generating records. The resulting route has its local host. |
| WorldGenerator::GenerateAgent | `0x08156780` | Sets agent/person/host/rating facts and inserts the agent, without that Reset. Its route remains empty. |

Thus these ordinary-person, Agent and mailbox creation paths cannot share an
unconditional local-host route default. Their zero trace/cursor values agree,
but only GeneratePerson explicitly captures the one-entry route. Later explicit
Reset again establishes one local-host entry. None of these birth observations
establish a restored actor's current route. Other special/plot creation paths
remain outside this recovery. Standalone raw person-name storage currently allows
127 bytes. The selected API below keeps the canonical containing actor as owner
instead of copying Connection::SetOwner's separate 63-byte buffer. It grants no
identity mutation and does not truncate existing names.

### Connection restoration and standalone storage

Connection::Load (`0x0811fcf0`) was followed through Person::Load's call at the
same identity/revision. It reads the owner string, one raw trace byte, four-byte
cursor and route list, checks the required reads and returns without resetting,
clamping, selecting hosts or deriving trace state. Its legacy owner-string
encoding branch does not change those observations. Connection::Save
(`0x0811fc00`) writes the same fields. The constructor's Date at Connection+0x60
is absent from this saved payload; no standalone deadline is invented here.

Body 45 now retains these observations through SessionActorConnection on the
canonical population/mailbox owner. Null old history stays unknown, empty stays
empty and repeated hops/raw cursor/trace combinations round-trip literally.
The canonical containing actor replaces the separately copied native owner name;
there is no new 63-byte identity truncation. Route host references and the
256-entry bound are standalone integrity choices. New-actor capture must still
honor the distinct generation paths recovered above; no storage conversion
selects one of them.

Pure codec/slot inspection and resaving execute no rule or connection action.
Normal opening likewise retains raw NPC connections. Follow-up of Person::Update
(`0x08163a20`) shows mail-head processing without connection trace advancement;
Agent::Update (`0x080ff800`) only delegates to Person::Update. Player::Update
(`0x08165760`) separately tests IsConnected, updates monitors and advances its
Connection trace. Person::IsConnected (`0x081639f0`) compares local/remote host
strings, independently of Connection route/trace fields. An NPC trace executor
or opening restriction is therefore not inferred from saved nonzero trace or
cursor values. Caught/disconnect execution must validate its actual captured
inputs when implemented. [Canonical storage contract](../content/npc.md#non-player-connection-storage),
[codec checks](../../tests/session_record.cpp),
[opening preservation](../../tests/actor_ratings.cpp),
[slot/restart checks](../../tests/session_storage.py).


### Selected connection initialization

Read-only follow-up rechecked GeneratePerson (`0x08156cc0`), GenerateAgent
(`0x08156780`) and World::CreatePerson(char*, char*) (`0x08170be0`) at revision
`1792877132011:770c9b27:4`, unsaved false. The distinct Reset/no-Reset paths above
remain the default contract. No database mutation or native gameplay run was
performed.

Selected world.actor-connections now maps those birth facts to create/prepare
in actor_connections.lua. C++ supplies final kind, optional local host and the
captured world-host inventory. Lua chooses raw trace/cursor and ordered hops;
C++ validates numeric/host/list bounds and scopes the output to one canonical
actor. Default Person emits zeroes plus local host; Agent/mailbox emit zeroes
with empty routes. Default missing-history preparation supplies nothing, rather
than inferring a constructor state from a restored actor's identity or hosts.

The API is a standalone authoring boundary. Parent population/factory declarations
first establish final kind, then a single private creation query supplies its
Connection. No host exposes that unfinished field. This avoids querying both
Person and Agent birth policy for one new Agent. The default's final facts and
record/RNG results match the recovered paths; the deferred query itself has no
RNG, record, clock or resource operations. New mailbox context queries after its
selected local host is known. Existing cohorts instead take only explicit
missing-history preparation during opening. Known raw facts skip it entirely.

Body 45 retains the accepted observations without provider state or a copied
owner-name buffer. Parent failure discards the complete candidate, including
already-declared actors/records and RNG. The administrator create_person bridge
also retains the nested ScriptFailure category. Selected replacements are checked
separately from default/native birth assertions. This enables creation and
preparation, not caught disconnect/reset, automatic NPC tracing or legal
scheduling. [Canonical authoring contract](../content/npc.md#selected-connection-creation-and-missing-history),
[focused checks](../../tests/actor_connections.py), [population oracle](../../tests/world_population.cpp),
[factory oracle](../../tests/person_factory.cpp).
