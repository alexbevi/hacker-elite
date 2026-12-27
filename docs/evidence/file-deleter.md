# File deletion and single-file mission prerequisites

## Reference and scope

Read-only MS8a1 recovery at standalone baseline `40400e3`. Manager status,
instances and doctor identify Ghidra 12.2/MCP 7.0.0, PID 9614 and project
`/Users/alex/Uplink.gpr`. Doctor retains its basename/qualified-path mismatch;
exact-path MCP reads confirm `/Linux/uplink.bin.x86`, x86:LE:32:default/gcc,
base 0x08048000, 6,710 functions, analyzed true, imported SHA-256
`ed9321f967e70fdc15bdfe4841f541053bee0bd58e0cdb9e0756be131d17106d`.
Function reads report `1792877132011:770c9b27:4`, unsaved false. No annotations,
binary changes or native execution were performed.

Selected rules and C++ controllers implement playable named-file deletion and
captured ALL completion. Default ALL parent generation, selected source/file
factories and running-computer destruction news are implemented.
[Paid default/custom ordinary type-2 continuation](#paid-all-deletion-continuation)
now covers captured and newborn sources with saved pending-news inspection.

## Task contract

| Qualified function | Address | Observed contract |
| --- | --- | --- |
| FileDeleter::FileDeleter | 0x080c3b50 | Null source, memory index -1, phase 0, required/completed work zero, remote flag true. |
| FileDeleter::SetTarget | 0x080c36c0 | Only phase 0 accepts a DataBank object with a live file at the supplied memory slot. Retains bank/slot, resets completed, sets required to size*9. The control ID's fileserverscreen substring sets the remote flag. |
| FileDeleter::Tick | 0x080c2e20 | No work or source checks without a visible interface. Phase 0 with a bound source changes to phase 1 and Deleting..., without consuming the supplied allocation. Phase 1 checks remote connection, then a live source, then positive allocation. Each unit increments completed; at required it enters phase 2, shows Finished and removes the source. It discards surplus allocation. |
| FileDeleter::Tick, phase 2 | 0x080c2e20 | A later visible tick clears source/slot/work, restores phase 0 and remote=true, resets progress width to 120 and reveals Select target. This reset does not consume work or recheck the deleted source. |
| FileDeleter::IsInterfaceVisible | 0x080c2330 | Tests for filedeleter_border PID. The table at 0x081a28e8, slot +0x1c, points here, resolving Tick's virtual visibility check. |
| FileDeleter::CreateInterface | 0x080c2800 | Title at 265,450,20,15 using software/del.tif. Border at 285,450,120,15; progress at 285,450,120,13; close at 405,450,13,13. Uses Select target and native title/progress/close tooltips. |
| FileDeleter::MoveTo | 0x080c37f0 | Moves title at x,y, border x+20,y, progress x+20,y+1, close x+140,y+1, then raises all controls. |
| FileDeleter::BorderClick / CloseClick | 0x080c3150 / 0x080c31b0 | Select this PID / remove this task and stop work. |
| FileDeleter_ReSetTargetProgram | 0x080c2b80 | Reselects only the eligible last-target PID, cancelling its control animations first. Tick calls it after completion and reset. |
| TaskManager::SetProgramTarget | 0x080dbce0 | Forwards object/control/slot to the selected task, then remembers and deselects it, even if that task ignores the target. |
| TaskManager::RunSoftware | 0x080dbd50 | Constructs FileDeleter for the installed File_Deleter identity, then uses the shared version/register/select path. |
| FileServerScreenInterface::FileClick | 0x0809af70 | Running firewall rejects before row targeting. Real rows forward their bank/memory start; Memory uses its existing individual-slot path. Native access logging remains a separate mechanism. |
| DataBank::RemoveData / RemoveDataFile | 0x08112a00 / 0x08112940 | Resolves the selected memory slot, removes its one sparse Data entry and all memory references to that entry. Other entries and capacity remain. Marks formatted when no live files remain. |

SetTarget's LEA at 0x080c3731 computes size+8*size with no floating-point or
version/modem term. Its tail call is incompletely rendered by the decompiler.
Assembly 0x080c3763..0x080c378e passes MoveTo(button.x, button.y+button.height+1,
1000), verified against vtable slot +0x24 pointing to 0x080c37f0. Task phases,
visibility, movement interpolation, checked selection and source lifetime belong
to C++. The selected rule chooses work cost and deletion outcomes. The
[pack view](../content/file-tools.md#file-deleter-task-and-window) selects captions
and displayed counters. Reinspection of Tick at revision
`1792877132011:0c9fe5fc:47` confirmed the explicit full-width assignment at reset.

Native phase-1 work checks failure conditions even with zero allocation. A
zero-size file still needs the first positive unit, because the counter increments
before comparison. Lost remote connection or missing source removes the task
without deletion. Native retains a raw bank/slot, which can resolve a later
replacement; standalone task integration must capture FileId/session/bank identity and reject stale
publication. That typed lifetime guard is a deliberate integrity adaptation.

## ALL deletion completion

Read-only recovery on 2026-11-18 used the pinned Linux program and revision
recorded in [the access-log evidence](access-log-tracing.md). The reachable
MissionGenerator::IsMissionComplete_DestroyFile at 0x08131a40 resolves the
completion target's VLocation before the ALL test. ALL scans Uplink's ordered
news for type 3 or 6 and exact first-data-field equality with that address. It
tests neither dates nor the target's file bank. No match calls MissionNotCompleted
with "We have not heard word yet that the damage has been done." A known empty
bank alone cannot satisfy this predicate.

ConsequenceGenerator::MissionCompleted_DestroyFile at 0x081225f0 returns for named
files. For ALL, Player proceeds directly; a different Person consumes R(100) and
proceeds below 30. MissionGenerator::Generate_TraceHacker(Mission*, Person*) at
0x08134cc0 then resolves the first attached link and delegates to the existing
computer/person factory at 0x081343b0. This link is a distinct field from the
completion target. No numeric trace-action test, pending-board deduplication,
recent-hack increment or news generation precedes this factory call.
MissionGenerator::MissionCompleted at 0x0812f480 obtains World::GetPlayer for the
consequence dispatch; its recipient Person supplies the reply sender instead.
The live mail handoff therefore passes PLAYER, not the employer mailbox.

The selected missions.file-delete v2 predicate receives a delivery-time metadata
snapshot, target-location presence and the existing named-file observations.
Lua owns type/address matching and awaiting-news/completed outcomes. C++ exposes
no news text to this query and bounds borrowed access to one invocation. Selected
world.mail retains native retry/reward/score behavior. SessionMail captures the
completed mission before removal and requests missions.generate file_completed;
SessionSecurity publishes rewards, mail, removal, temporary records, pending
trace jobs and RNG through the existing world transaction. The command's scoped
first-link lookup is lazy, preserving NPC refusal before resolution. Atomic
rollback, captured-world guards and bounded storage are deliberate standalone
integrity contracts. No second breach clock or native eligibility rule is added.

Automatic and Contact paths admit type-2 ALL jobs. The default parent now
generates them through its selected child, and running-computer security sweeps
produce destruction news as described below. The paid UI check below covers
saved ordinary type-2 continuation. Body 46 retains the mission/news/job facts;
body 55 adds the captured category. Runtime v215 introduced the completion host surface and export.
[The claim contract](../content/file-tools.md#file-deletion-mission-claims)
and [completion contract](../content/fines-and-investigations.md#all-deletion-investigation-admission)
define the modding API independently of native layout.

[Native factory vectors](../../tests/trace_admission.py) check the distinct
Player/NPC chance, action/dedup bypass, counters and first-link refusal order.
[Live checks](../../tests/all_deletion_completion.py) cover native/default and
custom news matching, news arriving after Send, stale/late failures, committed diagnostics, duplicate jobs,
temporary records and fresh-process/logging equality. ALL theft uses its separate
typed admission contract. No native executable run or physical UI parity is claimed.
The default scenario also crosses a due breach event in the same update and
checks that mail-completion diagnostics precede its admission record.

ALL theft remains a separate contract. IsMissionComplete_StealAllFiles at
0x08131cb0 reads the destination at Mission+0x204, count/size pair at +0x244 and
category at +0x284; it scans numbered unencrypted files and can reduce payment.
MissionCompleted_StealFile at 0x081226f0 calls AllFilesStolen at 0x08142090 before
the trace admission chance. Its owned objective, numeric conversions, admission
and paid continuation are covered by the [ALL theft contract](all-file-theft.md).

## ALL generation and destruction news

Read-only recovery on 2026-11-19 retains the exact Linux reference and revision
above. No native execution or database change was performed.

| Function | Address | Observed contract |
| --- | --- | --- |
| MissionGenerator::Generate_DestroyFile | 0x0813dad0 | R(2) chooses single/ALL. ALL uses GetRandomComputer(0x46); an employer/target-owner match returns no mission without rerolling. |
| MissionGenerator::Generate_DestroyAllFiles | 0x0813b820 | Populate target Data and publish a type-2 ALL offer; no delivery server or temporary account. |
| DataBank::RemoveDataFile / Format | 0x08112940 / 0x08112ca0 | Removing the last Data sets byte +0x24; Format also sets it. |
| Computer::CheckForSecurityBreaches | 0x0810aec0 | After the running computer's ordered log scan, read the flag at Computer+0x114, draw R(4), publish deletion news, clear the flag and call ChangeSecurityCodes. |
| NewsGenerator::AllFilesDeleted | 0x08141aa0 | Build type-3 news for the exact computer address, category and current recent-hack count; no RNG inside this function. |

The target selector shares the [ALL theft pool/fallback](all-file-theft.md#empty-pool-native-target-birth).
The ALL deletion child draws difficulty from Normal(5,2), clamps it to at least
five and adds one for TYPE 4 or two for TYPE 64. Its payment mean is difficulty
times 1400, rather than theft's 1500. It draws the acceptance offset with R(2),
then the category with R(4), file count from Normal(10,5), encryption from
Normal(difficulty,difficulty), and each size from Normal(10,5). The recovered
branch has no theft-style seven-level encryption cap. Assembly at
0x0813b856..0x0813b878 truncates difficulty directly from the extended result.
At 0x0813b8a9..0x0813b8e3, integer difficulty*1400 is converted to binary32 mean;
its extended product with the binary64 0.3 literal at 0x081b8988 is stored to
binary32 variation. The returned normal payment is stored to binary32 before the
R(2) draw. At 0x0813b9b8..0x0813ba05, it is reloaded and truncated under the x87
control word; signed division toward zero and multiplication by 100 finish the
payment. File count, encryption and each size truncate directly from extended
results at 0x0813bc63..0x0813bcc7 and 0x0813bd91..0x0813bdba. Contact maximum at
0x0813c0a3..0x0813c0dc multiplies the integer payment by binary64 1.1 at
0x081b29c8 and truncates without an intermediate binary32 store. Raw memory reads
verify both double literals.

Generated titles use the first four owner bytes plus rsrch/corp/custmr/softw and
an index. Memory reads at 0x081b839a and 0x081b83a6 verify the decompiler's unnamed
corp and softw literals. Data has type 1, selected size/encryption, compression zero, version 1
and software type zero. Failed placement grows the bank by that file's size and
retries. Placement is randomized unless Player is currently connected to the
target. Hour R(96) and minute R(60) draws occur even when live creation does not
apply backdating. The mission retains raw ALL, its category, source link,
employer/contact, minimum/accept ranks and native Contact answers. Source and
mission publication must share one checked candidate and RNG cursor.

<a id="scaled-all-deletion-draws"></a>

In the pinned Linux program, `Generate_DestroyAllFiles` calls
`NumberGenerator::RandomNumber(int)` at `0x08143e80` for acceptance, category,
hour and minute from `0x0813b8e3`, `0x0813bc25`, `0x0813bff6` and
`0x0813c013`. Its conditional call at `0x0813c26f` enters
`DataBank::RandomizeDataPlacement` at `0x08112720`, which calls that scaler
twice per live file. The default pack applies the
[Linux bounded conversion](session-start-date.md#bounded-draw-arithmetic-across-builds)
to portable 31-bit draws and retains their order and both date draws on live generation.

ConsequenceGenerator::ComputerHacked 0x081228b0 calls AddToRecentHacks(1)
before its news and action checks, including when the trace-action value is below
eight. CheckForSecurityBreaches performs those calls before AllFilesDeleted.
Deletion prose therefore observes the count after all earlier log admissions,
rather than the value captured at sweep entry. The standalone live callback
applies earlier prefixes and supplies the current host counter to the same
selected world.all-deletion-news query. Custom admission counter changes remain
observable; C++ does not assume a fixed increment. Runtime v256 records this
corrected host input. Default/custom count regressions and combined ALL-claim
checks preserve counters, evidence, prior news and flag acknowledgment together.

The bank flag is a pending destruction observation. Completion must not infer
news from a currently empty bank. Native breach processing promotes or handles
each log first, then chooses SCIENTIFIC/CORPORATE/CUSTOMER/SOFTWARE with scaled
R(4) at `0x0810b188`, calls AllFilesDeleted and clears the flag before ChangeSecurityCodes. This
ordering places the category draw after any log-triggered investigation draws
and before reset draws. The non-running-computer branch uses ComputerDestroyed
instead and remains a separate recovery/implementation scope.

AllFilesDeleted chooses its introduction from recent-hack counts 0..1, exactly
two, or other values. Category selects the headline and two further paragraphs.
News::SetData receives type 3, the target address and a null second argument.
It stores a single space for that argument. Assembly
at 0x08141c12..0x08141c85 reads the final category paragraph from local_2f0,
the middle paragraph from local_238 and the introduction from local_180. It
inserts introduction, two newlines, middle, two newlines and final paragraph into
local_3a8. Calls at 0x08141cc5 and 0x08141cdf pass local_c8 to SetHeadline and
local_3a8 to SetDetails. Unmatched raw categories leave headline and both category
paragraphs empty, retaining the introduction and four trailing newlines. The
[existing completion predicate](#all-deletion-completion) then finds this news;
it does not generate it.

FileBank already preserves the pending flag through erase/format and saves.
The selected reset check now runs the native pending-flag branch after logs,
draws its category and activates world.all-deletion-news. The independent Lua
news child owns native type/recipes, signed recent-count selection and text
arguments; C++ fixes captured target/date and validates the private result.
SessionSecurity composes news and flag consumption with logs, credential/system
changes and shared RNG under its existing complete-world publisher. Earlier
news observations are applied before later log admission callbacks. This maps
running-computer production without inferring deletion from current bank contents.
[The canonical API](../content/security.md#all-deletion-news-candidates) records
scope, authority and errors. The default mission parent now composes selected
ALL-deletion generation. The paid ordinary type-2 check below covers the complete
source-deletion/news/claim path.
Mission::SetCompletion at 0x08104e80 copies the third nonnull argument into
Mission+0x204, asserts a length below 64 and terminates the 64-byte field. This
is the ALL-deletion category passed by Generate_DestroyAllFiles, separate from
the target at +0x184 and raw ALL at +0x1c4. Missing source data remains unknown
in standalone older saves rather than being reconstructed from text.

[Body 55 category storage](../content/sessions.md#saved-all-deletion-categories)
now retains the raw category independently of display text on assignments,
offers and NPC queues, with absent older history left unknown. Storage itself
runs no provider. The selected
[private generation factory](../content/mission-generation.md#all-deletion-generation-candidates)
now maps Generate_DestroyAllFiles to missions.all-deletion-generation, using
mission_generation.lua's all_deletion entry and shared C++ all_file_generation
mechanisms. Runtime v253 exposes captured source/contact, scoped bank operations,
one typed offer and ordered text/position operations. It omits theft delivery,
resource and account hosts. Display strings use missions.delete.all.* in the
English catalog; the raw category remains protocol state.

[Default/custom checks](../../tests/all_deletion_generation.py) compare independent
numeric/RNG and placement vectors, all four descriptions/full details/public
terms, encryption above seven, initial/live dates, sparse banks, source-only
links, custom/empty categories and save round-trips. Failure checks retain the
borrowed world across invalid scope, budgets, cancellation and late script errors.
The unchanged theft contract has its own regression check for the shared C++
mechanisms. These checks do not prove live parent admission, destruction-news
publication or a paid interactive deletion journey.

[Destruction-news checks](../../tests/all_deletion_news.py) now compare all four
category texts, unknown categories, signed recent counts and paragraph bytes
under default/custom providers. Live checks cover pending-but-refilled banks,
unflagged empty banks, credential/category draw order, one-shot flag consumption,
stale/cancel/error rollback, unknown/full news history and fresh-process world/
RNG/queue equality without read-only profile writes. Reset tests retain log
admission before the category draw. These synthetic checks do not establish a
paid ALL-deletion UI journey or offline destruction behavior.

[Live parent generation](../content/mission-generation.md#live-all-deletion-generation)
now maps Generate_DestroyFile to mission-generation-v17 and its scoped
all_deletion host. C++ shares the checked ALL-file child dispatcher with theft;
Lua retains family/target selection, empty-pool constructor order, the strict
same-company no-job result and both initial/live generation rules. Runtime v258
adds the parent binding; body 55 retains generated categories. This path creates
no delivery host/account/code. Newborn sources remain published when their owner
matches the employer. Existing targets need no delivery assets, and one free
host slot can retain a new source plus deletion offer.

[Parent vectors](../../tests/mission_generation.py),
[dispatch/admission checks](../../tests/all_deletion_dispatch.py) and
[birth checks](../../tests/all_deletion_birth.py) cover default/custom selection,
source-only objectives, preserved bank owners, typed failures, capacity/stale
rollback, saved categories and fresh-process continuation. The paid journeys
below cover ordinary type-2 and private type-4 sources. LAN access remains open.

## Paid ALL deletion continuation

[all-deletion-journey-contract](../../tests/all_deletion_journey.py) uses the
existing Desktop controllers for four synthetic macOS cases: default/custom
factories with captured/newborn ordinary type-2 sources. The shared independent
constructor and file-generation models select bounded native vectors and check
generation RNG and payment. The custom child changes payment to 777 and file
count to two after retaining the original draws. It uses public pack replacement;
no production UI, host API, runtime contract or saved schema changes.

The fixture suppresses initial offers, gives rank-six board access and postpones
NPC uptake, expiry and loans. The recurring parent and selected source/file
factories generate the actual offer and Data. Password Breaker and File Deleter
then remove every source file, including constructor background files. Claims
before deletion and after the bank becomes empty remain unpaid without news.
The checkpoint retains an empty bank and its pending-deletion flag, with no
fabricated news. Fresh-process opening preserves the complete encoded state and
read-only continuation leaves profile bytes and modification times unchanged.

Both continuations cross the saved SecurityReset event under a controlled clock.
The selected sweep clears the pending flag, publishes target type-3 news and
rotates credentials. Its next deadline is relative to the previous due date.
A new UI submission pays exactly once, adds difficulty to the Uplink score and
five to the Neuromancer score, removes the assignment and creates a Player trace
investigation. Finance, Status and employer completion mail present the actual
reward through the existing UI. The complete encoded state agrees after payment
and two further MissionGeneration deadlines, including news, banks, offers, RNG
and event order. The four-case check passed locally; the protected custom theft
scenario also passed after sharing the fixture/model changes.

These checks use generated SDL events, synthetic assets and ordinary type-2
sources. Protected mainframes have a separate check below. Physical input,
audio, pixel parity and NPC competition remain outside these checks.

### Paid mainframe ALL deletion

The Linux x86 reference at revision `1792877132011:57ded7a6:3` confirms that
`MissionGenerator::Generate_DestroyFile` at `0x0813dad0` selects the ALL source
with mask `0x46`. `Generate_DestroyAllFiles` at `0x0813b820` adds one to the
clamped difficulty for TYPE 4. `WorldGenerator::GenerateCentralMainframe` at
`0x081587f0` sets TYPE 4 and gives File Server a security threshold of 3. See
the [private entry and parent grant](ordinary-missions.md#central-mainframe-access).

The [mainframe journey](../../tests/all_deletion_journey.py) creates a private
type-4 source through the selected mainframe constructor and makes it the only
eligible target. The scheduled offer retains its real background bank, matches
the independent generation model and carries no delivery grant. The fixture
starts with a known public relay and a satisfied voice challenge. A same-company
bounce, live Password Breaker work and the parent Proceed action grant File
Server access. The Player disables Proxy and Firewall, then deletes each
background and mission file with File Deleter.

The saved empty bank remains unpaid until the sweep publishes type-3 news for
the same address, acknowledges the bank flag and rotates the admin credential.
Default and replacement file generation both reach payment and the Player
investigation. A fresh process matches the uninterrupted paid state and two
further generation boundaries without rewriting its input save.

### Paid generated LAN ALL deletion

The pinned Linux x86 reference at revision `1792877132011:57ded7a6:3` selects
LANs through the `0x46` mask at `0x0813dad0`. `Generate_DestroyAllFiles`
at `0x0813b820` adds two to difficulty for TYPE 0x40 and identifies the LAN in
the public brief. `IsMissionComplete_DestroyFile` at `0x08131a40` checks
matching news for the ALL objective. The running-computer sweep at
`0x0810aec0` publishes the news after observing the bank's deletion flag.

`all-deletion-lan-journey-contract` uses an original generated level-zero LAN
as the sole eligible source. The independent oracle checks payment and RNG
for the rank-seven offer. The fixture shares the upgraded gateway and
pre-satisfied voice challenge with the
[paid theft journey](all-file-theft.md#paid-generated-lan-all-theft). The
Player disables the level-five Proxy from the router, then discovers the
route and earns main-server file access. File Deleter returns to target
selection after each file, so the Player clears the mission and background
files in one visit.

Default and replacement rules both retain the unpaid assignment and the
flagged empty bank across a fresh-process reopen. The scheduled sweep reports
type-3 news for the source and keeps the LAN running. The TYPE 0x40 path of
`ChangeSecurityCodes` at `0x0810ac40` re-enables the systems and preserves the
admin and main-server passwords. The continuations agree on the reward,
Player investigation and full state after two more generation boundaries.

## Mission contract

### Claims for a dial-up target

Read-only Ghidra recovery on 2026-11-26 used the Linux program at revision
`1792877132011:0c9fe5fc:3`. IsMissionComplete_DestroyFile (`0x08131a40`)
resolves Mission+0x184 through World::GetVLocation. The named-file branch
gets the computer from that location and searches its DataBank. The ALL
branch instead accepts type 3 or 6 news whose first data field matches
Mission+0x184 byte for byte.

The selected mail adapter now supplies the named-file observation from the
modem's owning bank. The ALL predicate still receives the saved location.
The [deferred mail fixture](../../tests/session_mail.cpp) checks a named file
while present, deletes it after Send, and verifies the award after reopen.
A separate ALL claim retries after a bulletin for the owning address and
settles after a bulletin for the modem number.
[ALL theft's source and delivery lookup](all-file-theft.md#saved-objective-mapping)
also resolves the saved locations through their owning computers.

### Named and ALL deletion

Person::Update 0x08163a20 handles one queued message for a non-PLAYER recipient.
For a PLAYER sender, it scans matching mission contact and a body substring of
the mission description before IsMissionComplete 0x081325e0 dispatches type 2 to
IsMissionComplete_DestroyFile 0x08131a40. The claim needs a valid target
location. A named-file claim also needs its computer and file bank.

For a named file, DataBank::GetData(char*) 0x08112f40 scans valid Data entries
and compares exact titles with strcmp. Absence completes; presence replies
According to our sources, the file has not yet been deleted. It does not inspect
the player's files, attachments, backup locations, encryption or compression.
The ALL marker at 0x081b7f24 instead requires matching Uplink news type 3 or 6.
Without it, the response is We have not heard word yet that the damage has been
done. ALL and news therefore require separate mechanisms.

MissionCompleted 0x0812f480 uses the existing full/half/already-paid balance and
reply policy, Uplink difficulty score, Neuromancer change by mission type, linked
host hiding and success cue. The table load at 0x0812f61c reads 0x0818fbc0;
the first three signed int32 entries are 0,0,5. Type 2 therefore adds five
Neuromancer score. ConsequenceGenerator::MissionCompleted_DestroyFile 0x081225f0
returns immediately for named files. Only ALL can generate the retaliation
trace job. Person::Update removes the completed assignment and continues its
native incrementing-index scan. Existing mail ordering/publication remains the
starting point, with a new selected objective predicate and type-2 reward policy.

Generate_DestroyFile 0x0813dad0 draws the single/ALL branch, selects low-security
type 2 for a single file, and returns no mission on an employer/target-owner match.
Generate_DestroySingleFile 0x0813c520 creates unencrypted type-1 Data and a type-2
mission, uses real bank placement/growth/
randomization, and preserves distinct minimum/automatic-accept ranks and Contact
ceiling. Its payment mean is difficulty*800, unlike theft. Its details request
destruction of data/backups and a notice to the employer, without an attachment.
MS8a3a below implements type validation, claims and Contact facts. Full generation
numeric/store/conversion vectors, offer catalogs and initial/live generation remain
to be checked before enabling default offers. Starter B at 0x0815a450 is also separate from
the ordinary mixed-family attempts.

## Selected work rule

MS8a1 adds org.hackerelite.base:tasks.file-deleter through ContentSet::activate,
with FileDeleterRule as its C++ owner. The
[public contract](../content/file-tools.md#file-deleter-work-rule) defines required(size)
and advance(required,completed,units), with only a scoped publish(completed,erase)
candidate host during advance. There are no file, phase, UI, clock, RNG or storage
hosts. Fresh VMs prevent hidden locals from changing the next query. C++ bounds
inputs/results, requires one publication and retires failed/cancelled owners
without fallback. It does not reproduce the nine-unit factor or completion test.

The default rule chooses size*9. Zero allocation preserves progress without a
delete outcome. Positive allocation advances to at most max(1,required), emitting
erase at the threshold, retaining the native zero-size first-unit behavior.
Custom providers can change both calculations, suppress deletion at the threshold
or emit an earlier delete candidate. C++ must still validate the actual captured
file and atomically publish its removal in the later task slice.

Base 0.139.0/runtime v136 add file-deleter-v1, the twenty-fourth game behavior and
two exports, for 52 total. All schemas remain null. Numeric patches, catalogs,
record body 13 and known saved world facts are unchanged. Runtime fingerprints
remain diagnostic; the active selection owns future work. No task/VM progress is
serialized and File_Deleter remains unlaunchable until integration.

Local macOS checks pass:

```sh
cmake --build --preset dev --target file-deleter-contract hacker-elite
ctest --preset dev -R '^file-deleter-contract$' --output-on-failure
```

Because the exposed feature/runtime identity also changes, the shared loader/
snapshot check passes after building gameplay-pack-contract and
hacker-elite-pack-probe and running
`ctest --preset dev -R '^gameplay-pack-contract$' --output-on-failure`.

The rule check covers native costs at zero/normal/maximum bank size, zero work,
the exact completion boundary, surplus/INT32_MAX allocation, zero-size first work,
custom cost/speed/early/suppressed outcomes, repeated fresh exports, caller input
rejection without poisoning the rule, cancellation and malformed/late/budget/
heap/module-scope failures without fallback. Exact dependency updates in 85
existing fixtures change no other test logic. The app build checks staging of
the new script/manifest and runtime identity. No task, deletion, UI, save/reload,
native execution, other-OS or hosted-CI parity is established by this rule check.

<a id="ms8a2-task-and-window"></a>

## Task and window

Standalone baseline `664ebda`. Fresh exact-path project/metadata/Program
Information reads retain the reference identity above, including imported
SHA-256, analyzed state and saved revision 4. New RunSoftware/UplinkTask/
SetTargetProgram reads confirm that the Deleter branch reaches SetFollowMouse
before version/register/select. Tick assembly 0x080c2f9a..0x080c2fc7 uses FILD
completed, FILD required, FDIVP, multiply by the binary32 constant 120, then
truncate-controlled FISTP. There is no intermediate binary32 store. The common
binary80 progress-width helper therefore serves both file tools, including
masked integer-indefinite for a zero required count. No native changes or
execution were performed.

GameSession admits installed File_Deleter by canonical title and exact version,
then creates FileDeleterTask. The selected work provider is unchanged. C++ owns
Target/Deleting/Finished, bind/clear, visibility/source/connection guards and
last-target selection. Binding captures the bank/address, memory slot and full
FileInstance, computes selected work without changing the world, and preflights
the movement. A dropped/cancelled/stale target publishes no binding or selection.
Source identity, not a reused slot/title, authorizes later removal.

The first visible bound tick enters Deleting without spending its allocation.
Only later Deleting ticks query work. Hidden views skip phase and source checks.
Lost remote connection, missing/changed source and provider/preflight errors
retire the task without an unpublished bank change. Remaining connected at a
different host preserves native work against the captured source bank; it grants
no new target. Finished holds its source reference until a later visible reset.
Completion/reset reselect only when this handle is the eligible last target;
another selected task is preserved. Close stops pending work. Dropping a picked
up tool through the normal right-click path lets its close control be clicked.

An erase candidate clones/validates the source bank in a complete SessionState.
Its next window caption/progress is prepared before Desktop's nested Memory and
File Server preflight. Publication rechecks session/task/access/view identity,
source snapshot, selection and full record, normalizing only a changed save
generation. It swaps one bank in place, preserving borrowed bank addresses,
other Data, capacity and ID progression, then publishes no-throw task/view state.
An explicit save during preflight remains valid and retains its new generation.
World mutation during preflight rejects deletion. The UI publication callback
must invoke the checked commit once and cannot throw after that call.

The [Lua Deleter view](../content/file-tools.md#file-deleter-task-and-window)
selects the native icon, initial rectangles and moved offsets. FileToolWindow
shares rendering and movement with Copier and retains each tool's phase
captions and control IDs. FileTargetPosition includes the row height for
Deleter's below-row placement.

Both tools now receive the current input timestamp before callbacks. Previously
target movement could start at the last frame's time and finish immediately
after an idle gap. The Deleter idle-gap/pause check observes an intermediate
position at 500 ms rather than an already completed 1000-ms move. Native motion
and caption continuation remain C++, not selected gameplay work.

Six file-deleter.ui.* catalog entries map CreateInterface's title/progress/close
tooltips and Select target/Deleting.../Finished. Game identities remain
File_Deleter and stable control IDs. Base 0.140.0 versions UI text only; runtime
v136, 24 behaviors/52 exports, null schemas and record body 13 remain. Normal
saves preserve changed banks without source snapshots, tasks, pending targets,
phases or views. Type-2 mission storage/evaluation/generation are still pending.

The local macOS owning build/CTest selection is:

```sh
cmake --build --preset dev --target hacker-elite file-deleter-task-contract file-copier-task-contract file-server-page-contract memory-contract
ctest --preset dev -R '^(file-deleter-task-contract|file-copier-task-contract|file-server-page-contract|memory-contract)$' --output-on-failure
```

All four selected checks pass, run in focused groups as their inputs change.
The application also builds and stages source-matching base 0.140.0 content.

The task check covers default/custom work, hidden phases, first-tick allocation,
dropped/stale/reset targets, replacement Data, disconnect/other-route work,
last-target eligibility, world/caption/provider preflight failure, changed-world
rejection and intervening save generation. Real SDL mouse input launches the
installed tool, selects Memory/File Server rows, deletes actual Data and closes
the tool. A newly exposed unsupported glyph verifies remote-row failure before
bank publication, retaining original rows. Pixel checks observe the freed Memory
row and retained neighbor immediately after deletion, before its ordinary poll.
Default/custom explicit saves survive fresh subprocesses with identical full
records, no tasks, no writes and the expected Memory pixels. No implicit save
occurs in the tool flow.

The Copier task check retains its independent binary80 width vectors and
source/store, translation, fallback, cancellation and presentation checks. The
Memory/File Server checks cover shared targeting and publication consumers.
Only the new task driver and updated shared-target/width names change existing
test behavior; 85 other fixture files only advance exact base dependencies.

Optional HE_DELETION_UI_RETAIL_ROOT and HE_DELETION_UI_RETAIL_LAYOUT select
retail assets for the same macOS driver. Local GOG windows-linux archives/fonts
are loaded by the standalone SDL executable, without running the Linux binary.
The complete task/UI/restart driver also passes with these retail assets.
Inspected captures show the native DEL icon/progress frame, freed Memory range
and retained neighboring Data. Retail inputs/captures stay outside tracked files.
These checks do not establish physical-input, audible, pixel-identical or native
full-flow parity. No other-OS or hosted checks were run.

<a id="ms8a3a-named-file-claims"></a>

## Named-file claims

The same project/program/hash and revision `1792877132011:770c9b27:4` were read
again for this slice. Fresh decompilation confirms
IsMissionComplete_DestroyFile, Rating::ChangeNeuromancerScore `0x08166b60`,
MissionGenerator::MissionFailed `0x0812f100` and Generate_DestroySingleFile.
Rating stores signed-32 addition directly, without a score clamp. Rank selection
uses the eleven existing thresholds, with rank zero below -1024 and rank ten
above 2047. Increased/decreased rank uses the existing Neuromancer mail. Failure
changes Uplink score by -2*difficulty and leaves Neuromancer unchanged. The
single-file generator supplies the existing payment-times-1.1 Contact ceiling
and sets “The data will be well protected.” only when difficulty is greater than 4.

This mixed contract maps the objective and reward/retry/abandonment policy to
selected Lua. `missions.file-delete` consumes recipient, body, exact contact,
captured description, raw filename and copied known/present bank observations.
The C++ owner exposes only bounded literal contains. SessionMail derives presence
from valid canonical target-bank entries at deferred delivery. Unavailable data
returns unsupported instead of treating a native assertion as an empty bank.
`world-mail-v5` dispatches type 1/2 to independently selected predicates, then
prepares the existing compound reward and queue result. Type 2 adds five default
Neuromancer score using explicit signed-32 wrap; custom reward policy can replace
that value. Named completion has no new RNG or consequence mechanism.

C++ retains record validation, stable IDs, captured queue/session identity,
stale full-record checks and atomic publication. Body 14 extends supported mission
types to 1/2 without new fields. Older bodies reject type 2; known worlds decode
without rules, inferred facts or writes. Session initialization and board offer
hosts can declare type 2 through Lua. Default board admission preserves its
existing rank/upfront-payment policy; Contact fact preparation uses the native
deletion threshold/text. This named-file boundary did not implement ALL
admission/evaluation or default deletion generation. The current ALL completion,
generation and news paths are described [above](#all-generation-and-destruction-news).
The [public API](../content/file-tools.md#named-file-deletion-missions) is a standalone
contract, not a recovered native script interface.

Two English entries are added: `mail.incomplete.not-deleted` combines the native
present-file reason with MissionNotCompleted's existing automated-response suffix;
`missions.deletion.money_reason` owns the generator's optional Contact explanation.
Protocol names and saved file identities remain independent of that text.

Local macOS checks cover direct default/custom predicates, exact contact/UTF-8
substring matching, absent/present/unknown/ALL cases, attachment-free completion,
rank crossing, signed score wrap, odd full/half/already-paid payments and custom
reward changes. Session-mail checks bind those facts to real banks, including a
player backup, same-title non-Data replacement, Send-before-delete, retry after an
incomplete response, stale prepared completion, selected failure rollback,
abandonment without refund/deletion and equal restored/uninterrupted records.
Board, Contact-facts and record/storage checks cover Lua-authored offers,
ceiling/explanation threshold, assignments/offers round trips and the body-13/14
type boundary. The selected initializer case covers Lua-authored assignments.
The application builds with the new API; staged pack files match sources.

These are synthetic worlds and automated runtime/storage checks. They do not
establish default deletion generation, a paid UI/fresh-process journey, native
execution, physical input, audible output or broader gameplay parity.
[Generation](#ms8a3b-generated-deletion-missions) and
[paid ALL continuation](#paid-all-deletion-continuation) have separate checks.

<a id="ms8a3b-generated-deletion-missions"></a>

## Generated deletion missions

The pinned Linux program/revision was read again. Generate_DestroyFile
`0x0813dad0` draws RandomNumber(2): zero selects GetRandomLowSecurityComputer(2),
one selects the separately unsupported ALL branch. Matching employer/target owner
returns no mission without rerolling. Generate_DestroySingleFile `0x0813c520`
uses max(2,trunc(RandomNormal(2,2))) plus a bonus for native computer type 4.
The ordinary caller selects type 2, so this slice does not enable mainframes.
Starter B `0x0815a450` repeatedly chooses a distinct company/low-security target,
calls this helper and overrides minimum rating to 2. It remains outside the
current supported twenty-attempt startup subset and native warm-up.

Disassembly resolves the numeric stores:

- `0x0813c54e..575` truncates the extended difficulty result via FISTP under
  the toward-zero x87 control word.
- `0x0813c599..5c6` uses difficulty*800, multiplies by the binary64 0.3 at
  `0x081b8988`, stores variation/mean as binary32 inputs, and stores payment's
  returned normal result as binary32. `0x0813c650..687` truncates that stored
  payment and applies signed division by 100 then multiplication by 100.
- RandomNumber(2) follows payment generation and supplies acceptance difficulty
  plus 0/1, capped at ten. Minimum rank is difficulty capped at ten.
- `0x0813c5d1..5ea` stores difficulty/3 as the binary32 size-normal variation.
  `0x0813c5ef..623` directly truncates the returned extended result and adds one.
  There is no binary32 result store here, unlike theft's size path.
- Data title generation follows those normal draws. Data::SetDetails creates
  type 1, computed size, encryption/compression zero, version 1 and category zero.
  There is no encryption draw. Placement/growth, InsertData and conditional
  RandomizeDataPlacement follow before the description draw. The
  [single-file draw check](ordinary-missions.md#scaled-single-file-draws)
  confirms the Linux scaler and both connected and live branches.

The three native descriptions are Find and destroy crucial data on a mainframe;
Break into a rival computer system and sabotage files; and Hack into a computer
and delete key files. Public terms contain payment, difficulty and automatic
acceptance rank, without theft's storage requirement. Assigned details retain
location/address/filename/size and say Destroy this data and all backups, then
Send a notice of completion to the contact. This wording does not add a backup
predicate to the named-file evaluator. Backdating still consumes hours 0..95 and
minutes 0..59 in live generation, whose visible creation date remains current.
Payment-times-1.1 Contact terms and the difficulty>4 explanation use the MS8a3a
fact provider. GiveLink and CreateMission preserve canonical target/order.

Selected Lua `missions.generate` now emits the supported type-1 theft and type-2
named deletion branches using the native weight table and unrenormalized twenty
initial/one-live attempts. It retains the default host-family eligibility,
conditional draw order and bank placement rules. Unsupported ALL, encryption and
other families do not acquire manufactured successful jobs. C++ file_offer now
requires explicit kind 1/2, creates the Data and typed offer together, and retains
validated banks/IDs/publication. mission-generation-v3 retires v2's implicit type.
This is a standalone authoring API, not a native scripting interface. Base
0.142.0/runtime v138 retain 25 behaviors/53 exports, null schemas and body 14.

Five English entries own the three descriptions and public/assigned details.
The existing deletion money-reason entry remains separate. Known saved boards,
source banks and event/RNG state restore without rerunning generation. Selected
live policy supplies subsequent outcomes. C++ remains responsible for UI flow,
access, tool/queue lifetime, checked publication and storage.

Local macOS verification passed:

- `mission-generation-contract` compares 21 independent rational/binary32 vectors
  for initial/live mixed theft/deletion, connected/sparse banks, IDs, placement,
  terms and RNG continuation. It also checks custom objective type, malformed
  kind, retired v2, rollback/cancellation, scheduled order and saved continuation.
- `mission-expiry-contract` preserves expiry/combined-world publication under the
  explicit-kind API. The existing theft default/custom UI/restart journey also
  passes after migration to v3.
- `deletion-mission-journey-contract` uses real board Accept, password discovery,
  File Deleter, attachment-free Reply/Send and deferred payment. Default reward
  is 1500 credits with five Neuromancer score; custom Lua changes file size/name,
  payment, work to three units/GQ and reward to 794 credits/37 score. Finance,
  Status and employer reply captions present those results. Other files/offers
  remain; whole-record hashes, removed source data, scores and recurring offers
  survive a fresh process without storage writes or recovered tasks/access.
- The application builds. All shipped staged pack files match source, current
  JSON parses and changed documentation links/anchors resolve.

Captures use synthetic art/fonts and remain outside tracked files. The journey
fixture supplies the DEL icon needed by window preparation; a missing icon
correctly rolls back task installation. These checks do not establish native
execution, physical input, audible output, retail-font layout or full mixed-family
startup/RNG parity. ALL/news, mainframes, the full population/warm-up and other
mission families remain open.

<a id="ms8b3-encryption-changes-during-deletion"></a>

## Encryption changes during deletion

Fresh FileDeleter::Tick `0x080c2e20` recovery under the exact reference/revision
above confirms that phase one resolves Data and checks presence before work.
It does not compare stored metadata or read encryption. Required work remains
from initial binding. Decrypter makes legitimate metadata changes possible
between dispatches, exposing an overly broad standalone source check.

The task now retains FileId rather than freezing the initial FileInstance.
Same-ID encryption changes between ticks leave deletion active; a replacement
ID at the memory slot still retires it. Each publication continues to capture
and recheck the full current value and world, so a change during preflight
cannot be overwritten. The Lua work/delete rule, phases, renderer, saved layout
and script API are unchanged. Focused same-ID encryption-change and stale
metadata-preflight cases pass in the existing local macOS task contract, along
with its default/custom, replacement, rollback and UI/restart coverage. The
application builds with the narrowed guard.
