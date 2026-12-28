# Access-log deletion and passive tracing

## Reference and scope

Read-only Ghidra inspection on 2026-11-16/17/19 used /Users/alex/Uplink.gpr,
exact program /Linux/uplink.bin.x86, x86:LE:32:default/gcc, base 0x08048000,
6,710 functions, analyzed true, unsaved false, revision
1792877132011:770c9b27:4. Imported SHA-256 is
ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d.
These are control-flow findings, not native execution or parity results.

Optional computer access-log banks have C++ ownership and standalone persistence.
Selected connection/login/disconnect writes, computer/account Logs and live
Log Deleter are implemented. Company, Uplink and bank administration reach the
shared Logs controller. Saved investigations use checked admission, NPC assignment
and scheduled attempts. [Tracing acceptance](../TRACING_PLAN.md) maps the
implemented scope to its owning contracts and checks.
[Connection tracing](connection-tracing.md) owns the separate active cursor,
deadline and caught contract.

| Qualified native function | Address | Recovered responsibility |
| --- | --- | --- |
| Connection::Connect | 0x08120520 | Append local/relay routing entries and the target connection entry. |
| UserIDScreenInterface::ProceedClick | 0x080b75b0 | Append a successful-login entry before the admin trace trigger. |
| Connection::GetGhost / TraceInProgress / Traced | 0x0811fa80 / 0x0811fa20 / 0x0811fa50 | Previous route host; active flag; active and cursor at final step. |
| Connection::Disconnect | 0x0811fff0 | Append target disconnect evidence and mark matching recent evidence suspicious. |
| LogBank::AddLog / LogModified | 0x0811b7b0 / 0x0811bad0 | Paired visible/original ownership and modified comparison. |
| LogBank::LogBank / Save / Load | 0x0811b230 / 0x0811bbb0 / 0x0811b450 | Construct paired arrays and serialize sparse slots plus modified originals. |
| Computer::Save / Load | 0x0810a340 / 0x0810a570 | Persist the computer-owned bank between its data and record banks. |
| LogBank::TraceLog | 0x0811bd70 | Restore eligible evidence and recursively follow matching routing logs. |
| LogDeleter::SetTarget / Tick | 0x080cf4b0 / 0x080ce350 | Admission, monitor trace trigger, removal and version-specific completion. |
| LogDeleter::CreateInterface / RemoveInterface | 0x080cdca0 / 0x080cda80 | Four controls, initial geometry/text and view-only removal. |
| LogDeleter::BorderDraw / ProgressDraw / CloseClick | 0x080cf1a0 / 0x080cefe0 / 0x080cefa0 | Corner/progress colors, text baseline and task retirement. |
| TaskManager::SetProgramTarget | 0x080dbce0 | Dispatch before clearing selection and recording last target, including refused/ignored tool targets. |
| Agent::AttemptMission_TraceUser / AttemptMission | 0x08100200 / 0x08100b10 | Attempt the queued trace-user mission and consume the attempt. |
| AttemptMissionEvent::Run | 0x08168240 | Resolve the scheduled agent and dispatch its mission attempt. |
| MissionGenerator::Generate_TraceHacker | 0x081343b0 / 0x08134cc0 | Create a trace-user mission from a compromised computer or completed mission. |
| Computer::CheckForSecurityBreaches / NotificationEvent::CheckForSecurityBreaches | 0x0810aec0 / 0x0816cd70 | Advance paired suspicion, generate investigations and recur after 480 minutes. |
| ConsequenceGenerator::ComputerHacked | 0x081228b0 | News/recent-hack effects, trace-action eligibility, NPC chance and pending-board deduplication. |
| NotificationEvent::GiveMissionToNPC / ScheduleStartingEvents | 0x0816bcf0 / 0x0816b5a0 | Select an investigator/mission, schedule the attempt and establish opening event order. |
| WorldGenerator::GetRandomAgent / GenerateAgent | 0x08156aa0 / 0x08156780 | Eligible person selection and native investigator rating generation. |
| Agent::GiveMission | 0x08101cf0 | Append the mission, apply advance payment and grant its links/codes. |
| ConsequenceGenerator::MissionCompleted_TraceUser | 0x08123be0 | Resolve the attributed person and request caught consequences only for status zero. |

## Combined diagnostic journey

[tracing-journey-contract](../../tests/tracing_journey.py) exercises the recovered
Connect/Disconnect, LogDeleter, breach-sweep, NPC dispatch and TraceLog contracts
above through Desktop. Its synthetic initial world has known actors, empty
computer banks, installed software and a controlled seed/schedule. It contains
no prewritten route evidence or queued investigation. Expanded-map callbacks
build a route from Gateway through a public relay and an ordinary relay to the
target. UserID input starts an active trace; manual disconnect must occur before its terminal hop.
The normal writer creates the routing evidence and paired suspicion flags.

The journey revisits the ordinary relay outside the original incident's ten-second
window, opens Administration/Logs and launches Log Deleter through the HUD. It
targets the original physical slot through the reversed visible rows, finishes
the selected work and closes the task. Version 1 retains a deleted marker and its
original. Version 4 removes the slot and shifts the remaining evidence. The
later connection's evidence remains separate from the original incident.

HUD fast-forward drives two actual security-reset boundaries, investigation
admission, NPC assignment and the named attempt. The first sweep advances
suspicion without an offer; the second creates a priority investigation. Default
dispatch transfers that offer to the known eligible investigator and schedules
the attempt. No test operation inserts the resulting mission or invokes a
private lookup in place of these controllers.

The default investigator with rating 9 recovers the version-1 marker and follows
three banks to the Player gateway. The accepted warning's subject and body
must appear in the existing mail view. Version 4 stops at missing routing
evidence and produces no caught warning. A selected custom world.log-trace
provider changes marker recovery to require skill greater than 100. Its version-1
chain therefore stops despite retaining the original, while version 4 remains
missing. This is an explicit custom gameplay difference, not native policy.

The uptake-v1 scenario keeps the default log-trace rule and instead replaces
missions.npc-dispatch. It selects the captured rank-3 person whose status excludes
that person under native selection, assigns the investigation and requests an
attempt one hour after notification. The default eligible investigator's queue
stays empty. The named attempt uses the selected person's rank, cannot recover
the version-1 marker and exhausts without Player attribution. The following
dispatch remains eight hours after notification. This is an explicit custom
eligibility/selection policy; C++ does not reapply native eligibility or choose a
fallback investigator.

The post-assignment reload for this scenario selects a dispatch module that
fails if activated. Known-phase opening and the accepted named attempt still run
without evaluating that producer. The saved queue, investigator and attempt date
remain owned values. Read-only reinspection of WorldGenerator::GetRandomAgent
0x08156aa0, NotificationEvent::GiveMissionToNPC 0x0816bcf0 and
Agent::AttemptMission_TraceUser 0x08100200 retained the reference/revision above.
Native selection checks targetability, positive rating and zero status; recovery
uses the actual selected investigator's rating. The custom departure is confined
to the fixture's public replacement.

Separate processes resume after the first sweep and after assignment. They
compare complete stored-state JSON at admission, assignment, attempt and later
UI boundaries with uninterrupted execution, including RNG, event sequence/order,
credentials, evidence, notices and save generation. The first continuation
performs the same explicit second save as the baseline. The post-assignment
continuation writes no profile files. Later updates must not replay the consumed
attempt. All five scenarios run with tracing disabled and at v3; final stored
state and UI results must match. Diagnostics separately require committed log
deletion, admission, assignment, matched slots, recovery, actual next hops and
origin/missing stop reasons, with no credentials or raw actor payloads.

This local macOS check uses authored resources and existing controllers. It
does not execute the native binary, test physical pointer delivery, establish
retail visual/audio parity or cover remaining administration/account consumers.
Map host selection dispatches registered callbacks because fixture hosts share
coordinates; other actions use synthetic pointer and text events. No gameplay
API, default rule, save format or runtime version changes for this acceptance.

## Stored evidence and route lookup

AddLog with index -1 appends at the sparse array extent. It owns an independent
original copy at the same index. LogModified compares type, suspicious flag,
source, owner and date; it does not compare the three data strings.

## Computer storage

LogBank constructs two owned arrays. Save writes the visible array extent, then
each visible slot or a -1 hole marker. A modified flag follows; true stores its
original separately. Load rebuilds both arrays and copies an unmodified visible
entry into an independent original. It rejects failed reads, extents greater
than 262144 and stored indices greater than 262143. Computer Save/Load explicitly
delegate to their LogBank between DataBank and RecordBank. This establishes the
computer owner independently of BankAccount's separate bank.

The standalone [storage contract](../content/logs.md#computer-access-log-storage)
uses one AccessLogBank value for both owners. Body 25 adds optional SessionComputer
banks without moving financial data or changing its raw-log fields. Earlier
bodies convert to unknown computer banks; no evidence is generated during decode.
The existing 4096-slot/32768-byte-data bounds and explicit visible/original pairs
are standalone integrity choices, not native loader limits. Standalone saves
retain original-only slots and every captured original rather than relying on
native LogModified to decide which originals to write. Retail save import remains
unsupported. Record and slot-storage checks cover unknown/empty banks, sparse
copies, malformed wire, rollback and no-write inspection in a fresh process.

## Connection, login and disconnect writes

Connect resets the active cursor/flag and records the world connection date. It
checks disabled target security and may begin a trace before traversing the
route. The log loop visits route indices in increasing order, skips locations
without computers, and appends local/relay/target evidence to each computer.
SetProperties uses the connection owner, suspicion 0 and the current world date.
GetGhost returns route[size-2], not the gateway independently of bounce order.

ProceedClick rejects unknown name/password records without a log. On success it
sets the remote principal, appends the type-1 log and only then checks the exact
lowercase admin name to request tracing. The native raw data1 format is
User [%s] logged on (level %d). The standalone catalog retains that wording,
with named name/level arguments, independently of developer diagnostics.
BypassClick at 0x080b7420 is a separate debug bypass producer, not evidence that
every grant or high-security child should append this UserID record.

Disconnect computes unfinished = TraceInProgress && !Traced before teardown.
Traced requires the active flag and cursor == route size minus one. It creates a
type-3 record with the previous source, connection owner, current date and flag 0.
For an unfinished trace it scans visible slots backwards, skipping holes. A
populated record whose date plus five minutes is strictly before the disconnect
date stops the search. The first type-2 record with matching owner/source gets
suspicion 1, as does its original when present. The disconnect record remains 0.
If no match survives, the new disconnect record gets 1. Append precedes monitor
shutdown, compromised-code changes and cursor/active-flag reset. The scan is by
physical index, so an old populated entry can stop a search even when earlier
slots have later dates. Equality at five minutes still permits a match.

The same verified Linux program/revision also establishes non-Player log writes.
Connection::Disconnect at 0x0811fff0 reads the embedded owner at +4 for both the
new entry and the matching type-2 search. The PLAYER comparison occurs only after
the append, guarding monitor shutdown and exposed-route code rotation. It does
not gate evidence creation. TraceInProgress at 0x0811fa20 returns the raw +0x58
byte. Traced at 0x0811fa50 tests that byte for nonzero and compares signed +0x5c
with size minus one using equality. A cursor beyond the last hop is not traced.

<a id="npc-disconnect-evidence-age"></a>
A windowed macOS 1.6.9 probe used an unfinished NPC trace and invoked
Disconnect at `0x1000f3430`, Ghidra revision `1792887617858:aebc3458:3`.
It changed the visible connection record's age
to 299, 300 or 301 seconds. Its original copy was 450 seconds old and had
a different source. At 299 and 300 seconds the callback marked both copies
of the connection record. At 301 seconds it marked the disconnect pair.
A fourth case put a 301-second-old visible record in a later slot than a
current matching connection. The older record stopped the search, so the
disconnect pair received the flags.

All four cases retained both dates, the original source, the selected
suspicion flags and the NPC's return to its local host after save and reopen.
The probe staged the records and called the native routine directly.
`session-access-logs-contract` checks both copies with unequal dates and
sources, a physical hole, and the older blocking slot.

The current access-log invocation captures a canonical population/mailbox Connection
without borrowing Player route/connected state. Lua uses connection_owner for
append and matching; C++ resolves immutable actor/history facts and derives the
two trace observations. Tests vary raw trace bytes and signed cursor boundaries,
including an unrelated newer PLAYER record, custom rules, rollback and saved
round trips. The separate selected
[caught connection stage](../content/security.md#caught-warning-and-code-change-candidates)
now composes target matching, evidence and reset in one private candidate. The
[saved trace-attempt publisher](../content/npc.md#saved-trace-attempt-execution)
commits this candidate with caught consequences and queue-head removal.

The [selected standalone API](../content/logs.md#selected-access-log-writes) maps
this policy to world.access-logs in access_logs.lua and checked SessionSecurity
publication. prepare fills unknown canonical banks without inventing activity;
known sparse values survive opening and restore. This event context adds no
wire fields.
Legacy route adapters without canonical computers produce an explicit partial
scope, not a second evidence bank. C++ validates permitted owners/slots and raw
values, formats login metadata through the selected catalog authority and swaps
only accepted banks. Default writes use no RNG. Provider failure after earlier
candidate appends discards the entire action and has no fallback.

### Generated background logs

Read-only follow-up in the pinned `/Linux/uplink.bin.x86` at revision
`1792877132011:57ded7a6:3` checked the two final `SetProperties` arguments.
`WorldGenerator::GenerateCentralMainframe` `0x081587f0` and
`WorldGenerator::GenerateInternalServicesMachine` `0x08159230` draw
`RandomNumber(10)` and append that many records. They pass owner one space and
the integers `(0, 1)` after the date and randomly selected source IP.
`AccessLog::SetProperties` `0x0811aef0` passes the final integer to `SetTYPE`
at `0x0811af3b` and the preceding integer to `SetSuspicious` at `0x0811afc2`.
`LogBank::AddLog` `0x0811b7b0` appends the visible record and copies it to the
matching original slot. The result is type 1, suspicion 0 and data1 `Accessed File`.
`Computer::CheckForSecurityBreaches` `0x0810aec0` skips the zero-suspicion entry.

The default factories in `company_world.lua` use those values through the
existing `log` host, whose standalone argument order is type, then suspicion.
[Mainframe](../../tests/central_mainframe_factory.py) and
[Internal Services](../../tests/internal_services_factory.py) vectors check
both copies and the retained RNG order. The [scheduled breach test](../../tests/trace_breach.py)
also checks the clean record at trace action 9 and the disposition of older
saved records with the reversed fields.

The focused [session check](../../tests/session_access_logs.cpp) independently
asserts route fields/copies, login text, 299/300/301-second bounds, holes and
physical reverse ordering. It covers discarded/stale/failed commands, replacement,
refusal, terminal teardown, custom writers, logging equality and fresh-process
retention. These are local synthetic assertions, not native execution parity.

## Route lookup

Connect writes type 4 at route index zero with source LOCAL, type 5 at relay
indices with the preceding host as source, and type 2 at the final target.
Types 4/5 record the following host in data1. Successful UserID login writes
type 1, using the ghost/source address and PLAYER owner; its data1 describes
the account name and security level. Those record values are gameplay evidence,
not permitted developer-log payloads.

TraceLog takes the next known destination, current log-bank address, incident
date and investigator skill. It scans visible slots in increasing index order.
A type -1 marker can be restored from its original at skill greater than 6.
A modified non-marker can be restored at skill greater than 8. LogModified at
0x0811bad0 compares type, suspicion, source, owner and Date::Equal in that order;
it ignores data1/data2/data3. Restoration copies the entire original, including
data fields, into the visible entry and retains the original. It happens before
the incident-date test, including for records that cannot match this incident.
Original-only holes are skipped. This lookup is not a read-only query.

Candidate dates must be strictly after incident minus ten seconds and strictly
before incident plus ten seconds. A type-4 entry whose data1 matches the known
destination returns the current bank address. A matching type-5 entry can follow
its source computer recursively, passing the current bank as the next known
destination. That branch requires a valid source computer. Current computer
TYPE 8 requires skill greater than 5; owning company TYPE 6 requires skill
greater than 7. Other entries do not supply a route continuation.

After exhausting slots, TraceLog returns the current bank address only for
computer TYPE 16, otherwise null. Disassembly at 0x0811c137..0x0811c149 confirms
this fallback; 0x0811c03f..0x0811c086 confirms the two skill gates and recursion.
Do not collapse these branches into a generic claim that a missing log was
deleted or that every marker stops an investigation. A matching type-5 record
with an unavailable source or a failed skill gate does not stop the scan: later
slots can still match. Once recursion is entered, however, the child result is
returned directly, including null; the parent does not resume its scan. The
incident date and skill are passed unchanged through every recursive call.

The standalone [lookup contract](../content/logs.md#passive-log-lookup) maps
matching/recovery to selected world.log-trace steps over copied banks. C++ follows
explicit continuations and collects actual observations without repeating a
mutating query. Per-bank fresh VMs keep work within the existing host/instruction
budgets; they introduce no delay between hops. Missing canonical metadata or an
uncaptured bank produces a distinct unavailable result. Native recursion proves
no cycle/depth guard: repeated (bank,destination) detection and a 256-step bound
are explicit standalone integrity choices. Earlier recovery remains in a valid
missing-result candidate, but provider failure returns no candidate at all.
Live scheduled publication and breach admission remain separate from this bounded
lookup owner; target scanning and attribution candidates are described below.

## Computer Logs presentation

LogScreen::GetTargetLogBank at 0x0810f690 uses the connected computer's bank for
TARGET 0 and the authenticated financial account's separate bank for TARGET 1.
The common renderer and row format are recovered under
[the statement presentation contract](financial-missions.md#account-statement-binding-and-presentation).
The same pinned program was re-read for LogScreenInterface::Create at 0x080a3a90,
LogDraw at 0x080a3e60, Update at 0x080a38a0 and AccessLog::GetDescription at
0x0811a970. Original copies, owner and suspicion do not choose visible text or
color. A visible type -1 is a deleted marker, not proof that its original is gone.

ScrollBox::SetNumItems at 0x080b9320 updates its count and calls ScrollChange only
when it must clamp the old index to max(0, count-window). With an unclamped index,
LogScreen Update preserves the old physical base offset even after an append.
An equal visible span does not reset the base or scrollbar. These are separate
values; deriving the base from last-index on every refresh changes native rows.
The scrollbar and fifteen row registrations survive updates and scrolling.

Standalone GameSession::remoteComputerLogs returns a copied canonical bank under
selected logs.read permission. The [Lua view](../content/logs.md#remote-computer-logs)
chooses navigation, row layout and scrolling. The shared remote view checks source
lifetime and preflights publication. Its title binds SessionComputer.name
for direct initialized/record-computer entries; company administration uses the
company title recovered below. Native LogScreen stores its own title rather than
deriving it from the bank. Calendar.short and remote.logs.* own the text.
The existing direct Logs entries on test/academic/social/criminal menus open it.
Customer statements share the log adapter under their captured financial reference;
company administration also reaches it. Other administration routes remain separate.

The view preserves visible slots and raw data1/data2 formatting, including signed
and non-normalized amount text. It never displays originals, actor, suspicion or
data3. Malformed compound transfer fields use native Invalid TransferTO/FROM
labels; parsing is bounded to native destination/account buffer capacities.
Other types missing required data1 show the explicit standalone Invalid log
label instead of reproducing a native assertion. No historical value is repaired.

LogClick at 0x080a4240 checks a running Proxy before passing the physical index
to TaskManager, including blank rows and no selected tool. TaskManager dispatches
before consuming selection and recording the last target, even if the selected
tool ignores/refuses that target. Standalone SessionLogTarget checks the captured
read authority and selected Proxy permission in this order. Statement targets
retain their exact authenticated bank/account reference, including the Player's
current account.

The pinned Linux program was re-read at revision 1792877132011:770c9b27:4.
LogScreen::GetTargetLogBank at 0x0810f690 resolves TARGET 1 through the remote
login record's exact Account Number and BankComputer's account tree, then returns
that account's embedded log bank at +0xd4. It has no Player-account exclusion.
LogDeleter::SetTarget at 0x080cf4b0 accepts OID_LOG_BANK 0x18 without consulting
its owner. It rejects busy work; versions other than 4 reject absent visible
entries, while version 4 requires a visible entry on both sides of a hole.
Accepted work sets required 60/completed 0, starts the 1000-ms movement and asks
the connected computer's Monitor to begin the Player trace. Missing native
computer/login/account pointers assert; standalone captured authority and source
validation reject instead.

Standalone current-account editing uses the shared [log targeting rule](../content/logs.md#live-log-tools),
SessionLogTarget and the selected tasks.log-deleter work provider. The mixed
bank adapter preserves untouched catalog recipes and materializes a copied
visible description as English raw data1. This is a representation adaptation;
native entries already own raw data. Versions 1..3 retain the original receipt;
version 4's incremental shifts move both copies. Local task checks cover these
originals through the selected robbery query, unchanged money/other owners,
failed/stale presentation, custom copy/data/shift edits and fresh-process saves.
The [customer Desktop scenario](../../tests/financial_customer.py) also covers HUD
launch, the current statement physical slot, refreshed catalog rows and native
right-click drop/Close without losing customer authority.
These synthetic checks do not establish visual or audible native parity.

## Company administration

WorldGenerator::GenerateInternalServicesMachine at 0x08159230 was re-read in the
pinned program on 2026-11-17. Main MenuScreen 1 enters Admin/page 7 at security 1.
Page 7 uses the company title and Admin menu subtitle. Its ordered rows are
View logs/page 3, Security/page 5 and Console/page 8 at security 1, then Exit/page
1 at security 10. The logs screen has TARGET 0, the company title, Access Logs
subtitle and next page 7. No extra password challenge or grant is created by
these transitions. MenuScreenInterface::Create 0x080a4830 and
ClickMenuScreenOption 0x080a5060 supply the existing shared geometry, permission
dimming and icon/text dispatch; four rows arrive at 250 ms intervals.

The [company menu contract](../content/authentication.md#ordinary-target-interface)
maps these pages to the current standalone routes. The
[Lua journeys](../../tests/lua/scenarios/company_menu.lua) check the row
timing, grant lifetime and return path on synthetic computers. The
[log deletion check](../../tests/ordinary_target.cpp) also compares the
physical records and storage. These checks do not execute the native game.

## Uplink administration

WorldGenerator::GenerateUplinkInternalServicesSystem at 0x0815f5e0 creates the
UserID page 0 with difficulty 300 and next page 1. Main menu 1's Admin row requires
security 1 and opens cypher 13. That page has difficulty 300 and next page 2.
Administrator menu 2 uses title Uplink and subtitle Administrator services. Its
ordered rows are Access fileserver/14, Access security/9, Access logs/10 at
security 1, followed by Main Menu/1 at security 10. Logs 10 returns to menu 2.
The lowercase admin record has security 1; the registered member has security 5.
The [English inventory](../../tests/fixtures/login-strings.json) records the native literal addresses,
including Main Menu as the suffix at 0x081a4b84 of Internal Services Main Menu.

CypherScreenInterface::Create at 0x08096b40 creates title 80,60,350,25, subtitle
80,80,350,20, grid 50,130,380,250 and Proceed 350,380,80,15. It uses the existing
proceed bitmaps and creates no Back/Close control. ProceedClick at 0x08096ed0
requires NumUnlocked == 0, calls SetSecurity(Admin,1), then runs the next screen.
It adds no UserID login event or high-security parent score. BypassClick at
0x08097000 is a distinct unconditional cheat path, not a new supported action.
Remove at 0x08096ae0 retires these controls. MenuScreenInterface::ClickMenuScreenOption
at 0x080a5060 runs the encoded page/address without another grant; Create at
0x080a4830 owns the existing 250 ms row timing and permission dimming.

HighSecurityPage reuses the grid mechanism as AdministrationCypher. The
[Lua form](../content/software.md#cypher-view) places the controls. C++ checks
and publishes the scoped proof. Lua world.authentication retains cypher outcomes
and adds Uplink files.list/logs.read thresholds 1. The selected
initialized-computers-v2 administration_cypher export supplies missing canonical
difficulty, default 300, without domain hosts, RNG, account regeneration or saved
schema changes. This is explicit standalone legacy preparation. Known facts skip
it. Failed navigation retains the preceding page/grant; equal-principal
reauthentication, route changes, changed cells or retired controls invalidate
pending proofs. Synthetic macOS checks exercise default live Decypher, custom
outcomes, permission denial, preflight failures and Logs returns. They do not
establish native execution or visual/input parity.

InterNIC's distinct GenerateInterNIC at 0x0815cb20 uses PasswordScreen 3 before
admin menu 4/Logs 5. The bank's PasswordScreen remains separately recovered in
[initialized entry](initialized-computers.md#remaining-public-service-entry).
Neither uses the Uplink cypher grant; their playable administration routes remain
unsupported.

## Log Deleter work

SetTarget at 0x080cf4b0 rejects a busy task or a non-LogBank object. Versions other than 4
require a populated slot. Version 4 can accept a hole only when populated slots
exist before and after it. Accepted targeting sets work to 60, moves the tool
over 1000 ms and requests BeginTrace if the current computer has a running
monitor. Rejection occurs before that trace trigger.

Tick at 0x080ce350 first calls IsInterfaceVisible at 0x080cd7d0, which tests only
whether the tool's border registration exists. MoveTo at 0x080cf6e0 schedules
four control movements for the requested duration; Tick does not wait for them.
The 1000 ms movement is presentation, not an additional deletion-work deadline.
For each CPU work unit Tick processes exactly one of these states:

| State | Work and transition |
| --- | --- |
| 0, target | A present target selects state 1. A hole selects state 2 and sets the shift cursor to the selected physical slot and shift counter to zero. This consumes one unit without removing evidence. |
| 1, removal | A lost visible slot selects state 3 and returns immediately. Otherwise disconnection removes the task. Each unit increments completed work; reaching required work performs the version-specific edit below. |
| 2, shifting | Disconnection removes the task. Increment the shift counter; only counter greater than 20 performs one cursor step and resets the counter. If cursor is before the final extent slot, move the next visible entry and its original into the current hole when present, then advance cursor even when the next slot is a hole. At the final slot, shrink visible extent by one and set original extent to the new visible extent, then select state 3. |
| 3, finished | Clear the source and selected slot, required/completed counters and state, publish Finished and reselect the tool when it remains the last target program. Shift cursor/counter are not reset by this branch. |

More allocated units can process later states in the same Tick. Admission sets
required work to 60; selecting removal costs a separate unit. Each shift step,
including final truncation, costs 21 units. Hidden controls pause both removal
and shifting. The task reset helper at 0x080ce0b0 only reselects the tool if it is
still the last target program; it does not override a later selected tool.
Read-only reinspection of both reset helpers and Tick callers at revision
`1792877132011:0c9fe5fc:47` confirmed that the failed last-target check returns
before any animation removals or call to SetTargetProgram. The
[shared pack rule](../content/logs.md#live-log-tools) selects when to request
pickup; the task registry checks eligibility at publication.

Version 1 replaces only the visible entry with type -1, source Unknown, owner one
space, suspicion 0, the original visible date and three null data fields. Version
2 uses the same values except source is one space. Version 3 first removes the
selected visible entry, then scans increasing physical slots for the first
remaining visible source different from 127.0.0.1. It copies that entry's type,
source, owner and all three independently owned data fields, restores the selected
entry's date and clears suspicion. If none qualifies, it draws one random world
location and creates type 1, owner one space, suspicion 0 and data1 Accessed File.
AccessLog::SetProperties at 0x0811b000 confirms the three data-field copies.
These paths retain the selected original without changing its date or suspicion.

Version 4 first clears only the selected visible entry, retaining its original
until a later shift overwrites that slot or final truncation removes it. A next
slot containing only an original is not shifted. Each step is a separate world
change; disconnection after visible removal can leave recoverable evidence.
A successful visible deletion and elimination of recoverable evidence are
therefore different outcomes.

WorldGenerator::GetRandomLocation at 0x08154e50 draws one index from the
root/left/right traversal of the location tree. ConvertIndexToDArray and its
recursive helper at 0x08162a60/0x081629e0 establish that traversal. The standalone
default reconstructs it from retained host insertion order using byte comparison,
with sorted keys and insertion indices preserving the same tree at the world
host limit. LogDeleter::Tick calls the location selector at `0x080cec8d`.
The selector scales the location bound at `0x08154e8f`. The default applies
that conversion to the existing session RNG. Unknown native
versions warn and remain in removal; the standalone default explicitly rejects
unsupported versions at admission instead of reproducing that stalled task.

CreateInterface uses title (265,450,20,15), border (285,450,120,15), progress
(285,450,120,13) and close (405,450,13,13). MoveTo insets progress/close by one
pixel vertically. The icon is software/log.tif; the title tooltip is Log Deleter
v%1.1f. Initial caption is Select target log; work uses Removing log...,
Shifting logs (0%), Shifting logs...(%d%%) and Finished. RemoveInterface removes the controls without removing the task;
CloseClick removes the task. Native visibility therefore pauses hidden work.
ProgressDraw uses width/100 for color, doubles it on hover, alpha 0.6, and places
text at x+5 and y+3+height/2. Border corners alternate low/high starting low at
top-left, alpha 0.85. FileCopier::BorderDraw 0x080c18d0,
FileDeleter::BorderDraw 0x080c33b0, Decrypter::BorderDraw 0x080bb570 and
Decypher::BorderDraw 0x080bcb70 confirm the same palette/orientation. The shared
FileToolWindow texture arguments now match that orientation.

The selected [rule/task contract](../content/logs.md#log-deleter-rule) maps this
work to tasks.log-deleter, private C++ bank/RNG candidates and checked live
publication. Both default and replacements use ContentSet::activate. C++ owns
typed source binding, controls and catalog text. Semantic work samples are a
standalone mechanism to retain intermediate presentation when batched work also
resets in one invocation; they add no Lua UX instructions. Diagnostics report
accepted edits separately from selected outcomes and retained originals.
No success diagnostic follows from preparing a candidate. The [Lua cases](../../tests/lua/game/software/log_deleter_test.lua)
check admission, work state and ordered edits against the per-unit oracle.
The [native adapter cases](../../tests/log_deleter.py) check copied-bank and RNG
integrity, maximum-capacity work and rejection. Live checks exercise task
publication, failure rollback, logging equality, fresh-process restore and
Desktop controls.

## Log Undeleter work

Recovered from the Linux x86 reference identified above, project
`/Users/alex/Uplink.gpr`, program `/Linux/uplink.bin.x86`, revision
`1792877132011:770c9b27:4`. The findings below use decompiled control flow and
field-copy calls, without database mutations or a retail execution comparison.

| Qualified function | Address | Contract |
| --- | --- | --- |
| LogUnDeleter::LogUnDeleter | 0x080d5230 | Source null, slot -1, phase 0, required/completed zero. |
| LogUnDeleter::SetTarget | 0x080d4d50 | Phase 0 only; object ID 0x18 and ValidIndex in both visible and original arrays. Captures bank/slot, required 60 and completed zero. Version is not consulted. |
| LogUnDeleter::Tick | 0x080d44b0 | Visible-interface gate and per-CPU-unit state machine below. No RNG. |
| AccessLog::SetProperties(AccessLog*) | 0x0811b000 | Requires a nonnull original; copies date, source, owner, type, suspicion and each nullable Data1/2/3 value. Original is retained. |
| LogUnDeleter_ReSetTargetProgram | 0x080d4210 | Only when this task remains the last target program, removes its four caption/movement animations and requests target pickup. |

Accepted targeting requires the target row button and moves the tool there over
1000 ms. If the displayed computer has a running Monitor it begins active tracing
after acceptance. UI movement, captions and target selection belong to C++.
Tick first checks interface visibility and processes each positive CPU unit:

| Phase | Native action |
| --- | --- |
| 0 | With no source, request target pickup; otherwise select phase 1 and publish Recovering log..., consuming one unit without incrementing completed work. |
| 1 | Check both indices. Disconnection removes the task before increment/copy. Otherwise increment completed, set progress width to the truncated x87 completed / required * 120, and at required work copy the original into the visible log, select phase 2, publish Finished and request pickup. |
| 2 | Clear source, slot, required/completed; select phase 0, publish Finished and request pickup. |

Additional CPU units can complete recovery and reset within one Tick. Hidden
interfaces pause work. Both entries must exist even when the visible entry has
been modified into a deletion marker; an original-only hole cannot be targeted.
Copying preserves null versus allocated-empty data strings and does not edit any
other pair. If either index disappears during phase 1, native sets phase 2 but
continues into increment and possible invalid access. The standalone default
instead returns lost-slot without copying. This is an explicit safe adaptation,
not a claim to emulate the unsafe dereference.

This is a mixed contract. The selected tasks.log-undeleter rule owns eligibility,
work and recovery decisions; C++ owns immutable capture, bounded state, exact
original copying, and live authority/publication. Original text is never
exposed to the provider. The [host contract](../content/logs.md#selected-log-undeleter)
returns private candidates which the C++ task publishes under current authority.
[Lua cases](../../tests/lua/game/software/log_undeleter_test.lua) check admission,
work boundaries, batched and single-unit progression, sample order and disconnection
against the independent per-unit oracle. [Native adapter checks](../../tests/log_undeleter.py)
cover exact copies, bounds, selected replacements, VM lifetime and atomic failure. The live task also covers computer/NPC-account and mixed current-account
restoration, Proxy/Monitor ordering, hidden pause, stale/failed publication,
disconnection, later selection, original-source retention and fresh-process
persistence. Synthetic Desktop checks cover default/custom work, fallback
captions, burst allocations, denied access, failed caption rollback and Close.
The [generated trace journey](account-change-missions.md#generated-trace-user-ui-continuation)
now composes four rendered relay hops, installed IP Lookup discovery of hidden
addresses outside saved Links, and selected recovery through saved rewards and
recurrence. Retail/physical walkthroughs and arbitrary-network investigation
remain open.

The recovery view uses the same C++ FileToolWindow mechanism as deletion:

| Qualified function | Address | Recovered view contract |
| --- | --- | --- |
| LogUnDeleter::IsInterfaceVisible | 0x080d3930 | Visibility means the logundeleter_border registration exists. |
| LogUnDeleter::CreateInterface / RemoveInterface | 0x080d3e00 / 0x080d3be0 | Create/remove the four controls; removing the view retains the task. |
| LogUnDeleter::MoveTo | 0x080d4ed0 | Move title to x/y, border to x+20/y, progress to x+20/y+1 and close to x+140/y+1; bring all four forward. Movement does not gate work. |
| LogUnDeleter::BorderClick / CloseClick | 0x080d47e0 / 0x080d4840 | Select the task for pointer targeting / remove the task. |
| LogUnDeleter::ProgressDraw / BorderDraw | 0x080d4880 / 0x080d4a40 | Shared deletion palette, hover/pressed colors, alpha and text baseline. |

Initial title/border/progress/close rectangles are 265/285/285/405 at y=450,
widths 20/120/120/13 and heights 15/15/13/13. The icon is software/log.tif.
CreateInterface uses Log Deleter v%1.1f as the title tooltip even for this tool;
the standalone preserves that native wording. Other text is Select target log,
Shows the progress of the log undelete, Close the LogUnDeleter, Recovering log...
and Finished, owned by log-undeleter.ui.* catalog IDs.

Tick assembly at 0x080d4618..0x080d4645 loads signed counters through FILD,
divides in x87 precision, multiplies by the float 120 constant, changes the
control word to truncation, writes progress width through FISTP, then restores
the original control word. The shared C++ progress helper preserves that
calculation. The decompiler's ROUND spelling does not establish nearest rounding.
Reinspection of the deletion and recovery Tick routines at revision
`1792877132011:0c9fe5fc:47` confirmed that work writes the width and the terminal
reset keeps it. The [pack views](../content/logs.md#log-tool-views) decide when
to display a work sample. C++ applies the native width conversion.

## Log Modifier commit

Read-only Ghidra inspection of the pinned Linux x86 program at revision
`1792877132011:57ded7a6:3` established the existing-row path.

| Qualified function | Address | Recovered contract |
| --- | --- | --- |
| TaskManager::RunSoftware | 0x080dbd50 | The installed Log_Modifier title selects the LogModifier task. |
| LogScreenInterface::LogClick / TaskManager::SetProgramTarget | 0x080a4240 / 0x080dbce0 | The Logs page resolves the reverse physical slot and checks Proxy before dispatch. The task manager calls SetTarget and consumes selection. Neither caller starts Monitor. |
| LogModifier::SetTarget | 0x080d32d0 | Accepts object type 0x18 while phase differs from 3. Requires a valid visible index before capturing the bank and physical slot. A second check on the same array and index selects the expanded editor. Movement to the target row takes 1000 ms. |
| LogModifier::CreateExpandedInterface | 0x080d2830 | When creating the editor, reads type, From and nullable Data1 from the visible row and selects phase 2. |
| LogModifier::NextTypeClick / ChangeLogType | 0x080d3460 / 0x080d2690 | Names the selected type and cycles through -1..7. The Data1 label conveys a destination for types 4 and 5. |
| LogModifier::CommitClick | 0x080d3500 | Disables the fields and type cycling, selects phase 3, sets required work to 50 and clears completed work. Does not inspect the software version. |
| LogModifier::Tick | 0x080d10d0 | Hidden interfaces pause. Each positive phase-3 CPU unit checks the visible index and Player connection before incrementing. A missing slot selects phase 4. A disconnect removes the task. At 50, reads the fields and writes the paired edit below. The next visible phase-4 tick removes the task. |
| StripCarriageReturns / AccessLog::SetProperties(AccessLog*) | 0x08050820 / 0x0811b000 | The former keeps bytes up to the first LF. The latter copies the whole record, including nullable data. |

The write changes type, From (at most 23 bytes) and Data1 in the visible row.
Date, owner, suspicion, Data2 and Data3 come from that row. Data1 is allocated
even when the field is empty. Tick copies the full resulting row over the
original or allocates an original at the physical slot when it is missing.
This explains why a high-skill investigation does not undo a committed
non-marker edit using the modified comparison, and why Log Undeleter recovers
the edited record. Both mechanisms still use their ordinary rules.

The phase-5 path would create a paired placeholder after 50 units. The first
`ValidIndex` gate at `0x080d3320..0x080d3327` already rejects a stable blank
slot. The version-2 branch requires that the same slot become invalid by the
second call at `0x080d333c`; there is no intervening mutation in SetTarget.
Blank creation therefore has no demonstrated reachable target in this build.
Reinspection at revision `1792877132011:0c9fe5fc:47` confirmed the object-type
and working-phase guards before the first index check, and editor creation
after the second. The [pack rule](../content/logs.md#selected-log-modifier)
owns admission in the standalone task. The standalone also blocks capturing
another row while the finished task awaits retirement.

The [selected commit contract](../content/logs.md#selected-log-modifier)
uses the existing paired-bank invariant and retains a complete UTF-8 prefix at
storage bounds. The Desktop closes the form when Commit is admitted and retains
the work indicator. The live task requires the captured access epoch and a
matching row throughout work to avoid editing a different row after compaction
or reconnecting. The native path checks the index and Player connection.
Reinspection at revision `1792877132011:0c9fe5fc:47` confirmed that the visible
phase-4 branch removes the expanded interface and retires the task on a later
Tick. The [default pack rule](../content/logs.md#selected-log-modifier) requests
that retirement.
The existing world/page publication guard covers both copies of the edit.
The [pack view](../content/logs.md#log-modifier-view) declares the editor's type
cycle. Read-only reinspection of NextTypeClick at revision
`1792877132011:0c9fe5fc:47` confirmed the native increment and wrap after 7.
The [Lua rule cases](../../tests/lua/game/software/log_modifier_test.lua) check
the commit cost, work guards and CPU boundaries. The
[native adapter contract](../../tests/log_modifier.cpp) checks the exact paired
edit, UTF-8 storage limits, recovery, lookup and account statements.
Earned framing claims are still open.

## Investigation admission

The following admission, dispatch and attribution findings were recovered on
2026-11-17 from the same pinned program. They describe native behavior; the
standalone implements private route-lookup/target-attempt candidates and live
breach-driven admission. NPC selection and scheduled attempts remain separate.

NotificationEvent::CheckForSecurityBreaches visits the computer tree's converted
array in its existing traversal order. It calls each computer's breach check,
then schedules type 3 at the prior event date plus 480 minutes. The existing
standalone security-reset event represents this notification. Investigation
admission must extend that sweep rather than introduce a second breach clock.

On a running computer, CheckForSecurityBreaches scans visible physical slots in
increasing order, without recovering originals. Suspicion exactly 1 advances to
2 in both visible and original entries, when the original exists. This also
requests security-code changes after the scan. There is one exemption: owner
PLAYER with a held player mission of type 6 whose second completion field equals
this computer's address clears only the visible suspicion to 0 and skips that
slot. It does not clear the original or request a reset for this entry.

Suspicion exactly 2 calls ComputerHacked, then becomes 3 in both copies. A slot
advanced from 1 to 2 is not processed as 2 in the same sweep. Other suspicion
values are untouched. Existing disabled-security, deleted-files and offline
recovery branches are separate causes/effects of this same breach check; log
admission cannot replace them or infer that every sweep must change credentials.

ComputerHacked first increments recent-hack counters and emits hacked-computer
news, before testing eligibility. Computer::SetTraceAction at 0x081099f0 proves
the compared field is traceAction at Computer+0xb0. Values less than 8 return;
this admission comparison is numeric, unlike CaughtHacking's action-bit effects.
Actor lookup occurs only after that numeric gate. `World::GetPerson` `0x08170870`
checks the Player handle and the person-name tree. A null result branches to
the `hacker` assertion at `0x08122b03`, before the Player/NPC split or RNG.
Player incidents consume no chance draw. Other people use scaled RandomNumber(100)
at `0x0812294d` and proceed at values 0 through 29. Stock background logs have suspicion 0
and never reach this lookup through an ordinary sweep.

For saved compatibility, default `missions.generate` returns `declined` for a
suspicion-2 incident whose owner is a single space and resolves to no actor.
It skips reporting and RNG. The scheduled sweep applies its usual paired
2-to-3 transition and retains the original type and owner. The codec preserves
raw history, and an unresolved named actor still fails the whole candidate.
This is standalone handling for the previous default birth fields.

The function then scans Uplink's pending board for type 6 with the same hacker
name and first link equal to this computer address. Any such pending mission
suppresses generation. Although it constructs a date twelve hours before now,
the duplicate loop contains no date comparison. This is not evidence for a
twelve-hour deduplication window or a check against already assigned missions.

Completed file missions provide another admission path. The steal/destroy
consequence functions at 0x081226f0/0x081225f0 require the second completion field
ALL; read_memory at 0x081b7f24 confirms bytes 41 4c 4c 00. Player completion
generates a trace mission directly. Other people use the same scaled 0..29 chance
at `0x08122661` for deletion and `0x081227c5` for theft.
These callers do not apply ComputerHacked's traceAction gate or pending-board
duplicate scan. Generate_TraceHacker(Mission*,Person*) resolves the completed
mission's first link and delegates to the computer/person overload. Steal's
all-files news is a separate preceding consequence.

Generate_TraceHacker draws native normal difficulty with arguments (7,2), clamps
it to at least 7, derives payment from another normal draw with mean
difficulty*1800 and spread 30% of that mean, and truncates payment to hundreds.
The below-7 branch uses the same payment arguments (12600,3780) before clamping.
It draws RandomNumber(3) for the acceptance-rating increment. Minimum rating is
min(difficulty,10); acceptance rating is min(difficulty+increment,10).
The resulting type-6 mission captures the hacker, compromised computer, employer,
contact, payment, ratings and first link. Computer TYPE 2 also receives a generated
temporary security-3 account/code; this credential work precedes mission creation.
Display strings and credentials are not tracing diagnostic payloads.
Player targets set NPC priority. CompanyUplink::CreateMission at 0x08103920
supplies the current date when unset and inserts newest first, retaining equal-date
order. These effects must share the invoking world candidate and RNG.

Disassembly at 0x081343e6..0x08134408 proves truncation of the extended difficulty
result toward zero. The payment path similarly truncates the extended result at
0x0813444c..0x0813446e without a final binary32 store. For difficulty at least 7,
the spread is binary32(mean × binary64(0.3)), through FMUL/FSTP at
0x08134425..0x08134432. Maximum Contact payment truncates the integer payment
multiplied by binary64(1.1) at 0x081348ec..0x08134921. These stores and casts are
independent of the financial factory's otherwise similar parameters.

For TYPE 2, the call at 0x081344c5 enters NameGenerator::GeneratePassword
0x0813fd80. It draws one word from the [allocated 100-slot blocks](password-administration.md#internic-entry),
retrying any vacant slot. Four RandomNumber(26) calls follow. The sequence through
0x08134529 constructs temp plus the fourth, third, second and first letters.
Name, Password and Security 3 enter the record bank before mission creation. The mission receives
the generated UserID code. Its contact is internal@ plus the computer's company
plus .net, rather than an independently supplied company mailbox. Mission::Mission
0x08105ae0 initializes priority false and an empty code tree; only PLAYER trace
targets set priority. The standalone's omitted saved codes/priority use those defaults.

<a id="scaled-trace-factory-draws"></a>
Linux x86 revision `1792877132011:0c9fe5fc:4` confirms that the acceptance
increment and all four letters at `0x081343b0` use the bounded scaler
`0x08143e80`. `GeneratePassword` at `0x0813fd80` also uses it for each
slot selection, including retries from vacant slots. The bundled trace
factory uses the [Linux conversion](session-start-date.md#bounded-draw-arithmetic-across-builds)
on the portable stream. The trace admission vectors check the rank,
rejected slots, record fields, link code and final RNG state. The LAN
catch uses the same factory before queuing the investigator's attempt.

Computer::AddToRecentHacks 0x08109a70 uses two 32-bit ADD instructions at
0x08109a79/0x08109a7c. The standalone retains their wrapping values, including
negative int32 results, rather than rejecting an otherwise valid admitted world.

BBSScreenInterface::AcceptClick 0x0808b7f0 and ContactClick 0x0808b580 compare the
type-6 captured hacker at Mission+0x184 with PLAYER. This is not the contact
address. Accept checks its -1 Contact requirement first, then this exclusion,
then rank. Direct CompanyUplink::GetMission 0x08103340 and board Draw
0x0808bbc0 provide no priority filter or separate private investigation list.

The [pack contract](../content/fines-and-investigations.md#breach-investigation-admission) defines
selected generation/reset APIs. C++ publishes paired banks, reset prefixes,
temporary records, pending jobs, counters and RNG in one checked world transaction.
Unknown legacy banks skip evidence scanning with an explicit unavailable observation.
Empty/NUL pools, duplicate temporary names, capacity and invalid output fail without
publication; they do not reroll or synthesize success. Selected hacked-computer
news now shares that transaction, as described below. ALL deletion uses the
[separate completion caller](file-deleter.md#all-deletion-completion).
[NPC queues/attempts](../content/npc.md#saved-trace-attempt-execution),
[ALL theft consequences](all-file-theft.md) and supported
[legal consequences](caught-legal-events.md) now share checked publication.
The Player can [accept non-self type-6 offers](../content/missions.md#automatic-admission)
and [submit a completion claim](../content/mail.md#trace-user-completion-mail).
Self-target offers retain the native denial. Private lookup candidates remain uncommitted.

## Hacked-computer news

Read-only recovery on 2026-11-18 used the same pinned Linux program. The caller at
0x081228b0 increments recent hacks before NewsGenerator::ComputerHacked at
0x08142770, which finishes before the numeric trace-action gate or actor lookup.
Computer::NumRecentHacks at 0x08109a90 reads the recent counter at Computer+4.
No separate news chance draw occurs.

News compares exact names in order: International Social Security Database,
International Academic Database, Global Criminal Database. Other computers emit
news only for TYPE 8. Thus a matching named database takes precedence over bank
type. Each category has fixed variants for signed counts 0/1, 2 and 3. Counts
outside 0..3, including a negative wrapped counter, take the repeated-hack branch
and consume three scaled RandomNumber(3) draws at `0x08142840`, `0x08142870` and
`0x081428a0`. Social uses draw one for headline/third
paragraph, draw two for the second paragraph, and draw three for first/fourth.
Academic and criminal use draw one for headline/fourth, draw two for second,
and draw three for first/third. Bank uses draw one for headline/second, draw two
for first and draw three for third/fourth. Other categories return without draws.

The common tail obtains Date::GetLongString from AccessLog+8, not the current
world date. Date::GetLongString at 0x08121a00 formats hour:minute.second, day,
English month and year. The stream order at 0x08142a80..0x08142b70 is first,
second, occurrence sentence, third, fourth, then an empty final stream, separated
by two newlines. Absent paragraphs keep their separators. Text retains native
spelling and spacing. The caller supplies type 1, the target address and a null
second argument. `News::SetData` at `0x08106620` stores a single space for
that null field in Linux x86 Ghidra revision `1792877132011:0c9fe5fc:3`.
CompanyUplink::CreateNews at 0x08103730 supplies the current date when unset
and prepends the entry, including for equal dates.

The standalone keeps these game choices in missions.generate under
mission-generation-v12. C++ carries the actual visible incident through the
sweep callback; the owner and occurrence date no longer travel as a name alone.
The news host declares one bounded SessionNews and validates selected catalog
recipes before the outer publication. The English calendar is rendered when
captured, while headline/details recipes and selected branch arguments persist.
Known history is required; unknown/full history, unauthorized/malformed text or a
later failed world effect rejects the whole candidate. This atomic rollback and
bounded history are standalone integrity contracts, not recovered native limits.
Body 46 is unchanged; runtime v213 records the added host surface.

[Independent news vectors](../../tests/computer_hacked_news.py) cover category
precedence, count branches, wrapped counters, all draw values, occurrence dates,
pre-chance RNG order, unknown/full history, retained entry order and save round
trips, including preservation of an earlier type-1 item with an empty field.
[Live breach checks](../../tests/trace_breach.py) cover default/custom
selection, stale/duplicate/failed publication, invalid news arguments, logging
equality and fresh-process continuation. ALL-file completion news has separate
[theft](all-file-theft.md) and [deletion](file-deleter.md) evidence.

#### Bank breach news across a retail reload

A windowed macOS 1.6.9 probe staged four suspicion-2 NPC logs in a
running bank with its recent count set to zero and trace action set to 8.
The log dates differed, with one hour between incidents. The per-computer
check at `0x1000d9f20` processed all four pairs and incremented both
counters four times. The first three incidents drew only their investigation
rolls. The fourth drew three news choices before its investigation roll.
All four rolls declined, leaving the board intact.

Four type-1 stories appeared at the front of the list in reverse incident
order. Each carried the sweep date, the bank address, one space in the
second field and the date of its own incident in the body. Another save and
reopen retained the rows and the processed log pairs. Rechecking the bank
published no further stories. The probe supplied the logs and seed, called
the computer's check directly and read the saved rows.

## Investigator selection and scheduling

WorldGenerator::GetRandomAgent 0x08156aa0 traverses the people tree's converted
index array and retains targetable people whose signed Uplink rank is above
zero and whose status is zero. At `0x08156b70`–`0x08156b78` the signed test
skips zero and negative ranks before calling GetStatus. Ghidra revision
`1792877132011:0c9fe5fc:3` confirms that branch. The standalone selector
passes saved signed ranks to Lua so a negative rank on one person cannot
abort the cohort scan.
Default vectors verify the rank gate. A replacement reads the signed int32
minimum.
Person::SetIsTargetable 0x08163880 and GetStatus 0x08163840 prove the two fields
at +0x220/+0x224. Selection is not a test of a C++ Agent subclass or handle.
Person::Person 0x08165250 initializes status at +0x224 to zero and targetability
at +0x220 to true. This native constructor does not establish the missing status
of an older standalone person. Agent::Agent 0x08102110 calls Person::Person and
constructs empty link/code/mission containers. Player::Player at 0x081664a0 and
0x08166530 calls Agent::Agent without another status write. Selected standalone
opening now uses this zero/empty contract for an explicitly missing NPC domain
with known population. That legacy policy is defined separately from native save
facts in the [preparation contract](../content/npc.md#npc-mission-dispatch-candidates).
GetRandomAgent draws one uniform index from the retained array, or generates an agent when
empty. GenerateAgent creates the associated computers/person/records and draws
the Uplink rating through native RandomNormalNumber(7,7) and integer conversion.
NameGenerator::GeneratePersonName 0x081406a0 removes the selected surname;
GenerateAgentAlias 0x081405d0 removes the selected alias. LoadNames 0x0813ff40
refills each empty process list from its resource and removes the last loaded
token. Initialise 0x0813f440 is empty; Shutdown 0x081409c0 clears these lists and
is called by World destructors. These findings establish mutable factory inputs,
not their standalone save/migration contract. The independently selected person factory prepares its
naming pools, constructor, social/criminal/academic/financial records and RNG;
checked uptake composes that complete candidate.

The skill used by AttemptMission_TraceUser is the Uplink rating, not an additional
statistic: Person constructs Rating at +0x188 (0x08165250), GenerateAgent passes
that subobject to SetUplinkRating, and SetUplinkRating 0x08166720 stores at
Rating+0x84. Their sum is Agent+0x20c, the attempted lookup's skill field.

NotificationEvent::GiveMissionToNPC 0x0816bcf0 selects this investigator before
inspecting the pending board.
In board order it accepts nonzero mission types whose minimum rating is no
greater than the investigator's rating, excluding type 6 naming that same
investigator as the target. Mission::SetMinRating 0x08104130 proves +0x2d4.
The first eligible NPC-priority mission is assigned immediately without an age
test, and its attempt is scheduled at this notification's date plus
RandomNumber(2)+1 hours. Priority therefore does not mean immediate tracing.

Eligible nonpriority missions must have creation date plus seven days strictly
before the current world date. They are collected in increasing difficulty,
preserving scan order for ties; SetDifficulty 0x08104110 proves +0x2d0. With
N candidates, the native index uses a normal draw with arguments (N>>2,N>>1),
converted to integer and clamped below at zero. The selected mission is assigned and its
attempt scheduled at the notification date plus RandomNumber(4)+1 hours.
Exact normal-draw/index bounds require the existing numeric/RNG contract rather
than substituting a uniform selection. At most one mission is assigned per
notification. With or without an assignment, type 6 recurs after 480 minutes
from its prior event date.

Fresh disassembly at 0x0816bec2..0x0816bed8 stores N>>1/N>>2 as float arguments.
After RandomNormalNumber, 0x0816bee0..0x0816bf15 sets x87 truncation toward zero,
converts the extended result directly and masks negative indices to zero. There
is no upper clamp or final binary32 result store. A singleton candidate still
calls RandomNormalNumber(0,0), consuming its twelve draws before the attempt delay.

The standalone [NPC dispatch contract](../content/npc.md#npc-mission-dispatch-candidates)
implements private selected investigator, board-selection and cadence candidates.
Captured optional rank/status is explicit. Unknown observations reject when the
selected rule reads them; an empty eligible cohort requests the independently
selected Agent factory. Checked uptake now composes that result, assignment,
advances, grants, attempt scheduling and cadence under one world guard. Successful
progress is logged only after publication. Synthetic checks do not establish
native execution or the complete interactive diagnostic journey.

GiveMission appends to the agent's queue: LList<Mission*>::PutData 0x081023d0
delegates to PutDataAtEnd. It applies half/full advance payment for payment
statuses 1/2 and grants the mission's links/codes. The mission is removed from
the pending board. AttemptMissionEvent stores an agent name, not a captured
mission pointer. On execution it resolves that person and attempts the queue
head. A later assignment therefore cannot assume its own mission is the one
that a particular attempt event will execute.

ScheduleStartingEvents inserts native type 3 (breaches) before type 6 (NPC
uptake), both at the current world date. For these event kinds the native opening
order is generation, breach/reset, daily fine checks, NPC uptake, expiry, interest.
This ordering belongs in the shared saved queue; neither notification supplies
a separate catch-up loop or per-hop timer. Initial scheduling for restored
standalone worlds lacking these facts remains an explicit migration decision.

### Checked uptake and assignment order

Read-only recovery on 2026-11-19 reused the verified `/Users/alex/Uplink.gpr`,
exact `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc, base `0x08048000`, SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Responses retained revision `1792877132011:770c9b27:4`, unsaved false. The instance
and program stayed unchanged; no native execution or database mutation occurred.

Fresh decompilation of GiveMissionToNPC (`0x0816bcf0`) confirms that both priority
and aged-job branches call Agent::GiveMission and remove the board entry before
drawing the attempt delay. The priority branch skips normal selection draws.
The recurring event is created after assignment/attempt scheduling, independently
of whether a job was selected, from the notification's prior date plus 480 minutes.
Agent::GiveMission (`0x08101cf0`) appends before applying an advance, then grants
links in mission order and codes through the mission's converted tree arrays.
Status 1 uses signed integer division toward zero for half payment; status 2 uses
the full signed payment. Neither branch changes the stored payment terms.

Person::ChangeBalance (`0x08164610`) resolves the independently saved selected
account index, does nothing for a known empty account list and calls
BankAccount::ChangeBalance (`0x08107ff0`) for a real account. The bank adds with
32-bit arithmetic and appends a type-1, suspicion-zero log at the current game
date with source unknown, raw owner and the supplied description in data1. Its
Player-only overdraft/fine branch does not run for NPC advances. Native NPC
advances draw no RNG. A selected custom assignment can draw, so dispatch resumes
its RNG after that child and before the delay draw.

In Linux revision `1792877132011:0c9fe5fc:3`, GetRandomAgent
(`0x08156aa0`) calls RandomNumber (`0x08143e80`) with the eligible
array's size. GiveMissionToNPC (`0x0816bcf0`) passes bounds 2 and 4 for
the priority and aged attempt delays. The x87 routine returns the
truncated product of the raw draw, the positive bound and 2⁻³¹.
The default provider applies that conversion to one sample from the
portable session stream per call. The dispatch vectors check the index,
deadline and final RNG state. The uptake journey checks named attempts
and successors across reload.

GiveLink (`0x08100cf0`) prepends only a newly owned link, but always reveals its
shared location. GiveCode (`0x08101540`) leaves exact duplicates unchanged and
removes/reinserts a same-host parsed account-key match; distinct accounts can share
a host. The existing Player code mechanism now serves the NPC code owner too,
without adding a second protocol or credential authority.

GetRandomAgent (`0x08156aa0`) observes the complete people-tree conversion, not
only generated population. GeneratePlayer (`0x08155e70`) explicitly calls
SetIsTargetable(false); mailbox generation has the separate untargetable contract
above. The standalone adapter observes the full saved actor insertion order,
keeps Player untargetable, and uses saved population/mailbox targetability plus
nullable canonical rank/status. It does not filter to Agent subclasses or
substitute zero for an observation the selected rule requests. Selection of a
Player/mailbox queue is explicitly unsupported by this standalone assignment API.

ScheduleStartingEvents (`0x0816b5a0`) and NotificationEvent::Run (`0x0816d1f0`)
confirm type 2 generation, type 3 breaches, type 4 daily mission checks, type 6
uptake, type 8 expiry and type 9 interest in the supported opening subset. The
shared standalone queue now prepares a missing uptake phase at that position.
Default restored missing history uses the selected eight-hour cadence as explicit
migration policy; it is not proof of an older native deadline. Known phases skip
activation and remain captured.

[The current contract](../content/npc.md#checked-npc-uptake) maps this mixed native
callback to selected missions.npc-dispatch v3, world.person-factory and the new
missions.npc-assignment behavior. C++ owns scoped storage, log formatting, borrowed
lifetimes and checked publication. Lua owns choices, advances, grants and timing.
The split assign/attempt hosts preserve the assignment boundary before delay
RNG, including under replacement children. Runtime v252 records these bindings;
base stays 0.1.0 and body 54 is unchanged.

[Independent selection vectors](../../tests/npc_mission_dispatch.py) cover native
order/numerics and the complete 513-actor bound. [Live uptake checks](../../tests/npc_mission_uptake.py)
cover default/custom assignment, non-first current-account advances, signed terms,
paired logs, known empty accounts, code/link grants, no-offer factory requests,
borrowed owner stability,
late/stale/cancel/limit/history rollback, named queue-head execution, saved
continuation and logging on/off equality. Three uptake boundaries compare
uninterrupted execution with a separate process restart for default and custom
rules. The account overview displays balances 103 and -221, and a
catalog-only label change retains gameplay state. This bounded recurring advance
proof uses action 1. The complete interactive bounce/deletion
journey, other attempt types and native execution remain unverified.

## NPC persistence

Person::Save/Load at 0x08163d60/0x08163f10 persist the four-byte status at +0x224
beside the existing targetable byte. Agent::Save/Load at 0x080ff870/0x081012b0
save/load that Person, handle, links at +0x228, code tree at +0x23c and mission
list at +0x24c. Player::Save/Load at 0x08165ad0/0x08165ba0 delegate to Agent,
so the player's Person status is persisted too. Agent::Load removes malformed
or control-containing remembered codes after reading them. GiveCode at 0x08101540 bounds newly copied values to
127 bytes, keeps exact duplicates unchanged and replaces a same-host entry when
both parsed account keys match. Distinct account keys may share a host.
GiveLink at 0x08100cf0 prepends a new link and always reveals its shared location;
the player UI refresh is conditional, but that location effect is not.

AttemptMissionEvent::Save/Load at 0x08167e20/0x08167e80 persist the base event and
agent name. Load also has an older fixed-array branch. SetAgentName at 0x08168190
bounds it to 127 bytes. Run at 0x08168240 resolves World::GetPerson by that name
before calling Agent::AttemptMission. AttemptMission at 0x08100b10 reads queue
index zero, dispatches types 1/2/6/7/8 and destroys/removes the head afterward.
Types 3/4 do not call an attempt implementation, but still lose that head.
An empty queue has no mission effect. Event identity therefore remains independent
of the mission that caused scheduling, and more than one event can name a person.

The [standalone body-28 contract](../content/npc.md#npc-status-queues-and-attempt-storage)
is a deliberate mapping, not native save interoperability. An optional independent
domain captures every existing person's raw status, grants and queue plus player
status. It references canonical IDs and shares the board's mission allocator.
Unknown status stays unknown, including when decoding body 27. Malformed remembered
codes reject atomically instead of being silently deleted. Ordered vectors retain
code/queue order; no native pointer/tree layout is serialized. Named attempt events
share the existing checked date/sequence queue. Selected initialization prepares missing status
with known population and preserves known grants/queues/events without another
rule call. Independent default/custom coverage, invalid/late writes, cancellation,
publication retry and read-only fresh-process restart checks cover that boundary.
The [checked uptake contract](../content/npc.md#checked-npc-uptake) now composes
selected factory/assignment/grant/payment operations and publishes the named attempt
plus recurring phase. Opening initializes a missing phase through selected timing;
known phases skip activation. Selected [ALL-file attempts and native no-op cases](npc-trace-publication.md#file-attempts-and-establishconnection) now execute through
that owner too. [NPC bank transfers](npc-trace-publication.md#npc-bank-transfer-attempts)
now compose selected settlement and money-transfer consequences. [Shutdown attempts](npc-trace-publication.md#npc-shutdown-attempts) now
publish the target running flag and bounce evidence before head consumption.

## Investigation attempts and attribution

[Publication and canonical-cohort recovery](npc-trace-publication.md) establishes
the direct consequence call path, mailbox/Player insertion-order gap and bank
action-9 dependency that the live state adapter must preserve.

AttemptMission_TraceUser takes the first queued mission and resolves its named
hacker and first-link computer. It scans that target bank in increasing physical
slot order. Before testing suspicion or owner, it restores markers at skill >6
and modified entries at skill >8 using the same original-copy predicate as
TraceLog. Recovery can therefore change evidence unrelated to this mission.

A visible entry with nonzero suspicion and owner exactly matching the captured
hacker has its visible and present original suspicion cleared to zero. For a
type-2 connection entry this happens before resolving its source computer and
calling TraceLog with the target address as known destination, that entry's date
and the investigator's unchanged rating. Other matching types are cleared but
do not initiate lookup. Unknown source, missing chain or an endpoint without an
attributable person continues the outer target scan; earlier recovery/clearing
remains. A failed child lookup never causes parent-bank backtracking, as above.

An endpoint equal to the expected person's local host completes the mission.
Person::GetLocalHost 0x081643f0 proves the compared Person+0x90 field; remote host
is distinct at +0xa8. Otherwise the first person in the converted people-tree
array with that local host becomes the attributed hacker. Its name replaces the
mission's captured hacker (native capacity 63 bytes), and the mission completes.
It can therefore attribute a different person rather than simply report that
the original suspect was not found. Shared local hosts require traversal order,
not sorting by display name or an arbitrary map iteration.

ConsequenceGenerator::MissionCompleted dispatches type 6 to
MissionCompleted_TraceUser, which resolves the attributed person and calls
CaughtHacking only when that person's status is zero. This uses the existing
[action-bit consequence contract](connection-tracing.md#host-defaults-and-caught-effects),
not automatic disconnection or a newly invented passive penalty. Legal effects
that remain unsupported there remain unsupported here. Finally Agent::AttemptMission
destroys/removes the queue head regardless of a successful or exhausted attempt.
All hops and terminal matching occur within that scheduled attempt.

The standalone [target-attempt contract](../content/logs.md#target-bank-attempts)
adds selected attempt/attribute exports to world.log-trace. Lua owns target filtering,
recovery, clearing and attribution; C++ reuses the selected chain steps on cumulative
private banks and retains actual ordered observations. Person attribution has a
fresh VM so target-bank scans and person-tree construction each fit the existing
runtime bounds. The captured person list includes the separately owned player at
its creation position; it does not create a second player owner. Independent
synthetic vectors and custom replacements check candidates, rollback and logging
silence. No native execution, saved investigator, live publication or legal parity
is established by these checks.

## Ownership, diagnostics and standalone limits

The [standalone contract](../content/logs.md#live-log-tools) defines the
selected rules and checked publication boundary. Computer and account
persistence establish the two owners. The standalone wire mapping is defined
separately above.

Diagnostics observe the actual selected candidate and accepted publication.
They never call TraceLog again, emit raw log contents or infer successful
chain-breaking from a completed tool caption. Report the actual matched slot,
recovery operation, next host and stopping branch using safe IDs and counts.

Selected [admission/generation](../content/fines-and-investigations.md#breach-investigation-admission)
and [NPC dispatch/attempts](../content/npc.md#saved-trace-attempt-execution) now
compose these recovered actions. The optional NPC domain captures person status,
mission queues, named attempts and Connection history. Initialization fills only
missing facts; execution retains shared board order, queue-head dispatch,
admission RNG, grants and complete-world publication. Missing required history
rejects rather than inventing zero status or a route. Supported caught/legal
owners are mapped in [the publication evidence](npc-trace-publication.md).
Administration challenges and other log producers retain their own recovery
boundaries. Replacement behavior, cycle/depth bounds and unsupported operations
are standalone contracts rather than native guarantees.
